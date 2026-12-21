#pragma once
#include "client/config/Config.h"
#include <atomic>

class ConfigManager final : public Manager<Config> {
public:
    ConfigManager();
    ~ConfigManager() = default;

    bool loadMaster();
    [[nodiscard]] bool wasRecovered() const { return masterConfig->wasRecovered(); }
    bool takeSaveFailure() { return saveFailed.exchange(false); }

    void applyLanguageConfig(std::string_view languageSettingName);
    void applyGlobalConfig();
    void applyModuleConfig();

    bool saveCurrentConfig();
    bool saveTo(std::wstring const& name);
    bool loadUserConfig(std::wstring const& name);

    std::filesystem::path getUserPath();

private:
    std::atomic<bool> saveFailed = false;
    bool masterWritable = true;
    std::shared_ptr<Config> masterConfig;
    std::shared_ptr<Config> loadedConfig;

    bool load(std::shared_ptr<Config> cfg);
    bool save(std::shared_ptr<Config> cfg);
};
