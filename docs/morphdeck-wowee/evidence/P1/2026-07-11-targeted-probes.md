# P1 Targeted Probes — 2026-07-11

## Probe A — Minimal clean catalog ingestion path (source-level)

### Commands
```bash
grep -RIn "import-wcrt-json\|validate-wcrt\|export-wcrt-json\|save .*wcrt\|load .*wcrt" /tmp/wowee-audit/tools/editor /tmp/wowee-audit/include/pipeline /tmp/wowee-audit/src/pipeline | head -120
```

### Evidence excerpts
```text
/tmp/wowee-audit/tools/editor/cli_creatures_catalog.cpp:53:        std::fprintf(stderr, "%s: failed to save %s.wcrt\n",
/tmp/wowee-audit/tools/editor/cli_creatures_catalog.cpp:105:        std::fprintf(stderr, "WCRT not found: %s.wcrt\n", base.c_str());
/tmp/wowee-audit/tools/editor/cli_creatures_catalog.cpp:155:    std::printf("WCRT: %s.wcrt\n", base.c_str());
/tmp/wowee-audit/tools/editor/cli_creatures_catalog.cpp:187:            "export-wcrt-json: WCRT not found: %s.wcrt\n", base.c_str());
/tmp/wowee-audit/tools/editor/cli_creatures_catalog.cpp:247:            "export-wcrt-json: cannot write %s\n", outPath.c_str());
/tmp/wowee-audit/tools/editor/cli_creatures_catalog.cpp:277:            "import-wcrt-json: cannot read %s\n", jsonPath.c_str());
/tmp/wowee-audit/tools/editor/cli_creatures_catalog.cpp:284:            "import-wcrt-json: bad JSON in %s: %s\n",
/tmp/wowee-audit/tools/editor/cli_creatures_catalog.cpp:388:            "import-wcrt-json: failed to save %s.wcrt\n", outBase.c_str());
/tmp/wowee-audit/tools/editor/cli_creatures_catalog.cpp:403:            "validate-wcrt: WCRT not found: %s.wcrt\n", base.c_str());
/tmp/wowee-audit/tools/editor/cli_creatures_catalog.cpp:471:    std::printf("validate-wcrt: %s.wcrt\n", base.c_str());
/tmp/wowee-audit/tools/editor/cli_creatures_catalog.cpp:505:    if (std::strcmp(argv[i], "--validate-wcrt") == 0 && i + 1 < argc) {
/tmp/wowee-audit/tools/editor/cli_creatures_catalog.cpp:508:    if (std::strcmp(argv[i], "--export-wcrt-json") == 0 && i + 1 < argc) {
/tmp/wowee-audit/tools/editor/cli_creatures_catalog.cpp:511:    if (std::strcmp(argv[i], "--import-wcrt-json") == 0 && i + 1 < argc) {
/tmp/wowee-audit/include/pipeline/wowee_creatures.hpp:20:// WCRT file says what they ARE — the canonical metadata
/tmp/wowee-audit/include/pipeline/wowee_creatures.hpp:24://   WSPN.entry.entryId  → WCRT.entry.creatureId
/tmp/wowee-audit/include/pipeline/wowee_creatures.hpp:25://   WLOT.entry.creatureId → WCRT.entry.creatureId
/tmp/wowee-audit/include/pipeline/wowee_creatures.hpp:26://   WCRT.entry.equipped* → WIT.entry.itemId
/tmp/wowee-audit/include/pipeline/wowee_creatures.hpp:29://   magic[4]            = "WCRT"
```

### Finding
WoWee source contains concrete CLI surfaces for creature catalog roundtrip: sample generation, import/export JSON, info, validate, and binary `.wcrt` save/load paths. This supports custom catalog ingestion at source-level, but not yet runtime-level because `wowee_editor` binary has not been built/executed in this probe.

## Probe B — Local AzerothCore connectivity/code path

### Commands
```bash
grep -RIn "AuthHandler\|WorldSocket\|connect\|realm\|realmlist\|SMSG_REALM_LIST\|AzerothCore\|worldserver\|authserver" /tmp/wowee-audit/include /tmp/wowee-audit/src /tmp/wowee-audit/tools | head -220
```

