#pragma once
#include <ll/api/Config.h>
#include <map>
#include <string>
#include <vector>

namespace migrated {
struct Config {
    int version = 1;
    bool onlyWithTools = true;
    long long maxBlocks = 3LL;
#ifdef COMPAT_LL_SDK
    template<class Visitor> void visit([[maybe_unused]] Visitor&& v) {
        v("version", this->version);
        v("onlyWithTools", this->onlyWithTools);
        v("maxBlocks", this->maxBlocks);
    }
#endif
};

struct SessionState {
    std::string COMMAND_NAME = std::string("bf");
    std::string COMMAND_ACTIVATE_LITERAL = std::string("enable");
    std::string COMMAND_DEACTIVATE_LITERAL = std::string("disable");
    std::string PLAYER_OUTPUT_COMMAND_ACTIVATION = std::string("[BreakFast] Ultra mining mode enabled");
    std::string PLAYER_OUTPUT_COMMAND_DEACTIVATION = std::string("[BreakFast] Ultra mining mode disabled");
    long long PERMISSION_LEVEL_TO_EXECUTE = 0LL;
    long long BREAK_BLOCK_MIN_VALUE = 1LL;
    long long BREAK_BLOCK_MAX_VALUE = 10LL;
    long long BREAK_BLOCK_DEFAULT_VALUE = 3LL;
    bool BREAK_BLOCKS_WITH_TOOLS_DEFAULT_VALUE = true;
    std::string SERVER_LOG_ACTIVATED_MESSAGE = std::string("{} activated BreakFast");
    std::string SERVER_LOG_DEACTIVATED_MESSAGE = std::string("{} deactivated BreakFast");
    std::string MOD_ID = std::string("breakfastmod");
    std::map<std::string, long long> PLAYERS = std::map<std::string, long long>{};
};
}
