#pragma once
#include "Config.h"
#include "TickQueue.h"
#include <ll/api/mod/NativeMod.h>
#include <ll/api/event/EventBus.h>
#include <filesystem>

namespace migrated {
class BreakFastEventsHandler final {
public:
    static BreakFastEventsHandler& getInstance();
    bool load();
    bool enable();
    bool disable();

private:
    ll::mod::NativeMod& self = *ll::mod::NativeMod::current();
    std::filesystem::path configPath;
    Config config;
    [[maybe_unused]] SessionState state;
    mc_java::TickQueue tasks;
    std::vector<ll::event::ListenerPtr> listeners;
    bool commandsRegistered = false;

    bool track(ll::event::ListenerPtr const& listener);
    void removeListeners();
    void registerCommands();
    bool reload();
    bool save() const;
};
}
