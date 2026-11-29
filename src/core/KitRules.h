#pragma once

#include <string>
#include <string_view>
#include <vector>

#include "core/Types.h"

namespace starterkit::core {

// 物品标识只接受 "命名空间:标识符"，字符集按 Bedrock 的实际情况收窄。
[[nodiscard]] bool isValidItemId(std::string_view id);

// 领取资格：返回 false 时 reason 为可直接展示给玩家的一句话。
[[nodiscard]] bool canClaim(
    ClaimRecord const*  record,
    long long           now,
    KitConfig const&    config,
    int                 onlineSeconds,
    std::string&        reason
);

// 归一条目：去重同 ID、合并数量、钳制到 1..64、最多 27 组（背包一格一组）。
[[nodiscard]] NormalizedConfig normalize(KitConfig input);

// 保守估算需要的背包格数：每 64 个算一格。
[[nodiscard]] int requiredStacks(std::vector<ItemSpec> const& items);

} // namespace starterkit::core
