#include "PingCheckMod.h"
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

struct Parameters1 {
    mc_java::PlayerSelector player{};
#ifdef COMPAT_LL_SDK
    template<class Visitor> void visit([[maybe_unused]] Visitor&& v) {
        v("player", this->player);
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

PingCheckMod& PingCheckMod::getInstance() {
    static PingCheckMod instance;
    return instance;
}

bool PingCheckMod::save() const {
    return ll::config::saveConfig(config, configPath);
}

bool PingCheckMod::reload() {
    bool current = ll::config::loadConfig(config, configPath);
    return current || save();
}

bool PingCheckMod::load() {
    configPath = self.getConfigDir() / "config.json";
    std::filesystem::create_directories(configPath.parent_path());
    return reload();
}

void PingCheckMod::removeListeners() {
    auto& bus = ll::event::EventBus::getInstance();
    for (auto const& listener : listeners) bus.removeListener(listener);
    listeners.clear();
}

bool PingCheckMod::track(ll::event::ListenerPtr const& listener) {
    if (!listener) {
        removeListeners();
        return false;
    }
    listeners.push_back(listener);
    return true;
}

bool PingCheckMod::disable() {
    removeListeners();
    tasks.clear();
    commandsRegistered = false;
    return save();
}

void PingCheckMod::registerCommands() {
    if (commandsRegistered) return;
    auto& command0 = ll::command::CommandRegistrar::getServerInstance()
        .getOrCreateCommand(std::string("ping"), std::string("Comando /ping <nick> para ver a lat\303\252ncia de um jogador."), CommandPermissionLevel::Any);
    command0.overload<Parameters0>().execute([this](
        [[maybe_unused]] CommandOrigin const& origin, CommandOutput& output,
        [[maybe_unused]] Parameters0 const& args) {
        (void)this;
        auto* actor = origin.getEntity();
        auto* player = actor && actor->isPlayer() ? static_cast<Player*>(actor) : nullptr;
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
        if (!origin.getEntity() || !origin.getEntity()->isPlayer()) { error("Player required"); return; }
        [[maybe_unused]] std::string local_inlined1_player = ctx_player;
        [[maybe_unused]] long long local_inlined2_ms = ctx_latency;
        [[maybe_unused]] std::string local_inlined3_color = ((local_inlined2_ms < 50LL) ? std::string("\302\247a") : ((local_inlined2_ms < 100LL) ? std::string("\302\247e") : ((local_inlined2_ms < 200LL) ? std::string("\302\2476") : std::string("\302\247c"))));
        feedback((((((std::string("") + mc_java::styled(std::string("PingCheck"), {std::string("\302\247b"), std::string("\302\247l")})) + mc_java::styled(std::string(" \302\273 "), {std::string("\302\2478")})) + mc_java::styled(local_inlined1_player, {std::string("\302\247e")})) + mc_java::styled(std::string(": "), {std::string("\302\2477")})) + mc_java::styled((mc_java::str(local_inlined2_ms) + std::string(" ms")), {local_inlined3_color, std::string("\302\247l")})));
        complete();
        return;
    });
    command0.overload<Parameters1>().required("player").execute([this](
        [[maybe_unused]] CommandOrigin const& origin, CommandOutput& output,
        [[maybe_unused]] Parameters1 const& args) {
        (void)this;
        bool hasOutput = false;
        [[maybe_unused]] auto feedback = [&](std::string const& s) { hasOutput = true; output.success(s); };
        [[maybe_unused]] auto error = [&](std::string const& s) { hasOutput = true; output.error(s); };
        [[maybe_unused]] auto complete = [&] { if (!hasOutput) output.success(""); };
        [[maybe_unused]] auto cancel = [&] { error("Cancelled"); };
        auto selection_player = mc_java::select<true, true>(args.player, origin);
        if (!selection_player.error.empty()) { error(selection_player.error); return; }
        [[maybe_unused]] auto target_player = selection_player.matches.front().name;
        auto reading_player = mc_java::readLatency(mc_java::findPlayer(target_player));
        if (!reading_player) { error("Latency unavailable"); return; }
        [[maybe_unused]] long long local_inlined2_ms = (*reading_player);
        [[maybe_unused]] std::string local_inlined3_color = ((local_inlined2_ms < 50LL) ? std::string("\302\247a") : ((local_inlined2_ms < 100LL) ? std::string("\302\247e") : ((local_inlined2_ms < 200LL) ? std::string("\302\2476") : std::string("\302\247c"))));
        feedback((((((std::string("") + mc_java::styled(std::string("PingCheck"), {std::string("\302\247b"), std::string("\302\247l")})) + mc_java::styled(std::string(" \302\273 "), {std::string("\302\2478")})) + mc_java::styled(target_player, {std::string("\302\247e")})) + mc_java::styled(std::string(": "), {std::string("\302\2477")})) + mc_java::styled((mc_java::str(local_inlined2_ms) + std::string(" ms")), {local_inlined3_color, std::string("\302\247l")})));
        complete();
        return;
    });
    commandsRegistered = true;
}

bool PingCheckMod::enable() {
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

LL_REGISTER_MOD(migrated::PingCheckMod, migrated::PingCheckMod::getInstance());
