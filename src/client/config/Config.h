#pragma once
#include <filesystem>
#include <optional>
#include "client/feature/setting/SettingGroup.h"
#include <nlohmann/json.hpp>

class Config {
public:
    explicit Config(std::filesystem::path path);

    // If returns nullopt, operation succeeded. If returns a number, operation unsuccessful.
    std::optional<errno_t> load();
    void addGroup(nlohmann::json obj);
    void addSetting(SettingGroup& group, nlohmann::json& obj);

    std::optional<errno_t> save(std::vector<SettingGroup*> groups);
    void saveGroup(SettingGroup& group, nlohmann::json& obj);
    void saveSetting(std::shared_ptr<Setting> set, nlohmann::json& obj);

    [[nodiscard]] std::vector<std::shared_ptr<SettingGroup>> getOutput() noexcept;
    [[nodiscard]] bool wasRecovered() const noexcept { return recovered; }
    [[nodiscard]] bool canSave() const noexcept { return writable; }
    [[nodiscard]] std::filesystem::path getPath() { return path; }

private:
    std::optional<std::string> original;
    bool writable = false;
    std::vector<std::shared_ptr<SettingGroup>> out;
    bool recovered = false;
    std::filesystem::path path;
};
