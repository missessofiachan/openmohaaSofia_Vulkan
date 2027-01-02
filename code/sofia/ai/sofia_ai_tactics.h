#pragma once

enum class SofiaWeaponArchetype : int {
    BoltRifle = 0,
    SemiRifle,
    SMG,
    AssaultLMG,
    Sniper,
    Shotgun,
    RocketAT,
    Pistol,
    Grenade
};

enum class SofiaTacticAction : int {
    HoldAndCrouch = 0,
    StrafeWeave,
    AdvanceToRange,
    FallBackReload,
    PeekCorner,
    HoldFireAndSidestep
};

struct SofiaTacticsInput {
    SofiaWeaponArchetype weapon = SofiaWeaponArchetype::Pistol;
    float targetDistance = 0.0f;
    float ammoFraction = 1.0f;
    bool reloading = false;
};

struct SofiaTacticsOutput {
    float idealMinRange = 0.0f;
    float idealMaxRange = 0.0f;
    float burstSeconds = 0.0f;
    SofiaTacticAction action = SofiaTacticAction::HoldAndCrouch;
};

class SofiaAiTactics {
public:
    static SofiaWeaponArchetype ArchetypeFromWeaponName(const char* weaponName);
    static float PreferredDistance(SofiaWeaponArchetype weapon);
    static SofiaTacticsOutput EvaluateCombatTactics(const SofiaTacticsInput& in);
    static SofiaTacticAction CheckRocketClearance(float targetDistance,
                                                  float forwardClearance);
    static SofiaTacticAction CheckFriendlyFire(const float muzzle[3],
                                               const float target[3],
                                               const float allyPos[3],
                                               float allyRadius);
};
