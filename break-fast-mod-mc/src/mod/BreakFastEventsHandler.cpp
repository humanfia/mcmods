#include "BreakFastEventsHandler.h"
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
#include "BlockRuntime.h"
#include <ll/api/event/player/PlayerDestroyBlockEvent.h>
#include <ll/api/event/player/PlayerDisconnectEvent.h>
#include <ll/api/event/player/PlayerJoinEvent.h>
#include "ServerRuntime.h"

namespace migrated {
struct Parameters0 {
#ifdef COMPAT_LL_SDK
    template<class Visitor> void visit([[maybe_unused]] Visitor&& v) {
    }
#endif
};

struct Parameters1 {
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

BreakFastEventsHandler& BreakFastEventsHandler::getInstance() {
    static BreakFastEventsHandler instance;
    return instance;
}

bool BreakFastEventsHandler::save() const {
    return ll::config::saveConfig(config, configPath);
}

bool BreakFastEventsHandler::reload() {
    bool current = ll::config::loadConfig(config, configPath);
    if (config.maxBlocks < 1LL) config.maxBlocks = 1LL;
    if (config.maxBlocks > 10LL) config.maxBlocks = 10LL;
    return current || save();
}

bool BreakFastEventsHandler::load() {
    configPath = self.getConfigDir() / "config.json";
    std::filesystem::create_directories(configPath.parent_path());
    return reload();
}

void BreakFastEventsHandler::removeListeners() {
    auto& bus = ll::event::EventBus::getInstance();
    for (auto const& listener : listeners) bus.removeListener(listener);
    listeners.clear();
}

bool BreakFastEventsHandler::track(ll::event::ListenerPtr const& listener) {
    if (!listener) {
        removeListeners();
        return false;
    }
    listeners.push_back(listener);
    return true;
}

bool BreakFastEventsHandler::disable() {
    removeListeners();
    tasks.clear();
    commandsRegistered = false;
    return save();
}

void BreakFastEventsHandler::registerCommands() {
    if (commandsRegistered) return;
    auto& command0 = ll::command::CommandRegistrar::getServerInstance()
        .getOrCreateCommand(std::string("bf"), std::string("Mod para minar en 3x3 m\303\241s r\303\241pido con un comando para activarlo o desactivarlo."), CommandPermissionLevel::Any);
    command0.overload<Parameters0>().text(std::string("enable")).execute([this](
        [[maybe_unused]] CommandOrigin const& origin, CommandOutput& output,
        [[maybe_unused]] Parameters0 const& args) {
        (void)this;
        #ifndef COMPAT_LL_SDK
        auto* actor = origin.getEntity();
        auto* player = actor && actor->isPlayer() ? static_cast<Player*>(actor) : nullptr;
        #endif
        [[maybe_unused]] std::string ctx_player = origin.getName();
        [[maybe_unused]] std::string ctx_uuid = ctx_player;
        #ifdef COMPAT_LL_SDK
        if (!compat::context().uuid.empty()) ctx_uuid = compat::context().uuid;
        #else
        if (player) {
            auto uuid = player->getUuid().asString();
            if (!uuid.empty()) ctx_uuid = uuid;
        }
        #endif
        bool hasOutput = false;
        [[maybe_unused]] auto feedback = [&](std::string const& s) { hasOutput = true; output.success(s); };
        [[maybe_unused]] auto error = [&](std::string const& s) { hasOutput = true; output.error(s); };
        [[maybe_unused]] auto complete = [&] { if (!hasOutput) output.success(""); };
        [[maybe_unused]] auto cancel = [&] { error("Cancelled"); };
        if (!origin.getEntity() || !origin.getEntity()->isPlayer()) { error("Player required"); return; }
        (void)(mc_java::put(state.PLAYERS, ctx_uuid, static_cast<long long>(true)));
        feedback(state.PLAYER_OUTPUT_COMMAND_ACTIVATION);
        complete();
        return;
    });
    command0.overload<Parameters1>().text(std::string("disable")).execute([this](
        [[maybe_unused]] CommandOrigin const& origin, CommandOutput& output,
        [[maybe_unused]] Parameters1 const& args) {
        (void)this;
        #ifndef COMPAT_LL_SDK
        auto* actor = origin.getEntity();
        auto* player = actor && actor->isPlayer() ? static_cast<Player*>(actor) : nullptr;
        #endif
        [[maybe_unused]] std::string ctx_player = origin.getName();
        [[maybe_unused]] std::string ctx_uuid = ctx_player;
        #ifdef COMPAT_LL_SDK
        if (!compat::context().uuid.empty()) ctx_uuid = compat::context().uuid;
        #else
        if (player) {
            auto uuid = player->getUuid().asString();
            if (!uuid.empty()) ctx_uuid = uuid;
        }
        #endif
        bool hasOutput = false;
        [[maybe_unused]] auto feedback = [&](std::string const& s) { hasOutput = true; output.success(s); };
        [[maybe_unused]] auto error = [&](std::string const& s) { hasOutput = true; output.error(s); };
        [[maybe_unused]] auto complete = [&] { if (!hasOutput) output.success(""); };
        [[maybe_unused]] auto cancel = [&] { error("Cancelled"); };
        if (!origin.getEntity() || !origin.getEntity()->isPlayer()) { error("Player required"); return; }
        (void)(mc_java::put(state.PLAYERS, ctx_uuid, static_cast<long long>(false)));
        feedback(state.PLAYER_OUTPUT_COMMAND_DEACTIVATION);
        complete();
        return;
    });
    commandsRegistered = true;
}

bool BreakFastEventsHandler::enable() {
    if (commandsRegistered || !listeners.empty()) return true;
    if (!track(ll::event::EventBus::getInstance().emplaceListener<ll::event::PlayerJoinEvent>(
        [this]([[maybe_unused]] ll::event::PlayerJoinEvent& event) {
            (void)this;
            [[maybe_unused]] Player* player = &event.self();
            [[maybe_unused]] std::string ctx_player = player ? player->getRealName() : "";
            [[maybe_unused]] std::string ctx_uuid = ctx_player;
            #ifdef COMPAT_LL_SDK
            if (!compat::context().uuid.empty()) ctx_uuid = compat::context().uuid;
            #else
            if (player) {
                auto uuid = player->getUuid().asString();
                if (!uuid.empty()) ctx_uuid = uuid;
            }
            #endif
            [[maybe_unused]] auto cancel = [&] { event.cancel(); };
            [[maybe_unused]] auto feedback = [&](std::string const& s) { if (player) player->sendMessage(s); };
            [[maybe_unused]] auto error = feedback;
            (void)(mc_java::put(state.PLAYERS, ctx_uuid, static_cast<long long>(false)));
            feedback(state.PLAYER_OUTPUT_COMMAND_DEACTIVATION);
        }))) return false;
    if (!track(ll::event::EventBus::getInstance().emplaceListener<ll::event::PlayerDisconnectEvent>(
        [this]([[maybe_unused]] ll::event::PlayerDisconnectEvent& event) {
            (void)this;
            [[maybe_unused]] Player* player = &event.self();
            [[maybe_unused]] std::string ctx_player = player ? player->getRealName() : "";
            [[maybe_unused]] std::string ctx_uuid = ctx_player;
            #ifdef COMPAT_LL_SDK
            if (!compat::context().uuid.empty()) ctx_uuid = compat::context().uuid;
            #else
            if (player) {
                auto uuid = player->getUuid().asString();
                if (!uuid.empty()) ctx_uuid = uuid;
            }
            #endif
            [[maybe_unused]] auto cancel = [] {};
            [[maybe_unused]] auto feedback = [&](std::string const& s) { if (player) player->sendMessage(s); };
            [[maybe_unused]] auto error = feedback;
            (void)(mc_java::put(state.PLAYERS, ctx_uuid, static_cast<long long>(false)));
            feedback(state.PLAYER_OUTPUT_COMMAND_DEACTIVATION);
        }))) return false;
    if (!track(ll::event::EventBus::getInstance().emplaceListener<ll::event::PlayerDestroyBlockEvent>(
        [this]([[maybe_unused]] ll::event::PlayerDestroyBlockEvent& event) {
            (void)this;
            [[maybe_unused]] Player* player = &event.self();
            [[maybe_unused]] std::string ctx_player = player ? player->getRealName() : "";
            [[maybe_unused]] std::string ctx_event = std::string("break");
            [[maybe_unused]] std::string ctx_uuid = ctx_player;
            #ifdef COMPAT_LL_SDK
            if (!compat::context().uuid.empty()) ctx_uuid = compat::context().uuid;
            #else
            if (player) {
                auto uuid = player->getUuid().asString();
                if (!uuid.empty()) ctx_uuid = uuid;
            }
            #endif
            [[maybe_unused]] auto cancel = [&] { event.cancel(); };
            [[maybe_unused]] auto feedback = [&](std::string const& s) { if (player) player->sendMessage(s); };
            [[maybe_unused]] auto error = feedback;
            if (event.isCancelled() || mc_blocks::active) return;
            mc_blocks::Edit edit(event.self(), event.pos());
            [&] {
                if (static_cast<bool>(false)) {
                    return;
                }
                [[maybe_unused]] std::string local_inlined2_player = ctx_player;
                if (static_cast<bool>((!mc_java::truth(static_cast<bool>(mc_java::get(state.PLAYERS, ctx_uuid, static_cast<long long>(false))))))) {
                    return;
                }
                [[maybe_unused]] std::string local_inlined3_heldItem = edit.tool();
                if (static_cast<bool>((config.onlyWithTools && (!mc_java::truth((edit.canDig(local_inlined3_heldItem, std::string("pickaxe")) || edit.canDig(local_inlined3_heldItem, std::string("shovel")))))))) {
                    return;
                }
                [[maybe_unused]] std::string local_inlined3_level = ctx_event;
                [[maybe_unused]] auto local_inlined3_center = edit.center;
                [[maybe_unused]] std::string local_inlined3_direction = edit.axis();
                [[maybe_unused]] long long local_inlined3_maxBlocks = config.maxBlocks;
                if (static_cast<bool>(((local_inlined3_maxBlocks < 1LL) || (local_inlined3_maxBlocks > 10LL)))) {
                    local_inlined3_maxBlocks = 3LL;
                }
                [[maybe_unused]] long long local_inlined3_half = mc_java::divide(local_inlined3_maxBlocks, 2LL, false);
                {
                [[maybe_unused]] long long local_inlined3_dx = static_cast<long long>(static_cast<unsigned long long>(0LL) - static_cast<unsigned long long>(local_inlined3_half));
                for (; (local_inlined3_dx <= local_inlined3_half); ++local_inlined3_dx) {
                    if (!edit.advance() || local_inlined3_dx == (std::numeric_limits<long long>::max)()) return;
                    {
                    [[maybe_unused]] long long local_inlined3_dy = static_cast<long long>(static_cast<unsigned long long>(0LL) - static_cast<unsigned long long>(local_inlined3_half));
                    for (; (local_inlined3_dy <= local_inlined3_half); ++local_inlined3_dy) {
                        if (!edit.advance() || local_inlined3_dy == (std::numeric_limits<long long>::max)()) return;
                        {
                        [[maybe_unused]] long long local_inlined3_dz = static_cast<long long>(static_cast<unsigned long long>(0LL) - static_cast<unsigned long long>(local_inlined3_half));
                        for (; (local_inlined3_dz <= local_inlined3_half); ++local_inlined3_dz) {
                            if (!edit.advance() || local_inlined3_dz == (std::numeric_limits<long long>::max)()) return;
                            [[maybe_unused]] auto local_inlined4_offsetPos = ((local_inlined3_direction == std::string("Y")) ? mc_blocks::move(local_inlined3_center, local_inlined3_dx, local_inlined3_dy, local_inlined3_dz) : ((local_inlined3_direction == std::string("Z")) ? mc_blocks::move(local_inlined3_center, local_inlined3_dx, local_inlined3_dy, 0LL) : ((local_inlined3_direction == std::string("X")) ? mc_blocks::move(local_inlined3_center, 0LL, local_inlined3_dy, local_inlined3_dz) : local_inlined3_center)));
                            if (static_cast<bool>((!mc_java::truth((local_inlined4_offsetPos == local_inlined3_center))))) {
                                [&] {
                                    [[maybe_unused]] auto local_inlined5_state = edit.read(local_inlined4_offsetPos);
                                    if (static_cast<bool>((local_inlined5_state.air() || (local_inlined5_state.speed < 0LL)))) {
                                        return;
                                    }
                                    if (!event.isCancelled()) edit.destroy(local_inlined4_offsetPos, true);
                                }();
                            }
                        }
                        }
                    }
                    }
                }
                }
            }();
        }))) return false;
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

LL_REGISTER_MOD(migrated::BreakFastEventsHandler, migrated::BreakFastEventsHandler::getInstance());
