# P1 WoWee CLI / Data Path Source Audit

Commit: c1f8e718851a9001ef1f139740b3f21ec7ff28ca

## main/argv references
```text
/tmp/wowee-audit/src/pipeline/wowee_raid_markers.cpp:291:        "configurations).");
/tmp/wowee-audit/src/pipeline/wowee_spell_cast_times.cpp:80:        // maxCastMs=0 means "no clamp configured" rather than
/tmp/wowee-audit/src/pipeline/wowee_instance_lockouts.cpp:83:    // overrides the epoch with its configured server reset
/tmp/wowee-audit/src/pipeline/wowee_server_config.cpp:1:#include "pipeline/wowee_server_config.hpp"
/tmp/wowee-audit/src/pipeline/wowee_server_config.cpp:64:WoweeServerConfig::findById(uint32_t configId) const {
/tmp/wowee-audit/src/pipeline/wowee_server_config.cpp:66:        if (e.configId == configId) return &e;
/tmp/wowee-audit/src/pipeline/wowee_server_config.cpp:71:WoweeServerConfig::findByKind(uint8_t configKind) const {
/tmp/wowee-audit/src/pipeline/wowee_server_config.cpp:74:        if (e.configKind == configKind) out.push_back(&e);
/tmp/wowee-audit/src/pipeline/wowee_server_config.cpp:88:        writePOD(os, e.configId);
/tmp/wowee-audit/src/pipeline/wowee_server_config.cpp:91:        writePOD(os, e.configKind);
/tmp/wowee-audit/src/pipeline/wowee_server_config.cpp:119:        if (!readPOD(is, e.configId)) {
/tmp/wowee-audit/src/pipeline/wowee_server_config.cpp:125:        if (!readPOD(is, e.configKind) ||
/tmp/wowee-audit/src/pipeline/wowee_server_config.cpp:156:        e.configId = id; e.name = name; e.description = desc;
/tmp/wowee-audit/src/pipeline/wowee_server_config.cpp:157:        e.configKind = kind;
/tmp/wowee-audit/src/pipeline/wowee_server_config.cpp:193:        e.configId = id; e.name = name; e.description = desc;
/tmp/wowee-audit/src/pipeline/wowee_server_config.cpp:194:        e.configKind = C::Performance;
/tmp/wowee-audit/src/pipeline/wowee_server_config.cpp:234:        e.configId = id; e.name = name; e.description = desc;
/tmp/wowee-audit/src/pipeline/wowee_server_config.cpp:235:        e.configKind = C::Security;
/tmp/wowee-audit/src/pipeline/asset_manager.cpp:62:    LOG_INFO("Initializing asset manager with data path: ", dataPath);
/tmp/wowee-audit/src/pipeline/asset_manager.cpp:66:    std::string manifestPath = dataPath + "/manifest.json";
/tmp/wowee-audit/src/pipeline/asset_manager.cpp:68:        LOG_ERROR("manifest.json not found in: ", dataPath);
/tmp/wowee-audit/src/pipeline/asset_manager.cpp:146:    // If a base-path fallback is configured (expansion-specific primary that only
/tmp/wowee-audit/src/pipeline/asset_manager.cpp:148:    if (!baseFallbackDataPath_.empty()) {
/tmp/wowee-audit/src/pipeline/asset_manager.cpp:156:    std::string manifestPath = basePath + "/manifest.json";
/tmp/wowee-audit/src/pipeline/asset_manager.cpp:163:        baseFallbackDataPath_ = basePath;
/tmp/wowee-audit/src/pipeline/asset_manager.cpp:285:void AssetManager::setExpansionDataPath(const std::string& path) {
/tmp/wowee-audit/src/pipeline/asset_manager.cpp:286:    expansionDataPath_ = path;
/tmp/wowee-audit/src/pipeline/asset_manager.cpp:287:    LOG_INFO("Expansion data path for CSV DBCs: ", expansionDataPath_);
/tmp/wowee-audit/src/pipeline/asset_manager.cpp:389:    if (dbcData.empty() && !expansionDataPath_.empty()) {
/tmp/wowee-audit/src/pipeline/asset_manager.cpp:395:        std::string csvPath = expansionDataPath_ + "/db/" + baseName + ".csv";
/tmp/wowee-audit/src/pipeline/asset_manager.cpp:440:    if (dbcData.empty() && !expansionDataPath_.empty()) {
/tmp/wowee-audit/src/pipeline/asset_manager.cpp:444:        std::string csvPath = expansionDataPath_ + "/db/" + baseName + ".csv";
/tmp/wowee-audit/src/pipeline/asset_manager.cpp:578:        LOG_WARNING("Cannot purge: no data path set");
/tmp/wowee-audit/src/pipeline/asset_manager.cpp:609:    fs::path manifestPath = fs::path(dataPath) / "manifest.json";
/tmp/wowee-audit/src/pipeline/asset_manager.cpp:659:            fs::path expManifest = expDir / "manifest.json";
/tmp/wowee-audit/src/pipeline/wowee_word_filters.cpp:260:        "to permit links via WCHN config.");
/tmp/wowee-audit/src/auth/auth_handler.cpp:289:        if (const char* home = std::getenv("HOME")) {
/tmp/wowee-audit/src/ui/window_manager.cpp:2696:    auto renderBankItemSlot = [&](const game::ItemSlot& slot, int pickType, int mainIdx,
/tmp/wowee-audit/src/ui/game_screen_hud.cpp:1486:    const char* home = std::getenv("HOME");
/tmp/wowee-audit/src/ui/keybinding_manager.cpp:106:        LOG_ERROR("KeybindingManager: Failed to open config file: ", filePath);
/tmp/wowee-audit/src/ui/keybinding_manager.cpp:312:        LOG_ERROR("KeybindingManager: Failed to write config file: ", filePath);
/tmp/wowee-audit/src/ui/character_screen.cpp:556:    const char* home = std::getenv("HOME");
/tmp/wowee-audit/src/ui/settings_panel.cpp:1251:    const char* home = std::getenv("HOME");
/tmp/wowee-audit/src/ui/game_screen_minimap.cpp:1511:    // Save keybindings to the same config file (appends [Keybindings] section)
/tmp/wowee-audit/src/ui/game_screen_minimap.cpp:1640:                // Backward compatibility: old configs only had fsr=0/1.
/tmp/wowee-audit/src/ui/game_screen_minimap.cpp:1692:    // Load keybindings from the same config file
/tmp/wowee-audit/src/ui/chat/chat_markup_renderer.cpp:67:    char* argv[] = {
/tmp/wowee-audit/src/ui/chat/chat_markup_renderer.cpp:73:    int rc = posix_spawn(&pid, opener, nullptr, nullptr, argv, environ);
/tmp/wowee-audit/src/ui/auth_screen.cpp:625:    const char* home = std::getenv("HOME");
/tmp/wowee-audit/src/audio/audio_engine.cpp:72:    ma_decoder_config decoderConfig = ma_decoder_config_init_default();
/tmp/wowee-audit/src/audio/audio_engine.cpp:157:    // Initialize with default config
/tmp/wowee-audit/src/audio/audio_engine.cpp:258:    ma_audio_buffer_config bufferConfig = ma_audio_buffer_config_init(
/tmp/wowee-audit/src/audio/audio_engine.cpp:328:    ma_audio_buffer_config bufferConfig = ma_audio_buffer_config_init(
/tmp/wowee-audit/src/audio/audio_engine.cpp:415:    ma_audio_buffer_config bufferConfig = ma_audio_buffer_config_init(
/tmp/wowee-audit/src/audio/audio_engine.cpp:513:    ma_decoder_config decoderConfig = ma_decoder_config_init_default();
/tmp/wowee-audit/src/main.cpp:84:int main([[maybe_unused]] int argc, [[maybe_unused]] char* argv[]) {
/tmp/wowee-audit/src/rendering/weather.cpp:399:// Zone-based weather configuration
/tmp/wowee-audit/src/rendering/weather.cpp:465:            // Zone has no configured weather — clear gradually
/tmp/wowee-audit/src/rendering/weather.cpp:474:                // Random intensity within configured range
/tmp/wowee-audit/src/rendering/animation_controller.cpp:792:    characterAnimator_.configureMountFSM(mountAnims, taxiFlight_);
/tmp/wowee-audit/src/rendering/animation/character_animator.cpp:107:void CharacterAnimator::configureMountFSM(const MountFSM::MountAnimSet& anims, bool taxiFlight) {
/tmp/wowee-audit/src/rendering/animation/character_animator.cpp:108:    mount_.configure(anims, taxiFlight);
/tmp/wowee-audit/src/rendering/animation/mount_fsm.cpp:11:void MountFSM::configure(const MountAnimSet& anims, bool taxiFlight) {
/tmp/wowee-audit/src/rendering/amd_fsr3_runtime.cpp:43:    PfnFfxConfigure configure = nullptr;
/tmp/wowee-audit/src/rendering/amd_fsr3_runtime.cpp:287:    fns_->configure = reinterpret_cast<decltype(fns_->configure)>(resolveSym("ffxConfigure"));
/tmp/wowee-audit/src/rendering/amd_fsr3_runtime.cpp:293:    const bool hasGenericApi = (fns_->createContext && fns_->destroyContext && fns_->configure && fns_->dispatch);
/tmp/wowee-audit/src/rendering/amd_fsr3_runtime.cpp:310:        (void)fns_->configure(nullptr, reinterpret_cast<ffxConfigureDescHeader*>(&globalDebug));
/tmp/wowee-audit/src/rendering/amd_fsr3_runtime.cpp:397:            if (fns_->configure(reinterpret_cast<ffxContext*>(&genericFramegenContext_),
/tmp/wowee-audit/src/rendering/vk_context.cpp:533:    if (const char* home = std::getenv("HOME"))
/tmp/wowee-audit/src/rendering/vk_context.cpp:537:    if (const char* home = std::getenv("HOME"))
/tmp/wowee-audit/src/rendering/terrain_manager.cpp:526:            // Add the data path as a prefix so the runtime picks them up
/tmp/wowee-audit/src/rendering/terrain_manager.cpp:528:            if (assetManager && !assetManager->getDataPath().empty()) {
/tmp/wowee-audit/src/rendering/terrain_manager.cpp:529:                extraPrefixes.push_back(assetManager->getDataPath() + "/");
/tmp/wowee-audit/src/rendering/terrain_manager.cpp:661:                // the asset tree; add the data path so the runtime picks
/tmp/wowee-audit/src/rendering/terrain_manager.cpp:663:                if (assetManager && !assetManager->getDataPath().empty()) {
/tmp/wowee-audit/src/rendering/terrain_manager.cpp:664:                    extraPrefixes.push_back(assetManager->getDataPath() + "/");
/tmp/wowee-audit/src/rendering/camera_controller.cpp:2382:    // Desired height and gravity are configurable constants
/tmp/wowee-audit/src/rendering/renderer.cpp:1228:                // No server weather — use zone-based weather configuration
/tmp/wowee-audit/src/core/application.cpp:173:    // Try to get WoW data path from environment variable
/tmp/wowee-audit/src/core/application.cpp:217:            assetManager->setExpansionDataPath(profile->dataPath);
/tmp/wowee-audit/src/core/application.cpp:219:            std::string expansionManifest = profile->dataPath + "/manifest.json";
/tmp/wowee-audit/src/core/application.cpp:1078:    // Update expansion data path for CSV DBC lookups and clear DBC cache
/tmp/wowee-audit/src/core/application.cpp:1080:        assetManager->setExpansionDataPath(profile->dataPath);
/tmp/wowee-audit/src/core/world_loader.cpp:1214:    const char* home = std::getenv("HOME");
/tmp/wowee-audit/src/core/world_loader.cpp:1229:    const char* home = std::getenv("HOME");
/tmp/wowee-audit/src/core/window.cpp:13:Window::Window(const WindowConfig& config)
/tmp/wowee-audit/src/core/window.cpp:14:    : config(config)
/tmp/wowee-audit/src/core/window.cpp:15:    , width(config.width)
/tmp/wowee-audit/src/core/window.cpp:16:    , height(config.height)
/tmp/wowee-audit/src/core/window.cpp:17:    , windowedWidth(config.width)
/tmp/wowee-audit/src/core/window.cpp:18:    , windowedHeight(config.height)
/tmp/wowee-audit/src/core/window.cpp:19:    , fullscreen(config.fullscreen)
/tmp/wowee-audit/src/core/window.cpp:20:    , vsync(config.vsync) {
/tmp/wowee-audit/src/core/window.cpp:28:    LOG_INFO("Initializing window: ", config.title);
/tmp/wowee-audit/src/core/window.cpp:39:    // clear error and avoids the misleading "not configured in SDL" message.
/tmp/wowee-audit/src/core/window.cpp:102:    if (config.fullscreen) {
/tmp/wowee-audit/src/core/window.cpp:105:    if (config.resizable) {
/tmp/wowee-audit/src/core/window.cpp:110:        config.title.c_str(),
/tmp/wowee-audit/src/game/warden_module.cpp:1196:    if (const char* home = std::getenv("HOME"))
/tmp/wowee-audit/src/game/warden_handler.cpp:61:std::string resolveCaseInsensitiveDataPath(const std::string& dataRoot, const std::string& wowPath) {
/tmp/wowee-audit/src/game/warden_handler.cpp:230:    if (const char* h = std::getenv("HOME")) cacheBase = std::string(h) + "/.local/share/wowee/warden_cache";
/tmp/wowee-audit/src/game/warden_handler.cpp:428:                    if (const char* h = std::getenv("HOME")) cacheDir = std::string(h) + "/.local/share/wowee/warden_cache";
/tmp/wowee-audit/src/game/warden_handler.cpp:801:                                            std::string rp = resolveCaseInsensitiveDataPath(am->getDataPath(), filePath);
/tmp/wowee-audit/src/game/warden_handler.cpp:1215:                                    resolveCaseInsensitiveDataPath(am->getDataPath(), filePath);
/tmp/wowee-audit/src/game/game_handler.cpp:1113:    const char* home = std::getenv("HOME");
/tmp/wowee-audit/src/game/game_handler.cpp:1145:        LOG_WARNING("Could not save character config to ", path);
/tmp/wowee-audit/src/game/game_handler.cpp:1194:    LOG_INFO("Character config saved to ", path);
/tmp/wowee-audit/src/game/game_handler.cpp:1285:        LOG_WARNING("Character config guid mismatch for ", ch->name, ", using defaults");
/tmp/wowee-audit/src/game/game_handler.cpp:1315:        LOG_INFO("Character config loaded from ", path);
/tmp/wowee-audit/src/game/warden_memory.cpp:624:    if (const char* home = std::getenv("HOME")) {
/tmp/wowee-audit/src/game/social_handler.cpp:33:    if (const char* home = std::getenv("HOME")) {
/tmp/wowee-audit/include/pipeline/wowee_creature_difficulties.hpp:89:    // is configured for that mode (caller falls back to
/tmp/wowee-audit/include/pipeline/asset_manifest.hpp:14: * Loaded once at startup from manifest.json. Read-only after init,
/tmp/wowee-audit/include/pipeline/asset_manifest.hpp:29:     * @param manifestPath Full path to manifest.json
/tmp/wowee-audit/include/pipeline/asset_manifest.hpp:74:    std::string manifestDir_;        // Directory containing manifest.json
/tmp/wowee-audit/include/pipeline/wowee_global_channels.hpp:12:// configuration vanilla WoW carried in
/tmp/wowee-audit/include/pipeline/wowee_server_config.hpp:12:// flat-text configuration files vanilla server forks
/tmp/wowee-audit/include/pipeline/wowee_server_config.hpp:13:// shipped. Each entry binds one configId to its
/tmp/wowee-audit/include/pipeline/wowee_server_config.hpp:37://     configId (uint32)
/tmp/wowee-audit/include/pipeline/wowee_server_config.hpp:40://     configKind (uint8)         — XPRate / DropRate /
/tmp/wowee-audit/include/pipeline/wowee_server_config.hpp:81:        uint32_t configId = 0;
/tmp/wowee-audit/include/pipeline/wowee_server_config.hpp:84:        uint8_t configKind = Misc;
/tmp/wowee-audit/include/pipeline/wowee_server_config.hpp:99:    const Entry* findById(uint32_t configId) const;
/tmp/wowee-audit/include/pipeline/wowee_server_config.hpp:101:    // Returns all entries of one configKind. Used by
/tmp/wowee-audit/include/pipeline/wowee_server_config.hpp:105:    std::vector<const Entry*> findByKind(uint8_t configKind) const;
/tmp/wowee-audit/include/pipeline/wowee_server_config.hpp:117:    //   makeRates       — 4 rate-multiplier configs
/tmp/wowee-audit/include/pipeline/wowee_server_config.hpp:121:    //   makePerformance — 4 server tuning configs
/tmp/wowee-audit/include/pipeline/wowee_server_config.hpp:126:    //   makeSecurity    — 4 anti-cheat configs
/tmp/wowee-audit/include/pipeline/wowee_npc_services.hpp:90:    // "all FlightMaster services configured for this
/tmp/wowee-audit/include/pipeline/asset_manager.hpp:22: * Reads pre-extracted loose files indexed by manifest.json.
/tmp/wowee-audit/include/pipeline/asset_manager.hpp:35:     * @param dataPath Path to directory containing manifest.json and extracted assets
/tmp/wowee-audit/include/pipeline/asset_manager.hpp:49:    const std::string& getDataPath() const { return dataPath; }
/tmp/wowee-audit/include/pipeline/asset_manager.hpp:60:     * Set expansion-specific data path for CSV DBC lookup.
/tmp/wowee-audit/include/pipeline/asset_manager.hpp:61:     * When set, loadDBC() checks expansionDataPath/db/Name.csv before
/tmp/wowee-audit/include/pipeline/asset_manager.hpp:64:    void setExpansionDataPath(const std::string& path);
/tmp/wowee-audit/include/pipeline/asset_manager.hpp:67:     * Set a base data path to fall back to when the primary manifest
/tmp/wowee-audit/include/pipeline/asset_manager.hpp:71:     * @param basePath  Path to the base extraction (Data/) that has a manifest.json
/tmp/wowee-audit/include/pipeline/asset_manager.hpp:144:     * manifest.json, override dir, and expansion-specific extracted assets.
/tmp/wowee-audit/include/pipeline/asset_manager.hpp:163:    std::string expansionDataPath_;  // e.g. "Data/expansions/wotlk"
/tmp/wowee-audit/include/pipeline/asset_manager.hpp:166:    // Base manifest (loaded from dataPath/manifest.json)
/tmp/wowee-audit/include/pipeline/asset_manager.hpp:171:    // Populated by setBaseFallbackPath(); ignored if baseFallbackDataPath_ is empty.
/tmp/wowee-audit/include/pipeline/asset_manager.hpp:172:    std::string    baseFallbackDataPath_;
/tmp/wowee-audit/include/pipeline/wowee_vehicles.hpp:140:    //                  driver-only seat config.
/tmp/wowee-audit/include/pipeline/wowee_battleground_rewards.hpp:12:// bracket reward configuration vanilla WoW carried
/tmp/wowee-audit/include/pipeline/wowee_word_filters.hpp:28:// time configuration where local laws and community
/tmp/wowee-audit/include/pipeline/wowee_word_filters.hpp:76:                         // a configured duration
/tmp/wowee-audit/include/pipeline/wowee_auction_houses.hpp:94:    // to dispatch to the correct AH config.
/tmp/wowee-audit/include/pipeline/wowee_action_bars.hpp:25:// default-control configuration: Key 1 -> Action Slot 1
/tmp/wowee-audit/include/pipeline/wowee_camera_presets.hpp:25://   self-contained client-side configurations
/tmp/wowee-audit/include/ui/game_screen.hpp:75:    // Settings panel (extracted from GameScreen — owns all settings UI and config state)
/tmp/wowee-audit/include/ui/keybinding_manager.hpp:11: * Manages keybinding configuration for in-game actions.
/tmp/wowee-audit/include/ui/keybinding_manager.hpp:12: * Supports loading/saving from config files and runtime rebinding.
/tmp/wowee-audit/include/ui/keybinding_manager.hpp:60:     * Load keybindings from config file.
/tmp/wowee-audit/include/ui/keybinding_manager.hpp:65:     * Save keybindings to config file.
/tmp/wowee-audit/include/ui/action_bar_panel.hpp:69:    int mainActionBarPage_ = 1;  // FrameXML main pages are 1..6.
/tmp/wowee-audit/include/ui/chat/chat_tab_manager.hpp:17: * Owns the tab configuration, unread badge counts, and message filtering.
/tmp/wowee-audit/include/ui/chat/gm_command_data.hpp:261:    GmCommandEntry{"reload config",   3, ".reload config",                      "Reload server config"},
/tmp/wowee-audit/include/platform/process.hpp:98:        // Build argv for exec
/tmp/wowee-audit/include/platform/process.hpp:99:        std::vector<const char*> argv;
/tmp/wowee-audit/include/platform/process.hpp:100:        argv.push_back("ffplay");
/tmp/wowee-audit/include/platform/process.hpp:102:            argv.push_back(arg.c_str());
/tmp/wowee-audit/include/platform/process.hpp:104:        argv.push_back(nullptr);
/tmp/wowee-audit/include/platform/process.hpp:106:        execvp("ffplay", const_cast<char* const*>(argv.data()));
/tmp/wowee-audit/include/third_party/ffx_fsr3_legacy_compat.h:138:FFX_API FfxErrorCode ffxFsr3ConfigureFrameGeneration(FfxFsr3Context* context, const FfxFrameGenerationConfig* config);
/tmp/wowee-audit/include/rendering/vk_context.hpp:279:    // Sampler cache — deduplicates VkSamplers by configuration hash.
/tmp/wowee-audit/include/rendering/weather.hpp:85:     * @brief Zone weather configuration
/tmp/wowee-audit/include/rendering/weather.hpp:97:     * @brief Set weather for a zone (used for zone-based weather configuration)
/tmp/wowee-audit/include/rendering/animation/character_animator.hpp:64:    void configureMountFSM(const MountFSM::MountAnimSet& anims, bool taxiFlight);
/tmp/wowee-audit/include/rendering/animation/mount_fsm.hpp:98:    void configure(const MountAnimSet& anims, bool taxiFlight);
/tmp/wowee-audit/include/rendering/terrain_manager.hpp:446:    std::unordered_map<uint32_t, GroundEffectEntry> groundEffectById_; // effectId -> config
/tmp/wowee-audit/include/rendering/camera_controller.hpp:220:    float camSmoothSpeed_ = CAM_SMOOTH_SPEED_DEFAULT;  // User-configurable camera smoothing (higher = tighter)
/tmp/wowee-audit/include/rendering/camera_controller.hpp:228:    float pivotHeight_ = PIVOT_HEIGHT_DEFAULT;  // User-configurable pivot height
/tmp/wowee-audit/include/core/window.hpp:24:    explicit Window(const WindowConfig& config);
/tmp/wowee-audit/include/core/window.hpp:55:    WindowConfig config;
/tmp/wowee-audit/include/game/game_handler.hpp:2969:    std::unordered_map<uint32_t, std::string> macros_;  // client-side macro text (persisted in char config)
/tmp/wowee-audit/tools/asset_pipeline_gui.py:267:        configured = self.state.extractor_path.strip()
/tmp/wowee-audit/tools/asset_pipeline_gui.py:268:        if configured:
/tmp/wowee-audit/tools/asset_pipeline_gui.py:269:            path = Path(configured)
/tmp/wowee-audit/tools/asset_pipeline_gui.py:332:        manifest_path = output_dir / "manifest.json"
/tmp/wowee-audit/tools/asset_pipeline_gui.py:403:        self._build_config_tab()
/tmp/wowee-audit/tools/asset_pipeline_gui.py:409:    def _build_config_tab(self) -> None:
/tmp/wowee-audit/tools/asset_pipeline_gui.py:461:        ttk.Button(buttons, text="Save Configuration", command=self.save_config).pack(side="left", padx=(0, 8))
/tmp/wowee-audit/tools/asset_pipeline_gui.py:473:        frame.columnconfigure(1, weight=1)
/tmp/wowee-audit/tools/asset_pipeline_gui.py:558:        tree_scroll.config(command=self._browser_tree.yview)
/tmp/wowee-audit/tools/asset_pipeline_gui.py:582:        manifest_path = output_dir / "manifest.json"
/tmp/wowee-audit/tools/asset_pipeline_gui.py:584:            self._browser_count_var.set("No manifest.json found")
/tmp/wowee-audit/tools/asset_pipeline_gui.py:1378:                anim_scroll.config(command=anim_tree.yview)
/tmp/wowee-audit/tools/asset_pipeline_gui.py:1794:        xscroll.config(command=tree.xview)
/tmp/wowee-audit/tools/asset_pipeline_gui.py:1795:        yscroll.config(command=tree.yview)
/tmp/wowee-audit/tools/asset_pipeline_gui.py:1833:            self._browser_dbc_more_btn.configure(state="disabled", text="All rows loaded")
/tmp/wowee-audit/tools/asset_pipeline_gui.py:1941:        st.configure(state="disabled")
/tmp/wowee-audit/tools/asset_pipeline_gui.py:2046:        st.configure(state="disabled")
/tmp/wowee-audit/tools/asset_pipeline_gui.py:2099:    def save_config(self) -> None:
/tmp/wowee-audit/tools/asset_pipeline_gui.py:2141:        self.pack_detail.configure(state="normal")
/tmp/wowee-audit/tools/asset_pipeline_gui.py:2145:            self.pack_detail.configure(state="disabled")
/tmp/wowee-audit/tools/asset_pipeline_gui.py:2162:        self.pack_detail.configure(state="disabled")
/tmp/wowee-audit/tools/asset_pipeline_gui.py:2253:        self.log_text.configure(state="normal")
/tmp/wowee-audit/tools/asset_pipeline_gui.py:2255:        self.log_text.configure(state="disabled")
/tmp/wowee-audit/tools/asset_pipeline_gui.py:2258:        self.log_text.configure(state="normal")
/tmp/wowee-audit/tools/asset_pipeline_gui.py:2261:        self.log_text.configure(state="disabled")
/tmp/wowee-audit/tools/asset_pipeline_gui.py:2283:        self.save_config()
/tmp/wowee-audit/tools/asset_pipeline_gui.py:2291:        self.cancel_btn.configure(state="normal")
/tmp/wowee-audit/tools/asset_pipeline_gui.py:2327:                self.root.after(0, lambda: self.cancel_btn.configure(state="disabled"))
/tmp/wowee-audit/tools/asset_pipeline_gui.py:2348:            f"manifest.json present: {summary['manifest_exists']}",
/tmp/wowee-audit/tools/asset_pipeline_gui.py:2378:        self.state_text.configure(state="normal")
/tmp/wowee-audit/tools/asset_pipeline_gui.py:2381:        self.state_text.configure(state="disabled")
/tmp/wowee-audit/tools/generate_ffx_sdk_vk_permutations.sh:50:with open(sys.argv[1], 'r', encoding='utf-8') as f:
/tmp/wowee-audit/tools/generate_ffx_sdk_vk_permutations.sh:75:with open(sys.argv[1], 'r', encoding='utf-8') as f:
/tmp/wowee-audit/tools/blp_convert/main.cpp:135:int main(int argc, char** argv) {
/tmp/wowee-audit/tools/blp_convert/main.cpp:136:    if (argc < 3) {
/tmp/wowee-audit/tools/blp_convert/main.cpp:137:        printUsage(argv[0]);
/tmp/wowee-audit/tools/blp_convert/main.cpp:141:    std::string mode = argv[1];
/tmp/wowee-audit/tools/blp_convert/main.cpp:144:        return convertBlpToPng(argv[2]) ? 0 : 1;
/tmp/wowee-audit/tools/blp_convert/main.cpp:148:        return convertPngToBlp(argv[2]) ? 0 : 1;
/tmp/wowee-audit/tools/blp_convert/main.cpp:152:        std::string dir = argv[2];
/tmp/wowee-audit/tools/blp_convert/main.cpp:153:        bool recursive = (argc > 3 && std::strcmp(argv[3], "--recursive") == 0);
/tmp/wowee-audit/tools/blp_convert/main.cpp:185:    printUsage(argv[0]);
/tmp/wowee-audit/tools/editor/cli_liquids_catalog.cpp:43:int handleGenStarter(int& i, int argc, char** argv) {
/tmp/wowee-audit/tools/editor/cli_liquids_catalog.cpp:44:    std::string base = argv[++i];
/tmp/wowee-audit/tools/editor/cli_liquids_catalog.cpp:46:    if (parseOptArg(i, argc, argv)) name = argv[++i];
/tmp/wowee-audit/tools/editor/cli_liquids_catalog.cpp:54:int handleGenMagical(int& i, int argc, char** argv) {
/tmp/wowee-audit/tools/editor/cli_liquids_catalog.cpp:55:    std::string base = argv[++i];
/tmp/wowee-audit/tools/editor/cli_liquids_catalog.cpp:57:    if (parseOptArg(i, argc, argv)) name = argv[++i];
/tmp/wowee-audit/tools/editor/cli_liquids_catalog.cpp:65:int handleGenHazardous(int& i, int argc, char** argv) {
/tmp/wowee-audit/tools/editor/cli_liquids_catalog.cpp:66:    std::string base = argv[++i];
/tmp/wowee-audit/tools/editor/cli_liquids_catalog.cpp:68:    if (parseOptArg(i, argc, argv)) name = argv[++i];
/tmp/wowee-audit/tools/editor/cli_liquids_catalog.cpp:76:int handleInfo(int& i, int argc, char** argv) {
/tmp/wowee-audit/tools/editor/cli_liquids_catalog.cpp:77:    std::string base = argv[++i];
/tmp/wowee-audit/tools/editor/cli_liquids_catalog.cpp:78:    bool jsonOut = consumeJsonFlag(i, argc, argv);
/tmp/wowee-audit/tools/editor/cli_liquids_catalog.cpp:136:int handleExportJson(int& i, int argc, char** argv) {
/tmp/wowee-audit/tools/editor/cli_liquids_catalog.cpp:141:    std::string base = argv[++i];
/tmp/wowee-audit/tools/editor/cli_liquids_catalog.cpp:143:    if (parseOptArg(i, argc, argv)) outPath = argv[++i];
/tmp/wowee-audit/tools/editor/cli_liquids_catalog.cpp:193:int handleImportJson(int& i, int argc, char** argv) {
/tmp/wowee-audit/tools/editor/cli_liquids_catalog.cpp:194:    std::string jsonPath = argv[++i];
/tmp/wowee-audit/tools/editor/cli_liquids_catalog.cpp:196:    if (parseOptArg(i, argc, argv)) outBase = argv[++i];
/tmp/wowee-audit/tools/editor/cli_liquids_catalog.cpp:281:int handleValidate(int& i, int argc, char** argv) {
/tmp/wowee-audit/tools/editor/cli_liquids_catalog.cpp:282:    std::string base = argv[++i];
/tmp/wowee-audit/tools/editor/cli_liquids_catalog.cpp:283:    bool jsonOut = consumeJsonFlag(i, argc, argv);
/tmp/wowee-audit/tools/editor/cli_liquids_catalog.cpp:385:bool handleLiquidsCatalog(int& i, int argc, char** argv, int& outRc) {
/tmp/wowee-audit/tools/editor/cli_liquids_catalog.cpp:386:    if (std::strcmp(argv[i], "--gen-liquids") == 0 && i + 1 < argc) {
/tmp/wowee-audit/tools/editor/cli_liquids_catalog.cpp:387:        outRc = handleGenStarter(i, argc, argv); return true;
/tmp/wowee-audit/tools/editor/cli_liquids_catalog.cpp:389:    if (std::strcmp(argv[i], "--gen-liquids-magical") == 0 && i + 1 < argc) {
/tmp/wowee-audit/tools/editor/cli_liquids_catalog.cpp:390:        outRc = handleGenMagical(i, argc, argv); return true;
/tmp/wowee-audit/tools/editor/cli_liquids_catalog.cpp:392:    if (std::strcmp(argv[i], "--gen-liquids-hazardous") == 0 && i + 1 < argc) {
/tmp/wowee-audit/tools/editor/cli_liquids_catalog.cpp:393:        outRc = handleGenHazardous(i, argc, argv); return true;
/tmp/wowee-audit/tools/editor/cli_liquids_catalog.cpp:395:    if (std::strcmp(argv[i], "--info-wliq") == 0 && i + 1 < argc) {
/tmp/wowee-audit/tools/editor/cli_liquids_catalog.cpp:396:        outRc = handleInfo(i, argc, argv); return true;
/tmp/wowee-audit/tools/editor/cli_liquids_catalog.cpp:398:    if (std::strcmp(argv[i], "--validate-wliq") == 0 && i + 1 < argc) {
/tmp/wowee-audit/tools/editor/cli_liquids_catalog.cpp:399:        outRc = handleValidate(i, argc, argv); return true;
/tmp/wowee-audit/tools/editor/cli_liquids_catalog.cpp:401:    if (std::strcmp(argv[i], "--export-wliq-json") == 0 && i + 1 < argc) {
/tmp/wowee-audit/tools/editor/cli_liquids_catalog.cpp:402:        outRc = handleExportJson(i, argc, argv); return true;
/tmp/wowee-audit/tools/editor/cli_liquids_catalog.cpp:404:    if (std::strcmp(argv[i], "--import-wliq-json") == 0 && i + 1 < argc) {
/tmp/wowee-audit/tools/editor/cli_liquids_catalog.cpp:405:        outRc = handleImportJson(i, argc, argv); return true;
/tmp/wowee-audit/tools/editor/cli_tiles.cpp:21:int handleAddTile(int& i, int argc, char** argv) {
/tmp/wowee-audit/tools/editor/cli_tiles.cpp:28:    std::string zoneDir = argv[++i];
/tmp/wowee-audit/tools/editor/cli_tiles.cpp:31:        tx = std::stoi(argv[++i]);
/tmp/wowee-audit/tools/editor/cli_tiles.cpp:32:        ty = std::stoi(argv[++i]);
/tmp/wowee-audit/tools/editor/cli_tiles.cpp:38:    if (i + 1 < argc && argv[i + 1][0] != '-') {
/tmp/wowee-audit/tools/editor/cli_tiles.cpp:39:        try { baseHeight = std::stof(argv[++i]); }
/tmp/wowee-audit/tools/editor/cli_tiles.cpp:100:int handleRemoveTile(int& i, int /*argc*/, char** argv) {
```

