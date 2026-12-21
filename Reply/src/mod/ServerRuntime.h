#pragma once
#include <string_view>
#include <optional>
namespace mc_java {
inline List players() {
    List names;
    auto collect = [&](Player& p) { names.push_back(p.getRealName()); return true; };
#ifdef LL_COMPAT_HARNESS
    compat::forEachPlayer(collect);
#else
    if (auto level = ll::service::getLevel()) level->forEachPlayer(collect);
#endif
    return names;
}
inline Player* findPlayer(std::string const& key) {
    if (key.empty()) return nullptr;
#ifdef LL_COMPAT_HARNESS
    return compat::findPlayer(key);
#else
    if (auto level = ll::service::getLevel()) {
        if (auto* p = level->getPlayer(key); p && p->getRealName() == key) return p;
        return level->findPlayer([&](Player const& p) {
            return p.getRealName() == key || p.getUuid().asString() == key;
        });
    }
    return nullptr;
#endif
}
// A literal selector matches a connected profile name. Opaque harness
// account keys must not be mistaken for player names.
inline std::string selectPlayer(std::string const& key) {
    if (key.empty()) return {};
    auto folded = changeCase(key, false);
    for (auto const& candidate : players())
        if (changeCase(candidate, false) == folded) return candidate;
    if (key.size() == 36 && key[8] == '-' && key[13] == '-' && key[18] == '-' && key[23] == '-'
        && std::count(key.begin(), key.end(), '-') == 4
        && folded.find_first_not_of("0123456789abcdef-") == std::string::npos) {
        if (auto* p = findPlayer(folded)) return p->getRealName();
    }
    return {};
}
inline std::string nameByUuid(std::string const& id) {
    if (id.empty()) return {};
    std::string result;
    auto match = [&](Player& p) {
#ifdef LL_COMPAT_HARNESS
        if (p.uuid != id) return true;
#else
        if (p.getUuid().asString() != id) return true;
#endif
        result = p.getRealName();
        return false;
    };
#ifdef LL_COMPAT_HARNESS
    compat::forEachPlayer(match);
#else
    if (auto level = ll::service::getLevel()) level->forEachPlayer(match);
#endif
    return result;
}
inline bool online(std::string const& key) { return findPlayer(key) != nullptr; }
inline std::string name(std::string const& key) {
    if (auto* p = findPlayer(key)) return p->getRealName();
    return {};
}
inline std::string uuid(std::string const& key) {
    if (auto* p = findPlayer(key)) {
#ifdef LL_COMPAT_HARNESS
        return p->uuid;
#else
        return p->getUuid().asString();
#endif
    }
    return {};
}
inline bool onGround(std::string const& key) {
    auto* p = findPlayer(key);
#ifdef LL_COMPAT_HARNESS
    return p && p->onGround;
#else
    return p && p->isOnGround();
#endif
}
inline long long permission(std::string const& key) {
    auto* p = findPlayer(key);
    return p ? static_cast<long long>(p->getCommandPermissionLevel()) : -1LL;
}
inline std::optional<long long> readLatency(Player const* p) {
    if (!p) return {};
#ifdef LL_COMPAT_HARNESS
    if (p->hasLatency) return p->latency;
#else
    if (auto status = p->getNetworkStatus()) return status->mCurrentPing->count();
#endif
    return {};
}
inline long long latency(std::string const& key) {
    return readLatency(findPlayer(key)).value_or(0);
}
inline double distance(std::string const& from, std::string const& to) {
    auto* a = findPlayer(from);
    auto* b = findPlayer(to);
    constexpr auto none = std::numeric_limits<double>::infinity();
    if (!a || !b) return none;
#ifdef LL_COMPAT_HARNESS
    if (a->world != b->world) return none;
    auto const& u = *a;
    auto const& v = *b;
#else
    if (a->getDimensionId() != b->getDimensionId()) return none;
    auto const& u = a->getPosition();
    auto const& v = b->getPosition();
#endif
    double dx = double(u.x) - v.x, dy = double(u.y) - v.y, dz = double(u.z) - v.z;
    return std::sqrt(dx*dx + dy*dy + dz*dz);
}
inline void send(std::string const& key, std::string const& text) {
    if (auto* p = findPlayer(key)) p->sendMessage(text);
}
inline bool whisper(CommandOrigin const& origin, std::string const& to, std::string const& text,
                    [[maybe_unused]] std::string_view verb = "tell") {
    auto* sender = origin.getEntity();
    if (!sender || !sender->isPlayer() || to.empty()) return false;
#ifdef LL_COMPAT_HARNESS
    compat::whisper(origin.getName(), name(to), text);
    return true;
#else
    auto source = origin.clone();
    if (!source) return false;
    std::ostringstream command;
    command << verb << ' ' << std::quoted(to) << ' ' << text;
    auto result = ll::command::CommandRegistrar::getServerInstance().executeCommand(command.str(), *source);
    return result.mSuccessCount > 0;
#endif
}
// Preserve literal angle brackets and unknown tags. Project recognized styling
// to plain text and translate the newline tag without evaluating click actions.
inline std::string mini(std::string const& input) {
    constexpr std::string_view tags =
        "|black|dark_blue|dark_green|dark_aqua|dark_red|dark_purple|gold|gray|grey|dark_gray|"
        "dark_grey|blue|green|aqua|red|light_purple|yellow|white|color|colour|c|bold|b|italic|"
        "i|em|underlined|u|strikethrough|st|obfuscated|obf|reset|gradient|rainbow|transition|"
        "font|hover|click|insertion|shadow|";
    std::string out;
    for (std::size_t i = 0; i < input.size();) {
        if (input[i] == '\\' && i+1 < input.size() && input[i+1] == '<') {
            out += '<'; i += 2; continue;
        }
        if (input[i] != '<') { out += input[i++]; continue; }
        auto j = input.find('>', i+1);
        if (j == std::string::npos) { out.append(input, i); break; }
        auto key = changeCase(input.substr(i+1, j-i-1), false);
        if (key.starts_with('/') || key.starts_with('!')) key.erase(0, 1);
        if (auto sep = key.find(':'); sep != std::string::npos) key.resize(sep);
        bool hex = key.size() == 7 && key[0] == '#' &&
            key.find_first_not_of("0123456789abcdef", 1) == std::string::npos;
        if (key == "newline" || key == "br") out += '\n';
        else if (!hex && tags.find("|" + key + "|") == std::string_view::npos) {
            out.append(input, i, j-i+1);
        }
        i = j + 1;
    }
    return out;
}
} // namespace mc_java
#include "SelectorRuntime.h"
