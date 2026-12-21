#include "Reply.h"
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
#ifndef LL_COMPAT_HARNESS
#include <ll/api/memory/Hook.h>
#include <mc/network/packet/TextPacket.h>
#include <mc/server/ServerPlayer.h>
namespace migrated {
namespace {
std::function<void(Player&, Player&)> observeWhisper;
LL_TYPE_INSTANCE_HOOK(WhisperDelivery, ll::memory::HookPriority::Normal, ServerPlayer,
                      &ServerPlayer::$sendNetworkPacket, void, Packet& packet) {
    if (observeWhisper && packet.getId() == MinecraftPacketIds::Text) {
        auto const& text = static_cast<TextPacket const&>(packet);
        auto const* body = std::get_if<TextPacketPayload::AuthorAndMessage>(&text.mBody.get());
        if (body && body->mType == TextPacketType::Whisper) {
            // The receiving ServerPlayer is the resolved target, including
            // nested execute, random selectors and names with spaces.
            auto* sender = getLevel().findPlayer([&](Player const& candidate) {
                return text.mXuid->empty() ? candidate.getRealName() == *body->mAuthor
                                          : candidate.getXuid() == *text.mXuid;
            });
            if (sender) observeWhisper(*sender, *this);
        }
    }
    origin(packet);
}
} // namespace
} // namespace migrated
#endif
#include "ServerRuntime.h"

