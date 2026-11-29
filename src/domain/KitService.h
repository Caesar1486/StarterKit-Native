#pragma once

class Player; // 前置声明，头文件不拖 mc 世界头进来

#include <chrono>
#include <filesystem>
#include <string>
#include <unordered_map>

#include "core/Types.h"
#include "infra/ClaimStore.h"
#include "infra/ConfigFile.h"
#include "infra/ItemGiver.h"
#include "infra/Log.h"

namespace starterkit::domain {

struct Outcome {
    bool        ok{false};
    std::string message;
};

// 领取/重置的唯一入口。命令层、事件层都只调这里，保证同一条规则只写一遍。
class KitService {
public:
    KitService(std::filesystem::path root, infra::Log* log);

    void reload();

    [[nodiscard]] core::KitConfig const& config() const { return mConfig.config; }
    [[nodiscard]] std::size_t            claimCount() const { return mStore.size(); }

    // 进服/离服时记录在线时长，用于 minPlayMinutes 门槛。
    void onJoin(std::string const& xuid, std::string const& name);
    void onLeave(std::string const& xuid);

    Outcome claim(::Player& player);
    Outcome resetByName(std::string const& name, bool all);
    Outcome giveByName(std::string const& name);

private:
    [[nodiscard]] int onlineSeconds(std::string const& xuid, long long now) const;

    std::filesystem::path mRoot;
    infra::Log*                  mLog;
    infra::ConfigFile     mConfigFile;
    infra::ClaimStore     mStore;
    infra::ItemGiver      mGiver;
    core::NormalizedConfig mConfig;

    struct Session {
        std::string name;
        long long   joinedAt{};
    };
    std::unordered_map<std::string, Session> mSessions;
};

} // namespace starterkit::domain
