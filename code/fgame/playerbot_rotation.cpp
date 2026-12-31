/*
===========================================================================
Copyright (C) 2024 the OpenMoHAA team

This file is part of OpenMoHAA source code.

OpenMoHAA source code is free software; you can redistribute it
and/or modify it under the terms of the GNU General Public License as
published by the Free Software Foundation; either version 2 of the License,
or (at your option) any later version.

OpenMoHAA source code is distributed in the hope that it will be
useful, but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU General Public License for more details.

You should have received a copy of the GNU General Public License
along with OpenMoHAA source code; if not, write to the Free Software
Foundation, Inc., 51 Franklin St, Fifth Floor, Boston, MA  02110-1301  USA
===========================================================================
*/
// playerbot_rotation.cpp: Manages bot rotation

#include "playerbot.h"
#if USE_SOFIA_AI
#include "gamecvars.h"
#endif

BotRotation::BotRotation()
{
    m_vAngDelta   = vec_zero;
    m_vAngSpeed   = vec_zero;
    m_vTargetAng  = vec_zero;
    m_vCurrentAng = vec_zero;
#if USE_SOFIA_AI
    m_sofiaHasCombatTarget = false;
    m_sofiaReadyToFire = false;
    m_sofiaAim.Reset();
    m_sofiaCombatTargetPos[0] = 0.0f;
    m_sofiaCombatTargetPos[1] = 0.0f;
    m_sofiaCombatTargetPos[2] = 0.0f;
    m_sofiaTargetPriority = AimPriority::Combat;
    m_sofiaProjectileSpeed = 0.0f;
    m_sofiaProjectileGravity = 0.0f;
    m_sofiaDebugTime = 0;
    m_sofiaWasEnabled = false;
#endif
}

void BotRotation::SetControlledEntity(Player *newEntity)
{
    controlledEntity = newEntity;
}

void BotRotation::ResetSofiaAim()
{
#if USE_SOFIA_AI
    m_sofiaAim.Reset();
    m_sofiaHasCombatTarget = false;
    m_sofiaReadyToFire = false;
#endif
}

float AngleDifference(float ang1, float ang2)
{
    float diff;

    diff = ang1 - ang2;
    if (ang1 > ang2) {
        if (diff > 180.0) {
            diff -= 360.0;
        }
    } else {
        if (diff < -180.0) {
            diff += 360.0;
        }
    }
    return diff;
}

void BotRotation::TurnThink(usercmd_t& botcmd, usereyes_t& eyeinfo)
{
#if USE_SOFIA_AI
    const bool sofiaAimEnabled = g_sofiaAiMP && g_sofiaAiMP->integer &&
        g_sofiaAiAim && g_sofiaAiAim->integer;
    if (sofiaAimEnabled) {
        if (!m_sofiaWasEnabled && controlledEntity) {
            const Vector current = controlledEntity->GetViewAngles();
            m_vCurrentAng[PITCH] = current[PITCH];
            m_vCurrentAng[YAW] = current[YAW];
            m_sofiaAim.Reset();
        }
        m_sofiaWasEnabled = true;
        SofiaAimTickInput in;
        SofiaAimTickOutput out;

        const Vector eyePos = controlledEntity->EyePosition();
        in.nowMs = level.inttime;
        in.frameTimeSec = level.frametime;
        in.entitySeed = controlledEntity->entnum;
        in.eyePos[0] = eyePos.x;
        in.eyePos[1] = eyePos.y;
        in.eyePos[2] = eyePos.z;
        in.currentAngles[0] = m_vCurrentAng[PITCH];
        in.currentAngles[1] = m_vCurrentAng[YAW];
        in.currentAngles[2] = 0.0f;
        in.hasCombatTarget = m_sofiaHasCombatTarget;
        in.targetPriority = m_sofiaTargetPriority;
        if (in.hasCombatTarget) {
            in.combatTargetPos[0] = m_sofiaCombatTargetPos[0];
            in.combatTargetPos[1] = m_sofiaCombatTargetPos[1];
            in.combatTargetPos[2] = m_sofiaCombatTargetPos[2];
            if (g_sofiaAiBallisticLead && g_sofiaAiBallisticLead->integer) {
                in.projectileSpeed = m_sofiaProjectileSpeed;
                in.projectileGravity = m_sofiaProjectileGravity;
            }
        }

        in.hasPathTarget = !m_sofiaHasCombatTarget;
        if (in.hasPathTarget) {
            Vector forward;
            m_vTargetAng.AngleVectors(&forward);
            const Vector worldTarget = controlledEntity->EyePosition()
                + forward * 256.0f;
            in.pathTargetPos[0] = worldTarget.x;
            in.pathTargetPos[1] = worldTarget.y;
            in.pathTargetPos[2] = worldTarget.z;
        }

        SofiaAi_SubmitAndResolveBotAim(m_sofiaAim, in, out);
        m_sofiaReadyToFire = out.readyToFire;
        if (out.applied) {
            m_vCurrentAng[PITCH] = out.outAngles[0];
            m_vCurrentAng[YAW] = out.outAngles[1];
            eyeinfo.angles[0] = m_vCurrentAng[PITCH];
            eyeinfo.angles[1] = m_vCurrentAng[YAW];
            botcmd.angles[0] = ANGLE2SHORT(m_vCurrentAng[PITCH])
                - controlledEntity->client->ps.delta_angles[PITCH];
            botcmd.angles[1] = ANGLE2SHORT(m_vCurrentAng[YAW])
                - controlledEntity->client->ps.delta_angles[YAW];
            botcmd.angles[2] = ANGLE2SHORT(m_vCurrentAng[ROLL])
                - controlledEntity->client->ps.delta_angles[ROLL];
            if (g_sofiaAiDebug && g_sofiaAiDebug->integer &&
                level.inttime >= m_sofiaDebugTime + 1000) {
                m_sofiaDebugTime = level.inttime;
                gi.DPrintf("Sofia AI aim: %s error=%.1f ready=%d\n",
                           m_sofiaAim.PriorityName(out.activePriority),
                           out.angularErrorDeg,
                           out.readyToFire ? 1 : 0);
            }
            return;
        }
    } else {
        if (m_sofiaWasEnabled) {
            m_sofiaAim.Reset();
            m_sofiaHasCombatTarget = false;
            m_sofiaReadyToFire = false;
        }
        m_sofiaWasEnabled = false;
    }
#endif

    float diff;
    float deltaDiff;
    float factor;
    float maxChange;
    float maxChangeDelta;
    float minChange;
    float changeSpeed;
    float speed;
    int   i;

    factor      = 1.0;
    maxChange   = Q_max(360, g_bot_turn_speed->integer);
    minChange   = 20;
    changeSpeed = g_bot_turn_speed->integer;

    if (m_vTargetAng[PITCH] > 180) {
        m_vTargetAng[PITCH] -= 360;
    }

    for (i = 0; i < 2; i++) {
        m_vCurrentAng[i] = AngleMod(m_vCurrentAng[i]);
        m_vTargetAng[i]  = AngleMod(m_vTargetAng[i]);

        diff      = AngleDifference(m_vCurrentAng[i], m_vTargetAng[i]);
        deltaDiff = fabs(diff);

        maxChangeDelta = maxChange * level.frametime;
        if (maxChangeDelta > deltaDiff) {
            maxChangeDelta = deltaDiff;
        }

        if (deltaDiff >= minChange) {
            m_vAngSpeed[i] = Q_min(1.0, m_vAngSpeed[i] + changeSpeed * level.frametime);
            maxChangeDelta *= m_vAngSpeed[i];
        } else {
            m_vAngSpeed[i] = Q_max(0.0, m_vAngSpeed[i] - changeSpeed * level.frametime);
        }

        speed = diff * level.frametime * 10 * factor;

        m_vAngDelta[i]   = Q_clamp_float(speed, -maxChangeDelta, maxChangeDelta);
        m_vCurrentAng[i] = AngleMod(m_vCurrentAng[i] - m_vAngDelta[i]);
    }

    if (m_vCurrentAng[PITCH] > 180) {
        m_vCurrentAng[PITCH] -= 360;
    }

    eyeinfo.angles[0] = m_vCurrentAng[0];
    eyeinfo.angles[1] = m_vCurrentAng[1];
    botcmd.angles[0]  = ANGLE2SHORT(m_vCurrentAng[0]) - controlledEntity->client->ps.delta_angles[0];
    botcmd.angles[1]  = ANGLE2SHORT(m_vCurrentAng[1]) - controlledEntity->client->ps.delta_angles[1];
    botcmd.angles[2]  = ANGLE2SHORT(m_vCurrentAng[2]) - controlledEntity->client->ps.delta_angles[2];
}

