#include "sofia_ai_sp_bridge.h"

#include <cstdio>

int main() {
    SofiaSpAimInput combat;
    combat.combatAlert = true;
    if (!SofiaAi_ShouldApplySpAim(combat)) {
        std::puts("[FAIL] combat alert SP aim blocked");
        return 1;
    }
    combat.scriptedSequence = true;
    if (SofiaAi_ShouldApplySpAim(combat)) {
        std::puts("[FAIL] scripted SP sequence was overridden");
        return 1;
    }
    std::puts("[PASS] test_sofia_ai_sp_bridge (2/2 suites passed)");
    return 0;
}
