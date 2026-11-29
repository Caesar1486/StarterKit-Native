#include <cstdio>
#include <string>

#include "core/KitRules.h"

using namespace starterkit::core;

namespace {

int gChecks = 0;
int gFailures = 0;

void check(bool condition, char const* what) {
    ++gChecks;
    if (!condition) {
        ++gFailures;
        std::printf("FAIL: %s\n", what);
    }
}

} // namespace

int main() {
    check(isValidItemId("minecraft:iron_pickaxe"), "合法 ID");
    check(!isValidItemId("iron_pickaxe"), "缺命名空间应拒绝");
    check(!isValidItemId("minecraft:"), "空标识应拒绝");
    check(!isValidItemId("Minecraft:Diamond"), "大写应拒绝");
    check(!isValidItemId("minecraft:diamond sword"), "空格应拒绝");

    KitConfig raw;
    raw.items = {{"minecraft:bread", 32}, {"minecraft:bread", 32}, {"bad id", 1}, {"minecraft:torch", 999}};
    auto normalized = normalize(raw);
    check(normalized.config.items.size() == 2, "去重后应剩 2 组");
    check(normalized.config.items[0].count == 64, "同 ID 合并后应钳到 64");
    check(normalized.config.items[1].count == 64, "超量应钳到 64");
    check(!normalized.warnings.empty(), "非法条目应产生 warning");

    KitConfig empty;
    auto fallback = normalize(empty);
    check(!fallback.config.items.empty(), "空礼包应回退默认");

    check(requiredStacks({{"a:b", 1}, {"a:c", 65}}) == 3, "1+65 个应需要 3 格");

    KitConfig config;
    ClaimRecord none;
    std::string reason;
    check(canClaim(nullptr, 1000, config, 0, reason), "首次领取应通过");
    check(!canClaim(&none, 1000, config, 0, reason), "一次性礼包第二次应拒绝");
    config.cooldownDays = 1;
    ClaimRecord recent{"name", 1000, 1};
    check(!canClaim(&recent, 1000 + 3600, config, 0, reason), "冷却期内应拒绝");
    check(canClaim(&recent, 1000 + 86400, config, 0, reason), "满冷却应通过");
    config.minPlayMinutes = 5;
    check(!canClaim(nullptr, 1000, config, 60, reason), "在线时长不足应拒绝");

    std::printf("core: %d checks, %d failures\n", gChecks, gFailures);
    return gFailures == 0 ? 0 : 1;
}
