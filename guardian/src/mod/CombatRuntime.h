#pragma once
#ifdef COMPAT_LL_SDK
#include <ll/compat/combat_loot.hpp>
#else
#include <ll/api/memory/Hook.h>
#include <mc/world/actor/ActorDamageSource.h>
#include <mc/world/actor/Mob.h>
#include <mc/entity/utilities/KnockbackParameters.h>
#include <mc/world/actor/ActorHurtResult.h>
#include <mc/world/level/Explosion.h>
#include <functional>
namespace mc_combat {
struct KnockbackEvent {
    Actor& actor;
    bool cancelled{};
    Actor& self() const { return actor; }
    void cancel() { cancelled = true; }
};
inline std::function<void(KnockbackEvent&)> onKnockback;
inline unsigned installed{};
inline bool explosive(ActorDamageSource const& source) {
    using Cause = SharedTypes::Legacy::ActorDamageCause;
    return source.mCause == Cause::EntityExplosion || source.mCause == Cause::BlockExplosion;
}

inline migrated::Config const* settings{};
inline bool protectedActor(Actor& actor) {
    if (!settings) return false;
    auto const& cfg = *settings;
    auto const& spawn = actor.getLevel().getDefaultSpawn();
    auto const& p = actor.getPosition();
    double dx = p.x - (spawn.x + 0.5);
    double dy = p.y - (spawn.y + 0.5);
    double dz = p.z - (spawn.z + 0.5);
    if (cfg.protectExplosions) {
        double r = static_cast<double>(cfg.protectionRadius);
        if (dx*dx + dy*dy + dz*dz <= r*r) return true;
    }
    return false;
}
// Keep nested explosions scoped to this server thread. A damage source test alone
// cannot guard a separate knockback call, which receives no ActorDamageSource.
inline thread_local unsigned blastDepth{};
LL_TYPE_INSTANCE_HOOK(BlastScope, ll::memory::HookPriority::Normal, Explosion, &Explosion::explode,
                      bool, IRandom& random) {
    struct Scope {
        Scope() { ++blastDepth; }
        ~Scope() { --blastDepth; }
    } scope;
    return origin(random);
}
LL_TYPE_INSTANCE_HOOK(BlastHurt, ll::memory::HookPriority::High, Actor, &Actor::hurt,
                      ActorHurtResult, ActorDamageSource const& source, float damage,
                      HurtParameters const& parameters) {
    // A default NotHurt result also leaves mShouldAllowKnockback false.
    if (explosive(source) && protectedActor(*this)) return {};
    return origin(source, damage, parameters);
}

LL_TYPE_INSTANCE_HOOK(Knockback, ll::memory::HookPriority::Normal, Mob, &Mob::$knockback,
                      void, Actor* source, float damage, float xd, float zd,
                      KnockbackParameters const& parameters) {
    if (blastDepth && protectedActor(*this)) return;
    KnockbackEvent event{*this};
    if (onKnockback) onKnockback(event);
    if (!event.cancelled) origin(source, damage, xd, zd, parameters);
}
} // namespace mc_combat
#endif
