// Multiplayer bridge for AI logic
// Hooks into BotController / BotRotation / BotMovement

// code/sofia/ai/sofia_ai_mp_bridge.h
#pragma once

#include "sofia_ai_aim.h"

struct SofiaAimTickInput {
    int   nowMs = 0;
    float frameTimeSec = 0.0f;
    int   entitySeed = 0;

    float eyePos[3] = {0.0f, 0.0f, 0.0f};
    float currentAngles[3] = {0.0f, 0.0f, 0.0f};

    bool  hasCombatTarget = false;
    AimPriority targetPriority = AimPriority::Combat;
    float combatTargetPos[3] = {0.0f, 0.0f, 0.0f};
    float combatTargetVel[3] = {0.0f, 0.0f, 0.0f};
    float projectileSpeed = 0.0f; // 0 = hitscan / no lead
    float projectileGravity = 0.0f;
    float maxLeadSec = 0.5f;

    bool  hasPathTarget = false;
    float pathTargetPos[3] = {0.0f, 0.0f, 0.0f};

    bool  criticalLock = false;
    float criticalTargetPos[3] = {0.0f, 0.0f, 0.0f};

    // Tunables (fed from CVars)
    float combatTurnDegPerSec = 420.0f;
    float pathTurnDegPerSec   = 220.0f;
    float combatSwayDeg       = 0.65f;
    float fireMaxErrorDeg     = 8.0f;
};

struct SofiaAimTickOutput {
    bool        applied = false;
    float       outAngles[3] = {0.0f, 0.0f, 0.0f};
    float       angularErrorDeg = 0.0f;
    bool        readyToFire = false;
    AimPriority activePriority = AimPriority::Idle;
};

void SofiaAi_SubmitAndResolveBotAim(SofiaAiAim& aim,
                                    const SofiaAimTickInput& in,
                                    SofiaAimTickOutput& out);
                                    