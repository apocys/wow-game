#!/usr/bin/env python3
"""MorphDeck ID and string registry checker (SPEC-00 §2, §5, §6). Standard library only.

Run from anywhere; paths resolve from the repository root (three levels above this file) unless --root is given.

Checks, over every file in modules/mod-morphdeck/data/sql/**.sql:

1. Every integer literal, and every `SET @X := <value>`, in 900000-919999 or 9000000-9099999 is in the ID
   registry below (mirrored from SPEC-00 §2).
2. A retired ID appears only inside a DELETE statement. Quest 900002 is retired but creature/loot 900002
   (Thornback) is live, so that one is only checked in quest context.
3. Every creature display (`creature_template_model.CreatureDisplayID`, `creature_model_info.DisplayID` outside a
   DELETE) exists in data/sql/base/db_world/creature_model_info.sql, and every item `displayid` is the displayid of
   some stock row in data/sql/base/db_world/item_template.sql.
4. The `enum Text` in modules/mod-morphdeck/src/morphdeck_text.h matches the SPEC-00 §5 registry (names and ids)
   and the set of `module_string` ids inserted for 'mod-morphdeck'; each SQL text equals the registry text, and,
   where the C++ fallback (`case TEXT_X: return "...";`) can be parsed, it equals the SQL text too.

Exit status 0 when every check passes, 1 otherwise.
"""
from __future__ import annotations

import argparse
import re
import sys
from pathlib import Path

# --- SPEC-00 §2: ID registry -------------------------------------------------------------------------------------

LIVE_IDS = {
    900001: 'creature_template Purrli',
    900002: 'creature_template Thornback / creature_loot_template Thornback loot',
    900003: 'creature_template Warden Bramblewick',
    9000001: 'creature.guid Purrli, Northshire',
    9000002: 'creature.guid Purrli, Northshire',
    9000003: 'creature.guid Purrli, Northshire',
    9000004: 'creature.guid Purrli, Valley of Trials',
    9000005: 'creature.guid Purrli, Valley of Trials',
    9000006: 'creature.guid Purrli, Valley of Trials',
    9000020: 'creature.guid Warden, Northshire',
    9000021: 'creature.guid Warden, Valley of Trials',
    **{guid: 'creature.guid Thornback, Northshire' for guid in range(9000030, 9000035)},
    **{guid: 'creature.guid Thornback, Valley of Trials' for guid in range(9000035, 9000040)},
    900201: 'item_template Bramble Plate',
    900202: 'item_template Leaf Charm',
    900203: 'item_template Wind Curl',
    900301: 'quest_template First Thorn',
    900400: 'gossip_menu / npc_text Warden greeting',
    900401: 'npc_text Warden deck page',
    900101: 'fragment Wind Curl (characters DB only)',
}

# Retired everywhere: may only appear in a DELETE.
RETIRED_ANY = {
    900000: 'creature_template old demozone Warden',
    910001: 'creature_template / creature_model_info / creature.guid generator Purrli',
    9000010: 'creature.guid old Warden on map 9000',
}

# Retired only as a quest id (creature 900002 is live).
RETIRED_QUEST = {900002: 'quest_template old "The Lost Warden"'}
QUEST_TABLES = {
    'quest_template', 'quest_template_addon', 'quest_template_locale', 'quest_request_items', 'quest_offer_reward',
    'quest_details', 'quest_poi', 'quest_poi_points', 'quest_greeting', 'character_queststatus',
    'character_queststatus_rewarded', 'character_queststatus_daily', 'character_queststatus_weekly',
    'character_queststatus_monthly', 'character_queststatus_seasonal',
}
QUEST_RELATION_TABLES = {
    'creature_queststarter', 'creature_questender', 'gameobject_queststarter', 'gameobject_questender',
}

ID_RANGES = ((900000, 919999), (9000000, 9099999))

# --- SPEC-00 §5: string registry ---------------------------------------------------------------------------------

