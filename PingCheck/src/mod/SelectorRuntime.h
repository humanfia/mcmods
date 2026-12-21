#pragma once
#include <optional>
#ifdef COMPAT_LL_SDK
#include <ll/compat/selectors.hpp>
#else
#include <mc/legacy/ActorUniqueID.h>
#include <mc/server/commands/CommandPositionFloat.h>
#include <mc/server/commands/CommandSelector.h>
#include <mc/server/commands/CurrentCmdVersion.h>
#endif

namespace mc_java {
struct BlockPoint { long long x, y, z; };
struct VectorPoint { double x, y, z; };
#ifdef COMPAT_LL_SDK
using PlayerSelector = std::string;
using ActorSelector = std::string;
using BlockArgument = compat::selectors::Coordinates<true>;
using VectorArgument = compat::selectors::Coordinates<false>;
using RawVectorArgument = compat::selectors::Coordinates<false, false>;
using Selected = compat::selectors::Match;
template<bool Players, bool Single>
auto select(std::string const& raw, CommandOrigin const& origin) {
    return compat::selectors::resolve(raw, origin, Players, Single);
}
inline std::optional<BlockPoint> position(BlockArgument const& arg, CommandOrigin const& origin) {
    auto v = arg.position(origin);
    if (!v) return {};
    return BlockPoint{static_cast<long long>((*v)[0]), static_cast<long long>((*v)[1]),
                      static_cast<long long>((*v)[2])};
}
template<bool Center>
std::optional<VectorPoint> position(compat::selectors::Coordinates<false, Center> const& arg,
                                    CommandOrigin const& origin) {
    auto v = arg.position(origin);
    if (!v) return {};
    return VectorPoint{(*v)[0], (*v)[1], (*v)[2]};
}
#else
using PlayerSelector = CommandSelector<Player>;
using ActorSelector = CommandSelector<Actor>;
using BlockArgument = CommandPosition;
using VectorArgument = CommandPositionFloat;
using RawVectorArgument = CommandPositionFloat;
struct Selected {
    std::string id, name, type;
    double x, y, z, health;
};
struct Selection { std::vector<Selected> matches; std::string error; };
template<bool Players, bool Single, class T>
Selection select(CommandSelector<T> const& selector, CommandOrigin const& origin) {
    Selection result;
    for (Actor* actor : selector.results(origin)) {
        if (!actor) continue;
        auto* player = actor->isPlayer() ? static_cast<Player*>(actor) : nullptr;
        if (Players && !player)
            return {{}, "Only players may be affected by this command, but the provided selector includes entities"};
        auto const& pos = actor->getPosition();
        auto type = actor->getTypeName();
        if (type.starts_with("minecraft:")) type.erase(0, 10);
        result.matches.push_back({
            player ? player->getUuid().asString() : std::to_string(actor->getOrCreateUniqueID().rawID),
            player ? player->getRealName() : actor->getNameTag(), type, pos.x, pos.y, pos.z,
            static_cast<double>(actor->getHealth())});
    }
    if (result.matches.empty()) result.error = Players ? "No player was found" : "No entity was found";
    if (Single && result.matches.size() > 1) result.error = Players
        ? "Only one player is allowed, but the provided selector allows more than one"
        : "Only one entity is allowed, but the provided selector allows more than one";
    return result;
}
inline std::optional<BlockPoint> position(BlockArgument const& arg, CommandOrigin const& origin) {
    auto p = arg.getBlockPos(static_cast<int>(CurrentCmdVersion::Latest), origin, Vec3{});
    return BlockPoint{p.x, p.y, p.z};
}
inline std::optional<VectorPoint> position(VectorArgument const& arg, CommandOrigin const& origin) {
    auto p = arg.getPosition(static_cast<int>(CurrentCmdVersion::Latest), origin, Vec3{});
    return VectorPoint{p.x, p.y, p.z};
}
#endif
inline List names(std::vector<Selected> const& actors) {
    List result;
    for (auto const& actor : actors) result.push_back(actor.name);
    return result;
}
inline VectorPoint playerPoint(std::string const& key) {
    if (auto* player = findPlayer(key)) {
#ifdef COMPAT_LL_SDK
        auto const& p = *player;
#else
        auto const& p = player->getPosition();
#endif
        return {p.x, p.y, p.z};
    }
    return {};
}
} // namespace mc_java
