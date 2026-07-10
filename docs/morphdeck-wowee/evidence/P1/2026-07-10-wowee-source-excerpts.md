# P1 WoWee Source Excerpts

Source clone: /tmp/wowee-audit (temporary, not source of truth)
Commit: c1f8e718851a9001ef1f139740b3f21ec7ff28ca

## Asset manifest requirement
```text
/tmp/wowee-audit/src/pipeline/asset_manager.cpp-63-
/tmp/wowee-audit/src/pipeline/asset_manager.cpp-64-    setupFileCacheBudget();
/tmp/wowee-audit/src/pipeline/asset_manager.cpp-65-
/tmp/wowee-audit/src/pipeline/asset_manager.cpp-66-    std::string manifestPath = dataPath + "/manifest.json";
/tmp/wowee-audit/src/pipeline/asset_manager.cpp-67-    if (!std::filesystem::exists(manifestPath)) {
/tmp/wowee-audit/src/pipeline/asset_manager.cpp:68:        LOG_ERROR("manifest.json not found in: ", dataPath);
/tmp/wowee-audit/src/pipeline/asset_manager.cpp:69:        LOG_ERROR("Run asset_extract to extract MPQ archives first");
/tmp/wowee-audit/src/pipeline/asset_manager.cpp-70-        return false;
/tmp/wowee-audit/src/pipeline/asset_manager.cpp-71-    }
/tmp/wowee-audit/src/pipeline/asset_manager.cpp-72-
/tmp/wowee-audit/src/pipeline/asset_manager.cpp-73-    if (!manifest_.load(manifestPath)) {
/tmp/wowee-audit/src/pipeline/asset_manager.cpp-74-        LOG_ERROR("Failed to load manifest");
/tmp/wowee-audit/src/pipeline/asset_manager.cpp-75-        return false;
/tmp/wowee-audit/src/pipeline/asset_manager.cpp-76-    }
/tmp/wowee-audit/src/pipeline/asset_manager.cpp-77-
```

## Custom JSON DBC / custom_zones lookup
```text
/tmp/wowee-audit/src/pipeline/wowee_buff_book.cpp-75-    const Entry* cur = findById(buffId);
/tmp/wowee-audit/src/pipeline/wowee_buff_book.cpp-76-    while (cur != nullptr && visited.insert(cur->buffId).second) {
/tmp/wowee-audit/src/pipeline/wowee_buff_book.cpp-77-        out.push_back(cur);
/tmp/wowee-audit/src/pipeline/wowee_buff_book.cpp-78-        if (cur->previousRankId == 0) break;
/tmp/wowee-audit/src/pipeline/wowee_buff_book.cpp-79-        cur = findById(cur->previousRankId);
/tmp/wowee-audit/src/pipeline/wowee_buff_book.cpp-80-    }
/tmp/wowee-audit/src/pipeline/wowee_buff_book.cpp:81:    // Reverse so output flows root → tip.
/tmp/wowee-audit/src/pipeline/wowee_buff_book.cpp-82-    for (size_t a = 0, b = out.size(); a + 1 < b; ++a, --b) {
/tmp/wowee-audit/src/pipeline/wowee_buff_book.cpp-83-        std::swap(out[a], out[b - 1]);
/tmp/wowee-audit/src/pipeline/wowee_buff_book.cpp-84-    }
/tmp/wowee-audit/src/pipeline/wowee_buff_book.cpp-85-    return out;
/tmp/wowee-audit/src/pipeline/wowee_buff_book.cpp-86-}
/tmp/wowee-audit/src/pipeline/wowee_buff_book.cpp-87-
/tmp/wowee-audit/src/pipeline/wowee_buff_book.cpp-88-const WoweeBuffBook::Entry*
/tmp/wowee-audit/src/pipeline/wowee_buff_book.cpp-89-WoweeBuffBook::findChainTip(uint32_t buffId) const {
/tmp/wowee-audit/src/pipeline/wowee_buff_book.cpp-90-    const Entry* cur = findById(buffId);
/tmp/wowee-audit/src/pipeline/wowee_buff_book.cpp-91-    std::unordered_set<uint32_t> visited;
/tmp/wowee-audit/src/pipeline/wowee_buff_book.cpp-92-    while (cur != nullptr && cur->nextRankId != 0 &&
/tmp/wowee-audit/src/pipeline/wowee_buff_book.cpp-93-           visited.insert(cur->buffId).second) {
/tmp/wowee-audit/src/pipeline/wowee_buff_book.cpp-94-        cur = findById(cur->nextRankId);
/tmp/wowee-audit/src/pipeline/wowee_buff_book.cpp-95-    }
/tmp/wowee-audit/src/pipeline/wowee_buff_book.cpp-96-    return cur;
/tmp/wowee-audit/src/pipeline/wowee_buff_book.cpp-97-}
/tmp/wowee-audit/src/pipeline/wowee_buff_book.cpp-98-
/tmp/wowee-audit/src/pipeline/wowee_buff_book.cpp-99-bool WoweeBuffBookLoader::save(const WoweeBuffBook& cat,
--
/tmp/wowee-audit/src/pipeline/wowee_combat_formulas.cpp-58-    for (const auto& e : entries)
/tmp/wowee-audit/src/pipeline/wowee_combat_formulas.cpp-59-        if (e.formulaId == formulaId) return &e;
/tmp/wowee-audit/src/pipeline/wowee_combat_formulas.cpp-60-    return nullptr;
/tmp/wowee-audit/src/pipeline/wowee_combat_formulas.cpp-61-}
/tmp/wowee-audit/src/pipeline/wowee_combat_formulas.cpp-62-
/tmp/wowee-audit/src/pipeline/wowee_combat_formulas.cpp-63-std::vector<const WoweeCombatFormulas::Entry*>
/tmp/wowee-audit/src/pipeline/wowee_combat_formulas.cpp:64:WoweeCombatFormulas::findApplicable(uint8_t outputStatKind,
/tmp/wowee-audit/src/pipeline/wowee_combat_formulas.cpp-65-                                       uint8_t classId,
/tmp/wowee-audit/src/pipeline/wowee_combat_formulas.cpp-66-                                       uint8_t level) const {
/tmp/wowee-audit/src/pipeline/wowee_combat_formulas.cpp-67-    std::vector<const Entry*> out;
/tmp/wowee-audit/src/pipeline/wowee_combat_formulas.cpp-68-    uint16_t classMask = static_cast<uint16_t>(1u << classId);
/tmp/wowee-audit/src/pipeline/wowee_combat_formulas.cpp-69-    for (const auto& e : entries) {
/tmp/wowee-audit/src/pipeline/wowee_combat_formulas.cpp:70:        if (e.outputStatKind != outputStatKind) continue;
/tmp/wowee-audit/src/pipeline/wowee_combat_formulas.cpp-71-        // Class filter: 0 = all classes, otherwise
/tmp/wowee-audit/src/pipeline/wowee_combat_formulas.cpp-72-        // bitmask must include this class.
/tmp/wowee-audit/src/pipeline/wowee_combat_formulas.cpp-73-        if (e.classRestriction != 0 &&
/tmp/wowee-audit/src/pipeline/wowee_combat_formulas.cpp-74-            (e.classRestriction & classMask) == 0)
/tmp/wowee-audit/src/pipeline/wowee_combat_formulas.cpp-75-            continue;
/tmp/wowee-audit/src/pipeline/wowee_combat_formulas.cpp-76-        // Level gating: levelMin must be <= level
/tmp/wowee-audit/src/pipeline/wowee_combat_formulas.cpp-77-        // and levelMax (when set) must be >= level.
/tmp/wowee-audit/src/pipeline/wowee_combat_formulas.cpp-78-        if (e.levelMin > 0 && level < e.levelMin) continue;
/tmp/wowee-audit/src/pipeline/wowee_combat_formulas.cpp-79-        if (e.levelMax > 0 && level > e.levelMax) continue;
/tmp/wowee-audit/src/pipeline/wowee_combat_formulas.cpp-80-        out.push_back(&e);
/tmp/wowee-audit/src/pipeline/wowee_combat_formulas.cpp-81-    }
/tmp/wowee-audit/src/pipeline/wowee_combat_formulas.cpp-82-    return out;
/tmp/wowee-audit/src/pipeline/wowee_combat_formulas.cpp-83-}
/tmp/wowee-audit/src/pipeline/wowee_combat_formulas.cpp-84-
/tmp/wowee-audit/src/pipeline/wowee_combat_formulas.cpp-85-bool WoweeCombatFormulasLoader::save(
/tmp/wowee-audit/src/pipeline/wowee_combat_formulas.cpp-86-    const WoweeCombatFormulas& cat,
/tmp/wowee-audit/src/pipeline/wowee_combat_formulas.cpp-87-    const std::string& basePath) {
/tmp/wowee-audit/src/pipeline/wowee_combat_formulas.cpp-88-    std::ofstream os(normalizePath(basePath), std::ios::binary);
--
/tmp/wowee-audit/src/pipeline/wowee_combat_formulas.cpp-92-    writeStr(os, cat.name);
/tmp/wowee-audit/src/pipeline/wowee_combat_formulas.cpp-93-    uint32_t entryCount = static_cast<uint32_t>(cat.entries.size());
/tmp/wowee-audit/src/pipeline/wowee_combat_formulas.cpp-94-    writePOD(os, entryCount);
/tmp/wowee-audit/src/pipeline/wowee_combat_formulas.cpp-95-    for (const auto& e : cat.entries) {
/tmp/wowee-audit/src/pipeline/wowee_combat_formulas.cpp-96-        writePOD(os, e.formulaId);
/tmp/wowee-audit/src/pipeline/wowee_combat_formulas.cpp-97-        writeStr(os, e.name);
/tmp/wowee-audit/src/pipeline/wowee_combat_formulas.cpp:98:        writePOD(os, e.outputStatKind);
/tmp/wowee-audit/src/pipeline/wowee_combat_formulas.cpp-99-        writePOD(os, e.inputStatKind);
/tmp/wowee-audit/src/pipeline/wowee_combat_formulas.cpp-100-        writePOD(os, e.levelMin);
/tmp/wowee-audit/src/pipeline/wowee_combat_formulas.cpp-101-        writePOD(os, e.levelMax);
/tmp/wowee-audit/src/pipeline/wowee_combat_formulas.cpp-102-        writePOD(os, e.classRestriction);
/tmp/wowee-audit/src/pipeline/wowee_combat_formulas.cpp-103-        writePOD(os, e.pad0);
/tmp/wowee-audit/src/pipeline/wowee_combat_formulas.cpp-104-        writePOD(os, e.conversionRatioFp_x100);
/tmp/wowee-audit/src/pipeline/wowee_combat_formulas.cpp-105-    }
/tmp/wowee-audit/src/pipeline/wowee_combat_formulas.cpp-106-    return os.good();
/tmp/wowee-audit/src/pipeline/wowee_combat_formulas.cpp-107-}
/tmp/wowee-audit/src/pipeline/wowee_combat_formulas.cpp-108-
/tmp/wowee-audit/src/pipeline/wowee_combat_formulas.cpp-109-WoweeCombatFormulas WoweeCombatFormulasLoader::load(
/tmp/wowee-audit/src/pipeline/wowee_combat_formulas.cpp-110-    const std::string& basePath) {
/tmp/wowee-audit/src/pipeline/wowee_combat_formulas.cpp-111-    WoweeCombatFormulas out;
/tmp/wowee-audit/src/pipeline/wowee_combat_formulas.cpp-112-    std::ifstream is(normalizePath(basePath), std::ios::binary);
/tmp/wowee-audit/src/pipeline/wowee_combat_formulas.cpp-113-    if (!is) return out;
/tmp/wowee-audit/src/pipeline/wowee_combat_formulas.cpp-114-    char magic[4];
/tmp/wowee-audit/src/pipeline/wowee_combat_formulas.cpp-115-    is.read(magic, 4);
/tmp/wowee-audit/src/pipeline/wowee_combat_formulas.cpp-116-    if (std::memcmp(magic, kMagic, 4) != 0) return out;
--
/tmp/wowee-audit/src/pipeline/wowee_combat_formulas.cpp-125-        if (!readPOD(is, e.formulaId)) {
/tmp/wowee-audit/src/pipeline/wowee_combat_formulas.cpp-126-            out.entries.clear(); return out;
/tmp/wowee-audit/src/pipeline/wowee_combat_formulas.cpp-127-        }
/tmp/wowee-audit/src/pipeline/wowee_combat_formulas.cpp-128-        if (!readStr(is, e.name)) {
/tmp/wowee-audit/src/pipeline/wowee_combat_formulas.cpp-129-            out.entries.clear(); return out;
/tmp/wowee-audit/src/pipeline/wowee_combat_formulas.cpp-130-        }
/tmp/wowee-audit/src/pipeline/wowee_combat_formulas.cpp:131:        if (!readPOD(is, e.outputStatKind) ||
/tmp/wowee-audit/src/pipeline/wowee_combat_formulas.cpp-132-            !readPOD(is, e.inputStatKind) ||
/tmp/wowee-audit/src/pipeline/wowee_combat_formulas.cpp-133-            !readPOD(is, e.levelMin) ||
/tmp/wowee-audit/src/pipeline/wowee_combat_formulas.cpp-134-            !readPOD(is, e.levelMax) ||
/tmp/wowee-audit/src/pipeline/wowee_combat_formulas.cpp-135-            !readPOD(is, e.classRestriction) ||
/tmp/wowee-audit/src/pipeline/wowee_combat_formulas.cpp-136-            !readPOD(is, e.pad0) ||
/tmp/wowee-audit/src/pipeline/wowee_combat_formulas.cpp-137-            !readPOD(is, e.conversionRatioFp_x100)) {
/tmp/wowee-audit/src/pipeline/wowee_combat_formulas.cpp-138-            out.entries.clear(); return out;
/tmp/wowee-audit/src/pipeline/wowee_combat_formulas.cpp-139-        }
/tmp/wowee-audit/src/pipeline/wowee_combat_formulas.cpp-140-    }
/tmp/wowee-audit/src/pipeline/wowee_combat_formulas.cpp-141-    return out;
/tmp/wowee-audit/src/pipeline/wowee_combat_formulas.cpp-142-}
/tmp/wowee-audit/src/pipeline/wowee_combat_formulas.cpp-143-
/tmp/wowee-audit/src/pipeline/wowee_combat_formulas.cpp-144-bool WoweeCombatFormulasLoader::exists(
/tmp/wowee-audit/src/pipeline/wowee_combat_formulas.cpp-145-    const std::string& basePath) {
/tmp/wowee-audit/src/pipeline/wowee_combat_formulas.cpp-146-    std::ifstream is(normalizePath(basePath), std::ios::binary);
/tmp/wowee-audit/src/pipeline/wowee_combat_formulas.cpp-147-    return is.good();
/tmp/wowee-audit/src/pipeline/wowee_combat_formulas.cpp-148-}
/tmp/wowee-audit/src/pipeline/wowee_combat_formulas.cpp-149-
/tmp/wowee-audit/src/pipeline/wowee_combat_formulas.cpp-150-namespace {
/tmp/wowee-audit/src/pipeline/wowee_combat_formulas.cpp-151-
/tmp/wowee-audit/src/pipeline/wowee_combat_formulas.cpp-152-WoweeCombatFormulas::Entry makeFormula(
/tmp/wowee-audit/src/pipeline/wowee_combat_formulas.cpp-153-    uint32_t formulaId, const char* name,
/tmp/wowee-audit/src/pipeline/wowee_combat_formulas.cpp:154:    uint8_t outputStatKind, uint8_t inputStatKind,
/tmp/wowee-audit/src/pipeline/wowee_combat_formulas.cpp-155-    uint16_t classRestriction,
/tmp/wowee-audit/src/pipeline/wowee_combat_formulas.cpp-156-    uint8_t levelMin, uint8_t levelMax,
/tmp/wowee-audit/src/pipeline/wowee_combat_formulas.cpp-157-    uint32_t conversionRatioFp_x100) {
/tmp/wowee-audit/src/pipeline/wowee_combat_formulas.cpp-158-    WoweeCombatFormulas::Entry e;
/tmp/wowee-audit/src/pipeline/wowee_combat_formulas.cpp-159-    e.formulaId = formulaId; e.name = name;
/tmp/wowee-audit/src/pipeline/wowee_combat_formulas.cpp:160:    e.outputStatKind = outputStatKind;
```

