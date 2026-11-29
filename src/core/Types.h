#pragma once

#include <string>
#include <vector>

namespace starterkit::core {

// 一条礼包条目。type 为 "minecraft:iron_pickaxe" 这种带命名空间的标识。
struct ItemSpec {
    std::string type;
    int         count{1};
};

struct KitConfig {
    bool                   enabled{true};
    bool                   autoClaim{true};     // 首次进服就发
    int                    cooldownDays{0};     // 0 = 一辈子一次；>0 = 每隔 N 天可再领
    int                    minPlayMinutes{0};   // 0 = 不限制；>0 = 需在线满 N 分钟后才能领
    std::vector<ItemSpec>  items;
};

// 领取台账：按 XUID 记账，玩家改名不影响资格。
struct ClaimRecord {
    std::string name;       // 最近一次的名称，仅用于 info 显示
    long long   claimedAt{}; // Unix 秒
    int         times{1};
};

struct NormalizedConfig {
    KitConfig               config;
    std::vector<std::string> warnings; // 人话告警，交给 infra 写日志
};

} // namespace starterkit::core
