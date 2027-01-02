#include "../sofia_config.h"

#if USE_SOFIA_STEALTH

#include "g_sofia_stealth.h"
#include "g_sofia_stealth_math.h"
#include "g_sofia_acoustic_path_math.h"
#include "../qcommon/sofia_weapon_registry.h"
#include "../ai/g_sofia_ai.h"
#include "../ai/g_sofia_ai_math.h"

#include "../../fgame/g_local.h"
#include "../../fgame/gamecvars.h"
#include "../../fgame/entity.h"
#include "../../fgame/sentient.h"
#include "../../fgame/actor.h"
#include "../../fgame/player.h"

#define SOFIA_STEALTH_TICK_MS       100
#define SOFIA_LOS_GRACE_MS          250
#define SOFIA_DEESCALATE_DELAY_MS   30000
#define SOFIA_MUZZLE_FLASH_MS       1500
#define SOFIA_MAX_SIGHT_DIST        1500.0f
#define SOFIA_PROXIMITY_VIS_RADIUS  180.0f

typedef struct {
    float    suspicion;
    float    lastKnownPos[3];
    int      lastSeenTime;
    int      lastSightCheckTime;
    qboolean hadLOS;
    qboolean wasAlerted;
    qboolean needsDeescalate;
} sofiaStealthState_t;

static sofiaStealthState_t s_stealth[MAX_GENTITIES];
static float               s_playerLight01       = 0.65f;
static int                 s_lastMuzzleFlashTime = -10000;
static int                 s_lastTickTimeMs      = 0;

static Entity *SofiaStealth_GetEntity(int entNum)
{
    if (entNum < 0 || entNum >= MAX_GENTITIES) {
        return NULL;
    }
    return G_GetEntity(entNum);
}

static qboolean SofiaStealth_IsSilencedWeapon(int weaponId)
{
    return (weaponId == SOFIA_WEAPON_HISTANDARD_HDM || weaponId == SOFIA_WEAPON_DELISLE) ? qtrue : qfalse;
}

static qboolean SofiaStealth_IsHeavyWeapon(int weaponId)
{
    switch (weaponId) {
    case SOFIA_WEAPON_BAR:
    case SOFIA_WEAPON_STG44:
    case SOFIA_WEAPON_FG42:
    case SOFIA_WEAPON_VICKERS_BERTHIER:
    case SOFIA_WEAPON_BREDA30:
    case SOFIA_WEAPON_MG42:
    case SOFIA_WEAPON_BREDA38:
    case SOFIA_WEAPON_M1919_30CAL:
    case SOFIA_WEAPON_DTM:
    case SOFIA_WEAPON_FLAK_20MM:
    case SOFIA_WEAPON_PZB41:
        return qtrue;
    default:
        return qfalse;
    }
}

static int SofiaStealth_TraceCallback(
    const float start[3],
    const float end[3],
    int         passEntNum,
    float      *outFraction,
    int        *outSurfFlags,
    void       *ctx)
{
    Entity *skipEnt = SofiaStealth_GetEntity(passEntNum);
    trace_t tr;
    (void)ctx;
    tr = G_Trace(Vector(start), vec_zero, vec_zero, Vector(end), skipEnt, MASK_SOLID, false, "SofiaStealth", true);
    if (outFraction) {
        *outFraction = tr.fraction;
    }
    if (outSurfFlags) {
        *outSurfFlags = tr.surfaceFlags;
    }
    return (tr.fraction < 1.0f) ? 1 : 0;
}

void G_SofiaStealth_Init(void)
{
    G_SofiaStealth_Reset();
}

void G_SofiaStealth_Reset(void)
{
    memset(s_stealth, 0, sizeof(s_stealth));
    s_playerLight01       = 0.65f;
    s_lastMuzzleFlashTime = -10000;
    s_lastTickTimeMs      = 0;
}