## Server module generator references
```text
/tmp/wowee-audit/tools/editor/zone_manifest.cpp-86-
/tmp/wowee-audit/tools/editor/zone_manifest.cpp-87-        mapName = j.value("mapName", "");
/tmp/wowee-audit/tools/editor/zone_manifest.cpp-88-        if (mapName.empty()) mapName = j.value("name", "");
/tmp/wowee-audit/tools/editor/zone_manifest.cpp-89-        displayName = j.value("displayName", mapName);
/tmp/wowee-audit/tools/editor/zone_manifest.cpp-90-        biome = j.value("biome", "");
/tmp/wowee-audit/tools/editor/zone_manifest.cpp-91-        description = j.value("description", "");
/tmp/wowee-audit/tools/editor/zone_manifest.cpp:92:        // Cap to AzerothCore map_dbc/area_table_dbc string limits — keeps
/tmp/wowee-audit/tools/editor/zone_manifest.cpp-93-        // the SQL export valid and the README readable.
/tmp/wowee-audit/tools/editor/zone_manifest.cpp-94-        if (mapName.size() > 100) mapName.resize(100);
/tmp/wowee-audit/tools/editor/zone_manifest.cpp-95-        if (displayName.size() > 100) displayName.resize(100);
/tmp/wowee-audit/tools/editor/zone_manifest.cpp-96-        if (biome.size() > 64) biome.resize(64);
/tmp/wowee-audit/tools/editor/zone_manifest.cpp-97-        if (description.size() > 4096) description.resize(4096);
/tmp/wowee-audit/tools/editor/zone_manifest.cpp-98-        mapId = j.value("mapId", 9000u);
/tmp/wowee-audit/tools/editor/zone_manifest.cpp-99-        baseHeight = j.value("baseHeight", 100.0f);
/tmp/wowee-audit/tools/editor/zone_manifest.cpp-100-        // Sanitize edited values — baseHeight propagates into terrain mesh
/tmp/wowee-audit/tools/editor/zone_manifest.cpp-101-        // generation; volume into audio mixer.
/tmp/wowee-audit/tools/editor/zone_manifest.cpp-102-        if (!std::isfinite(baseHeight)) baseHeight = 100.0f;
/tmp/wowee-audit/tools/editor/zone_manifest.cpp-103-        hasCreatures = j.value("hasCreatures", false);
/tmp/wowee-audit/tools/editor/zone_manifest.cpp-104-
--
/tmp/wowee-audit/tools/editor/server_module_gen.hpp-8-
/tmp/wowee-audit/tools/editor/server_module_gen.hpp-9-namespace wowee {
/tmp/wowee-audit/tools/editor/server_module_gen.hpp-10-namespace editor {
/tmp/wowee-audit/tools/editor/server_module_gen.hpp-11-
/tmp/wowee-audit/tools/editor/server_module_gen.hpp-12-// Generates a complete AzerothCore server module from editor zone data
/tmp/wowee-audit/tools/editor/server_module_gen.hpp-13-// Output: SQL + worldserver.conf snippet + README for server admins
/tmp/wowee-audit/tools/editor/server_module_gen.hpp:14:class ServerModuleGenerator {
/tmp/wowee-audit/tools/editor/server_module_gen.hpp-15-public:
/tmp/wowee-audit/tools/editor/server_module_gen.hpp-16-    struct Config {
/tmp/wowee-audit/tools/editor/server_module_gen.hpp-17-        uint32_t mapId = 9000;
/tmp/wowee-audit/tools/editor/server_module_gen.hpp-18-        uint32_t startCreatureEntry = 100000;
/tmp/wowee-audit/tools/editor/server_module_gen.hpp-19-        uint32_t startQuestEntry = 100000;
/tmp/wowee-audit/tools/editor/server_module_gen.hpp-20-        uint32_t zoneId = 10000;
/tmp/wowee-audit/tools/editor/server_module_gen.hpp-21-        uint32_t areaId = 10001;
/tmp/wowee-audit/tools/editor/server_module_gen.hpp-22-        std::string mapName;
/tmp/wowee-audit/tools/editor/server_module_gen.hpp-23-        std::string displayName;
/tmp/wowee-audit/tools/editor/server_module_gen.hpp-24-    };
/tmp/wowee-audit/tools/editor/server_module_gen.hpp-25-
/tmp/wowee-audit/tools/editor/server_module_gen.hpp-26-    // Generate complete server module directory
--
/tmp/wowee-audit/tools/editor/editor_ui.cpp-439-                    app.getNpcSpawner().getSpawns(),
/tmp/wowee-audit/tools/editor/editor_ui.cpp-440-                    app.getQuestEditor().getQuests(),
/tmp/wowee-audit/tools/editor/editor_ui.cpp-441-                    sqlPath, app.getZoneManifest().mapId);
/tmp/wowee-audit/tools/editor/editor_ui.cpp-442-                app.showToast("SQL exported: " + sqlPath);
/tmp/wowee-audit/tools/editor/editor_ui.cpp-443-            }
/tmp/wowee-audit/tools/editor/editor_ui.cpp-444-            if (ImGui::MenuItem("Generate Server Module", nullptr, false, app.hasTerrainLoaded())) {
/tmp/wowee-audit/tools/editor/editor_ui.cpp:445:                editor::ServerModuleGenerator::generate(
/tmp/wowee-audit/tools/editor/editor_ui.cpp-446-                    app.getZoneManifest(),
/tmp/wowee-audit/tools/editor/editor_ui.cpp-447-                    app.getNpcSpawner().getSpawns(),
/tmp/wowee-audit/tools/editor/editor_ui.cpp-448-                    app.getQuestEditor().getQuests(),
/tmp/wowee-audit/tools/editor/editor_ui.cpp-449-                    "output");
/tmp/wowee-audit/tools/editor/editor_ui.cpp-450-                app.showToast("Server module: output/mod_wowee_" + app.getLoadedMap());
/tmp/wowee-audit/tools/editor/editor_ui.cpp-451-            }
/tmp/wowee-audit/tools/editor/editor_ui.cpp-452-            if (ImGui::MenuItem("Export Content Pack (.wcp)", "Ctrl+Shift+E", false, app.hasTerrainLoaded())) {
/tmp/wowee-audit/tools/editor/editor_ui.cpp-453-                std::string wcpPath = "output/" + app.getLoadedMap() + ".wcp";
/tmp/wowee-audit/tools/editor/editor_ui.cpp-454-                app.exportContentPack(wcpPath);
/tmp/wowee-audit/tools/editor/editor_ui.cpp-455-            }
/tmp/wowee-audit/tools/editor/editor_ui.cpp-456-            if (ImGui::BeginMenu("Validate Open Formats", app.hasTerrainLoaded())) {
/tmp/wowee-audit/tools/editor/editor_ui.cpp-457-                std::string zoneDir = "output/" + app.getLoadedMap();
--
/tmp/wowee-audit/tools/editor/server_module_gen.cpp-7-#include <chrono>
/tmp/wowee-audit/tools/editor/server_module_gen.cpp-8-#include <ctime>
/tmp/wowee-audit/tools/editor/server_module_gen.cpp-9-
/tmp/wowee-audit/tools/editor/server_module_gen.cpp-10-namespace wowee {
/tmp/wowee-audit/tools/editor/server_module_gen.cpp-11-namespace editor {
/tmp/wowee-audit/tools/editor/server_module_gen.cpp-12-
/tmp/wowee-audit/tools/editor/server_module_gen.cpp:13:bool ServerModuleGenerator::generate(const ZoneManifest& manifest,
/tmp/wowee-audit/tools/editor/server_module_gen.cpp-14-                                      const std::vector<CreatureSpawn>& creatures,
/tmp/wowee-audit/tools/editor/server_module_gen.cpp-15-                                      const std::vector<Quest>& quests,
/tmp/wowee-audit/tools/editor/server_module_gen.cpp-16-                                      const std::string& outputDir) {
/tmp/wowee-audit/tools/editor/server_module_gen.cpp-17-    namespace fs = std::filesystem;
/tmp/wowee-audit/tools/editor/server_module_gen.cpp-18-    // Sanitize mapName for filesystem and conf-key use. The original may
/tmp/wowee-audit/tools/editor/server_module_gen.cpp-19-    // contain spaces, slashes, or punctuation (we let the user pick); we
/tmp/wowee-audit/tools/editor/server_module_gen.cpp-20-    // need a strict identifier here for paths and conf keys.
/tmp/wowee-audit/tools/editor/server_module_gen.cpp-21-    std::string slug;
/tmp/wowee-audit/tools/editor/server_module_gen.cpp-22-    slug.reserve(manifest.mapName.size());
/tmp/wowee-audit/tools/editor/server_module_gen.cpp-23-    for (char c : manifest.mapName) {
/tmp/wowee-audit/tools/editor/server_module_gen.cpp-24-        if ((c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') ||
/tmp/wowee-audit/tools/editor/server_module_gen.cpp-25-            (c >= '0' && c <= '9') || c == '_' || c == '-') {
--
/tmp/wowee-audit/tools/editor/server_module_gen.cpp-55-        // Escape user-provided strings — a zone name like "King's Land"
/tmp/wowee-audit/tools/editor/server_module_gen.cpp-56-        // would otherwise produce invalid SQL.
/tmp/wowee-audit/tools/editor/server_module_gen.cpp-57-        const std::string mapName = SQLExporter::escape(cfg.mapName);
/tmp/wowee-audit/tools/editor/server_module_gen.cpp-58-        const std::string displayName = SQLExporter::escape(cfg.displayName);
/tmp/wowee-audit/tools/editor/server_module_gen.cpp-59-
/tmp/wowee-audit/tools/editor/server_module_gen.cpp-60-        f << "-- Register custom map\n";
/tmp/wowee-audit/tools/editor/server_module_gen.cpp:61:        f << "INSERT INTO `map_dbc` (`ID`, `MapName`, `MapType`, `MapDescription`) VALUES ("
/tmp/wowee-audit/tools/editor/server_module_gen.cpp-62-          << cfg.mapId << ", '" << mapName << "', 0, '"
/tmp/wowee-audit/tools/editor/server_module_gen.cpp-63-          << displayName << "') ON DUPLICATE KEY UPDATE `MapName`='"
/tmp/wowee-audit/tools/editor/server_module_gen.cpp-64-          << mapName << "';\n\n";
/tmp/wowee-audit/tools/editor/server_module_gen.cpp-65-
/tmp/wowee-audit/tools/editor/server_module_gen.cpp-66-        f << "-- Register zone area\n";
/tmp/wowee-audit/tools/editor/server_module_gen.cpp:67:        f << "INSERT INTO `area_table_dbc` (`ID`, `MapID`, `AreaName`, `ExploreFlag`) VALUES ("
/tmp/wowee-audit/tools/editor/server_module_gen.cpp-68-          << cfg.zoneId << ", " << cfg.mapId << ", '"
/tmp/wowee-audit/tools/editor/server_module_gen.cpp-69-          << displayName << "', 1) ON DUPLICATE KEY UPDATE `AreaName`='"
/tmp/wowee-audit/tools/editor/server_module_gen.cpp-70-          << displayName << "';\n";
/tmp/wowee-audit/tools/editor/server_module_gen.cpp-71-    }
/tmp/wowee-audit/tools/editor/server_module_gen.cpp-72-
/tmp/wowee-audit/tools/editor/server_module_gen.cpp-73-    // 2. Generate creature + quest SQL
/tmp/wowee-audit/tools/editor/server_module_gen.cpp-74-    if (!creatures.empty() || !quests.empty()) {
/tmp/wowee-audit/tools/editor/server_module_gen.cpp-75-        SQLExporter::exportAll(creatures, quests,
/tmp/wowee-audit/tools/editor/server_module_gen.cpp-76-                               dir + "/sql/02_spawns.sql",
/tmp/wowee-audit/tools/editor/server_module_gen.cpp-77-                               cfg.mapId, cfg.startCreatureEntry);
/tmp/wowee-audit/tools/editor/server_module_gen.cpp-78-    }
/tmp/wowee-audit/tools/editor/server_module_gen.cpp-79-
--
/tmp/wowee-audit/tools/editor/server_module_gen.cpp-96-    // 4. Generate zone flags SQL
/tmp/wowee-audit/tools/editor/server_module_gen.cpp-97-    {
/tmp/wowee-audit/tools/editor/server_module_gen.cpp-98-        std::ofstream f(dir + "/sql/04_zone_flags.sql");
/tmp/wowee-audit/tools/editor/server_module_gen.cpp-99-        f << "-- Zone gameplay flags\n";
/tmp/wowee-audit/tools/editor/server_module_gen.cpp-100-        if (manifest.isSanctuary) {
/tmp/wowee-audit/tools/editor/server_module_gen.cpp-101-            f << "-- Sanctuary zone (no PvP)\n";
/tmp/wowee-audit/tools/editor/server_module_gen.cpp:102:            f << "UPDATE `area_table_dbc` SET `Flags` = `Flags` | 0x800 WHERE `ID` = "
/tmp/wowee-audit/tools/editor/server_module_gen.cpp-103-              << cfg.zoneId << ";\n";
/tmp/wowee-audit/tools/editor/server_module_gen.cpp-104-        }
/tmp/wowee-audit/tools/editor/server_module_gen.cpp-105-        if (manifest.pvpEnabled) {
/tmp/wowee-audit/tools/editor/server_module_gen.cpp-106-            f << "-- PvP zone\n";
/tmp/wowee-audit/tools/editor/server_module_gen.cpp:107:            f << "UPDATE `area_table_dbc` SET `Flags` = `Flags` | 0x40 WHERE `ID` = "
/tmp/wowee-audit/tools/editor/server_module_gen.cpp-108-              << cfg.zoneId << ";\n";
/tmp/wowee-audit/tools/editor/server_module_gen.cpp-109-        }
/tmp/wowee-audit/tools/editor/server_module_gen.cpp-110-    }
/tmp/wowee-audit/tools/editor/server_module_gen.cpp-111-
/tmp/wowee-audit/tools/editor/server_module_gen.cpp-112-    // 5. Generate worldserver.conf snippet
/tmp/wowee-audit/tools/editor/server_module_gen.cpp-113-    {
/tmp/wowee-audit/tools/editor/server_module_gen.cpp-114-        std::ofstream f(dir + "/conf/mod_wowee.conf.dist");
/tmp/wowee-audit/tools/editor/server_module_gen.cpp-115-        f << "#\n# Wowee Custom Zone: " << cfg.displayName << "\n";
/tmp/wowee-audit/tools/editor/server_module_gen.cpp-116-        f << "# Add this to your worldserver.conf\n#\n\n";
/tmp/wowee-audit/tools/editor/server_module_gen.cpp-117-        f << "# Enable custom zone " << cfg.displayName << "\n";
/tmp/wowee-audit/tools/editor/server_module_gen.cpp-118-        f << "Wowee." << slug << ".Enabled = 1\n";
/tmp/wowee-audit/tools/editor/server_module_gen.cpp-119-        f << "Wowee." << slug << ".MapId = " << cfg.mapId << "\n";
```

