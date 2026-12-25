#!/usr/bin/env python3
"""Headless 3.3.5a (build 12340) client probe for the RUNBOOK checks (§3, §4, H1b).

It does what a game client does up to the character screen: SRP6 login on the authserver, realm list, world
server authentication (AUTH_OK) and the character list. It does not enter the world.

    CLIENTPROBE_PASSWORD=... deploy/clientprobe.py login HOST PORT ACCOUNT [WORLD] [--create-character NAME]
                                                    [--delete-character NAME]
        WORLD is "realm" (default: the address the realm list advertises) or HOST:PORT to override it.
        Either way the first realm's ID is sent to the world server, which checks it.
        Exit 0 only after world AUTH_OK and a character list. Exit 1: a network or protocol step failed and is
        printed as "FAILED: <stage>: ..." with stage auth-connect, auth, world-connect or world. The realm is
        closed only on "FAILED: auth-connect: ConnectionRefusedError". Exit 64: usage; HOST, PORT, ACCOUNT
        (1-17 characters, the core's limit) and WORLD are checked before any connection is opened.
        The character names on the account are printed. --create-character first creates NAME
        (human warrior; letters only, 2-12) over the protocol, as the client's create screen does;
        --delete-character NAME deletes one of the account's characters the same way (not both in one
        call). Both check the final character list: NAME must be in it after a create and absent after a
        delete, or the exit is 1.
    CLIENTPROBE_PASSWORD=... deploy/clientprobe.py mksql ACCOUNT
        Prints one INSERT that creates ACCOUNT (level 0) with that password, for a staging or test stack.
        ACCOUNT must be 3-16 characters A-Z, 0-9 or _. The INSERT fails if the account already exists;
        it never deletes or changes an existing account. Remove it afterwards with `account delete ACCOUNT`.

The password is read from the environment so it does not appear in the process list or shell history.
Standard library only.
"""
import hashlib
import hmac
import os
import re
import socket
import struct
import sys

N = int("894B645E89E1535BBDAD5B8B290650530801B18EBFBF5E8FAB3C82872A3E9BB7", 16)
G = 7
BUILD = 12340
SERVER_ENCRYPTION_KEY = bytes.fromhex("CC98AE04E897EACA12DDC09342915357")  # src/common/.../AuthCrypt.cpp
SERVER_DECRYPTION_KEY = bytes.fromhex("C2B3723CC6AED9B5343C53EE2F4367CE")
REALM_FLAG_SPECIFYBUILD = 0x04
ACCOUNT_RE = re.compile(r"[A-Z0-9_]{3,16}")
LOGIN_ACCOUNT_RE = re.compile(r"[A-Za-z0-9_]{1,17}")  # MAX_ACCOUNT_STR = 17 (AccountMgr.h)
PORT_RE = re.compile(r"[0-9]{1,5}")
SMSG_AUTH_CHALLENGE, CMSG_AUTH_SESSION, SMSG_AUTH_RESPONSE = 0x1EC, 0x1ED, 0x1EE
CMSG_CHAR_ENUM, SMSG_CHAR_ENUM, AUTH_OK = 0x037, 0x03B, 0x0C
CMSG_CHAR_CREATE, SMSG_CHAR_CREATE, CHAR_CREATE_SUCCESS = 0x036, 0x03A, 0x2F
CMSG_CHAR_DELETE, SMSG_CHAR_DELETE, CHAR_DELETE_SUCCESS = 0x038, 0x03C, 0x47
CHAR_ENUM_FIXED_AFTER_NAME = 8 + 1 + 8 + 12 + 12 + 1 + 12 + 23 * 9  # Player::BuildEnumData, 3.3.5a


def le(n, length=32):
    return n.to_bytes(length, "little")


def from_le(b):
    return int.from_bytes(b, "little")


def sha1(*parts):
    h = hashlib.sha1()
    for p in parts:
        h.update(p)
    return h.digest()


def srp_x(salt, user, password):
    return from_le(sha1(salt, sha1(f"{user.upper()}:{password.upper()}".encode())))


def sha1_interleave(s):
    """Session key from the 32-byte little-endian S, as SRP6::SHA1Interleave (src/common/.../SRP6.cpp)."""
    p = 0
    while p < len(s) and not s[p]:
        p += 1
    if p & 1:
        p += 1
    p //= 2
    even, odd = sha1(s[0::2][p:]), sha1(s[1::2][p:])
    return bytes(v for pair in zip(even, odd) for v in pair)


