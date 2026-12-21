#pragma once
#include <ll/api/Config.h>
#include <map>
#include <string>
#include <vector>

namespace migrated {
struct Config {
    int version = 1;
#ifdef COMPAT_LL_SDK
    template<class Visitor> void visit([[maybe_unused]] Visitor&& v) {
        v("version", this->version);
    }
#endif
};

struct SessionState {
    std::string MOD_ID = std::string("pingcheck");
};
}
