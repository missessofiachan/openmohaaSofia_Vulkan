#include "../sofia_config.h"

#if USE_SOFIA_AI

#include "g_sofia_ai.h"
#include "g_sofia_ai_math.h"
#include "sofia_ai_tactics.h"
#include "sofia_ai_blackboard.h"
#include "ai_sofia_director.h"
#include "ai_sofia_morale.h"
#include "ai_sofia_planner.h"
#include "ai_sofia_telemetry.h"
#include "ai_sofia_utility.h"

#include "../../fgame/g_local.h"
#include "../../fgame/gamecvars.h"
#include "../../fgame/entity.h"
#include "../../fgame/sentient.h"
#include "../../fgame/actor.h"
#include "../../fgame/player.h"
#include "../../fgame/playerbot.h"
#include "../../fgame/weapon.h"

#define SOFIA_TICK_INTERVAL_MS    100
#define SOFIA_MAX_SUPP_PER_FRAME  0.14f
#define SOFIA_MOVE_PROBE_DIST     48.0f
#define SOFIA_LEDGE_DROP_LIMIT    72.0f

typedef struct {
    float                suppression;
    qboolean             pinned;
    int                  lastSuppTime;
    float                tickSuppAdded;
    int                  radioStartTime;
    float                radioPos[3];
    float                moveDir[3];
    float                moveSpeed;
    int                  moveUntil;
    int                  interruptUntil;
    int                  lofCacheTime;
    qboolean             lofCacheResult;
    float                acousticPos[3];
    float                acousticDir[3];
    int                  acousticTime;
    int                  acousticPathType;

    qboolean             personaInit;
    sofiaPersona_t       persona;
    qboolean             hadCombatLOS;
    int                  reactUntil;
    int                  startleUntil;
    qboolean             aimTrackInit;
    float                aimTrackPos[3];
    float                aimTrackVel[3];
    int                  lastAimTrackTime;
    float                burstTightness;
    int                  lastFireTime;
    float                lkpPredPos[3];
    int                  lkpPredUntil;
    float                hotSpotPos[3];
    int                  hotSpotCrouched;
    int                  hotSpotTime;
    int                  deescalateUntil;

    sofiaUtilityAction_t lastAction;
    int                  stalenessMs;

    sofiaMoraleState_t   morale;
    qboolean             moraleInit;
    qboolean             wasAlive;
} sofiaAIState_t;

static sofiaAIState_t          s_aiState[MAX_GENTITIES];
static sofiaDynamicScripting_t s_playbookWeights;
static sofiaDirector_t         s_director;
static sofiaPortalGraph_t      s_portalGraph;
static sofiaTelemRing_t        s_telemetry;
static sofiaPlaystyle_t        s_playerStyle = SOFIA_STYLE_BALANCED;
static float                   s_avgEngageDist = 520.0f;
static int                     s_lastTickTimeMs = 0;
static int                     s_lastTelemTimeMs = 0;
static int                     s_tickCounter = 0;
static qboolean                s_portalsScanned = qfalse;

static Entity *SofiaAI_GetEntity(int entNum)
{
    if (entNum < 0 || entNum >= MAX_GENTITIES) {
        return NULL;
    }
    return G_GetEntity(entNum);
}

static qboolean SofiaAI_IsBotPlayer(const Entity *ent)
{
    return (ent && ent->IsSubclassOfPlayer() && ent->edict && (ent->edict->r.svFlags & SVF_BOT)) ? qtrue : qfalse;
}

static qboolean SofiaAI_IsEnabledForEntity(const Entity *ent)
{
    if (!ent || !ent->edict || !ent->edict->inuse) {
        return qfalse;
    }
    if (ent->IsSubclassOfActor()) {
        return (g_sofiaAiSP && g_sofiaAiSP->integer) ? qtrue : qfalse;
    }
    if (SofiaAI_IsBotPlayer(ent)) {
        return (g_sofiaAiMP && g_sofiaAiMP->integer) ? qtrue : qfalse;
    }
    return qfalse;
}

static qboolean SofiaAI_IsActionAllowed(const Entity *ent)
{
    if (!SofiaAI_IsEnabledForEntity(ent) || ent->IsDead()) {
        return qfalse;
    }
    if (ent->IsSubclassOfActor()) {
        const Actor *act = static_cast<const Actor *>(ent);
        if (!act->m_bDoAI || act->m_bAnimScriptSet || act->m_bScriptGoalValid) {
            return qfalse;
        }
        if (act->m_bEnemyIsDisguised || (act->m_Enemy && act->m_Enemy->m_bIsDisguised)) {
            return qfalse;
        }
    }
    return qtrue;
}

