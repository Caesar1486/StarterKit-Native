#include "entry/CommandEntry.h"

#include "ll/api/command/CommandHandle.h"
#include "ll/api/command/CommandRegistrar.h"

#include "mc/server/commands/CommandOrigin.h"
#include "mc/server/commands/CommandOutput.h"
#include "mc/server/commands/CommandPermissionLevel.h"
#include "mc/world/actor/player/Player.h"

namespace starterkit::entry {

// 参数结构体必须放在具名命名空间：pfr 反射用 extern 的成员名对象，匿名命名空间的类型没有外部链接。
struct EmptyParams {};

struct NameParams {
    std::string name;
};

namespace {

::Player* originPlayer(CommandOrigin const& origin) {
    ::Actor* entity = origin.getEntity();
    if (entity == nullptr || !entity->isPlayer()) return nullptr;
    return static_cast<::Player*>(entity);
}

} // namespace

bool CommandEntry::registerAll() {
    if (mRegistered) return true;
    if (!registerPlayerCommands()) return false;
    if (!registerAdminCommands()) return false;
    mRegistered = true;
    mLog.info("命令 /kit 与 /skit 已注册");
    return true;
}

bool CommandEntry::registerPlayerCommands() {
    auto& command = ll::command::CommandRegistrar::getInstance(false).getOrCreateCommand(
        "kit",
        "新手礼包：领取与查询",
        CommandPermissionLevel::Any
    );

    command.overload<EmptyParams>().execute(
        [this](CommandOrigin const& origin, CommandOutput& output, EmptyParams const&) {
            auto* player = originPlayer(origin);
            if (player == nullptr) {
                output.error("该命令只能由玩家执行");
                return;
            }
            auto outcome = mService.claim(*player);
            if (!outcome.ok) {
                output.error("{}", outcome.message);
                return;
            }
            output.success("{}", outcome.message);
        }
    );

    command.overload<EmptyParams>().text("info").execute(
        [this](CommandOrigin const& origin, CommandOutput& output, EmptyParams const&) {
            auto* player = originPlayer(origin);
            if (player == nullptr) {
                output.error("该命令只能由玩家执行");
                return;
            }
            auto const& config = mService.config();
            output.success("礼包状态：{}", config.enabled ? "启用" : "关闭");
            output.success("自动发放：{}", config.autoClaim ? "开" : "关");
            output.success(
                "冷却：{}",
                config.cooldownDays <= 0 ? "一次性" : std::to_string(config.cooldownDays) + " 天"
            );
            output.success("条目：{} 组 / 服务器已发放 {} 人", config.items.size(), mService.claimCount());
        }
    );

    command.overload<EmptyParams>().text("help").execute(
        [this](CommandOrigin const&, CommandOutput& output, EmptyParams const&) {
            output.success("/kit           领取新手礼包");
            output.success("/kit info      查看礼包配置与领取情况");
            output.success("/kit help      显示本帮助");
            output.success("管理员：/skit give|reset <玩家>、/skit resetall、/skit reload");
        }
    );

    return true;
}

bool CommandEntry::registerAdminCommands() {
    auto& command = ll::command::CommandRegistrar::getInstance(false).getOrCreateCommand(
        "skit",
        "新手礼包管理",
        CommandPermissionLevel::GameDirectors
    );

    command.overload<NameParams>().text("give").required("name").execute(
        [this](CommandOrigin const&, CommandOutput& output, NameParams const& params) {
            auto outcome = mService.giveByName(params.name);
            if (!outcome.ok) {
                output.error("{}", outcome.message);
                return;
            }
            output.success("{}", outcome.message);
        }
    );

    command.overload<NameParams>().text("reset").required("name").execute(
        [this](CommandOrigin const&, CommandOutput& output, NameParams const& params) {
            auto outcome = mService.resetByName(params.name, false);
            if (!outcome.ok) {
                output.error("{}", outcome.message);
                return;
            }
            output.success("{}", outcome.message);
        }
    );

    command.overload<EmptyParams>().text("resetall").execute(
        [this](CommandOrigin const&, CommandOutput& output, EmptyParams const&) {
            auto outcome = mService.resetByName("", true);
            if (!outcome.ok) {
                output.error("{}", outcome.message);
                return;
            }
            output.success("{}", outcome.message);
        }
    );

    command.overload<EmptyParams>().text("reload").execute(
        [this](CommandOrigin const&, CommandOutput& output, EmptyParams const&) {
            mService.reload();
            output.success("配置与台账已重新加载");
        }
    );

    command.overload<EmptyParams>().text("status").execute(
        [this](CommandOrigin const&, CommandOutput& output, EmptyParams const&) {
            auto const& config = mService.config();
            output.success(
                "enabled={} autoClaim={} cooldownDays={} items={} claimed={}",
                config.enabled,
                config.autoClaim,
                config.cooldownDays,
                config.items.size(),
                mService.claimCount()
            );
        }
    );

    return true;
}

} // namespace starterkit::entry