## asset manager manifest/data excerpts
```text
/tmp/wowee-audit/src/pipeline/asset_manager.cpp-42-    if (end == v || n == 0) {
/tmp/wowee-audit/src/pipeline/asset_manager.cpp-43-        return defValue;
/tmp/wowee-audit/src/pipeline/asset_manager.cpp-44-    }
/tmp/wowee-audit/src/pipeline/asset_manager.cpp-45-    return static_cast<size_t>(n);
/tmp/wowee-audit/src/pipeline/asset_manager.cpp-46-}
/tmp/wowee-audit/src/pipeline/asset_manager.cpp-47-} // namespace
/tmp/wowee-audit/src/pipeline/asset_manager.cpp-48-
/tmp/wowee-audit/src/pipeline/asset_manager.cpp-49-AssetManager::AssetManager() = default;
/tmp/wowee-audit/src/pipeline/asset_manager.cpp-50-AssetManager::~AssetManager() {
/tmp/wowee-audit/src/pipeline/asset_manager.cpp-51-    shutdown();
/tmp/wowee-audit/src/pipeline/asset_manager.cpp-52-}
/tmp/wowee-audit/src/pipeline/asset_manager.cpp-53-
/tmp/wowee-audit/src/pipeline/asset_manager.cpp:54:bool AssetManager::initialize(const std::string& dataPath_) {
/tmp/wowee-audit/src/pipeline/asset_manager.cpp-55-    if (initialized) {
/tmp/wowee-audit/src/pipeline/asset_manager.cpp-56-        LOG_WARNING("AssetManager already initialized");
/tmp/wowee-audit/src/pipeline/asset_manager.cpp-57-        return true;
/tmp/wowee-audit/src/pipeline/asset_manager.cpp-58-    }
/tmp/wowee-audit/src/pipeline/asset_manager.cpp-59-
/tmp/wowee-audit/src/pipeline/asset_manager.cpp-60-    dataPath = dataPath_;
/tmp/wowee-audit/src/pipeline/asset_manager.cpp-61-    overridePath_ = dataPath + "/override";
/tmp/wowee-audit/src/pipeline/asset_manager.cpp-62-    LOG_INFO("Initializing asset manager with data path: ", dataPath);
/tmp/wowee-audit/src/pipeline/asset_manager.cpp-63-
/tmp/wowee-audit/src/pipeline/asset_manager.cpp-64-    setupFileCacheBudget();
/tmp/wowee-audit/src/pipeline/asset_manager.cpp-65-
/tmp/wowee-audit/src/pipeline/asset_manager.cpp:66:    std::string manifestPath = dataPath + "/manifest.json";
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
/tmp/wowee-audit/src/pipeline/asset_manager.cpp-78-    if (std::filesystem::is_directory(overridePath_)) {
/tmp/wowee-audit/src/pipeline/asset_manager.cpp-79-        LOG_INFO("Override directory found: ", overridePath_);
/tmp/wowee-audit/src/pipeline/asset_manager.cpp-80-    }
/tmp/wowee-audit/src/pipeline/asset_manager.cpp-81-
/tmp/wowee-audit/src/pipeline/asset_manager.cpp-82-    initialized = true;
/tmp/wowee-audit/src/pipeline/asset_manager.cpp-83-    LOG_INFO("Asset manager initialized: ", manifest_.getEntryCount(),
/tmp/wowee-audit/src/pipeline/asset_manager.cpp-84-             " files indexed (file cache: ", fileCacheBudget / (1024 * 1024), " MB)");
/tmp/wowee-audit/src/pipeline/asset_manager.cpp-85-    return true;
/tmp/wowee-audit/src/pipeline/asset_manager.cpp-86-}
/tmp/wowee-audit/src/pipeline/asset_manager.cpp-87-
/tmp/wowee-audit/src/pipeline/asset_manager.cpp-88-void AssetManager::setupFileCacheBudget() {
/tmp/wowee-audit/src/pipeline/asset_manager.cpp-89-    auto& memMonitor = core::MemoryMonitor::getInstance();
/tmp/wowee-audit/src/pipeline/asset_manager.cpp-90-    size_t recommendedBudget = memMonitor.getRecommendedCacheBudget();
/tmp/wowee-audit/src/pipeline/asset_manager.cpp-91-    size_t dynamicBudget = (recommendedBudget * 3) / 4;
/tmp/wowee-audit/src/pipeline/asset_manager.cpp-92-
/tmp/wowee-audit/src/pipeline/asset_manager.cpp-93-    const size_t envFixedMB = parseEnvSizeMB("WOWEE_FILE_CACHE_MB");
/tmp/wowee-audit/src/pipeline/asset_manager.cpp-94-    const size_t envMaxMB = parseEnvSizeMB("WOWEE_FILE_CACHE_MAX_MB");
/tmp/wowee-audit/src/pipeline/asset_manager.cpp-95-
/tmp/wowee-audit/src/pipeline/asset_manager.cpp-96-    const size_t minBudgetBytes = 256ull * 1024ull * 1024ull;
/tmp/wowee-audit/src/pipeline/asset_manager.cpp-97-    const size_t defaultMaxBudgetBytes = 12288ull * 1024ull * 1024ull;  // 12 GB max for file cache
/tmp/wowee-audit/src/pipeline/asset_manager.cpp-98-    const size_t maxBudgetBytes = (envMaxMB > 0)
/tmp/wowee-audit/src/pipeline/asset_manager.cpp-99-        ? (envMaxMB * 1024ull * 1024ull)
--
/tmp/wowee-audit/src/pipeline/asset_manager.cpp-144-    if (!primaryPath.empty()) return primaryPath;
/tmp/wowee-audit/src/pipeline/asset_manager.cpp-145-
/tmp/wowee-audit/src/pipeline/asset_manager.cpp-146-    // If a base-path fallback is configured (expansion-specific primary that only
/tmp/wowee-audit/src/pipeline/asset_manager.cpp-147-    // holds DBC overrides), retry against the base extraction.
/tmp/wowee-audit/src/pipeline/asset_manager.cpp-148-    if (!baseFallbackDataPath_.empty()) {
/tmp/wowee-audit/src/pipeline/asset_manager.cpp-149-        return baseFallbackManifest_.resolveFilesystemPath(normalizedPath);
/tmp/wowee-audit/src/pipeline/asset_manager.cpp-150-    }
/tmp/wowee-audit/src/pipeline/asset_manager.cpp-151-    return {};
/tmp/wowee-audit/src/pipeline/asset_manager.cpp-152-}
/tmp/wowee-audit/src/pipeline/asset_manager.cpp-153-
/tmp/wowee-audit/src/pipeline/asset_manager.cpp-154-void AssetManager::setBaseFallbackPath(const std::string& basePath) {
/tmp/wowee-audit/src/pipeline/asset_manager.cpp-155-    if (basePath.empty() || basePath == dataPath) return;  // nothing to do
/tmp/wowee-audit/src/pipeline/asset_manager.cpp:156:    std::string manifestPath = basePath + "/manifest.json";
/tmp/wowee-audit/src/pipeline/asset_manager.cpp-157-    if (!std::filesystem::exists(manifestPath)) {
/tmp/wowee-audit/src/pipeline/asset_manager.cpp-158-        LOG_DEBUG("AssetManager: base fallback manifest not found at ", manifestPath,
/tmp/wowee-audit/src/pipeline/asset_manager.cpp-159-                  " — fallback disabled");
/tmp/wowee-audit/src/pipeline/asset_manager.cpp-160-        return;
/tmp/wowee-audit/src/pipeline/asset_manager.cpp-161-    }
/tmp/wowee-audit/src/pipeline/asset_manager.cpp-162-    if (baseFallbackManifest_.load(manifestPath)) {
/tmp/wowee-audit/src/pipeline/asset_manager.cpp-163-        baseFallbackDataPath_ = basePath;
/tmp/wowee-audit/src/pipeline/asset_manager.cpp-164-        LOG_INFO("AssetManager: base fallback path set to '", basePath,
/tmp/wowee-audit/src/pipeline/asset_manager.cpp-165-                 "' (", baseFallbackManifest_.getEntryCount(), " files)");
/tmp/wowee-audit/src/pipeline/asset_manager.cpp-166-    }
/tmp/wowee-audit/src/pipeline/asset_manager.cpp-167-}
/tmp/wowee-audit/src/pipeline/asset_manager.cpp-168-
/tmp/wowee-audit/src/pipeline/asset_manager.cpp-169-BLPImage AssetManager::loadTexture(const std::string& path) {
/tmp/wowee-audit/src/pipeline/asset_manager.cpp-170-    ZoneScopedN("AssetManager::loadTexture");
/tmp/wowee-audit/src/pipeline/asset_manager.cpp-171-    if (!initialized) {
/tmp/wowee-audit/src/pipeline/asset_manager.cpp-172-        LOG_ERROR("AssetManager not initialized");
/tmp/wowee-audit/src/pipeline/asset_manager.cpp-173-        return BLPImage();
/tmp/wowee-audit/src/pipeline/asset_manager.cpp-174-    }
/tmp/wowee-audit/src/pipeline/asset_manager.cpp-175-
/tmp/wowee-audit/src/pipeline/asset_manager.cpp-176-    std::string normalizedPath = normalizePath(path);
/tmp/wowee-audit/src/pipeline/asset_manager.cpp-177-
/tmp/wowee-audit/src/pipeline/asset_manager.cpp-178-    LOG_DEBUG("Loading texture: ", normalizedPath);
/tmp/wowee-audit/src/pipeline/asset_manager.cpp-179-
/tmp/wowee-audit/src/pipeline/asset_manager.cpp-180-    // Check for PNG override
/tmp/wowee-audit/src/pipeline/asset_manager.cpp-181-    BLPImage pngImage = tryLoadPngOverride(normalizedPath);
/tmp/wowee-audit/src/pipeline/asset_manager.cpp-182-    if (pngImage.isValid()) {
/tmp/wowee-audit/src/pipeline/asset_manager.cpp-183-        return pngImage;
/tmp/wowee-audit/src/pipeline/asset_manager.cpp-184-    }
/tmp/wowee-audit/src/pipeline/asset_manager.cpp-185-
/tmp/wowee-audit/src/pipeline/asset_manager.cpp-186-    std::vector<uint8_t> blpData = readFile(normalizedPath);
--
/tmp/wowee-audit/src/pipeline/asset_manager.cpp-597-            std::error_code ec;
/tmp/wowee-audit/src/pipeline/asset_manager.cpp-598-            auto count = fs::remove_all(p, ec);
/tmp/wowee-audit/src/pipeline/asset_manager.cpp-599-            if (!ec) {
/tmp/wowee-audit/src/pipeline/asset_manager.cpp-600-                LOG_INFO("Purged: ", p.string(), " (", count, " entries)");
/tmp/wowee-audit/src/pipeline/asset_manager.cpp-601-                removed += count;
/tmp/wowee-audit/src/pipeline/asset_manager.cpp-602-            } else {
/tmp/wowee-audit/src/pipeline/asset_manager.cpp-603-                LOG_WARNING("Failed to remove ", p.string(), ": ", ec.message());
/tmp/wowee-audit/src/pipeline/asset_manager.cpp-604-            }
/tmp/wowee-audit/src/pipeline/asset_manager.cpp-605-        }
/tmp/wowee-audit/src/pipeline/asset_manager.cpp-606-    }
/tmp/wowee-audit/src/pipeline/asset_manager.cpp-607-
/tmp/wowee-audit/src/pipeline/asset_manager.cpp-608-    // Root manifest
/tmp/wowee-audit/src/pipeline/asset_manager.cpp:609:    fs::path manifestPath = fs::path(dataPath) / "manifest.json";
/tmp/wowee-audit/src/pipeline/asset_manager.cpp-610-    if (fs::exists(manifestPath)) {
/tmp/wowee-audit/src/pipeline/asset_manager.cpp-611-        std::error_code ec;
/tmp/wowee-audit/src/pipeline/asset_manager.cpp-612-        fs::remove(manifestPath, ec);
/tmp/wowee-audit/src/pipeline/asset_manager.cpp-613-        if (!ec) {
/tmp/wowee-audit/src/pipeline/asset_manager.cpp-614-            LOG_INFO("Purged: ", manifestPath.string());
/tmp/wowee-audit/src/pipeline/asset_manager.cpp-615-            ++removed;
/tmp/wowee-audit/src/pipeline/asset_manager.cpp-616-        }
/tmp/wowee-audit/src/pipeline/asset_manager.cpp-617-    }
/tmp/wowee-audit/src/pipeline/asset_manager.cpp-618-
/tmp/wowee-audit/src/pipeline/asset_manager.cpp-619-    // Override directory
/tmp/wowee-audit/src/pipeline/asset_manager.cpp-620-    if (!overridePath_.empty() && fs::exists(overridePath_)) {
/tmp/wowee-audit/src/pipeline/asset_manager.cpp-621-        std::error_code ec;
/tmp/wowee-audit/src/pipeline/asset_manager.cpp-622-        auto count = fs::remove_all(overridePath_, ec);
/tmp/wowee-audit/src/pipeline/asset_manager.cpp-623-        if (!ec) {
/tmp/wowee-audit/src/pipeline/asset_manager.cpp-624-            LOG_INFO("Purged: ", overridePath_, " (", count, " entries)");
/tmp/wowee-audit/src/pipeline/asset_manager.cpp-625-            removed += count;
/tmp/wowee-audit/src/pipeline/asset_manager.cpp-626-        }
/tmp/wowee-audit/src/pipeline/asset_manager.cpp-627-    }
/tmp/wowee-audit/src/pipeline/asset_manager.cpp-628-
/tmp/wowee-audit/src/pipeline/asset_manager.cpp-629-    // HD texture packs
/tmp/wowee-audit/src/pipeline/asset_manager.cpp-630-    fs::path hdPath = fs::path(dataPath) / "hd";
/tmp/wowee-audit/src/pipeline/asset_manager.cpp-631-    if (fs::exists(hdPath)) {
/tmp/wowee-audit/src/pipeline/asset_manager.cpp-632-        std::error_code ec;
/tmp/wowee-audit/src/pipeline/asset_manager.cpp-633-        auto count = fs::remove_all(hdPath, ec);
/tmp/wowee-audit/src/pipeline/asset_manager.cpp-634-        if (!ec) {
/tmp/wowee-audit/src/pipeline/asset_manager.cpp-635-            LOG_INFO("Purged: ", hdPath.string(), " (", count, " entries)");
/tmp/wowee-audit/src/pipeline/asset_manager.cpp-636-            removed += count;
/tmp/wowee-audit/src/pipeline/asset_manager.cpp-637-        }
/tmp/wowee-audit/src/pipeline/asset_manager.cpp-638-    }
/tmp/wowee-audit/src/pipeline/asset_manager.cpp-639-
--
/tmp/wowee-audit/src/pipeline/asset_manager.cpp-647-            // Extracted assets
/tmp/wowee-audit/src/pipeline/asset_manager.cpp-648-            fs::path assetsDir = expDir / "assets";
/tmp/wowee-audit/src/pipeline/asset_manager.cpp-649-            if (fs::exists(assetsDir)) {
/tmp/wowee-audit/src/pipeline/asset_manager.cpp-650-                std::error_code ec;
/tmp/wowee-audit/src/pipeline/asset_manager.cpp-651-                auto count = fs::remove_all(assetsDir, ec);
/tmp/wowee-audit/src/pipeline/asset_manager.cpp-652-                if (!ec) {
/tmp/wowee-audit/src/pipeline/asset_manager.cpp-653-                    LOG_INFO("Purged: ", assetsDir.string(), " (", count, " entries)");
/tmp/wowee-audit/src/pipeline/asset_manager.cpp-654-                    removed += count;
/tmp/wowee-audit/src/pipeline/asset_manager.cpp-655-                }
/tmp/wowee-audit/src/pipeline/asset_manager.cpp-656-            }
/tmp/wowee-audit/src/pipeline/asset_manager.cpp-657-
/tmp/wowee-audit/src/pipeline/asset_manager.cpp-658-            // Expansion manifest
/tmp/wowee-audit/src/pipeline/asset_manager.cpp:659:            fs::path expManifest = expDir / "manifest.json";
/tmp/wowee-audit/src/pipeline/asset_manager.cpp-660-            if (fs::exists(expManifest)) {
/tmp/wowee-audit/src/pipeline/asset_manager.cpp-661-                std::error_code ec;
/tmp/wowee-audit/src/pipeline/asset_manager.cpp-662-                fs::remove(expManifest, ec);
/tmp/wowee-audit/src/pipeline/asset_manager.cpp-663-                if (!ec) {
/tmp/wowee-audit/src/pipeline/asset_manager.cpp-664-                    LOG_INFO("Purged: ", expManifest.string());
/tmp/wowee-audit/src/pipeline/asset_manager.cpp-665-                    ++removed;
/tmp/wowee-audit/src/pipeline/asset_manager.cpp-666-                }
/tmp/wowee-audit/src/pipeline/asset_manager.cpp-667-            }
/tmp/wowee-audit/src/pipeline/asset_manager.cpp-668-
/tmp/wowee-audit/src/pipeline/asset_manager.cpp-669-            // Overlay
/tmp/wowee-audit/src/pipeline/asset_manager.cpp-670-            fs::path overlayDir = expDir / "overlay";
/tmp/wowee-audit/src/pipeline/asset_manager.cpp-671-            if (fs::exists(overlayDir)) {
/tmp/wowee-audit/src/pipeline/asset_manager.cpp-672-                std::error_code ec;
/tmp/wowee-audit/src/pipeline/asset_manager.cpp-673-                auto count = fs::remove_all(overlayDir, ec);
/tmp/wowee-audit/src/pipeline/asset_manager.cpp-674-                if (!ec) {
/tmp/wowee-audit/src/pipeline/asset_manager.cpp-675-                    LOG_INFO("Purged: ", overlayDir.string(), " (", count, " entries)");
/tmp/wowee-audit/src/pipeline/asset_manager.cpp-676-                    removed += count;
/tmp/wowee-audit/src/pipeline/asset_manager.cpp-677-                }
/tmp/wowee-audit/src/pipeline/asset_manager.cpp-678-            }
/tmp/wowee-audit/src/pipeline/asset_manager.cpp-679-
/tmp/wowee-audit/src/pipeline/asset_manager.cpp-680-            // Generated CSVs
/tmp/wowee-audit/src/pipeline/asset_manager.cpp-681-            fs::path dbDir = expDir / "db";
/tmp/wowee-audit/src/pipeline/asset_manager.cpp-682-            if (fs::is_directory(dbDir)) {
/tmp/wowee-audit/src/pipeline/asset_manager.cpp-683-                for (auto& f : fs::directory_iterator(dbDir)) {
/tmp/wowee-audit/src/pipeline/asset_manager.cpp-684-                    if (f.path().extension() == ".csv") {
/tmp/wowee-audit/src/pipeline/asset_manager.cpp-685-                        std::error_code ec;
/tmp/wowee-audit/src/pipeline/asset_manager.cpp-686-                        fs::remove(f.path(), ec);
/tmp/wowee-audit/src/pipeline/asset_manager.cpp-687-                        if (!ec) ++removed;
/tmp/wowee-audit/src/pipeline/asset_manager.cpp-688-                    }
/tmp/wowee-audit/src/pipeline/asset_manager.cpp-689-                }
--
/tmp/wowee-audit/src/rendering/renderer.cpp-549-        LOG_WARNING("Mount dust effect initialization failed (non-fatal)");
/tmp/wowee-audit/src/rendering/renderer.cpp-550-
/tmp/wowee-audit/src/rendering/renderer.cpp-551-    chargeEffect = std::make_unique<ChargeEffect>();
/tmp/wowee-audit/src/rendering/renderer.cpp-552-    if (!chargeEffect->initialize(vkCtx, perFrameSetLayout))
/tmp/wowee-audit/src/rendering/renderer.cpp-553-        LOG_WARNING("Charge effect initialization failed (non-fatal)");
/tmp/wowee-audit/src/rendering/renderer.cpp-554-
/tmp/wowee-audit/src/rendering/renderer.cpp-555-    levelUpEffect = std::make_unique<LevelUpEffect>();
/tmp/wowee-audit/src/rendering/renderer.cpp-556-
/tmp/wowee-audit/src/rendering/renderer.cpp-557-    questMarkerRenderer = std::make_unique<QuestMarkerRenderer>();
/tmp/wowee-audit/src/rendering/renderer.cpp-558-
/tmp/wowee-audit/src/rendering/renderer.cpp-559-    LOG_INFO("Vulkan sub-renderers initialized (Phase 3)");
/tmp/wowee-audit/src/rendering/renderer.cpp-560-
/tmp/wowee-audit/src/rendering/renderer.cpp:561:    // LightingManager doesn't use GL — initialize for data-only use
/tmp/wowee-audit/src/rendering/renderer.cpp-562-    lightingManager = std::make_unique<LightingManager>();
/tmp/wowee-audit/src/rendering/renderer.cpp-563-    [[maybe_unused]] auto* assetManager = core::Application::getInstance().getAssetManager();
/tmp/wowee-audit/src/rendering/renderer.cpp-564-
/tmp/wowee-audit/src/rendering/renderer.cpp-565-    // Create zone manager; enrich music paths from DBC if available
/tmp/wowee-audit/src/rendering/renderer.cpp-566-    zoneManager = std::make_unique<game::ZoneManager>();
/tmp/wowee-audit/src/rendering/renderer.cpp-567-    zoneManager->initialize();
/tmp/wowee-audit/src/rendering/renderer.cpp-568-    if (assetManager) {
/tmp/wowee-audit/src/rendering/renderer.cpp-569-        zoneManager->enrichFromDBC(assetManager);
/tmp/wowee-audit/src/rendering/renderer.cpp-570-    }
/tmp/wowee-audit/src/rendering/renderer.cpp-571-
/tmp/wowee-audit/src/rendering/renderer.cpp-572-    // Audio is now owned by AudioCoordinator (created by Application).
/tmp/wowee-audit/src/rendering/renderer.cpp-573-    // Renderer receives AudioCoordinator* via setAudioCoordinator().
/tmp/wowee-audit/src/rendering/renderer.cpp-574-
/tmp/wowee-audit/src/rendering/renderer.cpp-575-    // Create secondary command buffer resources for multithreaded rendering
/tmp/wowee-audit/src/rendering/renderer.cpp-576-    if (!createSecondaryCommandResources()) {
/tmp/wowee-audit/src/rendering/renderer.cpp-577-        LOG_WARNING("Failed to create secondary command buffers — falling back to single-threaded rendering");
/tmp/wowee-audit/src/rendering/renderer.cpp-578-    }
/tmp/wowee-audit/src/rendering/renderer.cpp-579-
/tmp/wowee-audit/src/rendering/renderer.cpp-580-    // Create PostProcessPipeline (§4.3 — owns FSR/FXAA/FSR2/FSR3/brightness)
/tmp/wowee-audit/src/rendering/renderer.cpp-581-    postProcessPipeline_ = std::make_unique<PostProcessPipeline>();
/tmp/wowee-audit/src/rendering/renderer.cpp-582-    postProcessPipeline_->initialize(vkCtx);
/tmp/wowee-audit/src/rendering/renderer.cpp-583-
/tmp/wowee-audit/src/rendering/renderer.cpp-584-    // Create render graph and register virtual resources
/tmp/wowee-audit/src/rendering/renderer.cpp-585-    renderGraph_ = std::make_unique<RenderGraph>();
/tmp/wowee-audit/src/rendering/renderer.cpp-586-
/tmp/wowee-audit/src/rendering/renderer.cpp-587-    // Create overlay system (selection circle + fullscreen overlay)
/tmp/wowee-audit/src/rendering/renderer.cpp-588-    overlaySystem_ = std::make_unique<OverlaySystem>(vkCtx);
/tmp/wowee-audit/src/rendering/renderer.cpp-589-    renderGraph_->registerResource("shadow_depth");
/tmp/wowee-audit/src/rendering/renderer.cpp-590-    renderGraph_->registerResource("reflection_texture");
/tmp/wowee-audit/src/rendering/renderer.cpp-591-    renderGraph_->registerResource("scene_color");
--
/tmp/wowee-audit/src/core/application.cpp-166-    gameServices_.audioCoordinator = audioCoordinator_.get();
/tmp/wowee-audit/src/core/application.cpp-167-    gameServices_.assetManager = assetManager.get();
/tmp/wowee-audit/src/core/application.cpp-168-    gameServices_.expansionRegistry = expansionRegistry_.get();
/tmp/wowee-audit/src/core/application.cpp-169-
/tmp/wowee-audit/src/core/application.cpp-170-    // Create game handler with explicit service dependencies
/tmp/wowee-audit/src/core/application.cpp-171-    gameHandler = std::make_unique<game::GameHandler>(gameServices_);
/tmp/wowee-audit/src/core/application.cpp-172-
/tmp/wowee-audit/src/core/application.cpp-173-    // Try to get WoW data path from environment variable
/tmp/wowee-audit/src/core/application.cpp-174-    const char* dataPathEnv = std::getenv("WOW_DATA_PATH");
/tmp/wowee-audit/src/core/application.cpp-175-    std::string dataPath = dataPathEnv ? dataPathEnv : "./Data";
/tmp/wowee-audit/src/core/application.cpp-176-
/tmp/wowee-audit/src/core/application.cpp-177-    // Scan for available expansion profiles
/tmp/wowee-audit/src/core/application.cpp:178:    expansionRegistry_->initialize(dataPath);
/tmp/wowee-audit/src/core/application.cpp-179-
/tmp/wowee-audit/src/core/application.cpp-180-    // Load expansion-specific opcode table
/tmp/wowee-audit/src/core/application.cpp-181-    if (gameHandler && expansionRegistry_) {
/tmp/wowee-audit/src/core/application.cpp-182-        auto* profile = expansionRegistry_->getActive();
/tmp/wowee-audit/src/core/application.cpp-183-        if (profile) {
/tmp/wowee-audit/src/core/application.cpp-184-            std::string opcodesPath = profile->dataPath + "/opcodes.json";
/tmp/wowee-audit/src/core/application.cpp-185-            if (!gameHandler->getOpcodeTable().loadFromJson(opcodesPath)) {
/tmp/wowee-audit/src/core/application.cpp-186-                LOG_ERROR("Failed to load opcodes from ", opcodesPath);
/tmp/wowee-audit/src/core/application.cpp-187-            }
/tmp/wowee-audit/src/core/application.cpp-188-            game::setActiveOpcodeTable(&gameHandler->getOpcodeTable());
/tmp/wowee-audit/src/core/application.cpp-189-
/tmp/wowee-audit/src/core/application.cpp-190-            // Load expansion-specific update field table
```