static int SofiaAI_GetTeamIndex(const Entity *ent)
{
    if (!ent || !ent->IsSubclassOfSentient()) {
        return 0;
    }
    const Sentient *s = static_cast<const Sentient *>(ent);
    return (s->m_Team == TEAM_AXIS) ? 1 : 0;
}

static qboolean SofiaAI_SameTeam(const Entity *a, const Entity *b)
{
    if (!a || !b || !a->IsSubclassOfSentient() || !b->IsSubclassOfSentient()) {
        return qfalse;
    }
    const Sentient *sa = static_cast<const Sentient *>(a);
    const Sentient *sb = static_cast<const Sentient *>(b);
    return (sa->m_Team == sb->m_Team) ? qtrue : qfalse;
}

static void SofiaAI_EnsurePersona(const Entity *ent, sofiaAIState_t *st)
{
    if (!ent || !st || st->personaInit) {
        return;
    }
    SofiaAI_ComputePersona(
        ent->entnum,
        (int)ent->origin.x,
        (int)ent->origin.y,
        (int)ent->origin.z,
        &st->persona
    );
    st->personaInit = qtrue;
}

static void SofiaAI_EnsureMorale(sofiaAIState_t *st)
{
    if (!st || st->moraleInit) {
        return;
    }
    SofiaMorale_Init(&st->morale);
    st->moraleInit = qtrue;
}

static float SofiaAI_PointToSegmentClosest(const float p[3], const float a[3], const float b[3], float outClosest[3])
{
    float ab[3], ap[3];
    float abLenSq, t, dx, dy, dz;

    ab[0]   = b[0] - a[0];
    ab[1]   = b[1] - a[1];
    ab[2]   = b[2] - a[2];
    ap[0]   = p[0] - a[0];
    ap[1]   = p[1] - a[1];
    ap[2]   = p[2] - a[2];
    abLenSq = ab[0] * ab[0] + ab[1] * ab[1] + ab[2] * ab[2];
    if (abLenSq <= 1e-4f) {
        outClosest[0] = a[0];
        outClosest[1] = a[1];
        outClosest[2] = a[2];
    } else {
        t = (ap[0] * ab[0] + ap[1] * ab[1] + ap[2] * ab[2]) / abLenSq;
        t = SofiaAI_Clamp01(t);
        outClosest[0] = a[0] + ab[0] * t;
        outClosest[1] = a[1] + ab[1] * t;
        outClosest[2] = a[2] + ab[2] * t;
    }
    dx = p[0] - outClosest[0];
    dy = p[1] - outClosest[1];
    dz = p[2] - outClosest[2];
    return sqrtf(dx * dx + dy * dy + dz * dz);
}

static qboolean SofiaAI_IsMoveSafe(Entity *ent, const float dir[3], float dist)
{
    float start[3], end[3], dropEnd[3];
    trace_t tr;
    if (!ent || dist <= 0.0f) {
        return qfalse;
    }
    start[0] = ent->origin.x;
    start[1] = ent->origin.y;
    start[2] = ent->origin.z + 24.0f;
    end[0]   = start[0] + dir[0] * dist;
    end[1]   = start[1] + dir[1] * dist;
    end[2]   = start[2];
    tr = G_Trace(Vector(start), vec_zero, vec_zero, Vector(end), ent, MASK_SOLID, false, "SofiaAIMove", true);
    if (tr.fraction < 0.85f) {
        return qfalse;
    }
    dropEnd[0] = end[0];
    dropEnd[1] = end[1];
    dropEnd[2] = end[2] - SOFIA_LEDGE_DROP_LIMIT;
    tr = G_Trace(Vector(end), vec_zero, vec_zero, Vector(dropEnd), ent, MASK_SOLID, false, "SofiaAILedge", true);
    return (tr.fraction < 1.0f) ? qtrue : qfalse;
}

void G_SofiaAI_Init(void)
{
    G_SofiaAI_Reset();
}

void G_SofiaAI_Reset(void)
{
    memset(s_aiState, 0, sizeof(s_aiState));
    SofiaDir_InitScripting(&s_playbookWeights);
    SofiaDir_InitDirector(&s_director);
    botManager.GetSofiaBlackboard(0).Reset();
    botManager.GetSofiaBlackboard(1).Reset();
    SofiaPlanner_Init(&s_portalGraph);
    SofiaTelem_Init(&s_telemetry);
    s_playerStyle    = SOFIA_STYLE_BALANCED;
    s_avgEngageDist  = 520.0f;
    s_lastTickTimeMs = 0;
    s_lastTelemTimeMs = 0;
    s_tickCounter    = 0;
    s_portalsScanned = qfalse;
}