void G_SofiaStealth_SetPlayerLight(float light01)
{
    s_playerLight01 = SofiaStealth_Clamp01(light01);
}

float G_SofiaStealth_GetSuspicion(int entNum)
{
    if (entNum <= 0 || entNum >= MAX_GENTITIES) {
        return 0.0f;
    }
    return s_stealth[entNum].suspicion;
}

qboolean G_SofiaStealth_FilterSight(int srcEntNum, int destEntNum, qboolean rawVisible)
{
    Entity *src  = SofiaStealth_GetEntity(srcEntNum);
    Entity *dest = SofiaStealth_GetEntity(destEntNum);
    Actor *act;
    Sentient *destSent;
    sofiaStealthState_t *st;
    int enabled, isActor, aiOff, scripted, disguised, inCombat, sameTeam;
    float dtSec, dist, horizSpeed, light, vis, awareness;
    int isCrouched = 0;

    if (!rawVisible || !src || !dest || srcEntNum <= 0 || srcEntNum >= MAX_GENTITIES) {
        return rawVisible;
    }
    if (!dest->IsSubclassOfPlayer()) {
        return rawVisible;
    }

    enabled  = (g_sofiaStealth && g_sofiaStealth->integer != 0) ? 1 : 0;
    isActor  = src->IsSubclassOfActor() ? 1 : 0;
    act      = isActor ? static_cast<Actor *>(src) : NULL;
    destSent = dest->IsSubclassOfSentient() ? static_cast<Sentient *>(dest) : NULL;

    aiOff     = (act && !act->m_bDoAI) ? 1 : 0;
    scripted  = (act && (act->m_bAnimScriptSet || act->m_bScriptGoalValid)) ? 1 : 0;
    disguised = ((act && act->m_bEnemyIsDisguised) || (destSent && destSent->m_bIsDisguised)) ? 1 : 0;
    inCombat  = (act && act->m_ThinkState == THINKSTATE_ATTACK) ? 1 : 0;
    sameTeam  = (act && destSent && act->m_Team == destSent->m_Team) ? 1 : 0;

    if (SofiaStealth_ShouldBypassFilter(enabled, isActor, aiOff, scripted, disguised, inCombat, sameTeam)) {
        return rawVisible;
    }

    st = &s_stealth[srcEntNum];
    if (st->lastSightCheckTime <= 0 || level.inttime < st->lastSightCheckTime) {
        dtSec = 0.05f;
    } else {
        dtSec = (float)(level.inttime - st->lastSightCheckTime) * 0.001f;
        if (dtSec > 0.25f) {
            dtSec = 0.25f;
        }
    }
    st->lastSightCheckTime = level.inttime;

    {
        Player *pl = static_cast<Player *>(dest);
        isCrouched = (pl->client && (pl->client->ps.pm_flags & PMF_DUCKED)) ? 1 : 0;
    }
    horizSpeed = sqrtf(dest->velocity.x * dest->velocity.x + dest->velocity.y * dest->velocity.y);
    dist       = (dest->origin - src->origin).length();

    light = SofiaStealth_LightFactor(s_playerLight01);
    light = SofiaStealth_ApplyMuzzleFlash(light, level.inttime - s_lastMuzzleFlashTime, SOFIA_MUZZLE_FLASH_MS);
    vis   = SofiaStealth_CalcVisibility(light, isCrouched, horizSpeed);
    vis   = SofiaStealth_ApplyProximityVis(vis, dist, SOFIA_PROXIMITY_VIS_RADIUS);

    awareness = SofiaAI_DifficultyProfile(G_SofiaAI_GetHardcoreLevel()).awarenessScale;
    st->suspicion = SofiaStealth_StepSuspicion(
        st->suspicion, 1, vis * SofiaStealth_HighAlertFillMult(st->wasAlerted) * awareness,
        dist, SOFIA_MAX_SIGHT_DIST, dtSec
    );
    st->hadLOS          = qtrue;
    st->lastSeenTime    = level.inttime;
    st->lastKnownPos[0] = dest->origin.x;
    st->lastKnownPos[1] = dest->origin.y;
    st->lastKnownPos[2] = dest->origin.z;

    if (st->suspicion >= 1.0f) {
        st->wasAlerted      = qtrue;
        st->needsDeescalate = qtrue;
        return qtrue;
    }
    return qfalse;
}