## SQL exporter old schema references
```text
/tmp/wowee-audit/tools/editor/cli_list_formats.cpp-36-    {"WOW ", ".wow",   "world",     "WDT/WDL",                         "Per-zone world manifest + weather"},
/tmp/wowee-audit/tools/editor/cli_list_formats.cpp-37-
/tmp/wowee-audit/tools/editor/cli_list_formats.cpp-38-    // Catalog / DBC replacements.
/tmp/wowee-audit/tools/editor/cli_list_formats.cpp-39-    {"WITM", ".wit",   "items",     "Item.dbc + item_template",        "Item catalog (gear, consumables, quest items)"},
/tmp/wowee-audit/tools/editor/cli_list_formats.cpp:40:    {"WCRT", ".wcrt",  "creatures", "creature_template",               "Creature catalog (NPCs, mobs, vendors)"},
/tmp/wowee-audit/tools/editor/cli_list_formats.cpp-41-    {"WSPN", ".wspn",  "wspn",      "creature SQL",                    "Creature/object spawns by zone+coord"},
/tmp/wowee-audit/tools/editor/cli_list_formats.cpp-42-    {"WLOT", ".wlot",  "loot",      "creature_loot_template",          "Loot tables and drop chances"},
/tmp/wowee-audit/tools/editor/cli_list_formats.cpp-43-    {"WGOT", ".wgot",  "objects",   "gameobject_template",             "GameObject catalog (chests / doors)"},
/tmp/wowee-audit/tools/editor/cli_list_formats.cpp-44-    {"WSND", ".wsnd",  "audio",     "SoundEntries.dbc",                "Sound entry catalog"},
/tmp/wowee-audit/tools/editor/cli_list_formats.cpp-45-    {"WSPL", ".wspl",  "spells",    "Spell.dbc + spell_template",      "Spell catalog (effects, durations, costs)"},
/tmp/wowee-audit/tools/editor/cli_list_formats.cpp-46-    {"WQTM", ".wqt",   "quests",    "quest_template + Quest*.dbc",     "Quest catalog (objectives, rewards)"},
/tmp/wowee-audit/tools/editor/cli_list_formats.cpp-47-    {"WMSX", ".wms",   "maps",      "Map.dbc + AreaTable.dbc",         "Map and area catalog"},
/tmp/wowee-audit/tools/editor/cli_list_formats.cpp-48-    {"WCHC", ".wchc",  "chars",     "ChrClasses.dbc + ChrRaces.dbc",   "Class + race catalog"},
--
/tmp/wowee-audit/tools/editor/cli_list_formats.cpp-129-    {"WBAB", ".wbab",  "spells",    "Spell.dbc nextRank/prevRank ptrs",  "Buff & Aura book — long-duration class buffs with rank chains"},
/tmp/wowee-audit/tools/editor/cli_list_formats.cpp-130-    {"WTBD", ".wtbd",  "guilds",    "guild_member tabard config blob",   "Tabard design / heraldry catalog (3-color)"},
/tmp/wowee-audit/tools/editor/cli_list_formats.cpp-131-    {"WSPM", ".wspm",  "spellfx",   "AreaTrigger.dbc + decal blob",      "Spell persistent marker catalog (AoE ground decals)"},
/tmp/wowee-audit/tools/editor/cli_list_formats.cpp-132-    {"WLDN", ".wldn",  "server",    "TutorialPopup + LevelMilestone msgs","Learning notification catalog (level-up milestones)"},
/tmp/wowee-audit/tools/editor/cli_list_formats.cpp:133:    {"WCRE", ".wcre",  "creatures", "creature_template resist + immunity","Creature resist + CC-immunity profile catalog"},
/tmp/wowee-audit/tools/editor/cli_list_formats.cpp-134-    {"WPTT", ".wptt",  "pets",      "PetTalent.dbc + PetTalentTab.dbc",   "Hunter pet talent tree catalog (3 trees, grid+graph)"},
/tmp/wowee-audit/tools/editor/cli_list_formats.cpp-135-    {"WHRD", ".whrd",  "raid",      "implicit Heroic-mode loot scaling",  "Heroic loot scaling catalog (per instance+difficulty)"},
/tmp/wowee-audit/tools/editor/cli_list_formats.cpp-136-    {"WRPR", ".wrpr",  "factions",  "npc_vendor reqstanding + rep gates", "Reputation reward tier catalog (per faction)"},
/tmp/wowee-audit/tools/editor/cli_list_formats.cpp-137-    {"WMNL", ".wmnl",  "worldmap",  "WorldMapTransforms.dbc + Overlay",   "Minimap multi-level catalog (vertical zones)"},
/tmp/wowee-audit/tools/editor/cli_list_formats.cpp-138-    {"WPCR", ".wpcr",  "pets",      "Spell.dbc pet ops + npc_text stable","Pet care + action catalog (Hunter / Warlock / stable mgmt)"},
/tmp/wowee-audit/tools/editor/cli_list_formats.cpp-139-    {"WMVC", ".wmvc",  "cinematic", "embedded cinematic credit-roll blob","Movie credits roll catalog (per-cinematic)"},
/tmp/wowee-audit/tools/editor/cli_list_formats.cpp-140-    {"WSPV", ".wspv",  "spells",    "implicit Spell.dbc context overrides","Spell variant catalog (stance/talent/racial substitution)"},
/tmp/wowee-audit/tools/editor/cli_list_formats.cpp-141-    {"WVOX", ".wvox",  "audio",     "CreatureTextSounds + per-quest voice","Voiceover audio catalog (per-NPC, per-event clips)"},
--
/tmp/wowee-audit/tools/editor/cli_list_formats.cpp-159-    {"WQGR", ".wqgr",  "quests",    "QuestRelations.dbc + per-quest scripts","Quest graph catalog (chain prereq DAG + cycle detection)"},
/tmp/wowee-audit/tools/editor/cli_list_formats.cpp-160-    {"WCRA", ".wcra",  "crafting",  "SpellReagents.dbc + Spell.dbc effect-24","Crafting recipe catalog (trade-skill recipe expansion)"},
/tmp/wowee-audit/tools/editor/cli_list_formats.cpp-161-    {"WLOC", ".wloc",  "world",     "AreaPOI + GO spawns + AreaTrigger.dbc","World locations catalog (POI/RareSpawn/HerbNode/MineralVein/FishingSpot/Trigger/PortalLand)"},
/tmp/wowee-audit/tools/editor/cli_list_formats.cpp-162-    {"WBND", ".wbnd",  "loot",      "ItemTemplate.bondingType + LootMgr",  "Soulbind rules catalog (BoP/BoE/BoU/BoA + raid-trade window)"},
/tmp/wowee-audit/tools/editor/cli_list_formats.cpp:163:    {"WBHV", ".wbhv",  "ai",        "creature_template.AIName + ScriptMgr","Creature behavior catalog (combat AI archetypes + special abilities)"},
/tmp/wowee-audit/tools/editor/cli_list_formats.cpp-164-    {"WIRC", ".wirc",  "loot",      "ItemRandomProperties.dbc + LootMgr",  "Item random-property pool catalog (weighted suffix enchants)"},
/tmp/wowee-audit/tools/editor/cli_list_formats.cpp-165-    {"WPRC", ".wprc",  "spells",    "SpellProcEvents + per-spell procFlags","Spell proc rules catalog (event triggers + ICD + self-loop guard)"},
/tmp/wowee-audit/tools/editor/cli_list_formats.cpp-166-    {"WAUH", ".wauh",  "economy",   "AuctionHouse.dbc + AuctionMgr",       "Auction house config catalog (deposit/cut rates + duration tiers)"},
/tmp/wowee-audit/tools/editor/cli_list_formats.cpp-167-    {"WBRD", ".wbrd",  "pvp",       "BattlemasterList.dbc + BattlegroundMgr","Battleground reward stages catalog (per-bracket honor + marks)"},
/tmp/wowee-audit/tools/editor/cli_list_formats.cpp-168-    {"WSWP", ".wswp",  "audio",     "(absent in vanilla — patch-level edits)","Sound swap rules catalog (priority + condition-gated substitution)"},
/tmp/wowee-audit/tools/editor/cli_list_formats.cpp-169-    {"WTUR", ".wtur",  "ui",        "TutorialFrame.xml + Tutorial.lua",    "Tutorial steps catalog (event-triggered first-time-player popup sequences)"},
/tmp/wowee-audit/tools/editor/cli_list_formats.cpp-170-    {"WCMD", ".wcmd",  "chat",      "ChatFrame.lua + per-command CommandHandler","Chat slash command catalog (security-gated registry + aliases + throttle)"},
/tmp/wowee-audit/tools/editor/cli_list_formats.cpp-171-    {"WCAM", ".wcam",  "camera",    "CameraMgr hard-coded camera profiles","Camera preset catalog (per-purpose FOV/distance/pitch/damping)"},
--
/tmp/wowee-audit/tools/editor/FORMAT_SPEC.md-99-6. WOB buildings with valid magic
/tmp/wowee-audit/tools/editor/FORMAT_SPEC.md-100-7. WOC collision mesh with valid magic
/tmp/wowee-audit/tools/editor/FORMAT_SPEC.md-101-
/tmp/wowee-audit/tools/editor/FORMAT_SPEC.md-102-## SQL Server Export
/tmp/wowee-audit/tools/editor/FORMAT_SPEC.md:103:- AzerothCore-flavored INSERT statements for: `creature_template`, `creature`,
/tmp/wowee-audit/tools/editor/FORMAT_SPEC.md-104-  `creature_addon`, `waypoint_data`, `quest_template`, `creature_queststarter`,
/tmp/wowee-audit/tools/editor/FORMAT_SPEC.md-105-  `creature_questender`.
/tmp/wowee-audit/tools/editor/FORMAT_SPEC.md-106-- Coordinates: editor render coords are converted to WoW canonical via
/tmp/wowee-audit/tools/editor/FORMAT_SPEC.md-107-  `core::coords::renderToCanonical` (X/Y swap) before write.
/tmp/wowee-audit/tools/editor/FORMAT_SPEC.md-108-- Orientation: editor degrees from +renderX (west) → WoW radians from +X (north).
/tmp/wowee-audit/tools/editor/FORMAT_SPEC.md-109-  Conversion: `wowYaw = π/2 - editorYaw` then normalised to [0, 2π).
/tmp/wowee-audit/tools/editor/FORMAT_SPEC.md-110-- Quest objectives: KillCreature targets fill RequiredNpcOrGo[1..4]; CollectItem
/tmp/wowee-audit/tools/editor/FORMAT_SPEC.md-111-  targets fill RequiredItemId[1..6]. Target ID parsed from objective.targetName.
--
/tmp/wowee-audit/tools/editor/npc_spawner.cpp-154-        selectedIdx_ = -1;
/tmp/wowee-audit/tools/editor/npc_spawner.cpp-155-        idCounter_ = 1;
/tmp/wowee-audit/tools/editor/npc_spawner.cpp-156-
/tmp/wowee-audit/tools/editor/npc_spawner.cpp-157-        // Cap NPC count — same defense pattern as QuestEditor / ObjectPlacer.
/tmp/wowee-audit/tools/editor/npc_spawner.cpp:158:        // 50k creatures is generous; each emits a creature_template +
/tmp/wowee-audit/tools/editor/npc_spawner.cpp-159-        // creature INSERT, plus optional addon/waypoint rows.
/tmp/wowee-audit/tools/editor/npc_spawner.cpp-160-        constexpr size_t kMaxSpawns = 50'000;
/tmp/wowee-audit/tools/editor/npc_spawner.cpp-161-
/tmp/wowee-audit/tools/editor/npc_spawner.cpp-162-        for (const auto& js : arr) {
/tmp/wowee-audit/tools/editor/npc_spawner.cpp-163-            if (spawns_.size() >= kMaxSpawns) {
/tmp/wowee-audit/tools/editor/npc_spawner.cpp-164-                LOG_WARNING("NPC cap reached (", kMaxSpawns,
/tmp/wowee-audit/tools/editor/npc_spawner.cpp-165-                            ") — remaining entries dropped");
/tmp/wowee-audit/tools/editor/npc_spawner.cpp-166-                break;
/tmp/wowee-audit/tools/editor/npc_spawner.cpp-167-            }
/tmp/wowee-audit/tools/editor/npc_spawner.cpp-168-            CreatureSpawn s;
/tmp/wowee-audit/tools/editor/npc_spawner.cpp-169-            s.name = js.value("name", "");
/tmp/wowee-audit/tools/editor/npc_spawner.cpp-170-            s.modelPath = js.value("model", "");
/tmp/wowee-audit/tools/editor/npc_spawner.cpp:171:            // creature_template.name is varchar(100); modelPath is internal
/tmp/wowee-audit/tools/editor/npc_spawner.cpp-172-            // but capped to keep export sane. Trim instead of dropping.
/tmp/wowee-audit/tools/editor/npc_spawner.cpp-173-            if (s.name.size() > 100) s.name.resize(100);
/tmp/wowee-audit/tools/editor/npc_spawner.cpp-174-            if (s.modelPath.size() > 1024) s.modelPath.resize(1024);
/tmp/wowee-audit/tools/editor/npc_spawner.cpp-175-            s.displayId = js.value("displayId", 0u);
/tmp/wowee-audit/tools/editor/npc_spawner.cpp-176-            s.orientation = js.value("orientation", 0.0f);
/tmp/wowee-audit/tools/editor/npc_spawner.cpp-177-            // Normalise orientation to [0, 360) for consistent gizmo behaviour.
/tmp/wowee-audit/tools/editor/npc_spawner.cpp-178-            if (std::isfinite(s.orientation)) {
/tmp/wowee-audit/tools/editor/npc_spawner.cpp-179-                s.orientation = std::fmod(s.orientation, 360.0f);
--
/tmp/wowee-audit/tools/editor/sql_exporter.cpp-57-    f << "-- Target: AzerothCore / TrinityCore 3.3.5a\n";
/tmp/wowee-audit/tools/editor/sql_exporter.cpp-58-    f << "-- Map ID: " << mapId << "\n";
/tmp/wowee-audit/tools/editor/sql_exporter.cpp-59-    f << "-- Creatures: " << spawns.size() << "\n\n";
/tmp/wowee-audit/tools/editor/sql_exporter.cpp-60-
/tmp/wowee-audit/tools/editor/sql_exporter.cpp:61:    // creature_template entries
/tmp/wowee-audit/tools/editor/sql_exporter.cpp-62-    f << "-- =============================================\n";
/tmp/wowee-audit/tools/editor/sql_exporter.cpp:63:    f << "-- creature_template (NPC definitions)\n";
/tmp/wowee-audit/tools/editor/sql_exporter.cpp-64-    f << "-- =============================================\n\n";
/tmp/wowee-audit/tools/editor/sql_exporter.cpp-65-
/tmp/wowee-audit/tools/editor/sql_exporter.cpp-66-    for (size_t i = 0; i < spawns.size(); i++) {
/tmp/wowee-audit/tools/editor/sql_exporter.cpp-67-        const auto& s = spawns[i];
/tmp/wowee-audit/tools/editor/sql_exporter.cpp-68-        uint32_t entry = startEntry + static_cast<uint32_t>(i);
/tmp/wowee-audit/tools/editor/sql_exporter.cpp-69-
/tmp/wowee-audit/tools/editor/sql_exporter.cpp:70:        // AzerothCore creature_template.npcflag bits.
/tmp/wowee-audit/tools/editor/sql_exporter.cpp-71-        uint32_t npcFlags = 0;
/tmp/wowee-audit/tools/editor/sql_exporter.cpp-72-        if (s.questgiver) npcFlags |= 0x02;
/tmp/wowee-audit/tools/editor/sql_exporter.cpp-73-        if (s.trainer) npcFlags |= 0x10;
/tmp/wowee-audit/tools/editor/sql_exporter.cpp-74-        if (s.vendor) npcFlags |= 0x80;
/tmp/wowee-audit/tools/editor/sql_exporter.cpp-75-        if (s.repair) npcFlags |= 0x1000;
/tmp/wowee-audit/tools/editor/sql_exporter.cpp-76-        if (s.innkeeper) npcFlags |= 0x10000;
/tmp/wowee-audit/tools/editor/sql_exporter.cpp-77-        if (s.banker) npcFlags |= 0x20000;
/tmp/wowee-audit/tools/editor/sql_exporter.cpp-78-        if (s.auctioneer) npcFlags |= 0x200000;
--
/tmp/wowee-audit/tools/editor/sql_exporter.cpp-85-        // 11707 (a generic humanoid) so the export is at least usable;
/tmp/wowee-audit/tools/editor/sql_exporter.cpp-86-        // the user can fix it after if they meant something else.
/tmp/wowee-audit/tools/editor/sql_exporter.cpp-87-        uint32_t displayId = s.displayId == 0 ? 11707 : s.displayId;
/tmp/wowee-audit/tools/editor/sql_exporter.cpp-88-
/tmp/wowee-audit/tools/editor/sql_exporter.cpp:89:        f << "INSERT INTO `creature_template` "
/tmp/wowee-audit/tools/editor/sql_exporter.cpp:90:          << "(`entry`, `name`, `minlevel`, `maxlevel`, `minhealth`, `maxhealth`, "
/tmp/wowee-audit/tools/editor/sql_exporter.cpp-91-          << "`mana`, `armor`, `mindmg`, `maxdmg`, `faction`, `npcflag`, "
/tmp/wowee-audit/tools/editor/sql_exporter.cpp:92:          << "`unit_flags`, `modelid1`, `scale`) VALUES ("
/tmp/wowee-audit/tools/editor/sql_exporter.cpp-93-          << entry << ", "
/tmp/wowee-audit/tools/editor/sql_exporter.cpp-94-          << "'" << escapeSql(s.name) << "', "
/tmp/wowee-audit/tools/editor/sql_exporter.cpp-95-          << s.level << ", " << s.level << ", "
/tmp/wowee-audit/tools/editor/sql_exporter.cpp-96-          << s.health << ", " << s.health << ", "
/tmp/wowee-audit/tools/editor/sql_exporter.cpp-97-          << s.mana << ", " << s.armor << ", "
/tmp/wowee-audit/tools/editor/sql_exporter.cpp-98-          << s.minDamage << ", " << s.maxDamage << ", "
/tmp/wowee-audit/tools/editor/sql_exporter.cpp-99-          << s.faction << ", " << npcFlags << ", "
/tmp/wowee-audit/tools/editor/sql_exporter.cpp-100-          << unitFlags << ", "
--
/tmp/wowee-audit/tools/editor/sql_exporter.cpp-206-                                const std::vector<CreatureSpawn>* spawns,
/tmp/wowee-audit/tools/editor/sql_exporter.cpp-207-                                uint32_t creatureStartEntry) {
/tmp/wowee-audit/tools/editor/sql_exporter.cpp-208-    // Build a spawn.id -> SQL creature entry map. Allows quest hooks defined
/tmp/wowee-audit/tools/editor/sql_exporter.cpp-209-    // by the editor's UI (which uses spawn.id) to point at the matching
/tmp/wowee-audit/tools/editor/sql_exporter.cpp:210:    // creature_template row (which uses creatureStartEntry + index).
/tmp/wowee-audit/tools/editor/sql_exporter.cpp-211-    std::unordered_map<uint32_t, uint32_t> spawnIdToEntry;
/tmp/wowee-audit/tools/editor/sql_exporter.cpp-212-    if (spawns) {
/tmp/wowee-audit/tools/editor/sql_exporter.cpp-213-        for (size_t i = 0; i < spawns->size(); i++) {
/tmp/wowee-audit/tools/editor/sql_exporter.cpp-214-            spawnIdToEntry[(*spawns)[i].id] = creatureStartEntry + static_cast<uint32_t>(i);
/tmp/wowee-audit/tools/editor/sql_exporter.cpp-215-        }
/tmp/wowee-audit/tools/editor/sql_exporter.cpp-216-    }
/tmp/wowee-audit/tools/editor/sql_exporter.cpp-217-    auto resolveCreatureEntry = [&](uint32_t spawnId) {
/tmp/wowee-audit/tools/editor/sql_exporter.cpp-218-        if (!spawns || spawns->empty()) return spawnId;
```