TEXTS = {
    1: ('TEXT_LOGIN', '|cff66ccffMorphDeck|r is active on this realm. Seek Warden Bramblewick, or type .morphdeck deck.'),
    2: ('TEXT_BOND_NEW', '|cff66ccffMorphDeck|r: {} bonded. Deck {}/{}. Fragment unlocked: {}.'),
    3: ('TEXT_BOND_REPEAT', "|cff66ccffMorphDeck|r: {}'s resonance is already part of your deck."),
    4: ('TEXT_STATUS', 'MorphDeck: Deck {}/{}, fragments {}, Wind Curl energy {}/{}.'),
    5: ('TEXT_NOT_LOADED', 'MorphDeck: your deck is still loading, try again in a moment.'),
    6: ('TEXT_GRANT_OK', 'MorphDeck: {} granted to {}.'),
    7: ('TEXT_GRANT_ALREADY', 'MorphDeck: {} already owns {}.'),
    8: ('TEXT_RESET_OK', 'MorphDeck: deck reset for {}.'),
    9: ('TEXT_CHAR_NOT_FOUND', "MorphDeck: character '{}' not found."),
    10: ('TEXT_USAGE_NAME', 'MorphDeck: a character name is required from the console.'),
    11: ('TEXT_DISABLED', 'MorphDeck is disabled on this realm.'),
    20: ('TEXT_ENERGY_LOW', '|cff66ccffMorphDeck|r: not enough Wind Curl energy ({}/{} needed).'),
    21: ('TEXT_ENERGY_SPENT', '|cff66ccffMorphDeck|r: Wind Curl! Energy {}/{}.'),
    22: ('TEXT_ITEM_GIVEN', '|cff66ccffMorphDeck|r: you receive the Wind Curl.'),
    23: ('TEXT_BAGS_FULL', '|cff66ccffMorphDeck|r: your bags are full. Ask Warden Bramblewick for your Wind Curl.'),
    30: ('TEXT_GOSSIP_DECK', 'Show me my Morphdeck.'),
    31: ('TEXT_GOSSIP_REISSUE', 'I lost my Wind Curl.'),
    32: ('TEXT_GOSSIP_BACK', 'Back.'),
    33: ('TEXT_DECK_HEADER', 'Morphdeck {}/{} - Wind Curl energy {}/{}'),
    34: ('TEXT_DECK_OWNED', '[{}] {} - {}'),
    35: ('TEXT_DECK_UNKNOWN', '[{}] ??? - undiscovered'),
}
MODULE_NAME = 'mod-morphdeck'

# --- SQL tokenizer -----------------------------------------------------------------------------------------------

TOKEN_RE = re.compile(r"""
    (?P<ws>\s+)
  | (?P<comment>--[^\n]*|\#[^\n]*|/\*.*?\*/)
  | (?P<string>'(?:[^'\\]|\\.|'')*')
  | (?P<dstring>"(?:[^"\\]|\\.|"")*")
  | (?P<ident>`[^`]*`)
  | (?P<var>@@?\w+)
  | (?P<number>\d+(?:\.\d+)?(?:[eE][-+]?\d+)?)
  | (?P<word>[A-Za-z_][\w$]*)
  | (?P<punct>:=|<=|>=|<>|!=|[-+*/%(),;.=<>])
""", re.VERBOSE | re.DOTALL)


class Token:
    __slots__ = ('kind', 'text', 'line')

    def __init__(self, kind: str, text: str, line: int):
        self.kind, self.text, self.line = kind, text, line

    def value(self) -> str:
        if self.kind == 'string':
            body = self.text[1:-1].replace("''", "'")
            return re.sub(r'\\(.)', lambda m: {'n': '\n', 'r': '\r', 't': '\t', '0': '\0'}.get(m.group(1), m.group(1)),
                          body)
        if self.kind == 'ident':
            return self.text[1:-1]
        return self.text


def tokenize(text: str, path: Path) -> list[Token]:
    tokens, pos, line = [], 0, 1
    while pos < len(text):
        m = TOKEN_RE.match(text, pos)
        if not m:
            raise SyntaxError(f'{path}:{line}: cannot tokenize near {text[pos:pos + 30]!r}')
        kind = m.lastgroup
        if kind not in ('ws', 'comment'):
            tokens.append(Token(kind, m.group(), line))
        line += m.group().count('\n')
        pos = m.end()
    return tokens


def split_statements(tokens: list[Token]) -> list[list[Token]]:
    statements, current = [], []
    for tok in tokens:
        if tok.kind == 'punct' and tok.text == ';':
            if current:
                statements.append(current)
            current = []
        else:
            current.append(tok)
    if current:
        statements.append(current)
    return statements


