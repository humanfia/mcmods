#include "Guardian.h"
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
#ifdef LL_COMPAT_HARNESS
#include <compat/explosion.h>
#endif
#ifndef LL_COMPAT_HARNESS
#include <ll/api/memory/Hook.h>
#include <mc/world/events/BlockEventCoordinator.h>
#include <type_traits>
#include <unordered_set>
namespace migrated {
namespace {
using MutableRef = EventRef<MutableBlockGameplayEvent<CoordinatorResult>>;
using SendMutable = CoordinatorResult (BlockEventCoordinator::*)(MutableRef);
Config const* blastConfig = nullptr;
LL_TYPE_INSTANCE_HOOK(BlastFilter, ll::memory::HookPriority::Normal, BlockEventCoordinator,
                      static_cast<SendMutable>(&BlockEventCoordinator::sendEvent),
                      CoordinatorResult, MutableRef ref) {
    auto result = origin(ref);
    // EventRef copies refer to the same mutable event. Filter after other handlers
    // have finished but before control returns to the explosion's block consumer.
    ref.get().visit([](auto& item) {
        auto& event = item.value();
        if constexpr (std::is_same_v<decltype(event), ExplosionStartedEvent&>) {
            if (!blastConfig) return;
            auto const& cfg = *blastConfig;
            auto level = ll::service::getLevel();
            if (!level) return;
            auto const& spawn = level->getDefaultSpawn();
            if (cfg.protectExplosions) {
                double radius = static_cast<double>(cfg.protectionRadius);
                std::erase_if(event.mBlocks.get(), [&](BlockPos const& p) {
                    // Both block and spawn are block centers; the half offsets cancel.
                    double dx = static_cast<double>(p.x) - spawn.x;
                    double dy = static_cast<double>(p.y) - spawn.y;
                    double dz = static_cast<double>(p.z) - spawn.z;
                    return dx*dx + dy*dy + dz*dz <= radius*radius;
                });
            }
        }
    });
    return result;
}
} // namespace
} // namespace migrated
#endif
#include "CombatRuntime.h"
#include <ll/api/event/player/PlayerAttackEvent.h>
#include "ServerRuntime.h"

