#include "sofia_ai_tactics.h"

#include <cstdio>

int main() {
    SofiaTacticsInput in;
    in.weapon = SofiaWeaponArchetype::SMG;
    in.targetDistance = 400.0f;
    SofiaTacticsOutput out = SofiaAiTactics::EvaluateCombatTactics(in);
    if (out.action != SofiaTacticAction::StrafeWeave) {
        std::puts("[FAIL] SMG did not select CQB weave");
        return 1;
    }
    const float muzzle[3] = {0.0f, 0.0f, 0.0f};
    const float target[3] = {100.0f, 0.0f, 0.0f};
    const float ally[3] = {50.0f, 1.0f, 0.0f};
    if (SofiaAiTactics::CheckFriendlyFire(muzzle, target, ally, 8.0f)
        != SofiaTacticAction::HoldFireAndSidestep) {
        std::puts("[FAIL] friendly-fire check did not hold fire");
        return 1;
    }
    if (SofiaAiTactics::ArchetypeFromWeaponName("models/weapons/KAR98sniper.tik") != SofiaWeaponArchetype::Sniper ||
        SofiaAiTactics::ArchetypeFromWeaponName("models/weapons/mp44.tik") != SofiaWeaponArchetype::AssaultLMG ||
        SofiaAiTactics::ArchetypeFromWeaponName("models/weapons/It_W_Moschetto.tik") != SofiaWeaponArchetype::SMG ||
        SofiaAiTactics::ArchetypeFromWeaponName("models/weapons/It_W_Carcano.tik") != SofiaWeaponArchetype::BoltRifle ||
        SofiaAiTactics::PreferredDistance(SofiaWeaponArchetype::Sniper) <= SofiaAiTactics::PreferredDistance(SofiaWeaponArchetype::SMG)) {
        std::puts("[FAIL] weapon registry archetype mapping failed");
        return 1;
    }
    std::puts("[PASS] test_sofia_ai_tactics (4/4 suites passed)");
    return 0;
}