def statement_kind_and_table(stmt: list[Token]) -> tuple[str, str]:
    words = [t.text.upper() if t.kind == 'word' else None for t in stmt]
    kind = words[0] or ''
    table = ''
    for i, tok in enumerate(stmt):
        if tok.kind == 'word' and tok.text.upper() in ('FROM', 'INTO', 'UPDATE', 'TABLE') and i + 1 < len(stmt):
            nxt = stmt[i + 1]
            if nxt.kind in ('ident', 'word') and nxt.text.upper() not in ('IF',):
                table = nxt.value()
                break
            if nxt.kind == 'word' and nxt.text.upper() == 'IF':
                # CREATE TABLE IF NOT EXISTS `t`
                for later in stmt[i + 1:i + 6]:
                    if later.kind == 'ident':
                        table = later.value()
                        break
                break
    return kind, table


def parse_insert_rows(stmt: list[Token]) -> tuple[list[str], list[list[Token]]]:
    """Return (columns, rows) for `INSERT INTO t (cols) VALUES (...), (...)`; ([], []) if not that shape."""
    idx = next((i for i, t in enumerate(stmt) if t.kind == 'word' and t.text.upper() == 'VALUES'), None)
    if idx is None:
        return [], []
    head = stmt[:idx]
    open_idx = next((i for i, t in enumerate(head) if t.text == '('), None)
    columns = [t.value() for t in head[open_idx:] if t.kind in ('ident', 'word')] if open_idx is not None else []
    rows, depth, current, cell = [], 0, [], []
    for tok in stmt[idx + 1:]:
        if tok.text == '(':
            depth += 1
            if depth == 1:
                current, cell = [], []
                continue
        elif tok.text == ')':
            depth -= 1
            if depth == 0:
                current.append(cell)
                rows.append(current)
                continue
        elif tok.text == ',' and depth == 1:
            current.append(cell)
            cell = []
            continue
        if depth >= 1:
            cell.append(tok)
    # Each cell is a list of tokens; collapse a single-token cell, keep signed numbers.
    flat_rows = []
    for row in rows:
        flat = []
        for cell_tokens in row:
            if len(cell_tokens) == 2 and cell_tokens[0].text == '-' and cell_tokens[1].kind == 'number':
                flat.append(Token('number', '-' + cell_tokens[1].text, cell_tokens[1].line))
            elif len(cell_tokens) == 1:
                flat.append(cell_tokens[0])
            else:
                flat.append(Token('expr', ' '.join(t.text for t in cell_tokens), cell_tokens[0].line if cell_tokens else 0))
        flat_rows.append(flat)
    return columns, flat_rows


def in_id_range(value: int) -> bool:
    return any(lo <= value <= hi for lo, hi in ID_RANGES)


def as_int(token: Token, variables: dict[str, int]) -> int | None:
    if token.kind == 'number' and re.fullmatch(r'-?\d+', token.text):
        return int(token.text)
    if token.kind == 'var':
        return variables.get(token.text.lower())
    return None


# --- base data ---------------------------------------------------------------------------------------------------

def load_model_displays(path: Path) -> set[int]:
    displays = set()
    with path.open(encoding='utf-8') as fh:
        for line in fh:
            m = re.match(r'\((\d+),', line)
            if m:
                displays.add(int(m.group(1)))
    return displays


def load_item_displays(path: Path) -> set[int]:
    text = path.read_text(encoding='utf-8')
    create = text.split('CREATE TABLE', 1)[1].split('(', 1)[1].split('ENGINE=', 1)[0]
    columns = re.findall(r'^\s+`(\w+)`\s', create, re.M)
    display_index = columns.index('displayid')
    value_re = re.compile(r"\s*('(?:[^'\\]|\\.|'')*'|[^,]*)\s*,")
    displays = set()
    for line in text.splitlines():
        if not line.startswith('('):
            continue
        pos, field = 1, 0
        while field < display_index:
            m = value_re.match(line, pos)
            if not m:
                break
            pos, field = m.end(), field + 1
        m = re.match(r'\s*(-?\d+)', line[pos:])
        if field == display_index and m:
            displays.add(int(m.group(1)))
    return displays


