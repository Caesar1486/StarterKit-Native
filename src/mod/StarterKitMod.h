#pragma once

#include <memory>

#include "ll/api/mod/NativeMod.h"

#include "domain/KitService.h"
#include "entry/CommandEntry.h"
#include "entry/EventEntry.h"
#include "infra/Log.h"

namespace starterkit {

class StarterKitMod {
public:
    static StarterKitMod& getInstance();

    StarterKitMod();

    [[nodiscard]] ll::mod::NativeMod& getSelf() const { return mSelf; }

    bool load();
    bool enable();
    bool disable();

private:
    ll::mod::NativeMod& mSelf;
    std::unique_ptr<infra::Log>            mLog;
    std::unique_ptr<domain::KitService>    mService;
    std::unique_ptr<entry::CommandEntry>   mCommands;
    std::unique_ptr<entry::EventEntry>     mEvents;
};

} // namespace starterkit
