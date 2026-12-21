#pragma once
#include <functional>
#include <utility>
#include <vector>
namespace mc_java {
class TickQueue {
    using Action = std::function<void()>;
    std::vector<std::pair<long long, Action>> pending;
public:
    void after(long long ticks, Action action) {
        pending.emplace_back(ticks > 0 ? ticks : 1, std::move(action));
    }
    void advance() {
        // Separate dispatch from collection so tasks can enqueue further tasks.
        std::vector<Action> ready;
        auto batch = std::exchange(pending, {});
        for (auto& [left, action] : batch) {
            if (--left == 0) ready.push_back(std::move(action));
            else pending.emplace_back(left, std::move(action));
        }
        for (auto& action : ready) action();
    }
    void clear() { pending.clear(); }
};
}