void G_SofiaAI_Shutdown(void)
{
    G_SofiaAI_Reset();
}

int G_SofiaAI_GetHardcoreLevel(void)
{
    return (g_sofiaAiHardcore) ? g_sofiaAiHardcore->integer : 0;
}

float G_SofiaAI_GetReactionScale(int entNum)
{
    float scale = SofiaAI_DifficultyProfile(G_SofiaAI_GetHardcoreLevel()).reactionScale;
    Entity *ent = SofiaAI_GetEntity(entNum);
    if (ent && entNum > 0 && entNum < MAX_GENTITIES) {
        SofiaAI_EnsurePersona(ent, &s_aiState[entNum]);
        scale *= s_aiState[entNum].persona.reactionMult;
    }
    return scale;
}

int G_SofiaAI_GetMoraleBand(int entNum)
{
    if (entNum <= 0 || entNum >= MAX_GENTITIES) {
        return (int)MORALE_STEADY;
    }
    SofiaAI_EnsureMorale(&s_aiState[entNum]);
    return (int)s_aiState[entNum].morale.band;
}

int G_SofiaAI_GetLastAction(int entNum)
{
    if (entNum <= 0 || entNum >= MAX_GENTITIES) {
        return (int)UTILITY_SUPPRESS;
    }
    return (int)s_aiState[entNum].lastAction;
}

void G_SofiaAI_OnBulletTrace(int attackerNum, const float start[3], const float end[3])
{
    Entity *attacker;
    int i;
    float resist;

    if (!g_sofiaAiSuppression || !g_sofiaAiSuppression->integer || !start || !end) {
        return;
    }
    attacker = SofiaAI_GetEntity(attackerNum);
    if (!attacker || !attacker->edict || !attacker->edict->inuse) {
        return;
    }

    resist = SofiaAI_DifficultyProfile(G_SofiaAI_GetHardcoreLevel()).suppressionResist;

    for (i = 0; i < MAX_GENTITIES; i++) {
        Entity *ent = SofiaAI_GetEntity(i);
        sofiaAIState_t *st;
        float entPos[3], closest[3], torso[3];
        float d;
        trace_t tr;

        if (!ent || i == attackerNum || !SofiaAI_IsActionAllowed(ent) || SofiaAI_SameTeam(attacker, ent)) {
            continue;
        }
        st = &s_aiState[i];
        if (st->lastSuppTime != level.inttime) {
            st->lastSuppTime  = level.inttime;
            st->tickSuppAdded = 0.0f;
        }
        if (st->tickSuppAdded >= SOFIA_MAX_SUPP_PER_FRAME) {
            continue;
        }

        entPos[0] = ent->origin.x;
        entPos[1] = ent->origin.y;
        entPos[2] = ent->origin.z;
        d = SofiaAI_PointToSegmentClosest(entPos, start, end, closest);
        if (d < 96.0f) {
            torso[0] = entPos[0];
            torso[1] = entPos[1];
            torso[2] = entPos[2] + 36.0f;
            tr = G_Trace(Vector(torso), vec_zero, vec_zero, Vector(closest), ent, MASK_SOLID, false, "SofiaAISupp", true);
            if (tr.fraction >= 0.95f) {
                float nextSupp = SofiaAI_AddSuppression(st->suppression, d, 96.0f);
                float delta    = (nextSupp - st->suppression) * resist;
                float budget   = SOFIA_MAX_SUPP_PER_FRAME - st->tickSuppAdded;
                if (delta > budget) {
                    delta = budget;
                }
                if (delta > 0.0f) {
                    st->suppression    = SofiaAI_Clamp01(st->suppression + delta);
                    st->tickSuppAdded += delta;
                    st->pinned         = SofiaAI_IsPinnedHysteresis(st->suppression, st->pinned) ? qtrue : qfalse;
                    if (st->suppression >= 0.45f) {
                        st->hotSpotPos[0]   = entPos[0];
                        st->hotSpotPos[1]   = entPos[1];
                        st->hotSpotPos[2]   = entPos[2];
                        st->hotSpotTime     = level.inttime;
                        st->burstTightness  = 0.0f;
                    }
                    if (g_sofiaDirector && g_sofiaDirector->integer) {
                        SofiaDir_UpdateDirector(&s_director, delta * 0.20f, 0.0f, level.inttime);
                    }
                }
            }
        }
    }
}