class StageError(RuntimeError):
    """A failure tagged with the step it happened in: auth-connect, auth, world-connect or world."""

    def __init__(self, stage, error):
        super().__init__(f"{type(error).__name__}: {error}")
        self.stage = stage


def connect(stage, host, port):
    try:
        return socket.create_connection((host.strip("[]"), int(port)), timeout=10)  # [v6] -> v6
    except OSError as e:
        raise StageError(stage, e) from e


def recv_exact(sock, n):
    data = b""
    while len(data) < n:
        chunk = sock.recv(n - len(data))
        if not chunk:
            raise ConnectionError(f"connection closed after {len(data)}/{n} bytes")
        data += chunk
    return data


class Arc4Drop1024:
    def __init__(self, key):
        s = list(range(256))
        j = 0
        for i in range(256):
            j = (j + s[i] + key[i % len(key)]) & 255
            s[i], s[j] = s[j], s[i]
        self.s, self.i, self.j = s, 0, 0
        self.crypt(bytes(1024))

    def crypt(self, data):
        s, out = self.s, bytearray()
        for b in data:
            self.i = (self.i + 1) & 255
            self.j = (self.j + s[self.i]) & 255
            s[self.i], s[self.j] = s[self.j], s[self.i]
            out.append(b ^ s[(s[self.i] + s[self.j]) & 255])
        return bytes(out)


def auth_login(host, port, user, password):
    """Returns (session key, list of (realm id, realm name, advertised address))."""
    name = user.upper().encode()
    sock = connect("auth-connect", host, port)
    body = (b"WoW\0" + bytes([3, 3, 5]) + struct.pack("<H", BUILD) + b"68x\0" + b"niW\0" + b"SUne"
            + struct.pack("<I", 0) + bytes(4) + bytes([len(name)]) + name)
    sock.sendall(bytes([0, 8]) + struct.pack("<H", len(body)) + body)
    head = recv_exact(sock, 3)
    if head[2] != 0:
        raise RuntimeError(f"logon challenge refused, error {head[2]} (unknown or banned account?)")
    b_pub = from_le(recv_exact(sock, 32))
    g = from_le(recv_exact(sock, recv_exact(sock, 1)[0]))
    n = from_le(recv_exact(sock, recv_exact(sock, 1)[0]))
    salt = recv_exact(sock, 32)
    recv_exact(sock, 16)
    security_flags = recv_exact(sock, 1)[0]
    if security_flags:
        raise RuntimeError(f"account needs a PIN, matrix or token (security flags {security_flags:#x}); unsupported")
    if (g, n) != (G, N):
        raise RuntimeError("unexpected SRP6 parameters")
    a = from_le(os.urandom(19))
    a_pub = le(pow(G, a, N))
    b_bytes = le(b_pub)
    u = from_le(sha1(a_pub, b_bytes))
    x = srp_x(salt, user, password)
    s = le(pow((b_pub - 3 * pow(G, x, N)) % N, a + u * x, N))
    key = sha1_interleave(s)
    hn_xor_hg = bytes(i ^ j for i, j in zip(sha1(le(N)), sha1(le(G, 1))))
    m1 = sha1(hn_xor_hg, sha1(name), salt, a_pub, b_bytes, key)
    sock.sendall(bytes([1]) + a_pub + m1 + bytes(20) + bytes([0, 0]))
    proof = recv_exact(sock, 2)
    if proof[1] != 0:
        raise RuntimeError(f"logon proof refused, error {proof[1]} (wrong password?)")
    if recv_exact(sock, 20) != sha1(a_pub, m1, key):
        raise RuntimeError("server proof mismatch")
    recv_exact(sock, 10)
    sock.sendall(bytes([0x10]) + bytes(4))
    cmd, size = struct.unpack("<BH", recv_exact(sock, 3))
    if cmd != 0x10:
        raise RuntimeError(f"expected a realm list (0x10), got {cmd:#x}")
    data = recv_exact(sock, size)
    realms, off = [], 6
    for _ in range(struct.unpack_from("<H", data, 4)[0]):  # AuthSession.cpp HandleRealmList, 3.x layout
        _type, _locked, flags = data[off:off + 3]
        off += 3
        end = data.index(b"\0", off)
        realm_name = data[off:end].decode(errors="replace")
        off = end + 1
        end = data.index(b"\0", off)
        address = data[off:end].decode(errors="replace")
        off = end + 1 + 4 + 2  # population (float), character count, timezone
        realm_id = data[off]
        off += 1
        if flags & REALM_FLAG_SPECIFYBUILD:
            off += 5
        if off > len(data):
            raise RuntimeError("realm list: truncated realm entry")
        realms.append((realm_id, realm_name, address))
    if off + 2 != len(data):  # 3.x trailer: uint8 0x10, uint8 0x00
        raise RuntimeError(f"realm list: {len(data) - off} trailing bytes, expected 2")
    sock.close()
    return key, realms


