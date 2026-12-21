#include "pch.h"
#include "Config.h"
#include "ConfigFile.h"
#include <nlohmann/json.hpp>

using nlohmann::json;

Config::Config(std::filesystem::path path)
    : path(path) {
}

namespace {
    json& findOrAppend(json& entries, const std::string& name) {
        for (auto& entry : entries) {
            if (entry.contains("name") && entry["name"] == name) return entry;
        }
        entries.push_back({ { "name", name } });
        return entries.back();
    }
}

std::optional<errno_t> Config::load() {
    out.clear();
    recovered = false;
    writable = false;
    if (auto error = configFile::read(path, original)) return error;
    writable = !original || configFile::backupBeforeUpgrade(path, *original);
    if (!writable) Logger::Warn("Could not back up the existing profile; saving is disabled");
    if (!original) return std::nullopt;

    try {
        const auto obj = json::parse(*original);
        if (!obj.is_object() || (obj.contains("settings") && !obj.at("settings").is_array())) {
            writable = false;
            return EINVAL;
        }
        if (obj.contains("settings")) {
            for (const auto& group : obj.at("settings"))
                addGroup(group);
        }
        return std::nullopt;
    } catch (const json::parse_error& error) {
        Logger::Warn("Invalid profile JSON at byte {}", error.byte);
        if (!writable || !configFile::backup(path)) {
            writable = false;
            return EACCES;
        }
        recovered = true;
        return EINVAL;
    }
}

void Config::addGroup(nlohmann::json obj) {
    if (!obj.contains("name") || !obj["name"].is_string() || !obj.contains("settings") || !obj["settings"].is_array())
        return;
    auto group = std::make_shared<SettingGroup>(obj["name"].get<std::string>());
    for (auto& setting : obj["settings"]) {
        try {
            addSetting(*group, setting);
        } catch (const json::exception& error) {
            Logger::Warn("Ignoring invalid setting in {} (JSON error {})", group->name(), error.id);
        }
    }
    out.push_back(std::move(group));
}

void Config::addSetting(SettingGroup& group, nlohmann::json& obj) {
    if (!obj.contains("name") || !obj["name"].is_string() || !obj.contains("type") ||
        !obj["type"].is_number_integer() || !obj.contains("value"))
        return;
    auto set = std::make_shared<Setting>(obj.at("name").get<std::string>(), L"", L"");
    auto jVal = obj.at("value");
    auto type = obj.at("type").get<int>();

    switch ((Setting::Type)type) {
    case Setting::Type::Bool:
        set->resolvedValue = BoolValue(jVal);
        break;
    case Setting::Type::Key:
        set->resolvedValue = KeyValue(jVal);
        break;
    case Setting::Type::Int:
        set->resolvedValue = IntValue(jVal);
        break;
    case Setting::Type::Float:
        set->resolvedValue = FloatValue(jVal);
        break;
    case Setting::Type::Color:
        set->resolvedValue = ColorValue(jVal);
        break;
    case Setting::Type::Vec2:
        set->resolvedValue = Vec2Value(jVal);
        break;
    case Setting::Type::Enum:
        set->resolvedValue = EnumValue(jVal);
        break;
    case Setting::Type::Text:
        set->resolvedValue = TextValue(jVal);
        break;
    case Setting::Type::Snap:
        set->resolvedValue = SnapValue(jVal);
        break;
    case Setting::Type::Action:
        return;
    default:
        return;
    }
    group.addSetting(set);
}

std::optional<errno_t> Config::save(std::vector<SettingGroup*> list) {
    if (!writable) return EACCES;
    std::optional<std::string> disk;
    if (auto error = configFile::read(path, disk)) return error;
    // Another client or editor may have changed the shared file since we loaded it.
    if (disk != original) return EBUSY;
    try {
        auto document = original && !recovered ? json::parse(*original) : json::object();
        if (!document.contains("settings")) document["settings"] = json::array();
        for (auto* group : list) {
            saveGroup(*group, findOrAppend(document["settings"], group->name()));
        }
        auto data = document.dump(4);
        if (data == original) return std::nullopt;
        if (auto error = configFile::write(path, data, original.has_value())) return error;
        original = std::move(data);
        recovered = false;
        return std::nullopt;
    } catch (const json::exception& error) {
        Logger::Warn("Could not serialize settings: {}", error.what());
        return EINVAL;
    }
}

void Config::saveGroup(SettingGroup& group, json& j) {
    if (!j.contains("settings")) j["settings"] = json::array();
    auto& entries = j["settings"];
    if (!entries.is_array()) return;
    if (group.name() == "global") {
        // The language enum already includes the migrated system-default option.
        std::erase_if(entries.get_ref<json::array_t&>(), [](const json& entry) {
            return entry.contains("name") && entry["name"] == "detectLanguage" && entry.contains("type") &&
                   entry["type"] == static_cast<size_t>(Setting::Type::Bool);
        });
    }
    group.forEach([&](std::shared_ptr<Setting> set) {
        if (set->value->index() == static_cast<size_t>(Setting::Type::Action)) return;
        saveSetting(set, findOrAppend(entries, set->name()));
    });
}

void Config::saveSetting(std::shared_ptr<Setting> set, nlohmann::json& jout) {
    const auto type = set->value->index();
    if (jout.contains("type") && jout["type"] != type) return;
    jout["type"] = type;
    json value = json::object();
    std::visit(
        [&](auto& obj) {
            obj.store(value);
        },
        *set->value);
    auto& saved = jout["value"];
    if (saved.is_object() && value.is_object()) {
        // Missing snap keys mean that snapping was turned off, not that old anchors should survive.
        if (type == static_cast<size_t>(Setting::Type::Snap)) {
            for (const auto* key : { "type", "module", "idx", "pos" })
                saved.erase(key);
        }
        saved.update(value, true);
    } else {
        saved = std::move(value);
    }
}

std::vector<std::shared_ptr<SettingGroup>> Config::getOutput() noexcept {
    return out;
}
