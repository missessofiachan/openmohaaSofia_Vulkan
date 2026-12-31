// Multiplayer bridge for AI logic
// Hooks into BotController / BotRotation / BotMovement
#include "sofia_ai_mp_bridge.h"

void SofiaAi_SubmitAndResolveBotAim(SofiaAiAim& aim,
                                    const SofiaAimTickInput& in,
                                    SofiaAimTickOutput& out) {
    out = SofiaAimTickOutput{};

    if (in.criticalLock) {
        aim.Submit(AimPriority::Critical, in.criticalTargetPos, in.nowMs,
                   250, 540.0f, 0.0f);
    }

    if (in.hasCombatTarget) {
        float aimPos[3] = {
            in.combatTargetPos[0],
            in.combatTargetPos[1],
            in.combatTargetPos[2]
        };
        if (in.projectileSpeed > 1.0f) {
            if (in.projectileGravity > 0.0f) {
                SofiaAiAim::ComputeBallisticAimPoint(
                    in.eyePos, in.combatTargetPos, in.combatTargetVel,
                    in.projectileSpeed, in.projectileGravity,
                    in.maxLeadSec, aimPos);
            } else {
                SofiaAiAim::ComputeLeadPosition(in.eyePos,
                                                in.combatTargetPos,
                                                in.combatTargetVel,
                                                in.projectileSpeed,
                                                in.maxLeadSec,
                                                aimPos);
            }
        }
        aim.Submit(in.targetPriority, aimPos, in.nowMs,
                   220, in.combatTurnDegPerSec, in.combatSwayDeg);
    }

    if (in.hasPathTarget) {
        aim.Submit(AimPriority::FollowPath, in.pathTargetPos, in.nowMs,
                   300, in.pathTurnDegPerSec, 0.0f);
    }

    float resolvedTarget[3] = {};
    float turnRate = 360.0f;
    float swayAmp = 0.0f;
    AimPriority prio = AimPriority::Idle;

    if (!aim.Resolve(in.nowMs, resolvedTarget, turnRate, &prio, &swayAmp)) {
        return;
    }

    float desired[3] = {};
    SofiaAiAim::ComputeLookAngles(in.eyePos, resolvedTarget, desired);

    float swayed[3] = {};
    SofiaAiAim::ApplyMicroSway(desired, in.nowMs, in.entitySeed, swayAmp, swayed);

    SofiaAiAim::SlewAngles(in.currentAngles, swayed, turnRate,
                           in.frameTimeSec, out.outAngles);

    out.applied = true;
    out.activePriority = prio;
    out.angularErrorDeg = SofiaAiAim::AngularErrorDeg(out.outAngles, desired);
    out.readyToFire = (prio == AimPriority::Combat &&
                       out.angularErrorDeg <= in.fireMaxErrorDeg);
}