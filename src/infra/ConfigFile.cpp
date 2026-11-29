#include "infra/ConfigFile.h"

#include "core/KitRules.h"

#include <fstream>
#include <sstream>

#include <nlohmann/json.hpp>

namespace starterkit::infra {

namespace {

using nlohmann::json;

constexpr std::size_t kMaxFileBytes = 1U * 1024U * 1024U;

bool readBool(json const& node, char const* key, bool fallback) {
    auto it = node.find(key);
    return it != node.end() && it->is_boolean() ? it->get<bool>() : fallback;
}

int readInt(json const& node, char const* key, int fallback) {
    auto it = node.find(key);
    return it != node.end() && it->is_number_integer() ? it->get<int>() : fallback;
}

} // namespace

core::NormalizedConfig ConfigFile::load() {
    core::KitConfig raw;
    raw.items = {{"minecraft:iron_pickaxe", 1},
                 {"minecraft:iron_axe", 1},
                 {"minecraft:iron_shovel", 1},
                 {"minecraft:bread", 16},
                 {"minecraft:torch", 16}};

    std::ifstream file(mPath, std::ios::binary);
    if (!file) {
        core::NormalizedConfig fresh = core::normalize(raw);
        save(fresh);
        if (mLog) mLog->info("未找到 " + mPath.string() + "，已写出默认配置");
        return fresh;
    }

    std::error_code ec;
    auto const      size = std::filesystem::file_size(mPath, ec);
    if (!ec && size > kMaxFileBytes) {
        if (mLog) mLog->error("配置文件过大，忽略并回退默认：" + mPath.string());
        return core::normalize(raw);
    }

    std::stringstream buffer;
    buffer << file.rdbuf();
    json doc = json::parse(buffer.str(), nullptr, false); // false = 不抛异常
    if (doc.is_discarded() || !doc.is_object()) {
        if (mLog) mLog->error("配置文件不是合法 JSON，回退默认：" + mPath.string());
        return core::normalize(raw);
    }

    raw.enabled        = readBool(doc, "enabled", raw.enabled);
    raw.autoClaim      = readBool(doc, "autoClaim", raw.autoClaim);
    raw.cooldownDays   = readInt(doc, "cooldownDays", raw.cooldownDays);
    raw.minPlayMinutes = readInt(doc, "minPlayMinutes", raw.minPlayMinutes);

    auto itemsIt = doc.find("items");
    if (itemsIt != doc.end() && itemsIt->is_array()) {
        raw.items.clear();
        for (auto const& entry : *itemsIt) {
            if (!entry.is_object()) continue;
            auto typeIt = entry.find("type");
            if (typeIt == entry.end() || !typeIt->is_string()) continue;
            int count = 1;
            auto countIt = entry.find("count");
            if (countIt != entry.end() && countIt->is_number_integer()) count = countIt->get<int>();
            raw.items.push_back({typeIt->get<std::string>(), count});
        }
    }

    core::NormalizedConfig normalized = core::normalize(raw);
    if (mLog) {
        for (auto const& warning : normalized.warnings) mLog->warn(warning);
    }
    return normalized;
}

void ConfigFile::save(core::NormalizedConfig const& config) {
    json doc;
    doc["enabled"]        = config.config.enabled;
    doc["autoClaim"]      = config.config.autoClaim;
    doc["cooldownDays"]   = config.config.cooldownDays;
    doc["minPlayMinutes"] = config.config.minPlayMinutes;
    doc["items"]          = json::array();
    for (auto const& item : config.config.items) {
        doc["items"].push_back({{"type", item.type}, {"count", item.count}});
    }

    std::ofstream out(mPath, std::ios::binary | std::ios::trunc);
    if (!out) {
        if (mLog) mLog->error("写配置失败：" + mPath.string());
        return;
    }
    out << doc.dump(4) << '\n';
}

} // namespace starterkit::infra