float G_SofiaAI_GetSpreadMult(int entNum)
{
    float mult = 1.0f;
    Entity *ent = SofiaAI_GetEntity(entNum);
    if (!ent || !SofiaAI_IsEnabledForEntity(ent) || entNum <= 0 || entNum >= MAX_GENTITIES) {
        return 1.0f;
    }
    mult = SofiaAI_SpreadMultiplier(s_aiState[entNum].suppression);
    mult *= (1.0f - 0.25f * SofiaAI_Clamp01(s_aiState[entNum].burstTightness));
    if (s_playerStyle == SOFIA_STYLE_RUSHER) {
        mult *= 0.85f;
    }
    mult *= SofiaAI_DifficultyProfile(G_SofiaAI_GetHardcoreLevel()).accuracyMult;
    return mult;
}

qboolean G_SofiaAI_IsPinned(int entNum)
{
    Entity *ent = SofiaAI_GetEntity(entNum);
    if (!ent || !SofiaAI_IsEnabledForEntity(ent) || entNum <= 0 || entNum >= MAX_GENTITIES) {
        return qfalse;
    }
    return s_aiState[entNum].pinned;
}

qboolean G_SofiaAI_HasFriendlyInLineOfFire(int attackerNum, const float start[3], const float end[3])
{
    Entity *attacker = SofiaAI_GetEntity(attackerNum);
    sofiaAIState_t *st;
    trace_t tr;
    Entity *hit;
    qboolean result = qfalse;

    if (!attacker || !SofiaAI_IsEnabledForEntity(attacker) || !start || !end || attackerNum <= 0 || attackerNum >= MAX_GENTITIES) {
        return qfalse;
    }
    st = &s_aiState[attackerNum];
    if (st->lofCacheTime > 0 && level.inttime >= st->lofCacheTime &&
        (level.inttime - st->lofCacheTime) < 50 && level.inttime >= st->interruptUntil) {
        return st->lofCacheResult;
    }
    tr = G_Trace(Vector(start), vec_zero, vec_zero, Vector(end), attacker, MASK_SHOT, false, "SofiaAILOF", true);
    hit = tr.ent ? tr.ent->entity : NULL;
    if (hit && hit != attacker && !hit->IsDead() && SofiaAI_SameTeam(attacker, hit)) {
        result = qtrue;
    }
    st->lofCacheTime   = level.inttime;
    st->lofCacheResult = result;
    return result;
}

void G_SofiaAI_QueueRadioAlert(int entNum, const float pos[3])
{
    Entity *ent = SofiaAI_GetEntity(entNum);
    int teamIdx;
    if (!ent || !SofiaAI_IsEnabledForEntity(ent) || !pos || entNum <= 0 || entNum >= MAX_GENTITIES) {
        return;
    }
    if (s_aiState[entNum].radioStartTime == 0) {
        s_aiState[entNum].radioStartTime = level.inttime;
        s_aiState[entNum].radioPos[0]    = pos[0];
        s_aiState[entNum].radioPos[1]    = pos[1];
        s_aiState[entNum].radioPos[2]    = pos[2];
    }
    teamIdx = SofiaAI_GetTeamIndex(ent);
    botManager.GetSofiaBlackboard(teamIdx).UpdateBeliefContact(pos, NULL, level.inttime);
}

void G_SofiaAI_NotifyInterrupt(int entNum)
{
    if (entNum > 0 && entNum < MAX_GENTITIES) {
        s_aiState[entNum].interruptUntil = level.inttime + 500;
    }
}

void G_SofiaAI_OnDamaged(int victimNum, int attackerNum)
{
    Entity *victim   = SofiaAI_GetEntity(victimNum);
    Entity *attacker = SofiaAI_GetEntity(attackerNum);
    sofiaAIState_t *st;
    int flinchMs;

    if (!victim || !attacker || victimNum == attackerNum || !SofiaAI_IsEnabledForEntity(victim)) {
        return;
    }
    if (victim->IsDead() || SofiaAI_SameTeam(victim, attacker)) {
        return;
    }

    G_SofiaAI_NotifyInterrupt(victimNum);
    st = &s_aiState[victimNum];
    SofiaAI_EnsurePersona(victim, st);
    SofiaAI_EnsureMorale(st);

    flinchMs = SofiaAI_FlinchFloorMs(st->persona.reactionMult);
    if (st->reactUntil < level.inttime + flinchMs) {
        st->reactUntil = level.inttime + flinchMs;
    }
    st->burstTightness = 0.0f;
    st->aimTrackVel[0] += crandom() * 140.0f;
    st->aimTrackVel[1] += crandom() * 140.0f;

    if (g_sofiaMorale && g_sofiaMorale->integer) {
        SofiaMorale_OnShock(&st->morale, 0.20f);
    }
    if (g_sofiaDirector && g_sofiaDirector->integer) {
        SofiaDir_UpdateDirector(&s_director, 0.10f, 0.0f, level.inttime);
    }
    if (g_sofiaDynamicScripting && g_sofiaDynamicScripting->integer) {
        SofiaDir_UpdatePlaybook(&s_playbookWeights, PLAYBOOK_DEFENSIVE_BOUND, 0.08f);
    }
}