/*
====================
GetTargetAngles

Return the target angle
====================
*/
const Vector& BotRotation::GetTargetAngles() const
{
    return m_vTargetAng;
}

/*
====================
SetTargetAngles

Set the bot's angle
====================
*/
void BotRotation::SetTargetAngles(Vector vAngles)
{
    m_vTargetAng = vAngles;
}

void BotRotation::ClearSofiaCombatTarget()
{
#if USE_SOFIA_AI
    m_sofiaHasCombatTarget = false;
    m_sofiaTargetPriority = AimPriority::Combat;
    m_sofiaReadyToFire = false;
#endif
}

void BotRotation::SetSofiaCombatTarget(Vector vPos)
{
#if USE_SOFIA_AI
    m_sofiaHasCombatTarget = true;
    m_sofiaTargetPriority = AimPriority::Combat;
    m_sofiaReadyToFire = false;
    m_sofiaCombatTargetPos[0] = vPos.x;
    m_sofiaCombatTargetPos[1] = vPos.y;
    m_sofiaCombatTargetPos[2] = vPos.z;
#else
    (void)vPos;
#endif
}

void BotRotation::SetSofiaSoundTarget(Vector vPos)
{
#if USE_SOFIA_AI
    m_sofiaHasCombatTarget = true;
    m_sofiaTargetPriority = AimPriority::SoundCheck;
    m_sofiaReadyToFire = false;
    m_sofiaCombatTargetPos[0] = vPos.x;
    m_sofiaCombatTargetPos[1] = vPos.y;
    m_sofiaCombatTargetPos[2] = vPos.z;
#else
    (void)vPos;
#endif
}

void BotRotation::SetSofiaProjectileProfile(float speed, float gravity)
{
#if USE_SOFIA_AI
    m_sofiaProjectileSpeed = speed;
    m_sofiaProjectileGravity = gravity;
#else
    (void)speed;
    (void)gravity;
#endif
}

bool BotRotation::IsSofiaAimReadyToFire() const
{
#if USE_SOFIA_AI
    return m_sofiaReadyToFire;
#else
    return true;
#endif
}

/*
====================
AimAt

Make the bot face to the specified direction
====================
*/
void BotRotation::AimAt(Vector vPos)
{
    Vector vDelta = vPos - controlledEntity->EyePosition();
    Vector vTarget;

    VectorNormalize(vDelta);
    vectoangles(vDelta, vTarget);

#if USE_SOFIA_AI
    m_sofiaHasCombatTarget = true;
    m_sofiaReadyToFire = false;
    m_sofiaCombatTargetPos[0] = vPos.x;
    m_sofiaCombatTargetPos[1] = vPos.y;
    m_sofiaCombatTargetPos[2] = vPos.z;
#endif
    SetTargetAngles(vTarget);
}