float G_SofiaStealth_ScaleAudibleRange(int srcEntNum, const float pos[3], int eventType, float baseRange)
{
    Entity *src = SofiaStealth_GetEntity(srcEntNum);
    Player *pl;
    int isCrouched = 0, isMetal = 0, isWood = 0, isSoft = 0, wallBlocked = 0;
    float downEnd[3];
    trace_t tr;

    if (!g_sofiaStealth || !g_sofiaStealth->integer || !src || !src->IsSubclassOfPlayer() || !pos || baseRange <= 0.0f) {
        return baseRange;
    }
    if (eventType != AI_EVENT_FOOTSTEP && eventType != AI_EVENT_WEAPON_FIRE && eventType != AI_EVENT_MISC) {
        return baseRange;
    }
    pl = static_cast<Player *>(src);
    if (pl->m_bIsDisguised) {
        return baseRange;
    }
    isCrouched = (pl->client && (pl->client->ps.pm_flags & PMF_DUCKED)) ? 1 : 0;

    downEnd[0] = pos[0];
    downEnd[1] = pos[1];
    downEnd[2] = pos[2] - 48.0f;
    tr = G_Trace(Vector(pos), vec_zero, vec_zero, Vector(downEnd), src, MASK_SOLID, false, "SofiaStealthFloor", true);
    if (tr.fraction < 1.0f) {
        isMetal = (tr.surfaceFlags & SURF_METAL) ? 1 : 0;
        isWood  = (tr.surfaceFlags & SURF_WOOD) ? 1 : 0;
        isSoft  = (tr.surfaceFlags & (SURF_GRASS | SURF_SNOW | SURF_SAND | SURF_DIRT | SURF_MUD)) ? 1 : 0;
    }

    return SofiaStealth_CalcNoiseRadius(baseRange, isMetal, isWood, isSoft, isCrouched, wallBlocked);
}

void G_SofiaStealth_OnPlayerFire(int weaponId)
{
    if (!g_sofiaStealth || !g_sofiaStealth->integer) {
        return;
    }
    if (!SofiaStealth_IsSilencedWeapon(weaponId)) {
        s_lastMuzzleFlashTime = level.inttime;
    }
}

void G_SofiaStealth_OnGunfire(int shooterEntNum, const float muzzlePos[3], int weaponId)
{
    Entity *shooter = SofiaStealth_GetEntity(shooterEntNum);
    int isSilenced, isHeavy, i;
    float baseRadius;

    if (!g_sofiaStealth || !g_sofiaStealth->integer || !shooter || !muzzlePos) {
        return;
    }
    isSilenced = SofiaStealth_IsSilencedWeapon(weaponId) ? 1 : 0;
    isHeavy    = SofiaStealth_IsHeavyWeapon(weaponId) ? 1 : 0;
    baseRadius = SofiaStealth_GunfireRadius(isSilenced, isHeavy, 0);

    for (i = 0; i < MAX_GENTITIES; i++) {
        Entity *ent = SofiaStealth_GetEntity(i);
        Actor *act;
        float listenerPos[3];
        sofiaAcousticPath_t path;
        float dist;

        if (!ent || i == shooterEntNum || ent->IsDead() || !ent->IsSubclassOfActor()) {
            continue;
        }
        act = static_cast<Actor *>(ent);
        if (!act->m_bDoAI || act->m_bAnimScriptSet || act->m_bScriptGoalValid || act->m_bEnemyIsDisguised) {
            continue;
        }
        if (shooter->IsSubclassOfSentient() && act->m_Team == static_cast<Sentient *>(shooter)->m_Team) {
            continue;
        }

        dist = (ent->origin - Vector(muzzlePos)).length();
        if (dist > baseRadius) {
            continue;
        }

        listenerPos[0] = ent->origin.x;
        listenerPos[1] = ent->origin.y;
        listenerPos[2] = ent->origin.z + 48.0f;
        SofiaAcoustic_EvalPath(muzzlePos, listenerPos, shooterEntNum, SofiaStealth_TraceCallback, NULL, &path);

        if (dist <= SofiaStealth_GunfireRadius(isSilenced, isHeavy, (path.type != SOFIA_ACOUSTIC_CLEAR) ? 1 : 0)) {
            G_SofiaAI_SetAcousticCue(i, path.apparentPos, path.incomingDir, (int)path.type);
        }
    }
}

