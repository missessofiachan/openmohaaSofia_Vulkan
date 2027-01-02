#include "sofia_ai_blackboard.h"

#include <cstdio>

int main() {
    SofiaAiBlackboard board;
    const float zone[3] = {100.0f, 200.0f, 0.0f};
    if (!board.TryClaimZone(1, zone, 1000, 1, 128.0f) ||
        board.TryClaimZone(2, zone, 1000, 1, 128.0f)) {
        std::puts("[FAIL] objective claim cap failed");
        return 1;
    }
    if (!board.TryReserveGrenade(zone, 2000, 6000, 8000)) {
        std::puts("[FAIL] grenade reservation failed");
        return 1;
    }
    if (board.TryReserveGrenade(zone, 2500, 6000, 8000)) {
        std::puts("[FAIL] grenade cooldown failed");
        return 1;
    }
    board.PublishThreat(9, zone, 3000, 500.0f);
    int threatEnt = -1;
    float threatPos[3] = {};
    if (board.ReadThreat(zone, 3399, threatEnt, threatPos) ||
        !board.ReadThreat(zone, 3400, threatEnt, threatPos) ||
        threatEnt != 9 || board.ReadThreat(zone, 6500, threatEnt, threatPos)) {
        std::puts("[FAIL] delayed threat sharing failed");
        return 1;
    }
    board.ExpandBelief(5000, 900.0f, 180.0f);
    if (board.Belief().beliefRadius <= 64.0f) {
        std::puts("[FAIL] belief expansion failed");
        return 1;
    }
    board.BeginSquadSlots(2);
    if (!board.TryClaimAdvanceSlot() || board.TryClaimAdvanceSlot()) {
        std::puts("[FAIL] squad slot cap failed");
        return 1;
    }
    std::puts("[PASS] test_sofia_ai_blackboard (6/6 suites passed)");
    return 0;
}