namespace migrated {
struct Parameters0 {
    CommandRawText message{};
#ifdef COMPAT_LL_SDK
    template<class Visitor> void visit([[maybe_unused]] Visitor&& v) {
        v("message", this->message);
    }
#endif
};

struct Parameters1 {
    mc_java::PlayerSelector recipient{};
    CommandRawText text{};
#ifdef COMPAT_LL_SDK
    template<class Visitor> void visit([[maybe_unused]] Visitor&& v) {
        v("recipient", this->recipient);
        v("text", this->text);
    }
#endif
};

struct Parameters2 {
    mc_java::PlayerSelector recipient{};
    CommandRawText text{};
#ifdef COMPAT_LL_SDK
    template<class Visitor> void visit([[maybe_unused]] Visitor&& v) {
        v("recipient", this->recipient);
        v("text", this->text);
    }
#endif
};

struct Parameters3 {
    mc_java::PlayerSelector recipient{};
    CommandRawText text{};
#ifdef COMPAT_LL_SDK
    template<class Visitor> void visit([[maybe_unused]] Visitor&& v) {
        v("recipient", this->recipient);
        v("text", this->text);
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

Reply& Reply::getInstance() {
    static Reply instance;
    return instance;
}

bool Reply::save() const {
    return ll::config::saveConfig(config, configPath);
}

bool Reply::reload() {
    bool current = ll::config::loadConfig(config, configPath);
    return current || save();
}

bool Reply::load() {
    configPath = self.getConfigDir() / "config.json";
    std::filesystem::create_directories(configPath.parent_path());
    return reload();
}

void Reply::removeListeners() {
    auto& bus = ll::event::EventBus::getInstance();
    for (auto const& listener : listeners) bus.removeListener(listener);
    listeners.clear();
}

bool Reply::track(ll::event::ListenerPtr const& listener) {
    if (!listener) {
        removeListeners();
        return false;
    }
    listeners.push_back(listener);
    return true;
}

static bool removeHooks() {
#ifndef LL_COMPAT_HARNESS
    if (observeWhisper && !WhisperDelivery::unhook()) return false;
    observeWhisper = {};
#endif
    return true;
}

bool Reply::disable() {
    if (!removeHooks()) return false;
    removeListeners();
    tasks.clear();
    commandsRegistered = false;
    return save();
}

void Reply::registerCommands() {
    if (commandsRegistered) return;
    auto& command0 = ll::command::CommandRegistrar::getServerInstance()
        .getOrCreateCommand(std::string("r"), std::string("Adds a command - /r <message> - so players can easily reply to the last person that whispered them."), CommandPermissionLevel::Any);
    command0.overload<Parameters0>().required("message").execute([this](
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
        [[maybe_unused]] std::string local_player = ctx_player;
        [[maybe_unused]] std::string local_playerUUID = ctx_uuid;
        if (static_cast<bool>((!mc_java::truth(state.lastMessageSender.contains(local_playerUUID))))) {
            feedback(std::string("No one to reply to."));
            complete();
            return;
        }
        [[maybe_unused]] std::string local_targetUUID = mc_java::get(state.lastMessageSender, local_playerUUID);
        [[maybe_unused]] bool has_local_targetUUID = state.lastMessageSender.contains(local_playerUUID);
        [[maybe_unused]] std::string local_targetPlayer = mc_java::nameByUuid(local_targetUUID);
        [[maybe_unused]] bool has_local_targetPlayer = !mc_java::nameByUuid(local_targetUUID).empty();
        if (static_cast<bool>((!has_local_targetPlayer))) {
            feedback(std::string("Player is not online."));
            complete();
            return;
        }
        [[maybe_unused]] std::string local_message = args.message.mText;
        [[maybe_unused]] std::string local_command = mc_java::format(std::string("/tell %s %s"), {local_targetPlayer, local_message});
        if (!mc_java::whisper(origin, local_targetPlayer, local_message, std::string("tell"))) { error("Private message failed"); return; }
        (void)(mc_java::put(state.lastMessageSender, local_targetUUID, local_playerUUID));
        complete();
        return;
    });
#ifdef LL_COMPAT_HARNESS
    auto& command1 = ll::command::CommandRegistrar::getServerInstance()
        .getOrCreateCommand(std::string("msg"), std::string("Adds a command - /r <message> - so players can easily reply to the last person that whispered them."), CommandPermissionLevel::Any);
    command1.overload<Parameters1>().required("recipient").required("text").execute([this](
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
        if (!origin.getEntity() || !origin.getEntity()->isPlayer()) return;
        if (args.recipient.starts_with("@")) {
            auto recipients = mc_java::select<true, false>(args.recipient, origin);
            if (!recipients.error.empty()) { error(recipients.error); return; }
            auto visit = [&](std::string const& target_recipient) {
                [[maybe_unused]] std::string local_sender = ctx_player;
                if (static_cast<bool>(true)) {
                    [[maybe_unused]] std::string local_target = target_recipient;
                    (void)(mc_java::put(state.lastMessageSender, mc_java::uuid(local_target), ctx_uuid));
                }
                mc_java::whisper(origin, target_recipient, args.text.mText);
                complete();
                return;
            };
            for (auto const& recipient : recipients.matches) visit(recipient.name);
            return;
        }
        auto selection_recipient = mc_java::select<true, true>(args.recipient, origin);
        if (!selection_recipient.error.empty()) { error(selection_recipient.error); return; }
        [[maybe_unused]] auto target_recipient = selection_recipient.matches.front().name;
        [[maybe_unused]] std::string local_sender = ctx_player;
        if (static_cast<bool>(true)) {
            [[maybe_unused]] std::string local_target = target_recipient;
            (void)(mc_java::put(state.lastMessageSender, mc_java::uuid(local_target), ctx_uuid));
        }
        mc_java::whisper(origin, target_recipient, args.text.mText);
        complete();
        return;
    });
#endif
#ifdef LL_COMPAT_HARNESS
    auto& command2 = ll::command::CommandRegistrar::getServerInstance()
        .getOrCreateCommand(std::string("tell"), std::string("Adds a command - /r <message> - so players can easily reply to the last person that whispered them."), CommandPermissionLevel::Any);
    command2.overload<Parameters2>().required("recipient").required("text").execute([this](
        [[maybe_unused]] CommandOrigin const& origin, CommandOutput& output,
        [[maybe_unused]] Parameters2 const& args) {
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
        if (!origin.getEntity() || !origin.getEntity()->isPlayer()) return;
        if (args.recipient.starts_with("@")) {
            auto recipients = mc_java::select<true, false>(args.recipient, origin);
            if (!recipients.error.empty()) { error(recipients.error); return; }
            auto visit = [&](std::string const& target_recipient) {
                [[maybe_unused]] std::string local_sender = ctx_player;
                if (static_cast<bool>(true)) {
                    [[maybe_unused]] std::string local_target = target_recipient;
                    (void)(mc_java::put(state.lastMessageSender, mc_java::uuid(local_target), ctx_uuid));
                }
                mc_java::whisper(origin, target_recipient, args.text.mText);
                complete();
                return;
            };
            for (auto const& recipient : recipients.matches) visit(recipient.name);
            return;
        }
        auto selection_recipient = mc_java::select<true, true>(args.recipient, origin);
        if (!selection_recipient.error.empty()) { error(selection_recipient.error); return; }
        [[maybe_unused]] auto target_recipient = selection_recipient.matches.front().name;
        [[maybe_unused]] std::string local_sender = ctx_player;
        if (static_cast<bool>(true)) {
            [[maybe_unused]] std::string local_target = target_recipient;
            (void)(mc_java::put(state.lastMessageSender, mc_java::uuid(local_target), ctx_uuid));
        }
        mc_java::whisper(origin, target_recipient, args.text.mText);
        complete();
        return;
    });
#endif
#ifdef LL_COMPAT_HARNESS
    auto& command3 = ll::command::CommandRegistrar::getServerInstance()
        .getOrCreateCommand(std::string("w"), std::string("Adds a command - /r <message> - so players can easily reply to the last person that whispered them."), CommandPermissionLevel::Any);
    command3.overload<Parameters3>().required("recipient").required("text").execute([this](
        [[maybe_unused]] CommandOrigin const& origin, CommandOutput& output,
        [[maybe_unused]] Parameters3 const& args) {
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
        if (!origin.getEntity() || !origin.getEntity()->isPlayer()) return;
        if (args.recipient.starts_with("@")) {
            auto recipients = mc_java::select<true, false>(args.recipient, origin);
            if (!recipients.error.empty()) { error(recipients.error); return; }
            auto visit = [&](std::string const& target_recipient) {
                [[maybe_unused]] std::string local_sender = ctx_player;
                if (static_cast<bool>(true)) {
                    [[maybe_unused]] std::string local_target = target_recipient;
                    (void)(mc_java::put(state.lastMessageSender, mc_java::uuid(local_target), ctx_uuid));
                }
                mc_java::whisper(origin, target_recipient, args.text.mText);
                complete();
                return;
            };
            for (auto const& recipient : recipients.matches) visit(recipient.name);
            return;
        }
        auto selection_recipient = mc_java::select<true, true>(args.recipient, origin);
        if (!selection_recipient.error.empty()) { error(selection_recipient.error); return; }
        [[maybe_unused]] auto target_recipient = selection_recipient.matches.front().name;
        [[maybe_unused]] std::string local_sender = ctx_player;
        if (static_cast<bool>(true)) {
            [[maybe_unused]] std::string local_target = target_recipient;
            (void)(mc_java::put(state.lastMessageSender, mc_java::uuid(local_target), ctx_uuid));
        }
        mc_java::whisper(origin, target_recipient, args.text.mText);
        complete();
        return;
    });
#endif
    commandsRegistered = true;
}

bool Reply::enable() {
    if (commandsRegistered || !listeners.empty()) return true;
#ifndef COMPAT_LL_SDK
    if (!ll::service::getCommandRegistry()) {
        using Ready = ll::event::ServerCommandRegisterEvent;
        if (!track(ll::event::EventBus::getInstance().emplaceListener<Ready>(
            [this](Ready&) { registerCommands(); }))) return false;
    }
#endif
#ifndef LL_COMPAT_HARNESS
    if (WhisperDelivery::hook() != 0) {
        removeListeners();
        return false;
    }
    observeWhisper = [this](Player& sender, Player& peer) {
        struct { std::string recipient; } args{peer.getRealName()};
        [[maybe_unused]] auto ctx_player = sender.getRealName();
        [[maybe_unused]] auto ctx_uuid = sender.getUuid().asString();
        [[maybe_unused]] auto ctx_permission = static_cast<long long>(sender.getCommandPermissionLevel());
        [[maybe_unused]] std::string local_sender = ctx_player;
        if (static_cast<bool>(true)) {
            [[maybe_unused]] std::string local_target = args.recipient;
            (void)(mc_java::put(state.lastMessageSender, mc_java::uuid(local_target), ctx_uuid));
        }
    };
#endif
#ifndef COMPAT_LL_SDK
    if (ll::service::getCommandRegistry())
#endif
        registerCommands();
    return true;
}
} // namespace migrated

LL_REGISTER_MOD(migrated::Reply, migrated::Reply::getInstance());