## Open format / WOM / WANI references
```text
/tmp/wowee-audit/tools/editor/cli_list_formats.cpp-68-    {"WGLY", ".wgly",  "glyphs",    "GlyphProperties.dbc + GlyphSlot", "WotLK glyph catalog"},
/tmp/wowee-audit/tools/editor/cli_list_formats.cpp-69-    {"WVHC", ".wvhc",  "vehicles",  "Vehicle.dbc + VehicleSeat.dbc",   "Vehicle + seat-layout catalog"},
/tmp/wowee-audit/tools/editor/cli_list_formats.cpp-70-    {"WHOL", ".whol",  "holiday",   "Holidays.dbc + game_event",       "Calendar holiday + event catalog"},
/tmp/wowee-audit/tools/editor/cli_list_formats.cpp-71-    {"WLIQ", ".wliq",  "liquids",   "LiquidType.dbc",                  "Liquid material catalog (water/lava/slime)"},
/tmp/wowee-audit/tools/editor/cli_list_formats.cpp:72:    {"WANI", ".wani",  "anim",      "AnimationData.dbc",               "Animation ID + fallback + weapon-flag catalog"},
/tmp/wowee-audit/tools/editor/cli_list_formats.cpp-73-    {"WSVK", ".wsvk",  "spellfx",   "SpellVisualKit.dbc + SpellVisFx",  "Spell visual kit (cast/proj/impact effects)"},
/tmp/wowee-audit/tools/editor/cli_list_formats.cpp-74-    {"WWUI", ".wwui",  "ui",        "WorldStateUI.dbc + world_state",   "World-state UI (BG scoreboards / siege counters)"},
/tmp/wowee-audit/tools/editor/cli_list_formats.cpp-75-    {"WPCN", ".wpcn",  "logic",     "PlayerCondition.dbc + conditions", "Player condition (gates, AND/OR/NOT chains)"},
/tmp/wowee-audit/tools/editor/cli_list_formats.cpp-76-    {"WTSK", ".wtsk",  "crafting",  "SkillLineAbility.dbc + recipes",   "Trade skill recipes (per-profession crafts)"},
/tmp/wowee-audit/tools/editor/cli_list_formats.cpp-77-    {"WCEQ", ".wceq",  "creatures", "creature_equip_template",          "Creature equipment loadout (visible weapons)"},
/tmp/wowee-audit/tools/editor/cli_list_formats.cpp-78-    {"WSET", ".wset",  "items",     "ItemSet.dbc + ItemSetSpell.dbc",   "Item set + tier-bonus catalog"},
/tmp/wowee-audit/tools/editor/cli_list_formats.cpp-79-    {"WGTP", ".wgtp",  "ui",        "GameTips.dbc + tutorial hints",    "Game tips / tutorial / loading-screen catalog"},
/tmp/wowee-audit/tools/editor/cli_list_formats.cpp-80-    {"WCMP", ".wcmp",  "pets",      "CreatureFamily + companion SQL",   "Companion / vanity pet catalog"},
/tmp/wowee-audit/tools/editor/cli_list_formats.cpp-81-    {"WSMC", ".wsmc",  "spells",    "SpellMechanic.dbc + DR tables",    "Spell mechanic / CC category catalog"},
/tmp/wowee-audit/tools/editor/cli_list_formats.cpp-82-    {"WKBD", ".wkbd",  "input",     "KeyBinding.dbc + default binds",   "Default keybinding catalog"},
--
/tmp/wowee-audit/tools/editor/FORMAT_SPEC.md-19-- Backward compatible: older WHM files without alpha data still load (alphaSize=0)
/tmp/wowee-audit/tools/editor/FORMAT_SPEC.md-20-
/tmp/wowee-audit/tools/editor/FORMAT_SPEC.md-21-## WOM — Wowee Open Model (binary)
/tmp/wowee-audit/tools/editor/FORMAT_SPEC.md-22-- Extension: `.wom`
/tmp/wowee-audit/tools/editor/FORMAT_SPEC.md:23:- Magic: `WOM1` (0x314D4F57) static, `WOM2` (0x324D4F57) animated, `WOM3` (0x334D4F57) multi-batch
/tmp/wowee-audit/tools/editor/FORMAT_SPEC.md-24-- Layout: magic(4) + vertCount(4) + indexCount(4) + texCount(4) + boundRadius(4) + boundMin(12) + boundMax(12) + nameLen(2) + name + vertices + indices(uint32 each) + [pathLen(2) + path] × texCount
/tmp/wowee-audit/tools/editor/FORMAT_SPEC.md:25:- WOM1 Vertex: position(vec3=12) + normal(vec3=12) + texCoord(vec2=8) = 32 bytes
/tmp/wowee-audit/tools/editor/FORMAT_SPEC.md:26:- WOM2/WOM3 Vertex: + boneWeights(4) + boneIndices(4) = 40 bytes
/tmp/wowee-audit/tools/editor/FORMAT_SPEC.md:27:- WOM2/WOM3 trailing block: boneCount(4) + [keyBoneId(4) + parentBone(2) + pivot(12) + flags(4)] × bones
/tmp/wowee-audit/tools/editor/FORMAT_SPEC.md-28-  + animCount(4) + [id(4) + duration(4) + speed(4) + per-bone-keyframe-block] × anims
/tmp/wowee-audit/tools/editor/FORMAT_SPEC.md-29-- Keyframe: timeMs(4) + translation(12) + rotation(16) + scale(12) = 44 bytes
/tmp/wowee-audit/tools/editor/FORMAT_SPEC.md:30:- WOM3 Batches (after WOM2 trailing block): batchCount(4) + [indexStart(4) + indexCount(4) + textureIndex(4) + blendMode(2) + flags(2)] × N
/tmp/wowee-audit/tools/editor/FORMAT_SPEC.md:31:- WOM3 blendMode: 0=opaque, 1=alpha-test, 2=alpha, 3=add, 4=mod, 5=mod2x, 6=blendAdd, 7=screen
/tmp/wowee-audit/tools/editor/FORMAT_SPEC.md:32:- WOM3 flags: bit 0 = unlit, bit 1 = two-sided, bit 2 = no z-write
/tmp/wowee-audit/tools/editor/FORMAT_SPEC.md:33:- Backward compatible: WOM1 files load without bone/animation data; WOM3 falls back to single-batch when batches block missing
/tmp/wowee-audit/tools/editor/FORMAT_SPEC.md-34-
/tmp/wowee-audit/tools/editor/FORMAT_SPEC.md-35-## WOB — Wowee Open Building (binary)
/tmp/wowee-audit/tools/editor/FORMAT_SPEC.md-36-- Extension: `.wob`
/tmp/wowee-audit/tools/editor/FORMAT_SPEC.md-37-- Magic: `WOB1` (0x31424F57)
/tmp/wowee-audit/tools/editor/FORMAT_SPEC.md-38-- Layout: magic(4) + groupCount(4) + portalCount(4) + doodadCount(4) + boundRadius(4) + nameLen(2) + name + groups + portals + doodads
/tmp/wowee-audit/tools/editor/FORMAT_SPEC.md-39-- Group: nameLen(2) + name + vertexCount(4) + indexCount(4) + texCount(4) + outdoor(1) + boundMin(12) + boundMax(12)
/tmp/wowee-audit/tools/editor/FORMAT_SPEC.md-40-  + vertices(pos+normal+uv+color = 48 bytes) + indices(uint32) + texPaths(prefixed) + materialCount(4) + materials
/tmp/wowee-audit/tools/editor/FORMAT_SPEC.md-41-- Material: pathLen(2) + texturePath + flags(4) + shader(4) + blendMode(4)
/tmp/wowee-audit/tools/editor/FORMAT_SPEC.md-42-- Doodad: pathLen(2) + modelPath + position(12) + rotation(12 euler degrees) + scale(4)
/tmp/wowee-audit/tools/editor/FORMAT_SPEC.md-43-- Portal: groupA(4) + groupB(4) + vertexCount(4) + vertices(12 bytes each)
--
/tmp/wowee-audit/tools/editor/FORMAT_SPEC.md-117-| Format    | Replaces | Magic              | Extension     | Purpose                             |
/tmp/wowee-audit/tools/editor/FORMAT_SPEC.md-118-|-----------|----------|--------------------|---------------|-------------------------------------|
/tmp/wowee-audit/tools/editor/FORMAT_SPEC.md-119-| WOT       | (part of ADT) | `wot-1.0` JSON  | `.wot`        | Terrain metadata + placements       |
/tmp/wowee-audit/tools/editor/FORMAT_SPEC.md-120-| WHM       | ADT MCNK heights/alpha | `WHM1` (0x314D4857) | `.whm` | Heightmap + alpha layers       |
/tmp/wowee-audit/tools/editor/FORMAT_SPEC.md:121:| WOM1/2/3  | M2/skin  | `WOM1/2/3` (0x31/32/33 4D4F57) | `.wom` | Static / animated / multi-batch model |
/tmp/wowee-audit/tools/editor/FORMAT_SPEC.md-122-| WOB       | WMO + group files | `WOB1` (0x31424F57) | `.wob` | Building (groups + portals + doodads) |
/tmp/wowee-audit/tools/editor/FORMAT_SPEC.md-123-| WOC       | (none, novel) | `WOC1` (0x31434F57) | `.woc` | Walkability collision mesh        |
/tmp/wowee-audit/tools/editor/FORMAT_SPEC.md-124-| WCP       | MPQ archive | `WCP1` (0x31504357) | `.wcp` | Whole-zone bundle                |
/tmp/wowee-audit/tools/editor/FORMAT_SPEC.md-125-| zone.json | WDT      | `"format":"wowee-zone-1.0"` | `zone.json` | Map definition + audio/flags |
/tmp/wowee-audit/tools/editor/FORMAT_SPEC.md-126-| JSON DBC  | DBC      | `"format":"wowee-dbc-json-1.0"` | `*.json` | Data tables                  |
/tmp/wowee-audit/tools/editor/FORMAT_SPEC.md-127-| PNG       | BLP      | PNG signature      | `.png`        | Textures (loaded via override sys)  |
/tmp/wowee-audit/tools/editor/FORMAT_SPEC.md-128-
/tmp/wowee-audit/tools/editor/FORMAT_SPEC.md-129-## All formats are novel, portable, and open for redistribution.
/tmp/wowee-audit/tools/editor/FORMAT_SPEC.md-130-## No Blizzard intellectual property is used in any format definition.
/tmp/wowee-audit/tools/editor/FORMAT_SPEC.md-131-
--
/tmp/wowee-audit/tools/editor/cli_mesh_edit.cpp-69-    }
/tmp/wowee-audit/tools/editor/cli_mesh_edit.cpp-70-    if (wom.batches.empty()) {
/tmp/wowee-audit/tools/editor/cli_mesh_edit.cpp-71-        std::fprintf(stderr,
/tmp/wowee-audit/tools/editor/cli_mesh_edit.cpp-72-            "add-texture-to-mesh: %s.wom has no batches "
/tmp/wowee-audit/tools/editor/cli_mesh_edit.cpp:73:            "(run --migrate-wom to upgrade WOM1/WOM2 first)\n",
/tmp/wowee-audit/tools/editor/cli_mesh_edit.cpp-74-            womBase.c_str());
/tmp/wowee-audit/tools/editor/cli_mesh_edit.cpp-75-        return 1;
/tmp/wowee-audit/tools/editor/cli_mesh_edit.cpp-76-    }
/tmp/wowee-audit/tools/editor/cli_mesh_edit.cpp-77-    if (batchIdx < 0 ||
/tmp/wowee-audit/tools/editor/cli_mesh_edit.cpp-78-        static_cast<size_t>(batchIdx) >= wom.batches.size()) {
/tmp/wowee-audit/tools/editor/cli_mesh_edit.cpp-79-        std::fprintf(stderr,
/tmp/wowee-audit/tools/editor/cli_mesh_edit.cpp-80-            "add-texture-to-mesh: batchIdx %d out of range "
/tmp/wowee-audit/tools/editor/cli_mesh_edit.cpp-81-            "(have %zu batches)\n",
/tmp/wowee-audit/tools/editor/cli_mesh_edit.cpp-82-            batchIdx, wom.batches.size());
/tmp/wowee-audit/tools/editor/cli_mesh_edit.cpp-83-        return 1;
--
/tmp/wowee-audit/tools/editor/cli_migrate.cpp-19-
/tmp/wowee-audit/tools/editor/cli_migrate.cpp-20-namespace {
/tmp/wowee-audit/tools/editor/cli_migrate.cpp-21-
/tmp/wowee-audit/tools/editor/cli_migrate.cpp-22-int handleMigrateWom(int& i, int argc, char** argv) {
/tmp/wowee-audit/tools/editor/cli_migrate.cpp:23:    // Upgrade an older WOM (v1=static, v2=animated) to WOM3 by
/tmp/wowee-audit/tools/editor/cli_migrate.cpp-24-    // adding a default single-batch entry that covers the whole
/tmp/wowee-audit/tools/editor/cli_migrate.cpp:25:    // mesh. WOM3 is a strict superset; tooling that consumes
/tmp/wowee-audit/tools/editor/cli_migrate.cpp-26-    // batches (--info-batches, --export-glb per-primitive split,
/tmp/wowee-audit/tools/editor/cli_migrate.cpp-27-    // material-aware renderers) becomes useful on previously-
/tmp/wowee-audit/tools/editor/cli_migrate.cpp:28:    // batchless content. The save() function picks WOM3 magic
/tmp/wowee-audit/tools/editor/cli_migrate.cpp-29-    // automatically once batches.size() > 0.
/tmp/wowee-audit/tools/editor/cli_migrate.cpp-30-    std::string base = argv[++i];
/tmp/wowee-audit/tools/editor/cli_migrate.cpp-31-    std::string outBase;
/tmp/wowee-audit/tools/editor/cli_migrate.cpp-32-    if (i + 1 < argc && argv[i + 1][0] != '-') outBase = argv[++i];
/tmp/wowee-audit/tools/editor/cli_migrate.cpp-33-    if (base.size() >= 4 && base.substr(base.size() - 4) == ".wom")
/tmp/wowee-audit/tools/editor/cli_migrate.cpp-34-        base = base.substr(0, base.size() - 4);
/tmp/wowee-audit/tools/editor/cli_migrate.cpp-35-    if (!wowee::pipeline::WoweeModelLoader::exists(base)) {
/tmp/wowee-audit/tools/editor/cli_migrate.cpp-36-        std::fprintf(stderr, "WOM not found: %s.wom\n", base.c_str());
/tmp/wowee-audit/tools/editor/cli_migrate.cpp-37-        return 1;
/tmp/wowee-audit/tools/editor/cli_migrate.cpp-38-    }
--
/tmp/wowee-audit/tools/editor/cli_migrate.cpp-80-int handleMigrateZone(int& i, int argc, char** argv) {
/tmp/wowee-audit/tools/editor/cli_migrate.cpp-81-    // Batch-runs --migrate-wom in-place on every .wom under
/tmp/wowee-audit/tools/editor/cli_migrate.cpp-82-    // a zone directory. Idempotent (already-migrated files
/tmp/wowee-audit/tools/editor/cli_migrate.cpp-83-    // become no-ops). Useful when wowee_editor adds a new
/tmp/wowee-audit/tools/editor/cli_migrate.cpp:84:    // WOM3-only feature and you want to upgrade legacy zones
/tmp/wowee-audit/tools/editor/cli_migrate.cpp-85-    // in one shot.
/tmp/wowee-audit/tools/editor/cli_migrate.cpp-86-    std::string zoneDir = argv[++i];
/tmp/wowee-audit/tools/editor/cli_migrate.cpp-87-    namespace fs = std::filesystem;
/tmp/wowee-audit/tools/editor/cli_migrate.cpp-88-    if (!fs::exists(zoneDir) || !fs::is_directory(zoneDir)) {
/tmp/wowee-audit/tools/editor/cli_migrate.cpp-89-        std::fprintf(stderr,
/tmp/wowee-audit/tools/editor/cli_migrate.cpp-90-            "migrate-zone: %s is not a directory\n", zoneDir.c_str());
/tmp/wowee-audit/tools/editor/cli_migrate.cpp-91-        return 1;
/tmp/wowee-audit/tools/editor/cli_migrate.cpp-92-    }
/tmp/wowee-audit/tools/editor/cli_migrate.cpp-93-    int scanned = 0, upgraded = 0, alreadyV3 = 0, failed = 0;
/tmp/wowee-audit/tools/editor/cli_migrate.cpp-94-    std::error_code ec;
--
/tmp/wowee-audit/tools/editor/content_pack.cpp-333-    f.read(reinterpret_cast<char*>(&magic), 4);
/tmp/wowee-audit/tools/editor/content_pack.cpp-334-    return magic == expectedMagic;
/tmp/wowee-audit/tools/editor/content_pack.cpp-335-}
/tmp/wowee-audit/tools/editor/content_pack.cpp-336-
/tmp/wowee-audit/tools/editor/content_pack.cpp:337:// Returns true if `magic` matches any of the WOM family magics (WOM1/WOM2/WOM3).
/tmp/wowee-audit/tools/editor/content_pack.cpp-338-static bool checkAnyMagic(const std::string& path,
/tmp/wowee-audit/tools/editor/content_pack.cpp-339-                           std::initializer_list<uint32_t> expected) {
/tmp/wowee-audit/tools/editor/content_pack.cpp-340-    std::ifstream f(path, std::ios::binary);
/tmp/wowee-audit/tools/editor/content_pack.cpp-341-    if (!f) return false;
/tmp/wowee-audit/tools/editor/content_pack.cpp-342-    f.seekg(0, std::ios::end);
/tmp/wowee-audit/tools/editor/content_pack.cpp-343-    if (f.tellg() < 8) return false;
/tmp/wowee-audit/tools/editor/content_pack.cpp-344-    f.seekg(0, std::ios::beg);
/tmp/wowee-audit/tools/editor/content_pack.cpp-345-    uint32_t magic = 0;
/tmp/wowee-audit/tools/editor/content_pack.cpp-346-    f.read(reinterpret_cast<char*>(&magic), 4);
/tmp/wowee-audit/tools/editor/content_pack.cpp-347-    for (uint32_t e : expected) if (magic == e) return true;
--
/tmp/wowee-audit/tools/editor/content_pack.cpp-353-    ValidationResult r;
/tmp/wowee-audit/tools/editor/content_pack.cpp-354-    if (!fs::exists(zoneDir)) return r;
/tmp/wowee-audit/tools/editor/content_pack.cpp-355-
/tmp/wowee-audit/tools/editor/content_pack.cpp-356-    static constexpr uint32_t WHM_MAGIC = 0x314D4857; // "WHM1"
/tmp/wowee-audit/tools/editor/content_pack.cpp:357:    static constexpr uint32_t WOM_MAGIC = 0x314D4F57; // "WOM1"
/tmp/wowee-audit/tools/editor/content_pack.cpp:358:    static constexpr uint32_t WOM2_MAGIC = 0x324D4F57; // "WOM2"
/tmp/wowee-audit/tools/editor/content_pack.cpp:359:    static constexpr uint32_t WOM3_MAGIC = 0x334D4F57; // "WOM3"
/tmp/wowee-audit/tools/editor/content_pack.cpp-360-    static constexpr uint32_t WOB_MAGIC = 0x31424F57; // "WOB1"
/tmp/wowee-audit/tools/editor/content_pack.cpp-361-    static constexpr uint32_t WOC_MAGIC = 0x31434F57; // "WOC1"
/tmp/wowee-audit/tools/editor/content_pack.cpp-362-
/tmp/wowee-audit/tools/editor/content_pack.cpp-363-    for (auto& entry : fs::recursive_directory_iterator(zoneDir)) {
/tmp/wowee-audit/tools/editor/content_pack.cpp-364-        if (!entry.is_regular_file()) continue;
/tmp/wowee-audit/tools/editor/content_pack.cpp-365-        std::string ext = entry.path().extension().string();
/tmp/wowee-audit/tools/editor/content_pack.cpp-366-        std::string fname = entry.path().filename().string();
/tmp/wowee-audit/tools/editor/content_pack.cpp-367-        if (ext == ".wot") { r.hasWot = true; r.wotCount++; }
/tmp/wowee-audit/tools/editor/content_pack.cpp-368-        if (ext == ".whm") {
/tmp/wowee-audit/tools/editor/content_pack.cpp-369-            r.hasWhm = true; r.whmCount++;
/tmp/wowee-audit/tools/editor/content_pack.cpp-370-            if (checkMagic(entry.path().string(), WHM_MAGIC)) r.whmValid = true;
/tmp/wowee-audit/tools/editor/content_pack.cpp-371-        }
/tmp/wowee-audit/tools/editor/content_pack.cpp-372-        if (ext == ".wom") {
/tmp/wowee-audit/tools/editor/content_pack.cpp-373-            r.hasWom = true; r.womCount++;
/tmp/wowee-audit/tools/editor/content_pack.cpp:374:            if (checkAnyMagic(entry.path().string(), {WOM_MAGIC, WOM2_MAGIC, WOM3_MAGIC}))
/tmp/wowee-audit/tools/editor/content_pack.cpp-375-                r.womValid = true;
/tmp/wowee-audit/tools/editor/content_pack.cpp-376-            else r.womInvalidCount++;
/tmp/wowee-audit/tools/editor/content_pack.cpp-377-        }
/tmp/wowee-audit/tools/editor/content_pack.cpp-378-        if (ext == ".wob") {
/tmp/wowee-audit/tools/editor/content_pack.cpp-379-            r.hasWob = true; r.wobCount++;
/tmp/wowee-audit/tools/editor/content_pack.cpp-380-            if (checkMagic(entry.path().string(), WOB_MAGIC)) r.wobValid = true;
/tmp/wowee-audit/tools/editor/content_pack.cpp-381-            else r.wobInvalidCount++;
/tmp/wowee-audit/tools/editor/content_pack.cpp-382-        }
/tmp/wowee-audit/tools/editor/content_pack.cpp-383-        if (ext == ".woc") {
/tmp/wowee-audit/tools/editor/content_pack.cpp-384-            r.hasWoc = true; r.wocCount++;
--
/tmp/wowee-audit/tools/editor/cli_animations_catalog.cpp-18-
/tmp/wowee-audit/tools/editor/cli_animations_catalog.cpp-19-namespace {
/tmp/wowee-audit/tools/editor/cli_animations_catalog.cpp-20-
/tmp/wowee-audit/tools/editor/cli_animations_catalog.cpp-21-std::string stripWaniExt(std::string base) {
/tmp/wowee-audit/tools/editor/cli_animations_catalog.cpp:22:    stripExt(base, ".wani");
/tmp/wowee-audit/tools/editor/cli_animations_catalog.cpp-23-    return base;
/tmp/wowee-audit/tools/editor/cli_animations_catalog.cpp-24-}
/tmp/wowee-audit/tools/editor/cli_animations_catalog.cpp-25-
/tmp/wowee-audit/tools/editor/cli_animations_catalog.cpp-26-bool saveOrError(const wowee::pipeline::WoweeAnimation& c,
/tmp/wowee-audit/tools/editor/cli_animations_catalog.cpp-27-                 const std::string& base, const char* cmd) {
/tmp/wowee-audit/tools/editor/cli_animations_catalog.cpp-28-    if (!wowee::pipeline::WoweeAnimationLoader::save(c, base)) {
/tmp/wowee-audit/tools/editor/cli_animations_catalog.cpp:29:        std::fprintf(stderr, "%s: failed to save %s.wani\n",
/tmp/wowee-audit/tools/editor/cli_animations_catalog.cpp-30-                     cmd, base.c_str());
/tmp/wowee-audit/tools/editor/cli_animations_catalog.cpp-31-        return false;
/tmp/wowee-audit/tools/editor/cli_animations_catalog.cpp-32-    }
/tmp/wowee-audit/tools/editor/cli_animations_catalog.cpp-33-    return true;
/tmp/wowee-audit/tools/editor/cli_animations_catalog.cpp-34-}
/tmp/wowee-audit/tools/editor/cli_animations_catalog.cpp-35-
/tmp/wowee-audit/tools/editor/cli_animations_catalog.cpp-36-void printGenSummary(const wowee::pipeline::WoweeAnimation& c,
/tmp/wowee-audit/tools/editor/cli_animations_catalog.cpp-37-                     const std::string& base) {
/tmp/wowee-audit/tools/editor/cli_animations_catalog.cpp:38:    std::printf("Wrote %s.wani\n", base.c_str());
/tmp/wowee-audit/tools/editor/cli_animations_catalog.cpp-39-    std::printf("  catalog    : %s\n", c.name.c_str());
/tmp/wowee-audit/tools/editor/cli_animations_catalog.cpp-40-    std::printf("  animations : %zu\n", c.entries.size());
/tmp/wowee-audit/tools/editor/cli_animations_catalog.cpp-41-}
/tmp/wowee-audit/tools/editor/cli_animations_catalog.cpp-42-
/tmp/wowee-audit/tools/editor/cli_animations_catalog.cpp-43-int handleGenStarter(int& i, int argc, char** argv) {
/tmp/wowee-audit/tools/editor/cli_animations_catalog.cpp-44-    std::string base = argv[++i];
/tmp/wowee-audit/tools/editor/cli_animations_catalog.cpp-45-    std::string name = "StarterAnimations";
/tmp/wowee-audit/tools/editor/cli_animations_catalog.cpp-46-    if (parseOptArg(i, argc, argv)) name = argv[++i];
/tmp/wowee-audit/tools/editor/cli_animations_catalog.cpp-47-    base = stripWaniExt(base);
/tmp/wowee-audit/tools/editor/cli_animations_catalog.cpp-48-    auto c = wowee::pipeline::WoweeAnimationLoader::makeStarter(name);
--
/tmp/wowee-audit/tools/editor/cli_animations_catalog.cpp-77-    std::string base = argv[++i];
/tmp/wowee-audit/tools/editor/cli_animations_catalog.cpp-78-    bool jsonOut = consumeJsonFlag(i, argc, argv);
/tmp/wowee-audit/tools/editor/cli_animations_catalog.cpp-79-    base = stripWaniExt(base);
/tmp/wowee-audit/tools/editor/cli_animations_catalog.cpp-80-    if (!wowee::pipeline::WoweeAnimationLoader::exists(base)) {
/tmp/wowee-audit/tools/editor/cli_animations_catalog.cpp:81:        std::fprintf(stderr, "WANI not found: %s.wani\n", base.c_str());
/tmp/wowee-audit/tools/editor/cli_animations_catalog.cpp-82-        return 1;
/tmp/wowee-audit/tools/editor/cli_animations_catalog.cpp-83-    }
/tmp/wowee-audit/tools/editor/cli_animations_catalog.cpp-84-    auto c = wowee::pipeline::WoweeAnimationLoader::load(base);
```