namespace migrated {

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

Guardian& Guardian::getInstance() {
    static Guardian instance;
    return instance;
}

bool Guardian::save() const {
    return ll::config::saveConfig(config, configPath);
}

bool Guardian::reload() {
    bool current = ll::config::loadConfig(config, configPath);
    if (config.protectionRadius < 0LL) config.protectionRadius = 0LL;
    if (config.protectionRadius > 1000000LL) config.protectionRadius = 1000000LL;
    return current || save();
}

bool Guardian::load() {
    configPath = self.getConfigDir() / "config.json";
    std::filesystem::create_directories(configPath.parent_path());
    return reload();
}

void Guardian::removeListeners() {
    auto& bus = ll::event::EventBus::getInstance();
    for (auto const& listener : listeners) bus.removeListener(listener);
    listeners.clear();
}

bool Guardian::track(ll::event::ListenerPtr const& listener) {
    if (!listener) {
        removeListeners();
        return false;
    }
    listeners.push_back(listener);
    return true;
}

static bool removeHooks() {
#ifndef COMPAT_LL_SDK
    if (mc_combat::installed == 3) {
        if (!mc_combat::BlastScope::unhook()) return false;
        --mc_combat::installed;
    }
    if (mc_combat::installed == 2) {
        if (!mc_combat::BlastHurt::unhook()) return false;
        --mc_combat::installed;
    }
    if (mc_combat::installed == 1) {
        if (!mc_combat::Knockback::unhook()) return false;
        --mc_combat::installed;
    }
    mc_combat::settings = nullptr;
#endif
#ifndef LL_COMPAT_HARNESS
    if (blastConfig && !BlastFilter::unhook()) return false;
    blastConfig = nullptr;
#endif

    return true;
}

bool Guardian::disable() {
    if (!removeHooks()) return false;
    removeListeners();
    tasks.clear();
    commandsRegistered = false;
    return save();
}

void Guardian::registerCommands() {
    if (commandsRegistered) return;

    commandsRegistered = true;
}

bool Guardian::enable() {
    if (commandsRegistered || !listeners.empty()) return true;
    if (!track(ll::event::EventBus::getInstance().emplaceListener<ll::event::PlayerAttackEvent>(
        [this](ll::event::PlayerAttackEvent& event) {
            if (!config.protectPvP || !event.target().isPlayer()) return;
#ifdef LL_COMPAT_HARNESS
            auto const& ctx = compat::context();
            BlockPos spawn{ctx.spawnX, ctx.spawnY, ctx.spawnZ};
#else
            auto level = ll::service::getLevel();
            if (!level) return;
            auto const& spawn = level->getDefaultSpawn();
#endif
            double radius = static_cast<double>(config.protectionRadius);
            auto inside = [&](double x, double y, double z) {
                double dx = x - (spawn.x + 0.5);
                double dy = y - (spawn.y + 0.5);
                double dz = z - (spawn.z + 0.5);
                return dx*dx + dy*dy + dz*dz <= radius*radius;
            };
#ifdef LL_COMPAT_HARNESS
            auto const& p = event.self();
#else
            auto const& p = event.self().getPosition();
#endif
            if (inside(p.x, p.y, p.z)) event.cancel();
        }))) return false;
#ifdef LL_COMPAT_HARNESS
    if (!track(ll::event::EventBus::getInstance().emplaceListener<ll::event::ExplosionBlockEvent>(
        [this](ll::event::ExplosionBlockEvent& event) {
            if (!config.protectExplosions) return;
#ifdef LL_COMPAT_HARNESS
            auto const& ctx = compat::context();
            BlockPos spawn{ctx.spawnX, ctx.spawnY, ctx.spawnZ};
#else
            auto level = ll::service::getLevel();
            if (!level) return;
            auto const& spawn = level->getDefaultSpawn();
#endif
            double radius = static_cast<double>(config.protectionRadius);
            auto inside = [&](double x, double y, double z) {
                double dx = x - (spawn.x + 0.5);
                double dy = y - (spawn.y + 0.5);
                double dz = z - (spawn.z + 0.5);
                return dx*dx + dy*dy + dz*dz <= radius*radius;
            };
            event.removeBlocks(inside);
            event.removeEntities(inside);
        }))) return false;
    if (!track(ll::event::EventBus::getInstance().emplaceListener<mc_combat::BlastHit>(
        [this](mc_combat::BlastHit& event) {
            if (!config.protectExplosions) return;
#ifdef LL_COMPAT_HARNESS
            auto const& ctx = compat::context();
            BlockPos spawn{ctx.spawnX, ctx.spawnY, ctx.spawnZ};
#else
            auto level = ll::service::getLevel();
            if (!level) return;
            auto const& spawn = level->getDefaultSpawn();
#endif
            double radius = static_cast<double>(config.protectionRadius);
            auto inside = [&](double x, double y, double z) {
                double dx = x - (spawn.x + 0.5);
                double dy = y - (spawn.y + 0.5);
                double dz = z - (spawn.z + 0.5);
                return dx*dx + dy*dy + dz*dz <= radius*radius;
            };
            if (inside(event.x, event.y, event.z)) event.cancel();
        }))) return false;
#endif
#ifndef LL_COMPAT_HARNESS
    if (blastConfig) return true;
    if (BlastFilter::hook() != 0) {
        removeListeners();
        return false;
    }
    blastConfig = &config;
#endif
#ifndef COMPAT_LL_SDK
    if (mc_combat::installed) return mc_combat::installed == 3;
    if (mc_combat::Knockback::hook() != 0) {
        removeHooks();
        removeListeners();
        return false;
    }
    ++mc_combat::installed;
    if (mc_combat::BlastHurt::hook() != 0) {
        removeHooks();
        removeListeners();
        return false;
    }
    ++mc_combat::installed;
    if (mc_combat::BlastScope::hook() != 0) {
        removeHooks();
        removeListeners();
        return false;
    }
    ++mc_combat::installed;
    mc_combat::settings = &config;
#endif
    return true;
}
} // namespace migrated

LL_REGISTER_MOD(migrated::Guardian, migrated::Guardian::getInstance());
