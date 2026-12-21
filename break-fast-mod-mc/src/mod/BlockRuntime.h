#include <array>
#include <deque>
#include <set>
#include <limits>
#ifdef COMPAT_LL_SDK
#include <ll/compat/combat_loot.hpp>
#else
#include "LootTable.h"
#include <mc/util/Random.h>
#include <mc/world/item/Item.h>
#include <mc/world/item/ItemStack.h>
#include <mc/world/item/VanillaItemTags.h>
#include <mc/world/item/enchanting/EnchantUtils.h>
#include <mc/world/level/Spawner.h>
#include <mc/world/level/BlockSource.h>
#include <mc/world/level/dimension/Dimension.h>
#include <mc/world/level/block/components/BlockComponentDirectData.h>
#include <mc/world/level/block/Block.h>
#include <mc/world/level/BlockDestroySound.h>
#include <mc/world/level/block/BlockChangeContext.h>
#endif

namespace mc_blocks {
using Pos = std::array<int, 3>;
using Queue = std::deque<Pos>;
using Visited = std::set<Pos>;
inline constexpr Pos directions[] = {
    {0,-1,0}, {0,1,0}, {0,0,-1}, {0,0,1}, {-1,0,0}, {1,0,0}
};
inline Pos take(Queue& queue) {
    if (queue.empty()) return {};
    auto point = queue.front();
    queue.pop_front();
    return point;
}
inline Pos move(Pos p, long long x, long long y, long long z) {
    // Wrapping integer arithmetic as in Java BlockPos.
    return {int(unsigned(p[0]) + unsigned(x)), int(unsigned(p[1]) + unsigned(y)),
            int(unsigned(p[2]) + unsigned(z))};
}
inline Pos move(Pos p, Pos step) { return move(p, step[0], step[1], step[2]); }
struct State {
    std::string id;
    double speed{};
    bool air() const { return id.empty() || id == "air" || id == "minecraft:air"; }
    bool operator==(State const& other) const { return id == other.id; }
};
inline thread_local bool active = false;
struct Edit {
    [[maybe_unused]] Player& player;
    Pos center;
    unsigned budget = 65536;
    Visited destroyed;
    Edit(Player& p, BlockPos const& pos) : player(p), center{pos.x, pos.y, pos.z} { active = true; }
    ~Edit() { active = false; }
    bool advance() { return budget && --budget > 0; }
    std::string axis() const {
#ifdef COMPAT_LL_SDK
        return compat::blockTrace.axis == 0 ? "X" : "Z";
#else
        // Entity.getDirection uses Direction.fromYRot, independent of pitch.
        double quarter = std::floor(player.getRotation().y / 90.0 + 0.5);
        return std::fmod(quarter, 2.0) == 0 ? "Z" : "X";
#endif
    }
    bool canDig(std::string const& item, std::string const& action) const {
#ifdef COMPAT_LL_SDK
        // Harness inputs can be a category or an exact vanilla item ID.
        if (item == action) return true;
        for (auto tier : {"wooden", "stone", "copper", "iron", "golden", "diamond", "netherite"}) {
            auto id = std::string(tier) + "_" + action;
            if (item == id || item == "minecraft:" + id) return true;
        }
        return false;
#else
        auto const& stack = player.getSelectedItem();
        auto const* type = stack.mItem.get();
        if (!type || stack.isNull() || item != stack.getTypeName()) return false;
        if (action == "pickaxe") return type->hasTag(VanillaItemTags::Pickaxe());
        if (action == "shovel") return type->hasTag(VanillaItemTags::Shovel());
        if (action == "hoe") return type->hasTag(VanillaItemTags::Hoe());
        if (action == "axe") return type->hasTag(HashedString("minecraft:is_axe"));
        return false;
#endif
    }
    bool sneaking() const {
#ifdef COMPAT_LL_SDK
        return compat::blockTrace.sneaking;
#else
        return player.isSneaking();
#endif
    }
    std::string tool() const {
#ifdef COMPAT_LL_SDK
        return compat::blockTrace.tool;
#else
        return player.getSelectedItem().getTypeName();
#endif
    }
    State read(Pos const& p) const {
#ifdef COMPAT_LL_SDK
        auto& trace = compat::blockTrace;
        auto& cells = trace.dimensions[trace.world];
        if (auto it = cells.find(p); it != cells.end()) {
            auto id = it->second.type;
            if (!id.empty() && id.find(':') == std::string::npos) id = "minecraft:" + id;
            return {id, it->second.speed};
        }
        return {};
#else
        auto const& block = player.getDimension().getBlockSourceFromMainChunkSource().getBlock(BlockPos{p[0], p[1], p[2]});
        if (block.isAir()) return {};
        return {block.getTypeName(), block.mDirectData->mDestroySpeed};
#endif
    }
    void wear(long long amount) {
#ifdef COMPAT_LL_SDK
        compat::mining.hurtAndBreak(amount);
#else
        if (amount <= 0 || amount > 65536 || player.isCreative()) return;
        ItemStack stack(player.getSelectedItem());
        if (stack.isNull() || !stack.isDamageableItem()) return;
        // Bedrock applies Unbreaking and consumes the stack on the breaking hit.
        stack.hurtAndBreak(static_cast<int>(amount), &player);
        player.setSelectedItem(stack);
#endif
    }
    mc_loot::Drops drops(std::string const& id, bool selected) const {
#ifdef COMPAT_LL_SDK
        if (selected) return compat::mining.drops(id);
        return mc_loot::getDrops(id, "", false, 0, [](int) { return 0; });
#else
        auto const& stack = player.getSelectedItem();
        auto enchant = [&](Enchant::Type type) {
            return selected && !stack.isNull() ? EnchantUtils::getEnchantLevel(type, stack) : 0;
        };
        return mc_loot::getDrops(id, selected ? tool() : "", enchant(Enchant::Type::SilkTouch) > 0,
            enchant(Enchant::Type::Fortune), [&](int bound) { return player.getRandom().nextInt(bound); });
#endif
    }
    void spawn(Pos const& p, mc_loot::Stack const& item) {
#ifdef COMPAT_LL_SDK
        compat::mining.spawn(p, item);
#else
        auto& region = player.getDimension().getBlockSourceFromMainChunkSource();
        Vec3 at{p[0]+0.5f, p[1]+0.5f, p[2]+0.5f};
        for (int n = item.count; n > 0; n -= 64) {
            ItemStack stack;
            stack.reinit(std::string_view(item.item), (std::min)(n, 64), 0);
            if (!stack.isNull()) player.getLevel().getSpawner().spawnItem(region, stack, &player, at, 10);
        }
#endif
    }
    void destroy(Pos const& p, bool drop) {
        if (p == center || destroyed.contains(p)) return;
        auto state = read(p);
        if (state.air() || state.speed < 0) return;
#ifdef COMPAT_LL_SDK
        bool settle = drop && !compat::mining.creative;
        bool ok = compat::blockTrace.destroy(p);
#else
        bool settle = drop && !player.isCreative() && mc_loot::lookup(state.id);
        bool ok = player.getLevel().destroyBlock(player.getDimension().getBlockSourceFromMainChunkSource(),
            BlockPos{p[0], p[1], p[2]}, drop && !settle && !player.isCreative(),
            BlockChangeContext{}, BlockDestroySound::Play);
#endif
        if (!ok) return;
        destroyed.insert(p);
        if (settle) for (auto const& item : drops(state.id, true)) spawn(p, item);
    }
};
} // namespace mc_blocks
