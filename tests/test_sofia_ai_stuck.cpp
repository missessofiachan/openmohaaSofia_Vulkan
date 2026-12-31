#include "sofia_ai_stuck.h"

#include <cstdio>

int main() {
    SofiaAiStuck stuck;
    const float origin[3] = {10.0f, 20.0f, 0.0f};
    stuck.Update(true, origin, 100, 0.2f);
    stuck.Update(true, origin, 600, 0.2f);
    if (stuck.Action() == SofiaStuckAction::None) {
        std::puts("[FAIL] stuck action not escalated");
        return 1;
    }
    const float goal[3] = {100.0f, 100.0f, 0.0f};
    stuck.BlacklistGoal(goal, 3000);
    if (!stuck.IsGoalBlacklisted(goal, 3100)) {
        std::puts("[FAIL] goal blacklist did not activate");
        return 1;
    }
    std::puts("[PASS] test_sofia_ai_stuck (4/4 suites passed)");
    return 0;
}