def parse_char_enum(data):
    chars, off = [], 1
    for _ in range(data[0]):
        guid = struct.unpack_from("<Q", data, off)[0]
        off += 8
        end = data.index(b"\0", off)
        chars.append((guid, data[off:end].decode(errors="replace")))
        off = end + 1 + CHAR_ENUM_FIXED_AFTER_NAME
    if off != len(data):
        raise RuntimeError(f"SMSG_CHAR_ENUM: parsed {off} of {len(data)} bytes")
    return chars


def world_login(address, realm_id, user, key, create=None, delete=None):
    """Authenticates on the world server; optionally creates or deletes one character; returns the names."""
    host, port = address.rsplit(":", 1)
    sock = connect("world-connect", host, port)
    size = struct.unpack(">H", recv_exact(sock, 2))[0]
    opcode = struct.unpack("<H", recv_exact(sock, 2))[0]
    payload = recv_exact(sock, size - 2)
    if opcode != SMSG_AUTH_CHALLENGE:
        raise RuntimeError(f"expected SMSG_AUTH_CHALLENGE, got {opcode:#x}")
    server_seed, client_seed, name = payload[4:8], os.urandom(4), user.upper().encode()
    body = (struct.pack("<II", BUILD, 0) + name + b"\0" + struct.pack("<I", 0) + client_seed
            + struct.pack("<III", 0, 0, realm_id) + bytes(8) + sha1(name, bytes(4), client_seed, server_seed, key)
            + struct.pack("<I", 0))
    sock.sendall(struct.pack(">H", len(body) + 4) + struct.pack("<I", CMSG_AUTH_SESSION) + body)
    decrypt = Arc4Drop1024(hmac.new(SERVER_ENCRYPTION_KEY, key, hashlib.sha1).digest())
    encrypt = Arc4Drop1024(hmac.new(SERVER_DECRYPTION_KEY, key, hashlib.sha1).digest())

    def read_packet():
        first = decrypt.crypt(recv_exact(sock, 1))
        if first[0] & 0x80:
            head = first + decrypt.crypt(recv_exact(sock, 4))
            length, op = ((head[0] & 0x7F) << 16) | (head[1] << 8) | head[2], head[3] | (head[4] << 8)
        else:
            head = first + decrypt.crypt(recv_exact(sock, 3))
            length, op = (head[0] << 8) | head[1], head[2] | (head[3] << 8)
        if length < 2:
            raise RuntimeError(f"bad world packet length {length}")
        return op, recv_exact(sock, length - 2)

    for _ in range(20):  # the server may send e.g. SMSG_WARDEN_DATA first
        op, data = read_packet()
        if op == SMSG_AUTH_RESPONSE:
            break
    else:
        raise RuntimeError("no SMSG_AUTH_RESPONSE")
    if data[0] != AUTH_OK:
        raise RuntimeError(f"world auth response {data[0]:#x}, expected AUTH_OK (0x0C)")
    print("world login OK (AUTH_OK)")

    def send(opcode, body=b""):
        sock.sendall(encrypt.crypt(struct.pack(">H", len(body) + 4) + struct.pack("<I", opcode)) + body)

    def wait_for(opcode):
        skipped = []
        for _ in range(500):  # the server also sends unsolicited packets (warden, addon info, account data, ...)
            op, data = read_packet()
            if op == opcode:
                return data
            skipped.append(f"{op:#x}")
        raise RuntimeError(f"no reply {opcode:#x}; skipped {' '.join(skipped[-20:])}")

    def enum():
        send(CMSG_CHAR_ENUM)
        return parse_char_enum(wait_for(SMSG_CHAR_ENUM))

    if create:
        send(CMSG_CHAR_CREATE, create.encode() + b"\0" + bytes([1, 1, 0, 0, 0, 0, 0, 0, 0]))
        result = wait_for(SMSG_CHAR_CREATE)[0]
        if result != CHAR_CREATE_SUCCESS:
            raise RuntimeError(f"character create result {result:#x} (0x2F = success)")
        print(f"character '{create}' created")
    if delete:
        guids = [g for g, name in enum() if name.lower() == delete.lower()]
        if len(guids) != 1:
            raise RuntimeError(f"character '{delete}' not found on this account")
        send(CMSG_CHAR_DELETE, struct.pack("<Q", guids[0]))
        result = wait_for(SMSG_CHAR_DELETE)[0]
        if result != CHAR_DELETE_SUCCESS:
            raise RuntimeError(f"character delete result {result:#x} (0x47 = success)")
        print(f"character '{delete}' deleted")
    names = [name for _, name in enum()]
    sock.close()
    return names