void G_SofiaStealth_OnDistractionLure(const float impactPos[3], int surfFlags, float baseRadius)
{
    int i;
    float mult = 1.0f;
    if (!g_sofiaStealth || !g_sofiaStealth->integer || !impactPos || baseRadius <= 0.0f) {
        return;
    }
    if (surfFlags & SURF_METAL) {
        mult = 1.30f;
    } else if (surfFlags & SURF_WOOD) {
        mult = 1.10f;
    }
    for (i = 0; i < MAX_GENTITIES; i++) {
        Entity *ent = SofiaStealth_GetEntity(i);
        Actor *act;
        if (!ent || ent->IsDead() || !ent->IsSubclassOfActor()) {
            continue;
        }
        act = static_cast<Actor *>(ent);
        if (!act->m_bDoAI || act->m_bAnimScriptSet || act->m_bScriptGoalValid) {
            continue;
        }
        if ((ent->origin - Vector(impactPos)).length() <= baseRadius * mult) {
            float dir[3] = {impactPos[0] - ent->origin.x, impactPos[1] - ent->origin.y, 0.0f};
            G_SofiaAI_SetAcousticCue(i, impactPos, dir, (int)SOFIA_ACOUSTIC_CLEAR);
        }
    }
}

qboolean G_SofiaStealth_IsPlayerInShadowOrSilent(int playerEntNum)
{
    Entity *pl = SofiaStealth_GetEntity(playerEntNum);
    if (!pl || !pl->IsSubclassOfPlayer()) {
        return qfalse;
    }
    return (s_playerLight01 < 0.35f) ? qtrue : qfalse;
}

void G_SofiaStealth_Tick(void)
{
    float dtSec;
    int i;

    if (!g_sofiaStealth || !g_sofiaStealth->integer) {
        return;
    }
    if (level.inttime - s_lastTickTimeMs < SOFIA_STEALTH_TICK_MS) {
        return;
    }
    dtSec = (s_lastTickTimeMs > 0) ? ((float)(level.inttime - s_lastTickTimeMs) * 0.001f) : 0.1f;
    s_lastTickTimeMs = level.inttime;

    for (i = 0; i < MAX_GENTITIES; i++) {
        sofiaStealthState_t *st = &s_stealth[i];
        if (st->suspicion <= 0.0f && !st->needsDeescalate) {
            continue;
        }
        if (level.inttime - st->lastSeenTime > SOFIA_LOS_GRACE_MS) {
            st->hadLOS    = qfalse;
            st->suspicion = SofiaStealth_StepSuspicion(st->suspicion, 0, 0.0f, 0.0f, SOFIA_MAX_SIGHT_DIST, dtSec);
        }
        if (st->needsDeescalate &&
            SofiaStealth_ShouldDeescalate(st->suspicion, level.inttime - st->lastSeenTime, SOFIA_DEESCALATE_DELAY_MS)) {
            st->needsDeescalate = qfalse;
            st->wasAlerted      = qfalse;
            G_SofiaAI_OnDeescalate(i);
        }
    }
}

#endif /* USE_SOFIA_STEALTH */
