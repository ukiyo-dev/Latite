#include "pch.h"
#include <algorithm>
#include "ConfigManager.h"
#include "client/Latite.h"
#include "client/feature/module/ModuleManager.h"

namespace {
    std::optional<bool> getLegacyDetectLanguageValue(SettingGroup& group) {
        std::optional<bool> legacyDetectLanguage;
        group.forEach([&](std::shared_ptr<Setting> set) {
            if (set->name() != "detectLanguage") return;

            if (auto* value = std::get_if<BoolValue>(&set->resolvedValue)) {
                legacyDetectLanguage = value->value;
            }
        });

        return legacyDetectLanguage;
    }

    void migrateLegacyLanguageValue(Setting& languageSetting, std::optional<bool> legacyDetectLanguage) {
        if (!legacyDetectLanguage) return;

        auto* languageValue = std::get_if<EnumValue>(&languageSetting.resolvedValue);
        if (!languageValue) return;

        const int legacyLanguageValue = std::max(languageValue->val, 0);
        languageValue->val = (*legacyDetectLanguage && legacyLanguageValue == 0) ? 0 : legacyLanguageValue + 1;
    }
}

ConfigManager::ConfigManager() {
    auto folder = util::GetLatitePath() / "Configs";
    std::filesystem::create_directory(folder);
    auto path = folder / "default.json";
    masterConfig = std::make_shared<Config>(path);
}

bool ConfigManager::loadMaster() {
    loadedConfig = masterConfig;
    const auto error = masterConfig->load();
    if (!masterConfig->canSave()) saveFailed = true;
    if (!error || masterConfig->wasRecovered()) return true;
    masterWritable = false;
    saveFailed = true;
    return false;
}

void ConfigManager::applyLanguageConfig(std::string_view languageSettingName) {
    for (auto& item : loadedConfig->getOutput()) {
        // Might be a bit hacky
        if (Latite::getSettings().name() == item->name()) {
            std::shared_ptr<Setting> languageSetting;
            const auto legacyDetectLanguage = getLegacyDetectLanguageValue(*item);

            item->forEach([&](std::shared_ptr<Setting> set) {
                if (set->name() == languageSettingName) {
                    languageSetting = set;
                }
            });

            if (languageSetting) {
                migrateLegacyLanguageValue(*languageSetting, legacyDetectLanguage);
                Latite::get().loadLanguageConfig(languageSetting);
            }

            Latite::get().loadConfig(*item.get());
        }
    }
}

void ConfigManager::applyGlobalConfig() {
    for (auto& item : loadedConfig->getOutput()) {
        // Might be a bit hacky
        if (Latite::getSettings().name() == item->name()) {
            Latite::get().loadConfig(*item.get());
        }
    }
}

void ConfigManager::applyModuleConfig() {
    for (auto& item : loadedConfig->getOutput()) {
        auto mod = Latite::getModuleManager().find(item->name());
        if (!mod) {
            Logger::Warn("Could not find {} as module in config", item->name());
        } else {
            mod->loadConfig(*item.get());
        }
    }
}

bool ConfigManager::saveCurrentConfig() {
    return save(loadedConfig);
}

bool ConfigManager::saveTo(std::wstring const& name) {
    if (name.empty() || name == L"." || name == L".." || name.find_first_of(L"/\\:") != std::wstring::npos)
        return false;
    std::filesystem::path path = getUserPath() / (name + L".json");

    if (loadedConfig && path == loadedConfig->getPath()) return saveCurrentConfig();
    auto cfg = std::make_shared<Config>(path);
    if (cfg->load()) {
        saveFailed = true;
        return false;
    }
    return save(cfg);
}

bool ConfigManager::loadUserConfig(std::wstring const& name) {
    if (name.empty() || name == L"." || name == L".." || name.find_first_of(L"/\\:") != std::wstring::npos)
        return false;
    auto path = getUserPath() / name;
    // Backups must never become the active save target.
    if (_wcsicmp(path.extension().c_str(), L".json") != 0) path += ".json";
    std::error_code error;
    if (!std::filesystem::is_regular_file(path, error)) return false;
    auto config = std::make_shared<Config>(path);
    return load(std::move(config));
}

std::filesystem::path ConfigManager::getUserPath() {
    return util::GetLatitePath() / "Configs";
}

bool ConfigManager::load(std::shared_ptr<Config> cfg) {
    if (cfg->load()) return false;
    if (!cfg->canSave()) saveFailed = true;
    loadedConfig = std::move(cfg);
    return true;
}

bool ConfigManager::save(std::shared_ptr<Config> cfg) {
    std::lock_guard lock(mutex);
    if (!cfg || (!masterWritable && cfg->getPath() == masterConfig->getPath())) {
        saveFailed = true;
        return false;
    }
    std::vector<SettingGroup*> groups = {};
    groups.push_back(&Latite::getSettings());

    Latite::getModuleManager().forEach([&](std::shared_ptr<Module> mod) {
        groups.push_back(mod->settings.get());
    });

    if (auto error = cfg->save(groups)) {
        Logger::Warn("Failed to save {} (error {})", cfg->getPath().filename().string(), *error);
        saveFailed = true;
        return false;
    }
    return true;
}
