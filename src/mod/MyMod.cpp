#include "mod/MyMod.h"

#include <android/keycodes.h>
#include <filesystem>

#include <pl/Mod.hpp>
#include <pl/ModMenu.hpp>

namespace clange_me {

namespace {

constexpr std::string_view kQuickXpModuleId = "quick_xp";
constexpr std::string_view kQuickXpButtonId = "quick_xp_throw";

} // namespace

ClangeMeMod &ClangeMeMod::instance() {
    static ClangeMeMod instance;
    return instance;
}

ClangeMeMod::ClangeMeMod() : mSelf(*ll::mod::NativeMod::current()) {}

bool ClangeMeMod::load() {
    auto &self = getSelf();
    self.getLogger().debug("Loading...");

    std::error_code ec;
    std::filesystem::create_directories(self.getDataDir(), ec);
    if (ec) {
        self.getLogger().error("Failed to create data directory {}: {}", self.getDataDir().string(),
                               ec.message());
        return false;
    }

    std::filesystem::create_directories(self.getConfigDir(), ec);
    if (ec) {
        self.getLogger().error("Failed to create config directory {}: {}",
                               self.getConfigDir().string(), ec.message());
        return false;
    }

    mConfigFile.emplace();
    if (!mConfigFile->load()) {
        self.getLogger().warn("Failed to load typed config");
        return false;
    }
    mConfig = mConfigFile->value();

    self.getLogger().info("Loaded {} from {}", self.getName(), self.getModDir().string());
    return true;
}

bool ClangeMeMod::enable() {
    auto &self = getSelf();
    self.getLogger().debug("Enabling...");
    if (!mConfig.enabled) {
        self.getLogger().info("clange_me is disabled by config");
        return true;
    }

    const auto modId = self.getId();
    const bool moduleRegistered =
        pl::modmenu::ModuleBuilder(std::string(kQuickXpModuleId), "Quick XP")
            .description("Toggle the XP button to keep using your selected item.")
            .modId(modId)
            .defaultEnabled(true)
            .registerModule();
    if (!moduleRegistered) {
        self.getLogger().error("Failed to register the Quick XP menu module");
        return false;
    }

    const bool buttonRegistered =
        pl::modmenu::ButtonBuilder(std::string(kQuickXpButtonId), "Throw XP")
            .moduleId(std::string(kQuickXpModuleId))
            .modId(modId)
            .label("XP")
            .androidKeyCode(AKEYCODE_BUTTON_R2)
            .behavior(pl::modmenu::ButtonBehavior::Toggle)
            .registerButton();
    if (!buttonRegistered) {
        pl::modmenu::unregisterModule(kQuickXpModuleId);
        self.getLogger().error("Failed to register the Quick XP HUD button");
        return false;
    }

    mQuickXpRegistered = true;
    self.getLogger().info("Registered the toggle-to-use XP button");
    self.getLogger().info("Config message: {}", mConfig.message);
    return true;
}

bool ClangeMeMod::disable() {
    getSelf().getLogger().debug("Disabling...");
    unregisterQuickXpControls();
    return true;
}

bool ClangeMeMod::unload() {
    getSelf().getLogger().debug("Unloading...");
    unregisterQuickXpControls();
    mConfigFile.reset();
    return true;
}

void ClangeMeMod::unregisterQuickXpControls() {
    if (!mQuickXpRegistered) {
        return;
    }

    pl::modmenu::unregisterButton(kQuickXpButtonId);
    pl::modmenu::unregisterModule(kQuickXpModuleId);
    mQuickXpRegistered = false;
}

} // namespace clange_me