def parse_text_header(path: Path) -> tuple[dict[str, int], dict[str, str]]:
    text = path.read_text(encoding='utf-8')
    m = re.search(r'enum\s+Text\s*:\s*uint32\s*\{(.*?)\}', text, re.S)
    if not m:
        raise ValueError(f'{path}: no "enum Text : uint32 {{ ... }}" found')
    enum = {}
    for line in m.group(1).splitlines():
        line = line.split('//', 1)[0].strip()
        if not line:
            continue
        em = re.fullmatch(r'(TEXT_\w+)\s*=\s*(\d+)\s*,?', line)
        if not em:
            raise ValueError(f'{path}: cannot parse enum line {line!r} (expected "TEXT_NAME = N,")')
        enum[em.group(1)] = int(em.group(2))
    fallbacks = {}
    for cm in re.finditer(r'case\s+(?:Text::)?(TEXT_\w+)\s*:\s*return\s+((?:"(?:[^"\\]|\\.)*"\s*)+);', text, re.S):
        parts = re.findall(r'"((?:[^"\\]|\\.)*)"', cm.group(2))
        joined = ''.join(parts)
        fallbacks[cm.group(1)] = re.sub(r'\\(.)', lambda x: {'n': '\n', 't': '\t'}.get(x.group(1), x.group(1)), joined)
    return enum, fallbacks


# --- main --------------------------------------------------------------------------------------------------------

