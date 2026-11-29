#pragma once

#include "domain/KitService.h"
#include "infra/Log.h"

namespace starterkit::entry {

class CommandEntry {
public:
    CommandEntry(domain::KitService& service, infra::Log& log) : mService(service), mLog(log) {}

    // 幂等：热重载会再次调用。
    bool registerAll();

private:
    bool registerPlayerCommands();
    bool registerAdminCommands();

    domain::KitService& mService;
    infra::Log&                mLog;
    bool                mRegistered{false};
};

} // namespace starterkit::entry
