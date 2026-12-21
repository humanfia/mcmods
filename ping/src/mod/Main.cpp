#include "Main.h"
#include "JavaRuntime.h"
#include <chrono>
#include <ll/api/mod/RegisterHelper.h>
#include <ll/api/command/CommandHandle.h>
#include <ll/api/command/CommandRegistrar.h>
#include <ll/api/service/Bedrock.h>
#ifndef COMPAT_LL_SDK
#include <ll/api/event/command/ServerCommandRegisterEvent.h>
#include <mc/platform/UUID.h>
#endif
#include <mc/server/commands/CommandOrigin.h>
#include <mc/server/commands/CommandOutput.h>
#include <mc/server/commands/CommandRawText.h>
#include <mc/world/actor/player/Player.h>
#include <mc/world/level/Level.h>

#include "ServerRuntime.h"

namespace migrated {
struct Parameters0 {
#ifdef COMPAT_LL_SDK
    template<class Visitor> void visit([[maybe_unused]] Visitor&& v) {
    }
#endif
};

[[maybe_unused]] static void broadcast(std::string const& message) {
#ifdef COMPAT_LL_SDK
    compat::broadcast(message);
#else
    if (auto level = ll::service::getLevel()) {
        level->forEachPlayer([&](Player& player) {
            player.sendMessage(message);
            return true;
        });
    }
#endif
}

Main& Main::getInstance() {
    static Main instance;
    return instance;
}

bool Main::save() const {
    return ll::config::saveConfig(config, configPath);
}

bool Main::reload() {
    bool current = ll::config::loadConfig(config, configPath);
    return current || save();
}

bool Main::load() {
    configPath = self.getConfigDir() / "config.json";
    std::filesystem::create_directories(configPath.parent_path());
    return reload();
}

void Main::removeListeners() {
    auto& bus = ll::event::EventBus::getInstance();
    for (auto const& listener : listeners) bus.removeListener(listener);
    listeners.clear();
}

bool Main::track(ll::event::ListenerPtr const& listener) {
    if (!listener) {
        removeListeners();
        return false;
    }
    listeners.push_back(listener);
    return true;
}

bool Main::disable() {
    removeListeners();
    tasks.clear();
    commandsRegistered = false;
    return save();
}

void Main::registerCommands() {
    if (commandsRegistered) return;
    auto& command0 = ll::command::CommandRegistrar::getServerInstance()
        .getOrCreateCommand(std::string("ping"), std::string("Simple ping command"), CommandPermissionLevel::Any);
    command0.overload<Parameters0>().execute([this](
        [[maybe_unused]] CommandOrigin const& origin, CommandOutput& output,
        [[maybe_unused]] Parameters0 const& args) {
        (void)this;
        auto* actor = origin.getEntity();
        auto* player = actor && actor->isPlayer() ? static_cast<Player*>(actor) : nullptr;
        if (!player) return;
        if (!player || mc_java::findPlayer(player->getRealName()) != player) {
            output.error("Player not found"); return;
        }
        auto reading = mc_java::readLatency(player);
        if (!reading) { output.error("Latency unavailable"); return; }
        [[maybe_unused]] long long ctx_latency = *reading;
        [[maybe_unused]] std::string ctx_player = player->getRealName();
        bool hasOutput = false;
        [[maybe_unused]] auto feedback = [&](std::string const& s) { hasOutput = true; output.success(s); };
        [[maybe_unused]] auto error = [&](std::string const& s) { hasOutput = true; output.error(s); };
        [[maybe_unused]] auto complete = [&] { if (!hasOutput) output.success(""); };
        [[maybe_unused]] auto cancel = [&] { error("Cancelled"); };
        [[maybe_unused]] std::string local_source = ctx_player;
        [[maybe_unused]] std::string local_player = ctx_player;
        if (static_cast<bool>((!true))) {
            return;
        }
        feedback((mc_java::str(ctx_latency) + std::string(" ms")));
        complete();
        return;
    });
    commandsRegistered = true;
}

bool Main::enable() {
    if (commandsRegistered || !listeners.empty()) return true;
#ifndef COMPAT_LL_SDK
    if (!ll::service::getCommandRegistry()) {
        using Ready = ll::event::ServerCommandRegisterEvent;
        return track(ll::event::EventBus::getInstance().emplaceListener<Ready>(
            [this](Ready&) { registerCommands(); }));
    }
#endif
    registerCommands();
    return true;
}
} // namespace migrated

LL_REGISTER_MOD(migrated::Main, migrated::Main::getInstance());
