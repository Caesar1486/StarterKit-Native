#pragma once

#include "ll/api/event/EventBus.h"

#include "domain/KitService.h"
#include "infra/Log.h"

namespace starterkit::entry {

class EventEntry {
public:
    EventEntry(domain::KitService& service, infra::Log& log) : mService(service), mLog(log) {}

    bool subscribe();
    void unsubscribe();

private:
    domain::KitService& mService;
    infra::Log&                mLog;
    ll::event::ListenerPtr mJoinListener;
    ll::event::ListenerPtr mLeaveListener;
};

} // namespace starterkit::entry