### Evidence excerpts
```text
/tmp/wowee-audit/include/auth/auth_handler.hpp:35:using RealmListCallback = std::function<void(const std::vector<Realm>& realms)>;
/tmp/wowee-audit/include/auth/auth_handler.hpp:37:class AuthHandler {
/tmp/wowee-audit/include/auth/auth_handler.hpp:39:    AuthHandler();
/tmp/wowee-audit/include/auth/auth_handler.hpp:40:    ~AuthHandler();
/tmp/wowee-audit/include/auth/auth_handler.hpp:43:    [[nodiscard]] bool connect(const std::string& host, uint16_t port = 3724);
/tmp/wowee-audit/include/auth/auth_handler.hpp:44:    void disconnect();
/tmp/wowee-audit/include/auth/auth_handler.hpp:64:    const std::vector<Realm>& getRealms() const { return realms; }
/tmp/wowee-audit/include/auth/auth_handler.hpp:100:    std::vector<Realm> realms;
/tmp/wowee-audit/include/auth/auth_packets.hpp:127:    std::vector<Realm> realms;
/tmp/wowee-audit/include/auth/auth_packets.hpp:133:    // protocolVersion: 3 = legacy vanilla (uint8 realmCount, uint32 icon);
/tmp/wowee-audit/include/auth/auth_packets.hpp:134:    // TBC/WotLK use uint16 realmCount and byte-sized icon/lock/flags.
/tmp/wowee-audit/include/network/net_platform.hpp:95:// Returns true for errors that mean the peer closed the connection cleanly.
/tmp/wowee-audit/include/network/net_platform.hpp:97:// recv() when the server closes the connection, rather than returning 0.
/tmp/wowee-audit/include/network/net_platform.hpp:100:    return err == WSAENOTCONN    ||  // socket not connected (server closed)
/tmp/wowee-audit/include/network/net_platform.hpp:101:           err == WSAECONNRESET  ||  // connection reset by peer
/tmp/wowee-audit/include/network/net_platform.hpp:103:           err == WSAECONNABORTED;   // connection aborted
/tmp/wowee-audit/include/network/world_socket.hpp:35:class WorldSocket : public Socket {
/tmp/wowee-audit/include/network/world_socket.hpp:37:    WorldSocket();
/tmp/wowee-audit/include/network/world_socket.hpp:38:    ~WorldSocket() override;
/tmp/wowee-audit/include/network/world_socket.hpp:40:    bool connect(const std::string& host, uint16_t port) override;
/tmp/wowee-audit/include/network/world_socket.hpp:41:    void disconnect() override;
/tmp/wowee-audit/include/network/world_socket.hpp:98:    bool connected = false;                    // THREAD-SAFE: protected by ioMutex_
/tmp/wowee-audit/include/network/world_socket.hpp:105:    // Guards sockfd, connected, encryptionEnabled, receiveBuffer, cipher state,
/tmp/wowee-audit/include/network/socket.hpp:17:    virtual bool connect(const std::string& host, uint16_t port) = 0;
/tmp/wowee-audit/include/network/socket.hpp:18:    virtual void disconnect() = 0;
/tmp/wowee-audit/include/network/tcp_socket.hpp:14:    bool connect(const std::string& host, uint16_t port) override;
/tmp/wowee-audit/include/network/tcp_socket.hpp:15:    void disconnect() override;
/tmp/wowee-audit/include/network/tcp_socket.hpp:16:    bool isConnected() const override { return connected; }
/tmp/wowee-audit/include/network/tcp_socket.hpp:26:    bool connected = false;
/tmp/wowee-audit/include/ui/auth_screen.hpp:17: * Allows user to enter credentials and connect to auth server
/tmp/wowee-audit/include/ui/auth_screen.hpp:27:    void render(auth::AuthHandler& authHandler);
/tmp/wowee-audit/include/ui/auth_screen.hpp:94:    void attemptAuth(auth::AuthHandler& authHandler);
/tmp/wowee-audit/include/ui/ui_manager.hpp:4:#include "ui/realm_screen.hpp"
/tmp/wowee-audit/include/ui/ui_manager.hpp:18:namespace auth { class AuthHandler; }
/tmp/wowee-audit/include/ui/ui_manager.hpp:56:    void render(core::AppState appState, auth::AuthHandler* authHandler, game::GameHandler* gameHandler);
/tmp/wowee-audit/include/ui/ui_manager.hpp:68:    RealmScreen& getRealmScreen() { return *realmScreen; }
/tmp/wowee-audit/include/ui/ui_manager.hpp:93:    std::unique_ptr<RealmScreen> realmScreen;
/tmp/wowee-audit/include/ui/realm_screen.hpp:13: * Displays available realms and allows user to select one
/tmp/wowee-audit/include/ui/realm_screen.hpp:23:    void render(auth::AuthHandler& authHandler);
/tmp/wowee-audit/include/ui/realm_screen.hpp:26:     * Set callback for realm selection
/tmp/wowee-audit/include/ui/realm_screen.hpp:27:     * @param callback Function to call when realm is selected (receives realm name and address)
/tmp/wowee-audit/include/ui/realm_screen.hpp:40:        realmSelected = false;
/tmp/wowee-audit/include/ui/realm_screen.hpp:49:     * Preserves autoSelectAttempted so single-realm auto-connect doesn't re-fire.
/tmp/wowee-audit/include/ui/realm_screen.hpp:53:        realmSelected = false;
/tmp/wowee-audit/include/ui/realm_screen.hpp:60:     * Check if a realm has been selected
/tmp/wowee-audit/include/ui/realm_screen.hpp:62:    bool hasSelection() const { return realmSelected; }
/tmp/wowee-audit/include/ui/realm_screen.hpp:65:     * Get selected realm info
/tmp/wowee-audit/include/ui/realm_screen.hpp:73:    bool realmSelected = false;
/tmp/wowee-audit/include/ui/realm_screen.hpp:91:     * Get realm status text
/tmp/wowee-audit/include/ui/chat/gm_command_data.hpp:2:// Sourced from AzerothCore GM commands wiki.
/tmp/wowee-audit/include/ui/chat/gm_command_data.hpp:21:// The full AzerothCore list has 500+ commands — this table covers the
/tmp/wowee-audit/src/pipeline/wowee_chat_commands.cpp:278:        "as a system message before disconnect. "
/tmp/wowee-audit/src/pipeline/wowee_boss_encounters.cpp:228:        "platform jumps, Frostmourne soul realm). 15min hard "
/tmp/wowee-audit/src/pipeline/wowee_taxi.cpp:266:    // network with 1 central node connected to 5 outliers.
/tmp/wowee-audit/src/pipeline/wowee_cinematics.cpp:168:        e.mediaPath = "Movies/Intro/realm_intro.ogv";
/tmp/wowee-audit/src/pipeline/wowee_creature_difficulties.cpp:228:    // numbers from AzerothCore's creature_template).
/tmp/wowee-audit/src/pipeline/wowee_loot_modes.cpp:209:        "disconnects mid-distribution.");
/tmp/wowee-audit/src/pipeline/wowee_realm_list.cpp:1:#include "pipeline/wowee_realm_list.hpp"
/tmp/wowee-audit/src/pipeline/wowee_realm_list.cpp:64:WoweeRealmList::findById(uint32_t realmId) const {
/tmp/wowee-audit/src/pipeline/wowee_realm_list.cpp:66:        if (e.realmId == realmId) return &e;
/tmp/wowee-audit/src/pipeline/wowee_realm_list.cpp:79:WoweeRealmList::findByType(uint8_t realmType) const {
/tmp/wowee-audit/src/pipeline/wowee_realm_list.cpp:82:        if (e.realmType == realmType) out.push_back(&e);
/tmp/wowee-audit/src/pipeline/wowee_realm_list.cpp:96:        writePOD(os, e.realmId);
/tmp/wowee-audit/src/pipeline/wowee_realm_list.cpp:100:        writePOD(os, e.realmType);
/tmp/wowee-audit/src/pipeline/wowee_realm_list.cpp:101:        writePOD(os, e.realmCategory);
/tmp/wowee-audit/src/pipeline/wowee_realm_list.cpp:133:        if (!readPOD(is, e.realmId)) {
/tmp/wowee-audit/src/pipeline/wowee_realm_list.cpp:141:        if (!readPOD(is, e.realmType) ||
/tmp/wowee-audit/src/pipeline/wowee_realm_list.cpp:142:            !readPOD(is, e.realmCategory) ||
/tmp/wowee-audit/src/pipeline/wowee_realm_list.cpp:172:    e.realmId = 1;
/tmp/wowee-audit/src/pipeline/wowee_realm_list.cpp:175:        "Default Wowee server realm — WotLK 3.3.5a, Normal "
/tmp/wowee-audit/src/pipeline/wowee_realm_list.cpp:179:    e.realmType = R::Normal;
/tmp/wowee-audit/src/pipeline/wowee_realm_list.cpp:180:    e.realmCategory = R::Public;
/tmp/wowee-audit/src/pipeline/wowee_realm_list.cpp:188:    e.iconColorRGBA = packRgba(140, 200, 255);    // realm blue
/tmp/wowee-audit/src/pipeline/wowee_realm_list.cpp:201:        e.realmId = id; e.name = name; e.description = desc;
/tmp/wowee-audit/src/pipeline/wowee_realm_list.cpp:203:        e.realmType = type;
/tmp/wowee-audit/src/pipeline/wowee_realm_list.cpp:204:        e.realmCategory = R::Public;
/tmp/wowee-audit/src/pipeline/wowee_realm_list.cpp:217:        "Cluster realm — Normal PvE rule-set. World PvP "
/tmp/wowee-audit/src/pipeline/wowee_realm_list.cpp:221:        "Cluster realm — PvP rule-set. Cross-faction "
/tmp/wowee-audit/src/pipeline/wowee_realm_list.cpp:225:        "Cluster realm — Roleplay. Naming policy "
/tmp/wowee-audit/src/pipeline/wowee_realm_list.cpp:241:        e.realmId = id; e.name = name; e.description = desc;
/tmp/wowee-audit/src/pipeline/wowee_realm_list.cpp:243:        e.realmType = R::Normal;
/tmp/wowee-audit/src/pipeline/wowee_realm_list.cpp:244:        e.realmCategory = R::Public;
/tmp/wowee-audit/src/pipeline/wowee_realm_list.cpp:259:        "Vanilla 1.12.1 progression realm — original "
/tmp/wowee-audit/src/pipeline/wowee_realm_list.cpp:263:        "TBC 2.4.3 progression realm — Outland + 70-cap "
/tmp/wowee-audit/src/pipeline/wowee_realm_list.cpp:267:        "WotLK 3.3.5a progression realm — Northrend + "
/tmp/wowee-audit/src/pipeline/wowee_realm_list.cpp:271:        "Cata 4.3.4 progression realm — post-Shattering "
/tmp/wowee-audit/src/pipeline/wowee_realm_list.cpp:277:        c.entries.back().realmCategory = R::Beta;
/tmp/wowee-audit/src/pipeline/wowee_events.cpp:211:        "Snow falls across the realm. Greatfather Winter awaits.");
/tmp/wowee-audit/src/pipeline/wowee_server_broadcasts.cpp:223:        "[SERVER] Restart in 60 SECONDS. Disconnect now "
/tmp/wowee-audit/src/pipeline/wowee_trade_rules.cpp:222:        "characters via a cross-realm trade window. "
/tmp/wowee-audit/src/pipeline/wowee_light.cpp:189:    // some druid graves or shadow-realm scenes).
/tmp/wowee-audit/src/pipeline/wowee_locks.cpp:14:// SkillLine canonical ID for lockpicking (matches AzerothCore).
/tmp/wowee-audit/src/auth/auth_packets.cpp:29:    if (::connect(s, reinterpret_cast<sockaddr*>(&remote), sizeof(remote)) != 0) {
/tmp/wowee-audit/src/auth/auth_packets.cpp:364:    uint16_t realmCount;
/tmp/wowee-audit/src/auth/auth_packets.cpp:366:        realmCount = packet.readUInt8();
/tmp/wowee-audit/src/auth/auth_packets.cpp:368:        realmCount = packet.readUInt16();
/tmp/wowee-audit/src/auth/auth_packets.cpp:370:    LOG_INFO("REALM_LIST response: ", realmCount, " realms");
/tmp/wowee-audit/src/auth/auth_packets.cpp:372:    response.realms.clear();
/tmp/wowee-audit/src/auth/auth_packets.cpp:373:    response.realms.reserve(realmCount);
/tmp/wowee-audit/src/auth/auth_packets.cpp:375:    for (uint16_t i = 0; i < realmCount; ++i) {
/tmp/wowee-audit/src/auth/auth_packets.cpp:376:        Realm realm;
/tmp/wowee-audit/src/auth/auth_packets.cpp:380:            realm.icon = static_cast<uint8_t>(packet.readUInt32());
/tmp/wowee-audit/src/auth/auth_packets.cpp:382:            realm.icon = packet.readUInt8();
/tmp/wowee-audit/src/auth/auth_packets.cpp:386:        realm.lock = isLegacyVanilla ? 0 : packet.readUInt8();
/tmp/wowee-audit/src/auth/auth_packets.cpp:389:        realm.flags = packet.readUInt8();
/tmp/wowee-audit/src/auth/auth_packets.cpp:392:        realm.name = packet.readString();
/tmp/wowee-audit/src/auth/auth_packets.cpp:395:        realm.address = packet.readString();
/tmp/wowee-audit/src/auth/auth_packets.cpp:400:        std::memcpy(&realm.population, &populationBits, sizeof(float));
/tmp/wowee-audit/src/auth/auth_packets.cpp:403:        realm.characters = packet.readUInt8();
/tmp/wowee-audit/src/auth/auth_packets.cpp:406:        realm.timezone = packet.readUInt8();
/tmp/wowee-audit/src/auth/auth_packets.cpp:409:        realm.id = packet.readUInt8();
/tmp/wowee-audit/src/auth/auth_packets.cpp:412:        if (realm.hasVersionInfo()) {
/tmp/wowee-audit/src/auth/auth_packets.cpp:413:            realm.majorVersion = packet.readUInt8();
/tmp/wowee-audit/src/auth/auth_packets.cpp:414:            realm.minorVersion = packet.readUInt8();
/tmp/wowee-audit/src/auth/auth_packets.cpp:415:            realm.patchVersion = packet.readUInt8();
/tmp/wowee-audit/src/auth/auth_packets.cpp:416:            realm.build = packet.readUInt16();
/tmp/wowee-audit/src/auth/auth_packets.cpp:418:            LOG_DEBUG("  Realm ", static_cast<int>(i), " (", realm.name, ") version: ",
/tmp/wowee-audit/src/auth/auth_packets.cpp:419:                      static_cast<int>(realm.majorVersion), ".", static_cast<int>(realm.minorVersion), ".",
/tmp/wowee-audit/src/auth/auth_packets.cpp:420:                      static_cast<int>(realm.patchVersion), " (", realm.build, ")");
/tmp/wowee-audit/src/auth/auth_packets.cpp:422:            LOG_DEBUG("  Realm ", static_cast<int>(i), " (", realm.name, ") - no version info");
/tmp/wowee-audit/src/auth/auth_packets.cpp:426:        LOG_DEBUG("    Name: ", realm.name);
/tmp/wowee-audit/src/auth/auth_packets.cpp:427:        LOG_DEBUG("    Address: ", realm.address);
/tmp/wowee-audit/src/auth/auth_packets.cpp:428:        LOG_DEBUG("    ID: ", static_cast<int>(realm.id));
/tmp/wowee-audit/src/auth/auth_packets.cpp:429:        LOG_DEBUG("    Icon: ", static_cast<int>(realm.icon));
/tmp/wowee-audit/src/auth/auth_packets.cpp:430:        LOG_DEBUG("    Lock: ", static_cast<int>(realm.lock));
/tmp/wowee-audit/src/auth/auth_packets.cpp:431:        LOG_DEBUG("    Flags: ", static_cast<int>(realm.flags));
/tmp/wowee-audit/src/auth/auth_packets.cpp:432:        LOG_DEBUG("    Population: ", realm.population);
/tmp/wowee-audit/src/auth/auth_packets.cpp:433:        LOG_DEBUG("    Characters: ", static_cast<int>(realm.characters));
/tmp/wowee-audit/src/auth/auth_packets.cpp:434:        LOG_DEBUG("    Timezone: ", static_cast<int>(realm.timezone));
/tmp/wowee-audit/src/auth/auth_packets.cpp:436:        response.realms.push_back(realm);
/tmp/wowee-audit/src/auth/auth_packets.cpp:439:    LOG_INFO("Parsed ", response.realms.size(), " realms successfully");
/tmp/wowee-audit/src/auth/srp.cpp:231:    // This matches TrinityCore/AzerothCore's UpdateBigNumbers behavior
/tmp/wowee-audit/src/auth/auth_opcodes.cpp:42:        case AuthResult::DISCONNECTED: return "Disconnected from server";
/tmp/wowee-audit/src/auth/auth_handler.cpp:22:AuthHandler::AuthHandler() {
/tmp/wowee-audit/src/auth/auth_handler.cpp:23:    LOG_DEBUG("AuthHandler created");
/tmp/wowee-audit/src/auth/auth_handler.cpp:26:AuthHandler::~AuthHandler() {
/tmp/wowee-audit/src/auth/auth_handler.cpp:27:    disconnect();
/tmp/wowee-audit/src/auth/auth_handler.cpp:30:bool AuthHandler::connect(const std::string& host, uint16_t port) {
/tmp/wowee-audit/src/auth/auth_handler.cpp:43:    // Clear stale realm list from previous connection
/tmp/wowee-audit/src/auth/auth_handler.cpp:44:    realms.clear();
/tmp/wowee-audit/src/auth/auth_handler.cpp:55:    if (!socket->connect(hostTrimmed, port)) {
/tmp/wowee-audit/src/auth/auth_handler.cpp:56:        LOG_ERROR("Failed to connect to auth server");
/tmp/wowee-audit/src/auth/auth_handler.cpp:66:void AuthHandler::disconnect() {
/tmp/wowee-audit/src/auth/auth_handler.cpp:68:        socket->disconnect();
/tmp/wowee-audit/src/auth/auth_handler.cpp:92:    LOG_INFO("Disconnected from auth server");
/tmp/wowee-audit/src/auth/auth_handler.cpp:95:bool AuthHandler::isConnected() const {
/tmp/wowee-audit/src/auth/auth_handler.cpp:99:void AuthHandler::requestRealmList() {
/tmp/wowee-audit/src/auth/auth_handler.cpp:101:        LOG_ERROR("Cannot request realm list: not connected to auth server");
/tmp/wowee-audit/src/auth/auth_handler.cpp:111:        LOG_ERROR("Cannot request realm list: not authenticated (state: ", static_cast<int>(state), ")");
/tmp/wowee-audit/src/auth/auth_handler.cpp:115:    LOG_INFO("Requesting realm list");
/tmp/wowee-audit/src/auth/auth_handler.cpp:119:void AuthHandler::authenticate(const std::string& user, const std::string& pass) {
/tmp/wowee-audit/src/auth/auth_handler.cpp:123:void AuthHandler::authenticate(const std::string& user, const std::string& pass, const std::string& pin) {
/tmp/wowee-audit/src/auth/auth_handler.cpp:125:        LOG_ERROR("Cannot authenticate: not connected to auth server");
/tmp/wowee-audit/src/auth/auth_handler.cpp:126:        fail("Not connected");
/tmp/wowee-audit/src/auth/auth_handler.cpp:154:void AuthHandler::authenticateWithHash(const std::string& user, const std::vector<uint8_t>& authHash) {
/tmp/wowee-audit/src/auth/auth_handler.cpp:158:void AuthHandler::authenticateWithHash(const std::string& user, const std::vector<uint8_t>& authHash, const std::string& pin) {
/tmp/wowee-audit/src/auth/auth_handler.cpp:160:        LOG_ERROR("Cannot authenticate: not connected to auth server");
/tmp/wowee-audit/src/auth/auth_handler.cpp:161:        fail("Not connected");
/tmp/wowee-audit/src/auth/auth_handler.cpp:189:void AuthHandler::sendLogonChallenge() {
/tmp/wowee-audit/src/auth/auth_handler.cpp:198:void AuthHandler::handleLogonChallengeResponse(network::Packet& packet) {
/tmp/wowee-audit/src/auth/auth_handler.cpp:254:void AuthHandler::sendLogonProof() {
/tmp/wowee-audit/src/auth/auth_handler.cpp:338:void AuthHandler::submitPin(const std::string& pin) {
/tmp/wowee-audit/src/auth/auth_handler.cpp:342:void AuthHandler::submitSecurityCode(const std::string& code) {
/tmp/wowee-audit/src/auth/auth_handler.cpp:350:void AuthHandler::handleLogonProofResponse(network::Packet& packet) {
/tmp/wowee-audit/src/auth/auth_handler.cpp:397:void AuthHandler::sendRealmListRequest() {
/tmp/wowee-audit/src/auth/auth_handler.cpp:406:void AuthHandler::handleRealmListResponse(network::Packet& packet) {
/tmp/wowee-audit/src/auth/auth_handler.cpp:415:    realms = response.realms;
/tmp/wowee-audit/src/auth/auth_handler.cpp:421:    LOG_INFO("Total realms: ", realms.size());
/tmp/wowee-audit/src/auth/auth_handler.cpp:423:    for (size_t i = 0; i < realms.size(); ++i) {
/tmp/wowee-audit/src/auth/auth_handler.cpp:424:        const auto& realm = realms[i];
/tmp/wowee-audit/src/auth/auth_handler.cpp:425:        LOG_INFO("Realm ", (i + 1), ": ", realm.name);
/tmp/wowee-audit/src/auth/auth_handler.cpp:426:        LOG_INFO("  Address: ", realm.address);
/tmp/wowee-audit/src/auth/auth_handler.cpp:427:        LOG_INFO("  ID: ", static_cast<int>(realm.id));
/tmp/wowee-audit/src/auth/auth_handler.cpp:428:        LOG_INFO("  Population: ", realm.population);
/tmp/wowee-audit/src/auth/auth_handler.cpp:429:        LOG_INFO("  Characters: ", static_cast<int>(realm.characters));
/tmp/wowee-audit/src/auth/auth_handler.cpp:430:        if (realm.hasVersionInfo()) {
/tmp/wowee-audit/src/auth/auth_handler.cpp:431:            LOG_INFO("  Version: ", static_cast<int>(realm.majorVersion), ".",
/tmp/wowee-audit/src/auth/auth_handler.cpp:432:                     static_cast<int>(realm.minorVersion), ".", static_cast<int>(realm.patchVersion),
/tmp/wowee-audit/src/auth/auth_handler.cpp:433:                     " (build ", realm.build, ")");
/tmp/wowee-audit/src/auth/auth_handler.cpp:438:        onRealmList(realms);
/tmp/wowee-audit/src/auth/auth_handler.cpp:442:void AuthHandler::handlePacket(network::Packet& packet) {
/tmp/wowee-audit/src/auth/auth_handler.cpp:519:void AuthHandler::update(float /*deltaTime*/) {
/tmp/wowee-audit/src/auth/auth_handler.cpp:527:    // If the server drops the TCP connection mid-auth, surface it as an auth failure immediately
/tmp/wowee-audit/src/auth/auth_handler.cpp:534:            fail("Disconnected by auth server");
/tmp/wowee-audit/src/auth/auth_handler.cpp:539:void AuthHandler::setState(AuthState newState) {
/tmp/wowee-audit/src/auth/auth_handler.cpp:546:void AuthHandler::fail(const std::string& reason) {
/tmp/wowee-audit/src/ui/realm_screen.cpp:1:#include "ui/realm_screen.hpp"
/tmp/wowee-audit/src/ui/realm_screen.cpp:10:void RealmScreen::render(auth::AuthHandler& authHandler) {
/tmp/wowee-audit/src/ui/realm_screen.cpp:42:    // Get realm list
/tmp/wowee-audit/src/ui/realm_screen.cpp:43:    const auto& realms = authHandler.getRealms();
/tmp/wowee-audit/src/ui/realm_screen.cpp:45:    if (realms.empty()) {
/tmp/wowee-audit/src/ui/realm_screen.cpp:46:        ImGui::Text("No realms available. Requesting realm list...");
/tmp/wowee-audit/src/ui/realm_screen.cpp:49:        // Auto-select: prefer realm with characters, then single realm, then first available
/tmp/wowee-audit/src/ui/realm_screen.cpp:50:        if (!autoSelectAttempted && !realmSelected) {
/tmp/wowee-audit/src/ui/realm_screen.cpp:53:            // First: look for realm with characters
/tmp/wowee-audit/src/ui/realm_screen.cpp:55:            for (size_t i = 0; i < realms.size(); ++i) {
/tmp/wowee-audit/src/ui/realm_screen.cpp:56:                if (!realms[i].lock && realms[i].characters > 0) {
/tmp/wowee-audit/src/ui/realm_screen.cpp:62:            // If only one realm and it's unlocked, auto-connect
/tmp/wowee-audit/src/ui/realm_screen.cpp:63:            if (realms.size() == 1 && !realms[0].lock) {
/tmp/wowee-audit/src/ui/realm_screen.cpp:65:                realmSelected = true;
/tmp/wowee-audit/src/ui/realm_screen.cpp:66:                selectedRealmName = realms[0].name;
/tmp/wowee-audit/src/ui/realm_screen.cpp:67:                selectedRealmAddress = realms[0].address;
/tmp/wowee-audit/src/ui/realm_screen.cpp:68:                setStatus("Auto-selecting realm: " + realms[0].name);
/tmp/wowee-audit/src/ui/realm_screen.cpp:73:                // Pre-highlight realm with characters (don't auto-connect, let user confirm)
/tmp/wowee-audit/src/ui/realm_screen.cpp:81:        // Reserve space for bottom panel (selected realm info + buttons)
/tmp/wowee-audit/src/ui/realm_screen.cpp:102:            for (size_t i = 0; i < realms.size(); ++i) {
/tmp/wowee-audit/src/ui/realm_screen.cpp:103:                const auto& realm = realms[i];
/tmp/wowee-audit/src/ui/realm_screen.cpp:111:                snprintf(nameLabel, sizeof(nameLabel), "%s##realm%zu", realm.name.c_str(), i);
/tmp/wowee-audit/src/ui/realm_screen.cpp:116:                    if (ImGui::IsMouseDoubleClicked(0) && !realm.lock) {
/tmp/wowee-audit/src/ui/realm_screen.cpp:117:                        realmSelected = true;
/tmp/wowee-audit/src/ui/realm_screen.cpp:118:                        selectedRealmName = realm.name;
/tmp/wowee-audit/src/ui/realm_screen.cpp:119:                        selectedRealmAddress = realm.address;
/tmp/wowee-audit/src/ui/realm_screen.cpp:120:                        setStatus("Connecting to realm: " + realm.name);
/tmp/wowee-audit/src/ui/realm_screen.cpp:129:                if (realm.icon == 0) ImGui::Text("Normal");
/tmp/wowee-audit/src/ui/realm_screen.cpp:130:                else if (realm.icon == 1) ImGui::Text("PvP");
/tmp/wowee-audit/src/ui/realm_screen.cpp:131:                else if (realm.icon == 6) ImGui::Text("RP");
/tmp/wowee-audit/src/ui/realm_screen.cpp:132:                else if (realm.icon == 8) ImGui::Text("RP-PvP");
/tmp/wowee-audit/src/ui/realm_screen.cpp:133:                else ImGui::Text("Type %d", realm.icon);
/tmp/wowee-audit/src/ui/realm_screen.cpp:137:                ImVec4 popColor = getPopulationColor(realm.population);
/tmp/wowee-audit/src/ui/realm_screen.cpp:139:                if (realm.population < 0.5f) ImGui::Text("Low");
```

### Finding
WoWee has auth/network/realm-list code surfaces and catalog format entries for master server profile / realmlist data. This is not enough to claim verified local AzerothCore connectivity. No live authserver/worldserver connection probe was run and no successful login/realm/world flow evidence exists.

## Updated P1 gate impact
- Custom catalog ingestion: upgraded from broad source evidence to **source-level GO-WITH-RISKS**, runtime proof still pending.
- AzerothCore connectivity: remains **unproven / REVISE** until live local server probe or deeper code-path proof.
- Next probe should attempt contained build of `wowee_editor` or run a prebuilt editor/CLI if present, then import/validate one minimal clean WCRT JSON.
