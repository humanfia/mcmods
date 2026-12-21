#pragma once
#include <ll/api/Config.h>
#include <map>
#include <string>
#include <vector>

namespace migrated {
struct Config {
    int version = 1;
    long long protectionRadius = 100LL;
    bool protectPvP = true;
    bool protectExplosions = true;
#ifdef COMPAT_LL_SDK
    template<class Visitor> void visit([[maybe_unused]] Visitor&& v) {
        v("version", this->version);
        v("protectionRadius", this->protectionRadius);
        v("protectPvP", this->protectPvP);
        v("protectExplosions", this->protectExplosions);
    }
#endif
};

struct SessionState {
    std::string MOD_ID = std::string("guardian");
};
}