void G_SofiaAI_SetAcousticCue(int entNum, const float apparentPos[3], const float incomingDir[3], int pathType)
{
    sofiaAIState_t *st;
    if (entNum <= 0 || entNum >= MAX_GENTITIES) {
        return;
    }
    st = &s_aiState[entNum];
    if (apparentPos) {
        st->acousticPos[0] = apparentPos[0];
        st->acousticPos[1] = apparentPos[1];
        st->acousticPos[2] = apparentPos[2];
    }
    if (incomingDir) {
        st->acousticDir[0] = incomingDir[0];
        st->acousticDir[1] = incomingDir[1];
        st->acousticDir[2] = incomingDir[2];
    }
    st->acousticTime     = level.inttime;
    st->acousticPathType = pathType;
}

void G_SofiaAI_ClearAcousticCue(int entNum)
{
    if (entNum > 0 && entNum < MAX_GENTITIES) {
        s_aiState[entNum].acousticTime     = 0;
        s_aiState[entNum].acousticPathType = 0;
    }
}

void G_SofiaAI_ApplyMoveInput(int entNum, float dir[3], float *speed)
{
    sofiaAIState_t *st;
    if (entNum <= 0 || entNum >= MAX_GENTITIES || !dir || !speed) {
        return;
    }
    st = &s_aiState[entNum];
    if (level.inttime <= st->moveUntil && st->moveSpeed > 0.0f) {
        dir[0] = st->moveDir[0];
        dir[1] = st->moveDir[1];
        dir[2] = st->moveDir[2];
        *speed = st->moveSpeed;
    } else {
        *speed = 0.0f;
    }
}

qboolean G_SofiaAI_IsReacting(int entNum)
{
    if (entNum <= 0 || entNum >= MAX_GENTITIES) {
        return qfalse;
    }
    return (level.inttime < s_aiState[entNum].reactUntil) ? qtrue : qfalse;
}

void G_SofiaAI_ApplyAimTracking(int entNum, const float muzzle[3], float end[3])
{
    sofiaAIState_t *st;
    float dt;
    (void)muzzle;
    if (entNum <= 0 || entNum >= MAX_GENTITIES || !end) {
        return;
    }
    st = &s_aiState[entNum];
    if (!st->aimTrackInit) {
        st->aimTrackPos[0]   = end[0];
        st->aimTrackPos[1]   = end[1];
        st->aimTrackPos[2]   = end[2];
        st->aimTrackVel[0]   = 0.0f;
        st->aimTrackVel[1]   = 0.0f;
        st->aimTrackVel[2]   = 0.0f;
        st->lastAimTrackTime = level.inttime;
        st->aimTrackInit     = qtrue;
        return;
    }
    dt = (float)(level.inttime - st->lastAimTrackTime) * 0.001f;
    st->lastAimTrackTime = level.inttime;
    SofiaAI_StepAimTrack(st->aimTrackPos, st->aimTrackVel, end, dt, 36.0f, 10.5f, 96.0f);
    st->burstTightness = SofiaAI_BurstTighten(st->burstTightness, dt, 1);
    end[0] = st->aimTrackPos[0];
    end[1] = st->aimTrackPos[1];
    end[2] = st->aimTrackPos[2];
}

