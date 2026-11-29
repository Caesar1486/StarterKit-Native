#include "entry/EventEntry.h"

#include "ll/api/event/player/PlayerDisconnectEvent.h"
#include "ll/api/event/player/PlayerJoinEvent.h"
#include "mc/world/actor/player/Player.h"

namespace starterkit::entry {

bool EventEntry::subscribe() {
    if (mJoinListener) return true; // 幂等

    mJoinListener = ll::event::EventBus::getInstance().emplaceListener<ll::event::PlayerJoinEvent>(
        [this](ll::event::PlayerJoinEvent& event) noexcept {
            auto& player = event.self();
            if (player.isSimulatedPlayer()) return;

            mService.onJoin(player.getXuid(), player.getRealName());
            if (!mService.config().autoClaim) return;

            auto outcome = mService.claim(player);
            if (outcome.ok) {
                player.sendMessage("[新手礼包] " + outcome.message);
                mLog.info("自动发放：" + player.getRealName());
            } else if (outcome.message.find("已领取") == std::string::npos) {
                // “已领取过”是正常情况，不必刷频；其余原因（背包满、冷却中）要提示到人。
                player.sendMessage("[新手礼包] " + outcome.message);
            }
        }
    );
    if (!mJoinListener) {
        mLog.error("PlayerJoinEvent 订阅失败");
        return false;
    }

    mLeaveListener = ll::event::EventBus::getInstance().emplaceListener<ll::event::PlayerDisconnectEvent>(
        [this](ll::event::PlayerDisconnectEvent& event) noexcept { mService.onLeave(event.self().getXuid()); }
    );
    if (!mLeaveListener) {
        mLog.warn("PlayerDisconnectEvent 订阅失败：在线时长统计会退回按本次登录估算");
    }

    mLog.info("进服/离服事件已订阅");
    return true;
}

void EventEntry::unsubscribe() {
    auto& bus = ll::event::EventBus::getInstance();
    if (mJoinListener) {
        (void)bus.removeListener(mJoinListener);
        mJoinListener.reset();
    }
    if (mLeaveListener) {
        (void)bus.removeListener(mLeaveListener);
        mLeaveListener.reset();
    }
}

} // namespace starterkit::entry
