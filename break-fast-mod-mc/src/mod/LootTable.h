#pragma once
#include <algorithm>
#include <string>
#include <string_view>
#include <vector>

namespace mc_loot {
struct Stack {
    std::string item;
    int count;
};
using Drops = std::vector<Stack>;

inline std::string_view vanilla(std::string_view name) {
    if (name.starts_with("minecraft:")) name.remove_prefix(10);
    return name;
}

inline int tier(std::string_view tool) {
    auto name = vanilla(tool);
    if (!name.ends_with("_pickaxe")) return 0;
    name.remove_suffix(8);
    if (name == "wooden" || name == "golden") return 1;
    if (name == "stone") return 2;
    if (name == "iron") return 3;
    if (name == "diamond") return 4;
    if (name == "netherite") return 5;
    return 0;
}

struct Table {
    std::string_view block, item;
    int minimum;
    int base = 1, extra = 0;
    bool ore = false, additive = false;
};
// A deliberately bounded vanilla subset. Unlisted blocks keep native resource drops.
inline constexpr Table tables[] = {
    {"stone", "cobblestone", 1}, {"deepslate", "cobbled_deepslate", 1},
    {"cobblestone", "cobblestone", 1}, {"obsidian", "obsidian", 4},
    {"ancient_debris", "ancient_debris", 4}, {"netherite_block", "netherite_block", 4},
    {"diamond_block", "diamond_block", 3}, {"iron_block", "iron_block", 2},
    {"gold_block", "gold_block", 3}, {"glass", "", 0},
    {"coal_ore", "coal", 1, 1, 0, true}, {"iron_ore", "raw_iron", 2, 1, 0, true},
    {"copper_ore", "raw_copper", 2, 2, 3, true}, {"gold_ore", "raw_gold", 3, 1, 0, true},
    {"diamond_ore", "diamond", 3, 1, 0, true}, {"emerald_ore", "emerald", 3, 1, 0, true},
    {"lapis_ore", "lapis_lazuli", 2, 4, 5, true}, {"redstone_ore", "redstone", 3, 4, 1, true, true},
    {"nether_quartz_ore", "quartz", 1, 1, 0, true}, {"quartz_ore", "quartz", 1, 1, 0, true},
    {"nether_gold_ore", "gold_nugget", 1, 2, 4, true}
};
inline Table const* lookup(std::string_view id) {
    auto name = vanilla(id);
    if (name.starts_with("deepslate_") && name.ends_with("_ore")) name.remove_prefix(10);
    for (auto const& table : tables)
        if (name == table.block) return &table;
    return nullptr;
}
inline bool harvest(std::string_view block, std::string_view tool) {
    auto table = lookup(block);
    return !table || tier(tool) >= table->minimum;
}
template<class Roll>
Drops getDrops(std::string block, std::string_view tool, bool silk, int fortune, Roll&& roll) {
    if (block.empty() || vanilla(block) == "air" || !harvest(block, tool)) return {};
    auto table = lookup(block);
    if (block.find(':') == std::string::npos) block = "minecraft:" + block;
    if (!table || silk) return {{block, 1}};
    if (table->item.empty()) return {};
    int count = table->base + (table->extra ? roll(table->extra + 1) : 0);
    fortune = std::clamp(fortune, 0, 255);
    if (table->ore && fortune) {
        if (table->additive) count += roll(fortune + 1);
        else count *= 1 + (std::max)(0, roll(fortune + 2) - 1);
    }
    return {{"minecraft:" + std::string(table->item), count}};
}
} // namespace mc_loot