def main(argv):
    password = os.environ.get("CLIENTPROBE_PASSWORD", "")
    if not password or len(argv) < 2 or argv[0] not in ("login", "mksql"):
        print(__doc__, file=sys.stderr)
        return 64
    if argv[0] == "mksql":
        if len(argv) != 2 or not ACCOUNT_RE.fullmatch(argv[1].upper()):
            print("mksql: ACCOUNT must be 3-16 characters A-Z, 0-9 or _", file=sys.stderr)
            return 64
        user = argv[1].upper()
        salt = os.urandom(32)
        verifier = le(pow(G, srp_x(salt, user, password), N))
        print("INSERT INTO acore_auth.account (username, salt, verifier, email, reg_mail) "
              f"VALUES ('{user}', 0x{salt.hex()}, 0x{verifier.hex()}, '', '');")
        return 0
    opts = {}
    for flag in ("--create-character", "--delete-character"):
        if flag in argv:
            i = argv.index(flag)
            opts[flag] = argv[i + 1] if i + 1 < len(argv) else ""
            argv = argv[:i] + argv[i + 2:]
            if not re.fullmatch(r"[A-Za-z]{2,12}", opts[flag]):
                print(f"{flag}: NAME must be 2-12 letters", file=sys.stderr)
                return 64
    create, delete = opts.get("--create-character"), opts.get("--delete-character")
    if create and delete:
        print("--create-character and --delete-character cannot be combined", file=sys.stderr)
        return 64
    def valid_port(text):
        return bool(PORT_RE.fullmatch(text)) and 1 <= int(text) <= 65535

    def usage(why):
        print(f"login: {why}", file=sys.stderr)
        return 64

    if len(argv) not in (4, 5):
        print(__doc__, file=sys.stderr)
        return 64
    host, port_text, user = argv[1], argv[2], argv[3]
    world = argv[4] if len(argv) == 5 else "realm"
    # Local arguments are checked before any connection, so exit 1 always means a network or protocol step failed.
    if not (re.fullmatch(r"[A-Za-z0-9.-]{1,253}", host) or re.fullmatch(r"\[?[0-9A-Fa-f:]{2,39}\]?", host)
            and host.count("[") == host.count("]") and (host.startswith("[") == host.endswith("]"))):
        return usage(f"bad HOST {host!r}")
    if not valid_port(port_text):
        return usage(f"PORT must be 1-65535 in ASCII digits, got {port_text!r}")
    if not LOGIN_ACCOUNT_RE.fullmatch(user):
        return usage("ACCOUNT must be 1-17 characters A-Z, a-z, 0-9 or _")
    if world != "realm":
        whost, _, wport = world.rpartition(":")
        if not re.fullmatch(r"[A-Za-z0-9.-]{1,253}", whost) or not valid_port(wport):
            return usage(f"WORLD must be 'realm' or HOST:PORT, got {world!r}")
    port = int(port_text)
    stage = "auth"
    try:
        key, realms = auth_login(host, port, user, password)
        print("login OK")
        for realm_id, realm_name, address in realms:
            print(f"realm {realm_id} '{realm_name}' -> {address}")
        if not realms:
            raise RuntimeError("realm list is empty")
        realm_id, _, advertised = realms[0]
        address = advertised if world == "realm" else world
        ahost, _, aport = address.rpartition(":")
        if not ahost or not (PORT_RE.fullmatch(aport) and 1 <= int(aport) <= 65535):
            raise RuntimeError(f"bad world address {address!r}")  # server-advertised: a protocol failure
        stage = "world"
        names = world_login(address, realm_id, user, key, create, delete)
        print(f"character list received: {len(names)} character(s): {', '.join(names) or '-'}")
        lowered = [n.lower() for n in names]
        if create and create.lower() not in lowered:
            raise RuntimeError(f"'{create}' is not in the character list after the create")
        if delete and delete.lower() in lowered:
            raise RuntimeError(f"'{delete}' is still in the character list after the delete")
    except StageError as e:
        print(f"FAILED: {e.stage}: {e}")
        return 1
    except (OSError, RuntimeError, ValueError, IndexError, struct.error) as e:
        print(f"FAILED: {stage}: {type(e).__name__}: {e}")
        return 1
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