void G_SofiaAI_OnSightUpdate(int srcEntNum, int destEntNum, qboolean rawVisible)
{
    Entity *src  = SofiaAI_GetEntity(srcEntNum);
    Entity *dest = SofiaAI_GetEntity(destEntNum);
    sofiaAIState_t *st;
    int teamIdx;

    if (!src || !dest || srcEntNum <= 0 || srcEntNum >= MAX_GENTITIES || !SofiaAI_IsEnabledForEntity(src)) {
        return;
    }
    st      = &s_aiState[srcEntNum];
    teamIdx = SofiaAI_GetTeamIndex(src);
    SofiaAI_EnsurePersona(src, st);

    if (rawVisible) {
        float destPos[3] = {dest->origin.x, dest->origin.y, dest->origin.z};
        float destVel[3] = {dest->velocity.x, dest->velocity.y, dest->velocity.z};
        float dist       = (dest->origin - src->origin).length();
        s_avgEngageDist  = s_avgEngageDist * 0.92f + dist * 0.08f;
        s_playerStyle    = SofiaAI_ClassifyPlaystyle(s_avgEngageDist, 0.35f);

        if (!st->hadCombatLOS) {
            float yawDelta = SofiaAI_ClampRange(
                AngleSubtract(vectoyaw(dest->origin - src->origin), src->angles.y),
                -180.0f, 180.0f
            );
            float zDelta = dest->origin.z - src->origin.z;
            int delayMs  = SofiaAI_ReactionDelayMs(
                yawDelta, zDelta, 0,
                st->persona.reactionMult * SofiaAI_DifficultyProfile(G_SofiaAI_GetHardcoreLevel()).reactionScale
            );
            st->reactUntil = level.inttime + delayMs;
        }
        st->hadCombatLOS = qtrue;
        st->stalenessMs  = 0;
        botManager.GetSofiaBlackboard(teamIdx).UpdateBeliefContact(destPos, destVel, level.inttime);
    } else if (st->hadCombatLOS) {
        float destPos[3] = {dest->origin.x, dest->origin.y, dest->origin.z};
        float destVel[3] = {dest->velocity.x, dest->velocity.y, dest->velocity.z};
        SofiaAI_ExtrapolateLKP(destPos, destVel, 0.65f, 160.0f, st->lkpPredPos);
        st->lkpPredUntil = level.inttime + 1500;
        st->hadCombatLOS = qfalse;
    }
}

void G_SofiaAI_OnDeescalate(int entNum)
{
    if (entNum > 0 && entNum < MAX_GENTITIES) {
        s_aiState[entNum].deescalateUntil = level.inttime + 2000;
        s_aiState[entNum].suppression     = 0.0f;
        s_aiState[entNum].pinned          = qfalse;
    }
}

