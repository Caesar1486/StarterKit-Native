#include "core/KitRules.h"

#include <algorithm>
#include <cctype>
#include <cmath>
#include <map>
#include <unordered_map>

namespace starterkit::core {

namespace {

constexpr int kMaxCountPerStack = 64;
constexpr int kMaxStacks        = 27; // 玩家背包 36 格，礼包最多占 27 格，留出拾取空间

std::string trim(std::string value) {
    auto notSpace = [](unsigned char c) { return std::isspace(c) == 0; };
    value.erase(value.begin(), std::find_if(value.begin(), value.end(), notSpace));
    value.erase(std::find_if(value.rbegin(), value.rend(), notSpace).base(), value.end());
    return value;
}

} // namespace

bool isValidItemId(std::string_view id) {
    if (id.size() < 3 || id.size() > 64) return false;
    auto colon = id.find(':');
    if (colon == std::string_view::npos || colon == 0 || colon + 1 >= id.size()) return false;
    for (char c : id) {
        bool ok = std::islower(static_cast<unsigned char>(c)) != 0
               || std::isdigit(static_cast<unsigned char>(c)) != 0
               || c == ':' || c == '_' || c == '.' || c == '-';
        if (!ok) return false;
    }
    return true;
}

bool canClaim(
    ClaimRecord const* record,
    long long          now,
    KitConfig const&   config,
    int                onlineSeconds,
    std::string&       reason
) {
    if (!config.enabled) {
        reason = "礼包功能当前已关闭";
        return false;
    }
    if (config.minPlayMinutes > 0 && onlineSeconds < config.minPlayMinutes * 60) {
        reason = "需在线满 " + std::to_string(config.minPlayMinutes) + " 分钟后才能领取";
        return false;
    }
    if (record == nullptr) return true;
    if (config.cooldownDays <= 0) {
        reason = "你已领取过新手礼包";
        return false;
    }
    long long const interval = static_cast<long long>(config.cooldownDays) * 86400LL;
    if (now - record->claimedAt < interval) {
        long long const left = interval - (now - record->claimedAt);
        long long const days = (left + 86399LL) / 86400LL;
        reason = "冷却中，还需 " + std::to_string(days) + " 天";
        return false;
    }
    return true;
}

int requiredStacks(std::vector<ItemSpec> const& items) {
    int total = 0;
    for (auto const& item : items) {
        if (item.count <= 0) continue;
        total += (item.count + kMaxCountPerStack - 1) / kMaxCountPerStack;
    }
    return total;
}

NormalizedConfig normalize(KitConfig input) {
    NormalizedConfig out;
    out.config.enabled        = input.enabled;
    out.config.autoClaim      = input.autoClaim;
    out.config.cooldownDays   = std::clamp(input.cooldownDays, 0, 3650);
    out.config.minPlayMinutes = std::clamp(input.minPlayMinutes, 0, 10080);

    std::vector<std::string> order; // 保持配置里的顺序，方便服主对照
    std::unordered_map<std::string, int> merged;
    for (auto const& raw : input.items) {
        std::string const id = trim(raw.type);
        if (!isValidItemId(id)) {
            out.warnings.push_back("忽略非法物品标识：" + (id.empty() ? std::string("<空>") : id));
            continue;
        }
        int const count = std::clamp(raw.count, 1, kMaxCountPerStack);
        auto it = merged.find(id);
        if (it == merged.end()) {
            order.push_back(id);
            merged.emplace(id, count);
        } else {
            it->second = std::clamp(it->second + count, 1, kMaxCountPerStack);
        }
    }
    if (static_cast<int>(order.size()) > kMaxStacks) {
        out.warnings.push_back("礼包条目超过 27 组，已截断");
        order.resize(kMaxStacks);
    }
    for (auto const& id : order) out.config.items.push_back(ItemSpec{id, merged[id]});
    if (out.config.items.empty()) {
        out.warnings.push_back("礼包为空，已回退默认物品");
        out.config.items = {
            {"minecraft:iron_pickaxe", 1},
            {"minecraft:iron_axe", 1},
            {"minecraft:iron_shovel", 1},
            {"minecraft:bread", 16},
            {"minecraft:torch", 16},
        };
    }
    return out;
}

} // namespace starterkit::core
