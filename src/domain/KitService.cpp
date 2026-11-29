#include "domain/KitService.h"

#include "infra/ClaimStore.h"

#include "core/KitRules.h"

#include "ll/api/service/Bedrock.h"
#include "mc/world/actor/player/Player.h"
#include "mc/world/level/Level.h"

namespace starterkit::domain {

namespace {

long long nowSeconds() {
    using namespace std::chrono;
    return duration_cast<seconds>(system_clock::now().time_since_epoch()).count();
}

} // namespace

KitService::KitService(std::filesystem::path root, infra::Log* log)
: mRoot(std::move(root)),
  mLog(log),
  mConfigFile(mRoot / "config.json", log),
  mStore(mRoot / "data" / "claims.json", log),
  mGiver() {}

void KitService::reload() {
    mConfig = mConfigFile.load();
    mStore.load();
    if (mLog) {
        mLog->info("StarterKit 已加载：" + std::to_string(mConfig.config.items.size()) + " 组物品，已领取 " +
                   std::to_string(mStore.size()) + " 人");
    }
}

void KitService::onJoin(std::string const& xuid, std::string const& name) {
    mSessions[xuid] = Session{name, nowSeconds()};
}

void KitService::onLeave(std::string const& xuid) { mSessions.erase(xuid); }

int KitService::onlineSeconds(std::string const& xuid, long long now) const {
    auto it = mSessions.find(xuid);
    return it == mSessions.end() ? 0 : static_cast<int>(now - it->second.joinedAt);
}

Outcome KitService::claim(::Player& player) {
    std::string const xuid = player.getXuid();
    std::string const name = player.getRealName();
    long long const   now  = nowSeconds();

    std::string reason;
    if (!core::canClaim(mStore.find(xuid), now, mConfig.config, onlineSeconds(xuid, now), reason)) {
        return {false, reason};
    }

    auto give = mGiver.give(player, mConfig.config.items);
    if (!give.ok) return {false, give.message};

    auto const* old = mStore.find(xuid);
    core::ClaimRecord record{name, now, old == nullptr ? 1 : old->times + 1};
    if (!mStore.put(xuid, record)) {
        // 物品已经进了背包，此处只报告“记账失败”，服务器重启后可能重复发放一次，
        // 但绝不吞掉玩家已拿到的物品。
        return {true, "礼包已发放，但领取记录写入失败，请联系管理员检查 data/claims.json"};
    }
    return {true, "已发放新手礼包（" + std::to_string(give.given) + " 组），祝你玩得开心"};
}

Outcome KitService::resetByName(std::string const& name, bool all) {
    if (all) {
        mStore.clear();
        return {true, "已清空全部领取记录"};
    }
    auto level = ll::service::getLevel();
    if (!level) return {false, "服务器尚未就绪"};
    auto* player = level->getPlayer(name);
    if (player == nullptr) return {false, "玩家 " + name + " 不在线"};

    mStore.erase(player->getXuid());
    return {true, "已重置 " + name + " 的领取资格"};
}

Outcome KitService::giveByName(std::string const& name) {
    auto level = ll::service::getLevel();
    if (!level) return {false, "服务器尚未就绪"};
    auto* player = level->getPlayer(name);
    if (player == nullptr) return {false, "玩家 " + name + " 不在线"};
    auto give = mGiver.give(*player, mConfig.config.items);
    return {give.ok, give.ok ? "已向 " + name + " 发放礼包（不记账）" : give.message};
}

} // namespace starterkit::domain