void G_SofiaAI_Tick(void)
{
    float dtSec;
    int i, j;
    int aliveCount[2] = {0, 0};
    float moraleSum[2] = {0.0f, 0.0f};
    int topAction = (int)UTILITY_SUPPRESS;

    if (level.inttime - s_lastTickTimeMs < SOFIA_TICK_INTERVAL_MS) {
        return;
    }
    dtSec = (s_lastTickTimeMs > 0) ? ((float)(level.inttime - s_lastTickTimeMs) * 0.001f) : 0.1f;
    s_lastTickTimeMs = level.inttime;
    s_tickCounter++;

    if (!s_portalsScanned && g_sofiaRoomPlanner && g_sofiaRoomPlanner->integer) {
        gentity_t *ed;
        s_portalsScanned = qtrue;
        for (ed = active_edicts.next; ed != &active_edicts; ed = ed->next) {
            Entity *ent = ed->entity;
            if (ent && ent->IsSubclassOfDoor()) {
                float p[3] = {ent->origin.x, ent->origin.y, ent->origin.z};
                SofiaPlanner_AddPortal(&s_portalGraph, p, PORTAL_OPEN);
            }
        }
        if (s_portalGraph.count > 1) {
            SofiaPlanner_BuildAdjacency(&s_portalGraph, 768.0f);
        }
    }

    /* Pass 1: Track deaths for morale & count squad sizes */
    for (i = 0; i < MAX_GENTITIES; i++) {
        Entity *ent = SofiaAI_GetEntity(i);
        sofiaAIState_t *st = &s_aiState[i];
        int teamIdx;
        if (!ent || !SofiaAI_IsEnabledForEntity(ent)) {
            continue;
        }
        SofiaAI_EnsureMorale(st);
        teamIdx = SofiaAI_GetTeamIndex(ent);

        if (st->wasAlive && ent->IsDead()) {
            st->wasAlive = qfalse;
            if (g_sofiaMorale && g_sofiaMorale->integer) {
                for (j = 0; j < MAX_GENTITIES; j++) {
                    Entity *ally = SofiaAI_GetEntity(j);
                    if (j != i && ally && SofiaAI_IsActionAllowed(ally) && SofiaAI_SameTeam(ent, ally)) {
                        float d = (ally->origin - ent->origin).length();
                        SofiaAI_EnsurePersona(ally, &s_aiState[j]);
                        SofiaAI_EnsureMorale(&s_aiState[j]);
                        SofiaMorale_OnAllyDeath(&s_aiState[j].morale, d, 640.0f, s_aiState[j].persona.coverHoldMult);
                    }
                }
            }
        } else if (!ent->IsDead()) {
            st->wasAlive = qtrue;
            aliveCount[teamIdx]++;
            moraleSum[teamIdx] += st->morale.morale;
        }
    }

    if (g_sofiaDirector && g_sofiaDirector->integer) {
        SofiaDir_UpdateDirector(&s_director, 0.0f, dtSec, level.inttime);
    }
    botManager.GetSofiaBlackboard(0).ExpandBelief(level.inttime, 900.0f, 180.0f);
    botManager.GetSofiaBlackboard(1).ExpandBelief(level.inttime, 900.0f, 180.0f);

    if (g_sofiaRoomPlanner && g_sofiaRoomPlanner->integer && s_portalGraph.count > 0 &&
        botManager.GetSofiaBlackboard(1).Belief().lastContactTime > 0) {
        const sofiaSquadBelief_t& b1 = botManager.GetSofiaBlackboard(1).Belief();
        float squadPos[3] = {b1.lkpOrigin[0], b1.lkpOrigin[1], b1.lkpOrigin[2]};
        SofiaPlanner_SelectPlan(&s_portalGraph, 0, squadPos, b1.lkpOrigin, level.inttime);
    }

    botManager.GetSofiaBlackboard(0).BeginSquadSlots(aliveCount[0]);
    botManager.GetSofiaBlackboard(1).BeginSquadSlots(aliveCount[1]);

    /* Pass 2: Per-agent LOD-tiered utility, morale recovery & tactical movement */
    for (i = 0; i < MAX_GENTITIES; i++) {
        Entity *ent = SofiaAI_GetEntity(i);
        sofiaAIState_t *st = &s_aiState[i];
        int teamIdx;
        sofiaAITier_t tier;
        float distToPlayerSq = 1e12f;
        Entity *player0 = SofiaAI_GetEntity(0);

        if (!ent || !SofiaAI_IsActionAllowed(ent)) {
            continue;
        }
        SofiaAI_EnsurePersona(ent, st);
        SofiaAI_EnsureMorale(st);
        teamIdx = SofiaAI_GetTeamIndex(ent);

        if (player0 && player0->edict && player0->edict->inuse) {
            distToPlayerSq = (ent->origin - player0->origin).lengthSquared();
        }
        tier = SofiaAI_ClassifyTier(
            1, 0, 1, (level.inttime < st->interruptUntil) ? 1 : 0,
            distToPlayerSq, 450.0f * 450.0f, 1100.0f * 1100.0f
        );
        if (!SofiaAI_ShouldRunTier(tier, i, s_tickCounter)) {
            continue;
        }

        st->suppression = SofiaAI_DecaySuppression(st->suppression, dtSec);
        st->pinned      = SofiaAI_IsPinnedHysteresis(st->suppression, st->pinned) ? qtrue : qfalse;
        if (g_sofiaMorale && g_sofiaMorale->integer) {
            if (aliveCount[teamIdx] == 1 && st->morale.band == MORALE_STEADY) {
                SofiaMorale_OnLoneSurvivor(&st->morale);
            }
            SofiaMorale_TickRecovery(&st->morale, dtSec, st->pinned ? 1 : 0, aliveCount[teamIdx] - 1);
        }

        {
            float obsPos[3] = {ent->origin.x, ent->origin.y, ent->origin.z};
            botManager.GetSofiaBlackboard(teamIdx).MarkSectorCleared(obsPos);
        }

        if (botManager.GetSofiaBlackboard(teamIdx).Belief().lastContactTime > 0) {
            SofiaAiBlackboard& bb = botManager.GetSofiaBlackboard(teamIdx);
            sofiaUtilityInput_t uin;
            float supMult = 1.0f, bndMult = 1.0f, pshMult = 1.0f;
            float aggBonus = SofiaAI_DifficultyProfile(G_SofiaAI_GetHardcoreLevel()).aggressionBonus;
            float prefDist = 480.0f;
            if (ent->IsSubclassOfSentient()) {
                Weapon *w = static_cast<Sentient *>(ent)->GetActiveWeapon(WEAPON_MAIN);
                if (w) {
                    prefDist = SofiaAiTactics::PreferredDistance(
                        SofiaAiTactics::ArchetypeFromWeaponName(w->getName().c_str())
                    );
                }
            }
            memset(&uin, 0, sizeof(uin));
            uin.distToPlayer   = sqrtf(distToPlayerSq);
            uin.preferredDist  = prefDist;
            uin.suppression    = st->suppression;
            uin.stalenessSec   = (float)st->stalenessMs * 0.001f;
            uin.hasLkp         = 1;
            uin.isPinned       = st->pinned ? 1 : 0;
            uin.canAdvanceSlot = bb.TryClaimAdvanceSlot() ? 1 : 0;
            uin.canFlankSlot   = bb.TryClaimFlankSlot() ? 1 : 0;
            uin.canGrenadeSlot = bb.TryClaimGrenadeSlot() ? 1 : 0;
            uin.currentAction  = st->lastAction;
            uin.seed           = i + s_tickCounter;

            SofiaMorale_UtilityBias(&st->morale, &supMult, &bndMult, &pshMult);
            uin.playbookMult[0] = s_playbookWeights.weights[0] * supMult;
            uin.playbookMult[1] = s_playbookWeights.weights[1];
            uin.playbookMult[2] = s_playbookWeights.weights[2] * pshMult + aggBonus;
            uin.playbookMult[3] = s_playbookWeights.weights[3] * bndMult;

            st->lastAction = SofiaUtil_SelectAction(&uin, NULL);
            topAction      = (int)st->lastAction;
            st->stalenessMs += SOFIA_TICK_INTERVAL_MS;

            if (st->lastAction == UTILITY_FLANK_DOORWAY || st->lastAction == UTILITY_BOUND_COVER || st->lastAction == UTILITY_PUSH_LKP) {
                float targetPos[3];
                float moveVec[3];
                float len;
                if (st->lastAction == UTILITY_FLANK_DOORWAY && s_portalGraph.flankPortal >= 0 && s_portalGraph.flankPortal < s_portalGraph.count) {
                    targetPos[0] = s_portalGraph.nodes[s_portalGraph.flankPortal].origin[0];
                    targetPos[1] = s_portalGraph.nodes[s_portalGraph.flankPortal].origin[1];
                    targetPos[2] = s_portalGraph.nodes[s_portalGraph.flankPortal].origin[2];
                } else {
                    int sec = bb.PickUnclearedSector(i);
                    bb.SectorTarget(sec, targetPos);
                }
                moveVec[0] = targetPos[0] - ent->origin.x;
                moveVec[1] = targetPos[1] - ent->origin.y;
                moveVec[2] = 0.0f;
                len = sqrtf(moveVec[0] * moveVec[0] + moveVec[1] * moveVec[1]);
                if (len > 32.0f) {
                    moveVec[0] /= len;
                    moveVec[1] /= len;
                    if (SofiaAI_IsMoveSafe(ent, moveVec, SOFIA_MOVE_PROBE_DIST)) {
                        st->moveDir[0] = moveVec[0];
                        st->moveDir[1] = moveVec[1];
                        st->moveDir[2] = 0.0f;
                        st->moveSpeed  = 180.0f;
                        st->moveUntil  = level.inttime + 250;
                    }
                }
            }
        }
    }

    if (g_sofiaAiTelemetry && g_sofiaAiTelemetry->integer && (level.inttime - s_lastTelemTimeMs) >= 2000) {
        sofiaTelemRecord_t rec;
        char json[512];
        s_lastTelemTimeMs = level.inttime;
        memset(&rec, 0, sizeof(rec));
        Q_strncpyz(rec.map, level.mapname.c_str(), sizeof(rec.map));
        rec.timeMs             = level.inttime;
        rec.directorState      = (int)s_director.state;
        rec.directorIntensity  = s_director.intensity;
        rec.activeCombatants   = aliveCount[0] + aliveCount[1];
        rec.avgMorale          = (aliveCount[1] > 0) ? (moraleSum[1] / (float)aliveCount[1]) : 1.0f;
        rec.lkpBeliefRadius    = botManager.GetSofiaBlackboard(1).Belief().beliefRadius;
        rec.playbookWeights[0] = s_playbookWeights.weights[0];
        rec.playbookWeights[1] = s_playbookWeights.weights[1];
        rec.playbookWeights[2] = s_playbookWeights.weights[2];
        rec.playbookWeights[3] = s_playbookWeights.weights[3];
        rec.topUtilityAction   = topAction;
        rec.playerArchetype    = SofiaTelem_ClassifyArchetype(s_avgEngageDist, 0.0f, 0.35f);
        SofiaTelem_Push(&s_telemetry, &rec);
        if (SofiaTelem_FormatJSONL(&rec, json, sizeof(json)) > 0) {
            gi.DPrintf("[SofiaAI] %s", json);
        }
    }
}

#endif /* USE_SOFIA_AI */
