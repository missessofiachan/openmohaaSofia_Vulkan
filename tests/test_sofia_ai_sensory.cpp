#include "sofia_ai_sensory.h"

#include <cstdio>

int main() {
    SofiaAiSensory sensory;
    const float pos[3] = {100.0f, 20.0f, 0.0f};
    const float vel[3] = {10.0f, 0.0f, 0.0f};
    sensory.UpdateVision(7, true, pos, vel, true, 1000, 45.0f, 220.0f, 1.5f);

    int ent = -1;
    float target[3] = {};
    if (sensory.SelectCombatTarget(1000, 4500.0f, ent, target)) {
        std::puts("[FAIL] sensory combat target blocked before reaction");
        return 1;
    }
    if (!sensory.SelectCombatTarget(1500, 4500.0f, ent, target)) {
        std::puts("[FAIL] sensory combat target not selected after reaction");
        return 1;
    }
    const float hiddenPos[3] = {999.0f, 888.0f, 777.0f};
    sensory.UpdateVision(7, true, hiddenPos, vel, false, 2000, 0.0f,
                         220.0f, 1.5f);
    if (!sensory.SelectHoldCornerTarget(2500, 4500.0f, target) ||
        target[0] != pos[0] || target[1] != pos[1] || target[2] != pos[2]) {
        std::puts("[FAIL] hidden target updated last-known position");
        return 1;
    }

    const float damageOrigin[3] = {20.0f, 30.0f, 40.0f};
    if (sensory.SelectDamageReflex(0, target)) {
        std::puts("[FAIL] damage reflex available before damage");
        return 1;
    }
    sensory.UpdateDamageReflex(damageOrigin, 2000, 1.0f);
    if (sensory.SelectDamageReflex(2174, target)) {
        std::puts("[FAIL] damage reflex selected before reaction delay");
        return 1;
    }
    if (!sensory.SelectDamageReflex(2175, target) ||
        target[0] != damageOrigin[0] ||
        target[1] != damageOrigin[1] ||
        target[2] != damageOrigin[2]) {
        std::puts("[FAIL] damage reflex target not selected after reaction");
        return 1;
    }
    float extPos[3] = {};
    if (!sensory.SelectExtrapolatedTarget(2500, 4500.0f, 0.5f, 160.0f, extPos) ||
        extPos[0] <= pos[0]) {
        std::puts("[FAIL] extrapolated LKP target failed");
        return 1;
    }
    sensory.ApplyFlinchDelay(2600, 1.0f);
    std::puts("[PASS] test_sofia_ai_sensory (5/5 suites passed)");
    return 0;
}