def main() -> int:
    here = Path(__file__).resolve()
    parser = argparse.ArgumentParser(description=__doc__.split('\n', 1)[0])
    parser.add_argument('--root', type=Path, default=here.parents[3], help='repository root')
    parser.add_argument('--text-header', type=Path, default=None,
                        help='path to morphdeck_text.h (default: modules/mod-morphdeck/src/morphdeck_text.h)')
    args = parser.parse_args()
    root = args.root.resolve()
    module = root / 'modules/mod-morphdeck'
    text_header = args.text_header or module / 'src/morphdeck_text.h'

    errors: list[str] = []
    notes: list[str] = []

    sql_files = sorted((module / 'data/sql').rglob('*.sql'))
    if not sql_files:
        errors.append(f'no module SQL found under {module / "data/sql"}')

    creature_displays_used: list[tuple[int, str]] = []
    item_displays_used: list[tuple[int, str]] = []
    module_strings: dict[int, tuple[str, str]] = {}

    for path in sql_files:
        rel = path.relative_to(root)
        try:
            tokens = tokenize(path.read_text(encoding='utf-8'), rel)
        except SyntaxError as exc:
            errors.append(str(exc))
            continue
        variables: dict[str, int] = {}
        for stmt in split_statements(tokens):
            kind, table = statement_kind_and_table(stmt)
            where = f'{rel}:{stmt[0].line}'

            if kind == 'SET':
                for i, tok in enumerate(stmt[:-2]):
                    if tok.kind == 'var' and stmt[i + 1].text in (':=', '='):
                        val = stmt[i + 2]
                        if val.kind == 'number' and re.fullmatch(r'\d+', val.text):
                            variables[tok.text.lower()] = int(val.text)

            # Rules 1 and 2 over every integer literal of the statement.
            columns, rows = parse_insert_rows(stmt) if kind in ('INSERT', 'REPLACE') else ([], [])
            column_of: dict[int, str] = {}
            for row in rows:
                for col, cell in zip(columns, row):
                    column_of[id(cell)] = col
            for tok in stmt:
                if tok.kind != 'number' or not re.fullmatch(r'\d+', tok.text):
                    continue
                value = int(tok.text)
                if not in_id_range(value):
                    continue
                line_where = f'{rel}:{tok.line}'
                if value in RETIRED_ANY:
                    if kind != 'DELETE':
                        errors.append(f'{line_where}: retired id {value} ({RETIRED_ANY[value]}) used outside a DELETE')
                    continue
                if value in RETIRED_QUEST and kind != 'DELETE':
                    column = column_of.get(id(tok), '')
                    if table in QUEST_TABLES or (table in QUEST_RELATION_TABLES and column.lower() == 'quest'):
                        errors.append(f'{line_where}: retired quest id {value} ({RETIRED_QUEST[value]}) used outside '
                                      f'a DELETE ({kind} {table})')
                        continue
                if value not in LIVE_IDS and value not in RETIRED_QUEST:
                    errors.append(f'{line_where}: id {value} is in a MorphDeck range but not in the SPEC-00 §2 '
                                  f'registry ({kind} {table})')

            if kind == 'DELETE':
                continue

            # Rule 3: displays.
            if kind in ('INSERT', 'REPLACE') and rows:
                lower_cols = [c.lower() for c in columns]
                for row in rows:
                    cells = dict(zip(lower_cols, row))
                    if table == 'creature_template_model' and 'creaturedisplayid' in cells:
                        v = as_int(cells['creaturedisplayid'], variables)
                        creature_displays_used.append((v, where) if v is not None else (-1, where))
                    if table == 'creature_model_info' and 'displayid' in cells:
                        v = as_int(cells['displayid'], variables)
                        creature_displays_used.append((v, where) if v is not None else (-1, where))
                    if table == 'item_template' and 'displayid' in cells:
                        v = as_int(cells['displayid'], variables)
                        item_displays_used.append((v, where) if v is not None else (-1, where))
                    if table == 'module_string' and {'module', 'id', 'string'} <= set(lower_cols):
                        if cells['module'].value() == MODULE_NAME:
                            sid = as_int(cells['id'], variables)
                            if sid in module_strings:
                                errors.append(f'{where}: module_string id {sid} inserted twice '
                                              f'(also {module_strings[sid][1]})')
                            module_strings[sid] = (cells['string'].value(), where)
            if kind == 'UPDATE':
                for i, tok in enumerate(stmt[:-2]):
                    if tok.kind == 'ident' and stmt[i + 1].text == '=':
                        col = tok.value().lower()
                        v = as_int(stmt[i + 2], variables)
                        if table == 'item_template' and col == 'displayid':
                            item_displays_used.append((v if v is not None else -1, where))
                        if table == 'creature_template_model' and col == 'creaturedisplayid':
                            creature_displays_used.append((v if v is not None else -1, where))

    # Rule 3 against base data.
    base = root / 'data/sql/base/db_world'
    model_displays = load_model_displays(base / 'creature_model_info.sql')
    item_displays = load_item_displays(base / 'item_template.sql')
    for value, where in creature_displays_used:
        if value not in model_displays:
            errors.append(f'{where}: creature display {value} not in data/sql/base/db_world/creature_model_info.sql')
    for value, where in item_displays_used:
        if value not in item_displays:
            errors.append(f'{where}: item displayid {value} is not used by any stock item_template row')

    # Rule 4: strings.
    for sid, (text, where) in sorted(module_strings.items()):
        if sid not in TEXTS:
            errors.append(f'{where}: module_string id {sid} is not in the SPEC-00 §5 registry')
        elif text != TEXTS[sid][1]:
            errors.append(f'{where}: module_string id {sid} text differs from SPEC-00 §5:\n'
                          f'    sql:  {text!r}\n    spec: {TEXTS[sid][1]!r}')
    for sid in sorted(set(TEXTS) - set(module_strings)):
        errors.append(f'module_string id {sid} ({TEXTS[sid][0]}) is in SPEC-00 §5 but no module SQL inserts it')

    if not text_header.is_file():
        errors.append(f'{text_header}: not found; cannot cross-check enum Text against module_string')
    else:
        try:
            enum, fallbacks = parse_text_header(text_header)
        except ValueError as exc:
            errors.append(str(exc))
            enum, fallbacks = {}, {}
        expected = {name: sid for sid, (name, _) in TEXTS.items()}
        for name, sid in enum.items():
            if expected.get(name) != sid:
                errors.append(f'{text_header.name}: {name} = {sid} does not match SPEC-00 §5 '
                              f'({name} = {expected.get(name, "absent")})')
            if sid not in module_strings:
                errors.append(f'{text_header.name}: {name} = {sid} has no module_string row')
        for name, sid in expected.items():
            if name not in enum:
                errors.append(f'{text_header.name}: {name} = {sid} missing from enum Text')
        for sid in module_strings:
            if sid not in enum.values():
                errors.append(f'module_string id {sid} has no enumerator in {text_header.name}')
        if enum:
            if not fallbacks:
                notes.append(f'{text_header.name}: no "case TEXT_X: return \\"...\\";" fallbacks parsed; '
                             'C++ fallback text not compared')
            for name, fallback in fallbacks.items():
                sid = enum.get(name)
                if sid in module_strings and fallback != module_strings[sid][0]:
                    errors.append(f'{text_header.name}: fallback for {name} differs from module_string {sid}:\n'
                                  f'    c++: {fallback!r}\n    sql: {module_strings[sid][0]!r}')
            missing = sorted(set(enum) - set(fallbacks))
            if fallbacks and missing:
                notes.append(f'{text_header.name}: fallback text not parsed for {", ".join(missing)}')

    print(f'check_ids: {len(sql_files)} SQL files, {len(module_strings)} module strings, '
          f'{len(creature_displays_used)} creature displays, {len(item_displays_used)} item displays checked')
    for note in notes:
        print(f'note: {note}')
    if errors:
        for err in errors:
            print(f'ERROR: {err}')
        print(f'check_ids: FAILED ({len(errors)} error(s))')
        return 1
    print('check_ids: OK')
    return 0


if __name__ == '__main__':
    sys.exit(main())
