#include "pch.h"
#include "Config.h"
#include "ConfigFile.h"
#include <nlohmann/json.hpp>

using nlohmann::json;

Config::Config(std::filesystem::path path)
    : path(path) {
}

std::optional<errno_t> Config::load() {
    out.clear();
    recovered = false;
    std::ifstream input(path, std::ios::binary);
    if (!input) {
        if (errno == ENOENT) return std::nullopt;
        return errno ? errno : EIO;
    }
    try {
        const auto obj = json::parse(input);
        if (input.bad()) return EIO;
        if (obj.is_object() && obj.empty()) return std::nullopt;
        for (const auto& group : obj.at("settings").get_ref<const json::array_t&>()) {
            addGroup(group);
        }
        return std::nullopt;
    } catch (const json::exception& error) {
        out.clear();
        Logger::Warn("Invalid settings in {}: {}", path.filename().string(), error.what());
        if (input.bad()) return EIO;
        input.close();
        if (!configFile::backup(path)) return EACCES;
        recovered = true;
        return EINVAL;
    }
}

void Config::addGroup(nlohmann::json obj) {
    auto group = std::make_shared<SettingGroup>(obj.at("name").get<std::string>());
    for (auto& setting : obj.at("settings").get_ref<json::array_t&>()) {
        addSetting(*group, setting);
    }
    out.push_back(std::move(group));
}

void Config::addSetting(SettingGroup& group, nlohmann::json& obj) {
    auto set = std::make_shared<Setting>(obj.at("name").get<std::string>(), L"", L"");
    auto jVal = obj.at("value");
    auto type = obj.at("type").get<int>();

    // TODO: I think I need to do some metaprogramming magic instead of a spooky switch statement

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
    json jout;
    jout["settings"] = json::array();
    for (auto& grp : list) {
        json js = json::object();
        saveGroup(*grp, js);
        jout["settings"].push_back(js);
    }

    try {
        if (auto error = configFile::replace(path, jout.dump(4))) return error;
        return std::nullopt;
    } catch (const json::exception& error) {
        Logger::Warn("Could not serialize settings: {}", error.what());
        return EINVAL;
    }
}

void Config::saveGroup(SettingGroup& group, json& j) {
    j["name"] = group.name();
    j["settings"] = json::array();
    group.forEach([&](std::shared_ptr<Setting> set) {
        if (set->value->index() == static_cast<std::size_t>(Setting::Type::Action)) return;
        json jset;
        saveSetting(set, jset);
        j["settings"].push_back(jset);
    });
}

void Config::saveSetting(std::shared_ptr<Setting> set, nlohmann::json& jout) {
    jout["name"] = set->name();
    jout["type"] = (*set->value).index();
    auto& val = *set->value;

    std::visit(
        [&](auto&& obj) {
            nlohmann::json objc = json::object();
            obj.store(objc);
            jout["value"] = objc;
        },
        val);
}

std::vector<std::shared_ptr<SettingGroup>> Config::getOutput() noexcept {
    return out;
}
