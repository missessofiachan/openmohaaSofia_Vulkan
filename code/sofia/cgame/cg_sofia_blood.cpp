#include "cg_sofia_blood.h"

#if USE_SOFIA_BLOOD

#include "cg_sofia_blood_math.h"
#include "../qcommon/sofia_weapon_registry.h"
#include "../../cgame/cg_local.h"

#define MAX_SOFIA_BLOOD_MIST 96
#define MAX_SOFIA_LENS_FLECKS 12
#define MAX_SOFIA_CORPSE_CANDIDATES 16
#define MAX_SOFIA_TERRAIN_DECALS 96

typedef struct {
    int       active;
    int       spawnTimeMs;
    vec3_t    origin;
    vec3_t    normal;
    float     radius;
    float     rollDeg;
    float     alpha;
    float     lightRgb[3];
    qhandle_t shader;
} sofiaTerrainDecal_t;

typedef struct {
    int                active;
    int                entNum;
    vec3_t             lastOrigin;
    int                settleStartMs;
    sofia_blood_tier_t tier;
} sofiaCorpseCandidate_t;

typedef struct {
    int       active;
    int       entNum;
    int       spawnTimeMs;
    vec3_t    origin;
    vec3_t    normal;
    float     startDelaySec;
    float     growDurationSec;
    float     startRadius;
    float     maxRadius;
    float     targetAlpha;
    float     rollDeg;
    int       variant;
    float     lightRgb[3];
} sofiaCorpsePool_t;

typedef enum {
    SOFIA_PARTICLE_MIST = 0,
    SOFIA_PARTICLE_CLOTH_DUST,
    SOFIA_PARTICLE_DROPLET
} sofiaParticleKind_t;

typedef struct {
    int                 startTime;
    int                 duration;
    float               startSize;
    float               endSize;
    float               maxAlpha;
    float               dragCoeff;
    float               gravity;
    vec3_t              origin;
    vec3_t              dir;
    float               speed;
    byte                rgb[3];
    sofiaParticleKind_t kind;
    int                 variant;
} sofiaBloodMist_t;

typedef struct {
    int   startTime;
    int   duration;
    float normX;
    float normY;
    float sizePx;
    float maxAlpha;
    int   variant;
} sofiaLensFleck_t;

typedef struct {
    int    active;
    int    spawnTimeMs;
    vec3_t origin;
    vec3_t normal;
    float  yawDeg;
    float  halfSize;
    float  alpha;
    int    isRight;
    float  lightRgb[3];
} sofiaFootprint_t;

static cvar_t                      *s_cg_sofiaBlood;
static cvar_t                      *s_cg_sofiaBloodScale;
static cvar_t                      *s_cg_sofiaBloodTime;
static cvar_t                      *s_cg_sofiaBloodLens;
static cvar_t                      *s_cg_sofiaBloodLensTime;
static cvar_t                      *s_cg_sofiaBloodFootprints;
static cvar_t                      *s_cg_sofiaBloodPoolChance;
static cvar_t                      *s_cg_sofiaBloodDecalChance;
static qhandle_t                    s_sofiaBloodPools[SOFIA_BLOOD_POOL_COUNT][SOFIA_BLOOD_POOL_VARIANTS];
static qhandle_t                    s_sofiaLensShaders[SOFIA_BLOOD_LENS_VARIANTS];
static qhandle_t                    s_sofiaBootShaders[2];
static sofiaBloodMist_t             s_sofiaBloodMist[MAX_SOFIA_BLOOD_MIST];
static int                          s_sofiaBloodMistHead;
static sofiaLensFleck_t             s_sofiaLensFlecks[MAX_SOFIA_LENS_FLECKS];
static int                          s_sofiaLensFleckHead;
static sofia_blood_drip_queue_t     s_sofiaDripQueue;
static sofia_blood_burst_throttle_t s_sofiaBurstThrottle;
static sofiaCorpseCandidate_t       s_corpseCandidates[MAX_SOFIA_CORPSE_CANDIDATES];
static sofiaCorpsePool_t            s_corpsePools[SOFIA_BLOOD_MAX_CORPSE_POOLS];
static int                          s_corpsePoolHead = 0;
static sofiaFootprint_t             s_footprints[SOFIA_BLOOD_MAX_FOOTPRINTS];
static int                          s_footprintHead      = 0;
static sofiaTerrainDecal_t          s_terrainDecals[MAX_SOFIA_TERRAIN_DECALS];
static int                          s_terrainDecalHead   = 0;
static int                          s_bootStepsRemaining = 0;
static int                          s_bootIsRight        = 0;
static vec3_t                       s_bootLastPos        = {0.0f, 0.0f, 0.0f};
static float                        s_bootStrideAccum    = 0.0f;
static int                          s_bootInPool         = 0;
static int                          s_bootHasLastPos     = 0;
static sofia_blood_tier_t           s_lastWoundTier  = SOFIA_BLOOD_TIER_DEFAULT;
static uint32_t                     s_sofiaRngState = 0x5A17C3B1u;
static int                          s_lastPoolVariant[SOFIA_BLOOD_POOL_COUNT] = {-1, -1, -1, -1, -1};
static int                          s_lastLensVariant   = -1;
static int                          s_lastLensTimeMs    = -10000;
static int                          s_lastLocalFireTime = -10000;
static int                          s_lastVMAnimChanged = -1;
static char                         s_lastLocalFireWeapon[64];

static qhandle_t CG_SofiaBlood_PickPoolShader(sofia_blood_pool_t pool, int *outVariant)
{
    int variant = CG_SofiaBlood_PickShaderVariant(
        SOFIA_BLOOD_POOL_VARIANTS, s_lastPoolVariant[pool], &s_sofiaRngState
    );
    s_lastPoolVariant[pool] = variant;
    if (outVariant) {
        *outVariant = variant;
    }
    return s_sofiaBloodPools[pool][variant];
}

static void CG_SofiaBlood_SampleWorldLight(const vec3_t pos, float outLight[3])
{
    vec3_t vLight;
    if (cgi.R_GetLightingForSmoke) {
        cgi.R_GetLightingForSmoke(vLight, pos);
        outLight[0] = vLight[0];
        outLight[1] = vLight[1];
        outLight[2] = vLight[2];
    } else {
        outLight[0] = 0.65f;
        outLight[1] = 0.65f;
        outLight[2] = 0.65f;
    }
}

static int CG_SofiaBlood_IsZoomedOrOptic(void)
{
    const char *weaponstring = "";
    if (!cg.snap) {
        return 0;
    }
    if (cg.snap->ps.activeItems[1] >= 0) {
        weaponstring = CG_ConfigString(CS_WEAPONS + cg.snap->ps.activeItems[1]);
    }
    if (!Q_stricmp(weaponstring, "Spy Camera") || !Q_stricmp(weaponstring, "Binoculars")) {
        return 1;
    }
    if (cg.snap->ps.stats[STAT_INZOOM] && cg.snap->ps.stats[STAT_INZOOM] <= 30) {
        return 1;
    }
    return 0;
}

static void CG_SofiaBlood_UpdateLocalFireTracker(void)
{
    usercmd_t ucmd;
    int       cmdNum;

    if (!cg.snap) {
        return;
    }

    if (cg.snap->ps.iViewModelAnimChanged != s_lastVMAnimChanged) {
        s_lastVMAnimChanged = cg.snap->ps.iViewModelAnimChanged;
        if (cg.snap->ps.iViewModelAnim == VM_ANIM_FIRE ||
            cg.snap->ps.iViewModelAnim == VM_ANIM_FIRE_SECONDARY) {
            const char *wname = (cg.snap->ps.activeItems[1] >= 0)
                                    ? CG_ConfigString(CS_WEAPONS + cg.snap->ps.activeItems[1])
                                    : "";
            s_lastLocalFireTime = cg.time;
            Q_strncpyz(s_lastLocalFireWeapon, wname, sizeof(s_lastLocalFireWeapon));
        }
    }

    cmdNum = cgi.GetCurrentCmdNumber();
    if (cgi.GetUserCmd(cmdNum, &ucmd)) {
        if (ucmd.buttons & (BUTTON_ATTACKLEFT | BUTTON_ATTACKRIGHT)) {
            s_lastLocalFireTime = cg.time;
        }
    }
}

static sofia_blood_weapon_profile_t CG_SofiaBlood_AttributeWeaponProfile(const vec3_t impactPos)
{
    vec3_t      toImpact;
    float       dot;
    const char *weaponName = "";

    if (!cg.snap || (cg.time - s_lastLocalFireTime) > 1200) {
        return CG_SofiaBlood_MakeProfile(SOFIA_BLOOD_TIER_DEFAULT);
    }

    VectorSubtract(impactPos, cg.refdef.vieworg, toImpact);
    if (VectorNormalize(toImpact) < 1e-4f) {
        return CG_SofiaBlood_MakeProfile(SOFIA_BLOOD_TIER_DEFAULT);
    }

    dot = DotProduct(toImpact, cg.refdef.viewaxis[0]);
    if (dot <= 0.25f) {
        return CG_SofiaBlood_MakeProfile(SOFIA_BLOOD_TIER_DEFAULT);
    }

    if (s_lastLocalFireWeapon[0]) {
        return CG_SofiaBlood_ProfileForWeapon(s_lastLocalFireWeapon);
    }
    if (cg.snap->ps.activeItems[1] >= 0) {
        weaponName = CG_ConfigString(CS_WEAPONS + cg.snap->ps.activeItems[1]);
    }
    if (weaponName && weaponName[0]) {
        return CG_SofiaBlood_ProfileForWeapon(weaponName);
    }

    if (cg.snap->ps.pm_flags & PMF_TURRET) {
        return CG_SofiaBlood_ProfileForWeapon("mg42");
    }

    return CG_SofiaBlood_MakeProfile(SOFIA_BLOOD_TIER_DEFAULT);
}

static void CG_SofiaBlood_BuildConeDir(const vec3_t baseDir, float coneDeg, float azimDeg, vec3_t outDir)
{
    vec3_t right, up, perp;
    float  coneRad = DEG2RAD(coneDeg);
    float  azimRad = DEG2RAD(azimDeg);
    float  sinCone = sinf(coneRad);
    float  cosCone = cosf(coneRad);

    PerpendicularVector(right, baseDir);
    CrossProduct(baseDir, right, up);

    VectorScale(right, cosf(azimRad), perp);
    VectorMA(perp, sinf(azimRad), up, perp);

    VectorScale(baseDir, cosCone, outDir);
    VectorMA(outDir, sinCone, perp, outDir);
    VectorNormalize(outDir);
}

static void CG_SofiaBlood_PushParticle(
    const vec3_t        origin,
    const vec3_t        dir,
    float               speed,
    float               dragCoeff,
    float               gravity,
    int                 duration,
    float               startSize,
    float               endSize,
    float               maxAlpha,
    const float         rgb[3],
    sofiaParticleKind_t kind,
    int                 variant)
{
    sofiaBloodMist_t *p = &s_sofiaBloodMist[s_sofiaBloodMistHead % MAX_SOFIA_BLOOD_MIST];
    s_sofiaBloodMistHead++;

    p->startTime = cg.time;
    p->duration  = duration;
    p->startSize = startSize;
    p->endSize   = endSize;
    p->maxAlpha  = maxAlpha;
    p->dragCoeff = dragCoeff;
    p->gravity   = gravity;
    p->speed     = speed;
    p->kind      = kind;
    p->variant   = variant;
    VectorCopy(origin, p->origin);
    VectorCopy(dir, p->dir);
    VectorNormalize(p->dir);
    {
        int r = (int)(rgb[0] * 255.0f);
        int g = (int)(rgb[1] * 255.0f);
        int b = (int)(rgb[2] * 255.0f);
        p->rgb[0] = (byte)(r < 0 ? 0 : (r > 255 ? 255 : r));
        p->rgb[1] = (byte)(g < 0 ? 0 : (g > 255 ? 255 : g));
        p->rgb[2] = (byte)(b < 0 ? 0 : (b > 255 ? 255 : b));
    }
}

extern "C" void CG_SofiaBlood_RegisterCvars(void)
{
    s_cg_sofiaBlood      = cgi.Cvar_Get("cg_sofiaBlood", "1", CVAR_ARCHIVE);
    s_cg_sofiaBloodScale = cgi.Cvar_Get("cg_sofiaBloodScale", "1.0", CVAR_ARCHIVE);
    s_cg_sofiaBloodTime  = cgi.Cvar_Get("cg_sofiaBloodTime", "120", CVAR_ARCHIVE);
    s_cg_sofiaBloodLens     = cgi.Cvar_Get("cg_sofiaBloodLens", "1", CVAR_ARCHIVE);
    s_cg_sofiaBloodLensTime = cgi.Cvar_Get("cg_sofiaBloodLensTime", "1.8", CVAR_ARCHIVE);
    s_cg_sofiaBloodFootprints = cgi.Cvar_Get("cg_sofiaBloodFootprints", "1", CVAR_ARCHIVE);
    s_cg_sofiaBloodPoolChance  = cgi.Cvar_Get("cg_sofiaBloodPoolChance", "2.0", CVAR_ARCHIVE);
    s_cg_sofiaBloodDecalChance = cgi.Cvar_Get("cg_sofiaBloodDecalChance", "2.0", CVAR_ARCHIVE);
}

extern "C" void CG_SofiaBlood_Reset(void)
{
    memset(s_sofiaBloodMist, 0, sizeof(s_sofiaBloodMist));
    s_sofiaBloodMistHead = 0;
    memset(s_sofiaLensFlecks, 0, sizeof(s_sofiaLensFlecks));
    s_sofiaLensFleckHead = 0;
    CG_SofiaBlood_DripQueueReset(&s_sofiaDripQueue);
    memset(&s_sofiaBurstThrottle, 0, sizeof(s_sofiaBurstThrottle));
    memset(s_corpseCandidates, 0, sizeof(s_corpseCandidates));
    memset(s_corpsePools, 0, sizeof(s_corpsePools));
    s_corpsePoolHead = 0;
    memset(s_footprints, 0, sizeof(s_footprints));
    s_footprintHead      = 0;
    memset(s_terrainDecals, 0, sizeof(s_terrainDecals));
    s_terrainDecalHead   = 0;
    s_bootStepsRemaining = 0;
    s_bootIsRight        = 0;
    s_bootStrideAccum    = 0.0f;
    s_bootInPool         = 0;
    s_bootHasLastPos     = 0;
    s_lastWoundTier  = SOFIA_BLOOD_TIER_DEFAULT;
    s_lastLocalFireTime      = -10000;
    s_lastLensTimeMs         = -10000;
    s_lastLensVariant        = -1;
    s_lastVMAnimChanged      = -1;
    s_lastLocalFireWeapon[0] = '\0';
}

static void CG_SofiaBlood_EnsureMedia(void)
{
    static const char *s_poolNames[SOFIA_BLOOD_POOL_COUNT] = {
        "primary", "streak", "cluster", "soak", "puff"
    };
    int pool, v;
    if (s_sofiaBloodPools[SOFIA_BLOOD_POOL_PRIMARY][0]) {
        return;
    }
    for (pool = 0; pool < SOFIA_BLOOD_POOL_COUNT; pool++) {
        for (v = 0; v < SOFIA_BLOOD_POOL_VARIANTS; v++) {
            s_sofiaBloodPools[pool][v] = cgi.R_RegisterShader(
                va("sofia_blood_%s_%02d", s_poolNames[pool], v + 1)
            );
        }
    }
    for (v = 0; v < SOFIA_BLOOD_LENS_VARIANTS; v++) {
        const char *sname = va("sofia_blood_lens_%02d", v + 1);
        s_sofiaLensShaders[v] = cgi.R_RegisterShaderNoMip(sname);
        if (!s_sofiaLensShaders[v]) {
            s_sofiaLensShaders[v] = cgi.R_RegisterShader(sname);
        }
    }
    s_sofiaBootShaders[0] = cgi.R_RegisterShader("sofia_blood_boot_l");
    s_sofiaBootShaders[1] = cgi.R_RegisterShader("sofia_blood_boot_r");
}

extern "C" void CG_SofiaBlood_RegisterMedia(void)
{
    memset(s_sofiaBloodPools, 0, sizeof(s_sofiaBloodPools));
    memset(s_sofiaLensShaders, 0, sizeof(s_sofiaLensShaders));
    memset(s_sofiaBootShaders, 0, sizeof(s_sofiaBootShaders));
    CG_SofiaBlood_EnsureMedia();
    CG_SofiaBlood_Reset();
}

static void CG_SofiaBlood_PushTerrainDecal(
    qhandle_t    shader,
    const vec3_t origin,
    const vec3_t normal,
    float        radius,
    float        rollDeg,
    float        alpha,
    const float  worldLight[3])
{
    sofiaTerrainDecal_t *d;
    if (!shader) return;
    d = &s_terrainDecals[s_terrainDecalHead % MAX_SOFIA_TERRAIN_DECALS];
    s_terrainDecalHead = (s_terrainDecalHead + 1) % MAX_SOFIA_TERRAIN_DECALS;
    d->active      = 1;
    d->spawnTimeMs = cg.time;
    VectorCopy(origin, d->origin);
    VectorCopy(normal, d->normal);
    d->radius  = radius;
    d->rollDeg = rollDeg;
    d->alpha   = alpha;
    d->shader  = shader;
    CG_SofiaBlood_ModulateWorldLight(0.96f, 0.88f, 0.88f, worldLight[0], worldLight[1], worldLight[2], 0.35f, d->lightRgb);
}

static void CG_SofiaBlood_GetCorpseAnchor(int entNum, vec3_t outPos)
{
    centity_t   *cent = &cg_entities[entNum];
    refEntity_t *pREnt;
    dtiki_t     *tiki;
    int          iTag = -1;

    VectorCopy(cent->lerpOrigin, outPos);
    pREnt = cgi.R_GetRenderEntity(entNum);
    tiki  = (cent->currentState.modelindex > 0)
                ? cgi.R_Model_GetHandle(cgs.model_draw[cent->currentState.modelindex])
                : NULL;
    if (pREnt && tiki) {
        iTag = cgi.Tag_NumForName(tiki, "Bip01 Pelvis");
        if (iTag < 0) iTag = cgi.Tag_NumForName(tiki, "Bip01 Spine");
        if (iTag < 0) iTag = cgi.Tag_NumForName(tiki, "Bip01 Spine1");
        if (iTag >= 0) {
            orientation_t oTag = cgi.TIKI_Orientation(pREnt, iTag);
            int           i;
            for (i = 0; i < 3; i++) {
                VectorMA(outPos, oTag.origin[i], pREnt->axis[i], outPos);
            }
        }
    }
}

extern "C" void CG_SofiaBlood_AddMist(void)
{
    int        i;
    polyVert_t verts[4];
    vec3_t     right, up;

    if (!s_cg_sofiaBlood) {
        CG_SofiaBlood_RegisterCvars();
    }
    CG_SofiaBlood_EnsureMedia();
    if (!s_cg_sofiaBlood || !s_cg_sofiaBlood->integer || !s_sofiaBloodPools[SOFIA_BLOOD_POOL_PUFF][0]) {
        return;
    }

    CG_SofiaBlood_UpdateLocalFireTracker();

    /* Scan for newly dead bodies & step settled corpse blood pools */
    if (cg.snap) {
        int c, p;
        for (c = 0; c < cg.snap->numEntities; c++) {
            const entityState_t *es = &cg.snap->entities[c];
            int                  entNum = es->number;
            int                  alreadyTracked = 0;
            if (entNum == cg.snap->ps.clientNum || !(es->eFlags & EF_DEAD)) {
                continue;
            }
            for (p = 0; p < SOFIA_BLOOD_MAX_CORPSE_POOLS; p++) {
                if (s_corpsePools[p].active && s_corpsePools[p].entNum == entNum) {
                    alreadyTracked = 1;
                    break;
                }
            }
            if (!alreadyTracked) {
                for (p = 0; p < MAX_SOFIA_CORPSE_CANDIDATES; p++) {
                    if (s_corpseCandidates[p].active && s_corpseCandidates[p].entNum == entNum) {
                        alreadyTracked = 1;
                        break;
                    }
                }
            }
            if (!alreadyTracked) {
                for (p = 0; p < MAX_SOFIA_CORPSE_CANDIDATES; p++) {
                    if (!s_corpseCandidates[p].active) {
                        s_corpseCandidates[p].active        = 1;
                        s_corpseCandidates[p].entNum        = entNum;
                        CG_SofiaBlood_GetCorpseAnchor(entNum, s_corpseCandidates[p].lastOrigin);
                        s_corpseCandidates[p].settleStartMs = cg.time;
                        s_corpseCandidates[p].tier          = s_lastWoundTier;
                        break;
                    }
                }
            }
        }

        for (c = 0; c < MAX_SOFIA_CORPSE_CANDIDATES; c++) {
            sofiaCorpseCandidate_t *cand = &s_corpseCandidates[c];
            vec3_t                  curOrg, delta;
            if (!cand->active) {
                continue;
            }
            CG_SofiaBlood_GetCorpseAnchor(cand->entNum, curOrg);
            VectorSubtract(curOrg, cand->lastOrigin, delta);
            if (VectorLength(delta) > 2.0f) {
                VectorCopy(curOrg, cand->lastOrigin);
                cand->settleStartMs = cg.time;
                continue;
            }
            if ((cg.time - cand->settleStartMs) < 900) {
                continue;
            }

            {
                sofia_blood_corpse_plan_t plan;
                float                     scale = CG_SofiaBlood_ClampScale(s_cg_sofiaBloodScale ? s_cg_sofiaBloodScale->value : 1.0f);
                float                     poolChance = s_cg_sofiaBloodPoolChance ? s_cg_sofiaBloodPoolChance->value : 1.0f;
                SofiaBlood_PlanCorpsePoolWithChance(cand->tier, scale, poolChance, s_lastPoolVariant[SOFIA_BLOOD_POOL_SOAK], &s_sofiaRngState, &plan);
                cand->active = 0;
                if (!plan.shouldSpawn) {
                    continue;
                }

                /* Spatial deduplication (< 20 units) */
                {
                    int dup = 0;
                    for (p = 0; p < SOFIA_BLOOD_MAX_CORPSE_POOLS; p++) {
                        if (s_corpsePools[p].active) {
                            vec3_t d;
                            VectorSubtract(curOrg, s_corpsePools[p].origin, d);
                            if (VectorLengthSquared(d) < (20.0f * 20.0f)) {
                                dup = 1;
                                break;
                            }
                        }
                    }
                    if (dup) {
                        continue;
                    }
                }

                /* Center + 4-corner perimeter floor validation */
                {
                    trace_t trC, trP;
                    vec3_t  start, end;
                    int     cornerHit[4];
                    float   cornerNZ[4], cornerZ[4];
                    float   off = plan.maxRadius * 0.65f;
                    static const float ox[4] = {1.0f, -1.0f, 0.0f, 0.0f};
                    static const float oy[4] = {0.0f, 0.0f, 1.0f, -1.0f};
                    int     k;

                    VectorSet(start, curOrg[0], curOrg[1], curOrg[2] + 16.0f);
                    VectorSet(end, curOrg[0], curOrg[1], curOrg[2] - 64.0f);
                    CG_Trace(&trC, start, vec3_origin, vec3_origin, end, ENTITYNUM_NONE, MASK_SOLID, qfalse, qtrue, "CG_SofiaCorpsePoolC");

                    for (k = 0; k < 4; k++) {
                        VectorSet(start, curOrg[0] + ox[k] * off, curOrg[1] + oy[k] * off, curOrg[2] + 16.0f);
                        VectorSet(end, curOrg[0] + ox[k] * off, curOrg[1] + oy[k] * off, curOrg[2] - 64.0f);
                        CG_Trace(&trP, start, vec3_origin, vec3_origin, end, ENTITYNUM_NONE, MASK_SOLID, qfalse, qtrue, "CG_SofiaCorpsePoolP");
                        cornerHit[k] = (trP.fraction < 1.0f && !trP.startsolid) ? 1 : 0;
                        cornerNZ[k]  = trP.plane.normal[2];
                        cornerZ[k]   = trP.endpos[2];
                    }

                    if (SofiaBlood_ValidatePoolFootprint(
                            (trC.fraction < 1.0f && !trC.startsolid) ? 1 : 0,
                            trC.surfaceFlags, trC.plane.normal, trC.endpos,
                            cornerHit, cornerNZ, cornerZ)) {
                        sofiaCorpsePool_t *pool = &s_corpsePools[s_corpsePoolHead % SOFIA_BLOOD_MAX_CORPSE_POOLS];
                        float              wl[3];
                        s_corpsePoolHead++;
                        s_lastPoolVariant[SOFIA_BLOOD_POOL_SOAK] = plan.soakVariant;
                        pool->active          = 1;
                        pool->entNum          = cand->entNum;
                        pool->spawnTimeMs     = cg.time;
                        VectorCopy(trC.endpos, pool->origin);
                        VectorCopy(trC.plane.normal, pool->normal);
                        pool->startDelaySec   = plan.startDelaySec;
                        pool->growDurationSec = plan.growDurationSec;
                        pool->startRadius     = plan.startRadius;
                        pool->maxRadius       = plan.maxRadius;
                        pool->targetAlpha     = plan.targetAlpha;
                        pool->rollDeg         = plan.rollDeg;
                        pool->variant         = plan.soakVariant;
                        CG_SofiaBlood_SampleWorldLight(trC.endpos, wl);
                        CG_SofiaBlood_ModulateWorldLight(0.96f, 0.88f, 0.88f, wl[0], wl[1], wl[2], 0.35f, pool->lightRgb);
                    }
                }
            }
        }

        /* Render active corpse blood pools */
        for (p = 0; p < SOFIA_BLOOD_MAX_CORPSE_POOLS; p++) {
            const sofiaCorpsePool_t  *pool = &s_corpsePools[p];
            sofia_blood_corpse_eval_t ev;
            qhandle_t                 shader;
            vec3_t                    axisRight, axisUp, center, rVec, uVec, tmpR;
            polyVert_t                pVerts[4];
            byte                      rB, gB, bB, aB;
            int                       v;

            if (!pool->active) {
                continue;
            }
            ev = SofiaBlood_EvalCorpsePool(
                (float)(cg.time - pool->spawnTimeMs) * 0.001f,
                pool->startDelaySec, pool->growDurationSec,
                pool->startRadius, pool->maxRadius, pool->targetAlpha
            );
            if (!ev.active) {
                continue;
            }
            shader = s_sofiaBloodPools[SOFIA_BLOOD_POOL_SOAK][pool->variant & 3];
            if (!shader) {
                continue;
            }

            PerpendicularVector(tmpR, pool->normal);
            RotatePointAroundVector(axisRight, pool->normal, tmpR, pool->rollDeg);
            CrossProduct(pool->normal, axisRight, axisUp);
            VectorScale(axisRight, ev.radius, rVec);
            VectorScale(axisUp, ev.radius, uVec);
            VectorMA(pool->origin, 1.25f, pool->normal, center);

            VectorSubtract(center, rVec, pVerts[0].xyz);
            VectorAdd(pVerts[0].xyz, uVec, pVerts[0].xyz);
            pVerts[0].st[0] = 0.0f; pVerts[0].st[1] = 0.0f;

            VectorAdd(center, rVec, pVerts[1].xyz);
            VectorAdd(pVerts[1].xyz, uVec, pVerts[1].xyz);
            pVerts[1].st[0] = 1.0f; pVerts[1].st[1] = 0.0f;

            VectorAdd(center, rVec, pVerts[2].xyz);
            VectorSubtract(pVerts[2].xyz, uVec, pVerts[2].xyz);
            pVerts[2].st[0] = 1.0f; pVerts[2].st[1] = 1.0f;

            VectorSubtract(center, rVec, pVerts[3].xyz);
            VectorSubtract(pVerts[3].xyz, uVec, pVerts[3].xyz);
            pVerts[3].st[0] = 0.0f; pVerts[3].st[1] = 1.0f;

            rB = (byte)(pool->lightRgb[0] * ev.oxidation * 255.0f);
            gB = (byte)(pool->lightRgb[1] * ev.oxidation * 255.0f);
            bB = (byte)(pool->lightRgb[2] * ev.oxidation * 255.0f);
            aB = (byte)(ev.alpha * 255.0f);
            for (v = 0; v < 4; v++) {
                pVerts[v].modulate[0] = rB;
                pVerts[v].modulate[1] = gB;
                pVerts[v].modulate[2] = bB;
                pVerts[v].modulate[3] = aB;
            }
            cgi.R_AddPolyToScene(shader, 4, pVerts, 0);
        }
    }

    /* Restrained blood footprints from fresh corpse pools only */
    if (s_cg_sofiaBloodFootprints && s_cg_sofiaBloodFootprints->integer &&
        s_sofiaBootShaders[0] && s_sofiaBootShaders[1] && cg.snap) {
        const playerState_t *ps = &cg.snap->ps;
        int onGround = (ps->groundEntityNum != ENTITYNUM_NONE);
        int inWater  = (CG_PointContents(ps->origin, -1) & MASK_WATER) ? 1 : 0;
        int skipBoot = (ps->stats[STAT_HEALTH] <= 0) || (ps->pm_flags & PMF_TURRET);
        float bloodScale = s_cg_sofiaBloodScale ? s_cg_sofiaBloodScale->value : 1.0f;

        if (inWater || skipBoot) {
            s_bootStepsRemaining = 0;
            s_bootInPool         = 0;
            s_bootHasLastPos     = 0;
        } else {
            int inFreshPool = 0;
            int p;
            for (p = 0; p < SOFIA_BLOOD_MAX_CORPSE_POOLS; p++) {
                const sofiaCorpsePool_t *pool = &s_corpsePools[p];
                float ageSec;
                sofia_blood_corpse_eval_t ev;
                if (!pool->active) continue;
                ageSec = (float)(cg.time - pool->spawnTimeMs) * 0.001f;
                ev = SofiaBlood_EvalCorpsePool(
                    ageSec, pool->startDelaySec, pool->growDurationSec,
                    pool->startRadius, pool->maxRadius, pool->targetAlpha
                );
                if (ev.active && SofiaBlood_CheckPoolStep(
                        ps->origin, onGround, inWater, pool->origin, ev.radius, ageSec, 45.0f)) {
                    inFreshPool = 1;
                    break;
                }
            }

            if (inFreshPool) {
                s_bootStepsRemaining = 5 + (int)(CG_SofiaBlood_NextRandU32(&s_sofiaRngState) & 1u);
                s_bootInPool         = 1;
                s_bootStrideAccum    = 14.0f;
            } else {
                s_bootInPool = 0;
            }

            if (onGround && s_bootStepsRemaining > 0 && !s_bootInPool) {
                if (s_bootHasLastPos) {
                    float dx = ps->origin[0] - s_bootLastPos[0];
                    float dy = ps->origin[1] - s_bootLastPos[1];
                    s_bootStrideAccum += sqrtf(dx * dx + dy * dy);
                }
                VectorCopy(ps->origin, s_bootLastPos);
                s_bootHasLastPos = 1;

                if (s_bootStrideAccum >= 22.0f) {
                    vec3_t bootPos, traceStart, traceEnd;
                    float  velXY[2] = {ps->velocity[0], ps->velocity[1]};
                    float  yawDeg = 0.0f, halfSize = 6.5f;
                    trace_t trC, trT, trH;
                    float  yawRad, fwdX, fwdY;

                    s_bootStrideAccum = 0.0f;
                    SofiaBlood_ComputeBootPose(
                        ps->origin, velXY, cg.refdefViewAngles[YAW],
                        s_bootIsRight, bloodScale, &s_sofiaRngState,
                        bootPos, &yawDeg, &halfSize
                    );

                    yawRad = yawDeg * (3.14159265f / 180.0f);
                    fwdX   = cosf(yawRad);
                    fwdY   = sinf(yawRad);

                    VectorSet(traceStart, bootPos[0], bootPos[1], bootPos[2] + 18.0f);
                    VectorSet(traceEnd,   bootPos[0], bootPos[1], bootPos[2] - 36.0f);
                    CG_Trace(&trC, traceStart, vec3_origin, vec3_origin, traceEnd, ps->clientNum, MASK_SOLID, qfalse, qtrue, "SofiaFootC");

                    VectorSet(traceStart, bootPos[0] + fwdX * 5.5f, bootPos[1] + fwdY * 5.5f, bootPos[2] + 18.0f);
                    VectorSet(traceEnd,   bootPos[0] + fwdX * 5.5f, bootPos[1] + fwdY * 5.5f, bootPos[2] - 36.0f);
                    CG_Trace(&trT, traceStart, vec3_origin, vec3_origin, traceEnd, ps->clientNum, MASK_SOLID, qfalse, qtrue, "SofiaFootT");

                    VectorSet(traceStart, bootPos[0] - fwdX * 5.5f, bootPos[1] - fwdY * 5.5f, bootPos[2] + 18.0f);
                    VectorSet(traceEnd,   bootPos[0] - fwdX * 5.5f, bootPos[1] - fwdY * 5.5f, bootPos[2] - 36.0f);
                    CG_Trace(&trH, traceStart, vec3_origin, vec3_origin, traceEnd, ps->clientNum, MASK_SOLID, qfalse, qtrue, "SofiaFootH");

                    if (SofiaBlood_ValidateBootSurface(
                            trC.fraction < 1.0f, trC.surfaceFlags, trC.plane.normal, trC.endpos,
                            trT.fraction < 1.0f, trT.plane.normal[2], trT.endpos[2],
                            trH.fraction < 1.0f, trH.plane.normal[2], trH.endpos[2])) {
                        int isSoft = (trC.surfaceFlags & (SURF_SNOW | SURF_DIRT | SURF_MUD | SURF_GRASS | SURF_SAND)) ? 1 : 0;
                        int nextSteps = 0;
                        float alpha = SofiaBlood_EvalFootprintStep(s_bootStepsRemaining, isSoft, bloodScale, &nextSteps);
                        s_bootStepsRemaining = nextSteps;

                        if (alpha > 0.01f) {
                            sofiaFootprint_t *fp = &s_footprints[s_footprintHead % SOFIA_BLOOD_MAX_FOOTPRINTS];
                            float light[3];
                            vec3_t lightPos;
                            s_footprintHead = (s_footprintHead + 1) % SOFIA_BLOOD_MAX_FOOTPRINTS;
                            fp->active      = 1;
                            fp->spawnTimeMs = cg.time;
                            VectorCopy(trC.endpos, fp->origin);
                            VectorCopy(trC.plane.normal, fp->normal);
                            fp->yawDeg   = yawDeg;
                            fp->halfSize = halfSize;
                            fp->alpha    = alpha;
                            fp->isRight  = s_bootIsRight;
                            VectorMA(trC.endpos, 2.0f, trC.plane.normal, lightPos);
                            CG_SofiaBlood_SampleWorldLight(lightPos, light);
                            CG_SofiaBlood_ModulateWorldLight(1.0f, 1.0f, 1.0f, light[0], light[1], light[2], 0.35f, fp->lightRgb);
                        }
                    }
                    s_bootIsRight = !s_bootIsRight;
                }
            } else {
                VectorCopy(ps->origin, s_bootLastPos);
                s_bootHasLastPos = 1;
            }
        }

        /* Render active footprints */
        {
            float lifeMs = (s_cg_sofiaBloodTime && s_cg_sofiaBloodTime->value > 0.0f)
                               ? (s_cg_sofiaBloodTime->value * 1000.0f)
                               : 0.0f;
            int f;
            for (f = 0; f < SOFIA_BLOOD_MAX_FOOTPRINTS; f++) {
                sofiaFootprint_t *fp = &s_footprints[f];
                float ageMs, fade = 1.0f;
                polyVert_t fVerts[4];
                vec3_t center, fVec, rVec, fwd, fRight;
                float yawRad;
                byte rB, gB, bB, aB;
                int v;

                if (!fp->active) continue;
                ageMs = (float)(cg.time - fp->spawnTimeMs);
                if (ageMs < 0.0f) continue;
                if (lifeMs > 0.0f) {
                    if (ageMs >= lifeMs) {
                        fp->active = 0;
                        continue;
                    }
                    if (ageMs > lifeMs - 2000.0f) {
                        fade = (lifeMs - ageMs) / 2000.0f;
                        if (fade < 0.0f) fade = 0.0f;
                    }
                }

                yawRad = fp->yawDeg * (3.14159265f / 180.0f);
                VectorSet(fwd, cosf(yawRad), sinf(yawRad), 0.0f);
                CrossProduct(fwd, fp->normal, fRight);
                VectorNormalize(fRight);
                CrossProduct(fp->normal, fRight, fwd);
                VectorNormalize(fwd);

                VectorMA(fp->origin, 1.0f, fp->normal, center);
                VectorScale(fwd, fp->halfSize, fVec);
                VectorScale(fRight, fp->halfSize, rVec);

                VectorSubtract(center, rVec, fVerts[0].xyz);
                VectorAdd(fVerts[0].xyz, fVec, fVerts[0].xyz);
                fVerts[0].st[0] = 0.0f; fVerts[0].st[1] = 0.0f;

                VectorAdd(center, rVec, fVerts[1].xyz);
                VectorAdd(fVerts[1].xyz, fVec, fVerts[1].xyz);
                fVerts[1].st[0] = 1.0f; fVerts[1].st[1] = 0.0f;

                VectorAdd(center, rVec, fVerts[2].xyz);
                VectorSubtract(fVerts[2].xyz, fVec, fVerts[2].xyz);
                fVerts[2].st[0] = 1.0f; fVerts[2].st[1] = 1.0f;

                VectorSubtract(center, rVec, fVerts[3].xyz);
                VectorSubtract(fVerts[3].xyz, fVec, fVerts[3].xyz);
                fVerts[3].st[0] = 0.0f; fVerts[3].st[1] = 1.0f;

                rB = (byte)(fp->lightRgb[0] * 255.0f);
                gB = (byte)(fp->lightRgb[1] * 255.0f);
                bB = (byte)(fp->lightRgb[2] * 255.0f);
                aB = (byte)(fp->alpha * fade * 255.0f);
                for (v = 0; v < 4; v++) {
                    fVerts[v].modulate[0] = rB;
                    fVerts[v].modulate[1] = gB;
                    fVerts[v].modulate[2] = bB;
                    fVerts[v].modulate[3] = aB;
                }
                cgi.R_AddPolyToScene(s_sofiaBootShaders[fp->isRight ? 1 : 0], 4, fVerts, 0);
            }
        }
    }

    /* Render active terrain-safe blood decals */
    {
        float lifeMs = (s_cg_sofiaBloodTime && s_cg_sofiaBloodTime->value > 0.0f)
                           ? (s_cg_sofiaBloodTime->value * 1000.0f)
                           : 0.0f;
        int dIdx;
        for (dIdx = 0; dIdx < MAX_SOFIA_TERRAIN_DECALS; dIdx++) {
            sofiaTerrainDecal_t *d = &s_terrainDecals[dIdx];
            float ageMs, fade = 1.0f;
            vec3_t axisRight, axisUp, center, rVec, uVec, tmpR;
            polyVert_t dVerts[4];
            byte rB, gB, bB, aB;
            int v;

            if (!d->active || !d->shader) continue;
            ageMs = (float)(cg.time - d->spawnTimeMs);
            if (ageMs < 0.0f) continue;
            if (lifeMs > 0.0f) {
                if (ageMs >= lifeMs) {
                    d->active = 0;
                    continue;
                }
                if (ageMs > lifeMs - 2000.0f) {
                    fade = (lifeMs - ageMs) / 2000.0f;
                    if (fade < 0.0f) fade = 0.0f;
                }
            }

            PerpendicularVector(tmpR, d->normal);
            RotatePointAroundVector(axisRight, d->normal, tmpR, d->rollDeg);
            CrossProduct(d->normal, axisRight, axisUp);
            VectorScale(axisRight, d->radius, rVec);
            VectorScale(axisUp, d->radius, uVec);
            VectorMA(d->origin, 1.25f, d->normal, center);

            VectorSubtract(center, rVec, dVerts[0].xyz);
            VectorAdd(dVerts[0].xyz, uVec, dVerts[0].xyz);
            dVerts[0].st[0] = 0.0f; dVerts[0].st[1] = 0.0f;

            VectorAdd(center, rVec, dVerts[1].xyz);
            VectorAdd(dVerts[1].xyz, uVec, dVerts[1].xyz);
            dVerts[1].st[0] = 1.0f; dVerts[1].st[1] = 0.0f;

            VectorAdd(center, rVec, dVerts[2].xyz);
            VectorSubtract(dVerts[2].xyz, uVec, dVerts[2].xyz);
            dVerts[2].st[0] = 1.0f; dVerts[2].st[1] = 1.0f;

            VectorSubtract(center, rVec, dVerts[3].xyz);
            VectorSubtract(dVerts[3].xyz, uVec, dVerts[3].xyz);
            dVerts[3].st[0] = 0.0f; dVerts[3].st[1] = 1.0f;

            rB = (byte)(d->lightRgb[0] * 255.0f);
            gB = (byte)(d->lightRgb[1] * 255.0f);
            bB = (byte)(d->lightRgb[2] * 255.0f);
            aB = (byte)(d->alpha * fade * 255.0f);
            for (v = 0; v < 4; v++) {
                dVerts[v].modulate[0] = rB;
                dVerts[v].modulate[1] = gB;
                dVerts[v].modulate[2] = bB;
                dVerts[v].modulate[3] = aB;
            }
            cgi.R_AddPolyToScene(d->shader, 4, dVerts, 0);
        }
    }

    /* Step delayed gravity drips onto floor / snow */
    {
        float dripPos[3];
        float dripScale;
        float dripLight[3];
        while (CG_SofiaBlood_DripQueueStep(&s_sofiaDripQueue, cg.time, dripPos, &dripScale, dripLight)) {
            trace_t tr;
            vec3_t  start, end;
            VectorCopy(dripPos, start);
            start[0] += CG_SofiaBlood_RandRange(&s_sofiaRngState, -6.0f, 6.0f);
            start[1] += CG_SofiaBlood_RandRange(&s_sofiaRngState, -6.0f, 6.0f);
            VectorCopy(start, end);
            end[2] -= 104.0f;
            CG_Trace(&tr, start, vec3_origin, vec3_origin, end, ENTITYNUM_NONE, MASK_MARK, qfalse, qtrue, "CG_SofiaBloodDrip");
            if (tr.fraction < 1.0f && !tr.startsolid) {
                float rMult = 1.0f, aMult = 1.0f;
                int   allowRun = 0;
                if (CG_SofiaBlood_EvalSurface(tr.surfaceFlags, &rMult, &aMult, &allowRun)) {
                    qhandle_t shader = CG_SofiaBlood_PickPoolShader(SOFIA_BLOOD_POOL_SOAK, NULL);
                    if (shader) {
                        float sz = dripScale * CG_SofiaBlood_RandRange(&s_sofiaRngState, 0.30f, 0.55f) * rMult;
                        CG_ImpactMark(
                            shader, tr.endpos, tr.plane.normal,
                            CG_SofiaBlood_RandRange(&s_sofiaRngState, 0.0f, 360.0f),
                            sz, sz, 0.96f, 0.88f, 0.88f, 0.90f * aMult,
                            (s_cg_sofiaBloodTime && s_cg_sofiaBloodTime->value > 0.0f) ? qtrue : qfalse,
                            qfalse, qtrue, qfalse, 0.5f, 0.5f
                        );
                    }
                }
            }
        }
    }

    VectorCopy(cg.refdef.viewaxis[1], right);
    VectorCopy(cg.refdef.viewaxis[2], up);

    for (i = 0; i < MAX_SOFIA_BLOOD_MIST; i++) {
        const sofiaBloodMist_t *p = &s_sofiaBloodMist[i];
        int                     elapsed;
        float                   t, dt, disp, radius;
        vec3_t                  center, rVec, uVec;
        byte                    aByte;
        qhandle_t               shader;

        if (p->duration <= 0 || cg.time < p->startTime) {
            continue;
        }
        elapsed = cg.time - p->startTime;
        if (elapsed >= p->duration) {
            continue;
        }

        t    = (float)elapsed / (float)p->duration;
        dt   = (float)elapsed * 0.001f;
        disp = CG_SofiaBlood_ComputeDragDisplacement(p->speed, p->dragCoeff, dt);
        VectorMA(p->origin, disp, p->dir, center);
        center[2] -= CG_SofiaBlood_ComputeDropletGravityDrop(dt, p->gravity);

        radius = CG_SofiaBlood_ComputeMistRadius(p->startSize, p->endSize, t);
        aByte  = (byte)CG_SofiaBlood_ComputeMistAlphaByte(p->maxAlpha, t);
        if (aByte == 0) {
            continue;
        }

        VectorScale(right, radius, rVec);
        VectorScale(up, radius, uVec);

        VectorSubtract(center, rVec, verts[0].xyz);
        VectorAdd(verts[0].xyz, uVec, verts[0].xyz);
        verts[0].st[0] = 0.0f;
        verts[0].st[1] = 0.0f;

        VectorAdd(center, rVec, verts[1].xyz);
        VectorAdd(verts[1].xyz, uVec, verts[1].xyz);
        verts[1].st[0] = 1.0f;
        verts[1].st[1] = 0.0f;

        VectorAdd(center, rVec, verts[2].xyz);
        VectorSubtract(verts[2].xyz, uVec, verts[2].xyz);
        verts[2].st[0] = 1.0f;
        verts[2].st[1] = 1.0f;

        VectorSubtract(center, rVec, verts[3].xyz);
        VectorSubtract(verts[3].xyz, uVec, verts[3].xyz);
        verts[3].st[0] = 0.0f;
        verts[3].st[1] = 1.0f;

        for (int v = 0; v < 4; v++) {
            verts[v].modulate[0] = p->rgb[0];
            verts[v].modulate[1] = p->rgb[1];
            verts[v].modulate[2] = p->rgb[2];
            verts[v].modulate[3] = aByte;
        }

        shader = s_sofiaBloodPools[SOFIA_BLOOD_POOL_PUFF][p->variant & 3];
        if (shader) {
            cgi.R_AddPolyToScene(shader, 4, verts, 0);
        }
    }
}

extern "C" void CG_SofiaBlood_Draw2D(void)
{
    int   i;
    float w, h, cx, cy, halfW, halfH;

    if (!s_cg_sofiaBlood || !s_cg_sofiaBlood->integer || !s_cg_sofiaBloodLens || !s_cg_sofiaBloodLens->integer || !cg.snap) {
        return;
    }
    if (CG_SofiaBlood_IsZoomedOrOptic()) {
        return;
    }

    w     = (float)cgs.glconfig.vidWidth;
    h     = (float)cgs.glconfig.vidHeight;
    cx    = w * 0.5f;
    cy    = h * 0.5f;
    halfW = w * 0.5f;
    halfH = h * 0.5f;

    for (i = 0; i < MAX_SOFIA_LENS_FLECKS; i++) {
        const sofiaLensFleck_t *f = &s_sofiaLensFlecks[i];
        int                     elapsed;
        float                   t, alpha, sz;
        vec4_t                  col;
        qhandle_t               shader;

        if (f->duration <= 0 || cg.time < f->startTime) {
            continue;
        }
        elapsed = cg.time - f->startTime;
        if (elapsed >= f->duration) {
            continue;
        }
        shader = s_sofiaLensShaders[f->variant & 7];
        if (!shader) {
            shader = s_sofiaBloodPools[SOFIA_BLOOD_POOL_CLUSTER][f->variant & 3];
        }
        if (!shader) {
            continue;
        }

        t     = (float)elapsed / (float)f->duration;
        alpha = f->maxAlpha * (1.0f - t) * (1.0f - t);
        if (alpha <= 0.01f) {
            continue;
        }

        sz     = f->sizePx * h;
        col[0] = 1.0f;
        col[1] = 1.0f;
        col[2] = 1.0f;
        col[3] = alpha;

        cgi.R_SetColor(col);
        cgi.R_DrawStretchPic(
            cx + f->normX * halfW - sz * 0.5f,
            cy + f->normY * halfH - sz * 0.5f,
            sz,
            sz,
            0.0f, 0.0f, 1.0f, 1.0f,
            shader
        );
    }
    cgi.R_SetColor(NULL);
}

extern "C" void CG_SofiaBlood_SpawnImpact(const vec3_t pos, const vec3_t norm, int large)
{
    sofia_blood_weapon_profile_t prof;
    sofia_blood_impact_plan_t    plan;
    float                        scale;
    float                        worldLight[3];
    float                        bloodRgb[3];
    float                        dustRgb[3];
    vec3_t                       exitDir;
    int                          gMist, gDust, gSat, gDrip;
    int                          i;

    if (!s_cg_sofiaBlood) {
        CG_SofiaBlood_RegisterCvars();
    }
    CG_SofiaBlood_EnsureMedia();
    if (!s_cg_sofiaBlood || !s_cg_sofiaBlood->integer) {
        return;
    }
    if (!s_sofiaBloodPools[SOFIA_BLOOD_POOL_PRIMARY][0]) {
        return;
    }

    scale = CG_SofiaBlood_ClampScale(s_cg_sofiaBloodScale ? s_cg_sofiaBloodScale->value : 1.0f);
    prof  = CG_SofiaBlood_AttributeWeaponProfile(pos);
    s_lastWoundTier = prof.tier;
    CG_SofiaBlood_PlanImpact(&prof, scale, large, &s_sofiaRngState, &plan);

    CG_SofiaBlood_BurstAcquire(
        &s_sofiaBurstThrottle, cg.time, pos,
        plan.mistPuffCount, plan.spawnClothDust,
        (plan.wallDecalCount > 1 ? plan.wallDecalCount - 1 : 0), plan.queueDrip,
        &gMist, &gDust, &gSat, &gDrip
    );

    CG_SofiaBlood_SampleWorldLight(pos, worldLight);
    CG_SofiaBlood_ModulateWorldLight(0.14f, 0.02f, 0.02f, worldLight[0], worldLight[1], worldLight[2], 0.35f, bloodRgb);
    CG_SofiaBlood_ModulateWorldLight(0.76f, 0.70f, 0.62f, worldLight[0], worldLight[1], worldLight[2], 0.30f, dustRgb);

    VectorNegate(norm, exitDir);
    if ((cg.time - s_lastLocalFireTime) <= 350) {
        vec3_t toImp;
        VectorSubtract(pos, cg.refdef.vieworg, toImp);
        if (VectorNormalize(toImp) > 1e-4f) {
            exitDir[0] = exitDir[0] * 0.45f + toImp[0] * 0.55f;
            exitDir[1] = exitDir[1] * 0.45f + toImp[1] * 0.55f;
            exitDir[2] = exitDir[2] * 0.45f + toImp[2] * 0.55f;
        }
    }
    CG_SofiaBlood_ClampExitDir(exitDir, exitDir);

    /* 1. Entry-side uniform cloth / dust micro-puff */
    if (gDust > 0) {
        vec3_t dustOrigin, dustDir;
        int    pVar;
        CG_SofiaBlood_PickPoolShader(SOFIA_BLOOD_POOL_PUFF, &pVar);
        VectorMA(pos, 2.0f, norm, dustOrigin);
        CG_SofiaBlood_BuildConeDir(
            norm,
            CG_SofiaBlood_RandRange(&s_sofiaRngState, 0.0f, 18.0f),
            CG_SofiaBlood_RandRange(&s_sofiaRngState, 0.0f, 360.0f),
            dustDir
        );
        CG_SofiaBlood_PushParticle(
            dustOrigin, dustDir,
            CG_SofiaBlood_RandRange(&s_sofiaRngState, 32.0f, 58.0f),
            7.5f, 18.0f,
            140 + (int)(CG_SofiaBlood_NextRandU32(&s_sofiaRngState) % 100),
            3.5f * scale, 10.5f * scale, 0.34f,
            dustRgb, SOFIA_PARTICLE_CLOTH_DUST, pVar
        );
    }

    /* 2. High-drag aerodynamic exit mist */
    for (i = 0; i < gMist; i++) {
        vec3_t mistOrigin, mistDir;
        int    pVar;
        float  coneDeg = (plan.sprayArchetype == SOFIA_BLOOD_SPRAY_EXIT_JET)
                             ? CG_SofiaBlood_RandRange(&s_sofiaRngState, 2.0f, 12.0f)
                             : CG_SofiaBlood_RandRange(&s_sofiaRngState, 8.0f, 28.0f);
        float  speed   = (plan.sprayArchetype == SOFIA_BLOOD_SPRAY_EXIT_JET)
                             ? CG_SofiaBlood_RandRange(&s_sofiaRngState, 75.0f, 130.0f)
                             : CG_SofiaBlood_RandRange(&s_sofiaRngState, 42.0f, 82.0f);
        int    dur     = (plan.sprayArchetype == SOFIA_BLOOD_SPRAY_TIGHT)
                             ? (160 + (int)(CG_SofiaBlood_NextRandU32(&s_sofiaRngState) % 100))
                             : (220 + (int)(CG_SofiaBlood_NextRandU32(&s_sofiaRngState) % 190));

        CG_SofiaBlood_PickPoolShader(SOFIA_BLOOD_POOL_PUFF, &pVar);
        VectorCopy(pos, mistOrigin);
        mistOrigin[0] += CG_SofiaBlood_RandRange(&s_sofiaRngState, -2.5f, 2.5f);
        mistOrigin[1] += CG_SofiaBlood_RandRange(&s_sofiaRngState, -2.5f, 2.5f);
        mistOrigin[2] += CG_SofiaBlood_RandRange(&s_sofiaRngState, -2.5f, 2.5f);

        CG_SofiaBlood_BuildConeDir(
            exitDir, coneDeg, CG_SofiaBlood_RandRange(&s_sofiaRngState, 0.0f, 360.0f), mistDir
        );

        CG_SofiaBlood_PushParticle(
            mistOrigin, mistDir, speed, 6.8f, 65.0f, dur,
            CG_SofiaBlood_RandRange(&s_sofiaRngState, 6.0f, 9.0f) * plan.mistRadiusScale,
            CG_SofiaBlood_RandRange(&s_sofiaRngState, 18.0f, 30.0f) * plan.mistRadiusScale,
            CG_SofiaBlood_RandRange(&s_sofiaRngState, 0.68f, 0.88f) * plan.mistAlphaScale,
            bloodRgb, SOFIA_PARTICLE_MIST, pVar
        );
    }

    /* 3. Falling gravity-arcing dark micro-droplets */
    for (i = 0; i < plan.dropletCount && i < 3; i++) {
        vec3_t dropDir;
        int    pVar;
        CG_SofiaBlood_PickPoolShader(SOFIA_BLOOD_POOL_PUFF, &pVar);
        CG_SofiaBlood_BuildConeDir(
            exitDir,
            CG_SofiaBlood_RandRange(&s_sofiaRngState, 6.0f, 24.0f),
            CG_SofiaBlood_RandRange(&s_sofiaRngState, 0.0f, 360.0f),
            dropDir
        );
        CG_SofiaBlood_PushParticle(
            pos, dropDir,
            CG_SofiaBlood_RandRange(&s_sofiaRngState, 55.0f, 105.0f),
            2.2f, 260.0f,
            240 + (int)(CG_SofiaBlood_NextRandU32(&s_sofiaRngState) % 140),
            2.6f * scale, 4.2f * scale, 0.85f,
            bloodRgb, SOFIA_PARTICLE_DROPLET, pVar
        );
    }

    /* 4. Wall / cover splatters (1 primary + throttled satellites) */
    {
        float decalChance = s_cg_sofiaBloodDecalChance ? s_cg_sofiaBloodDecalChance->value : 1.0f;
        int   totalWall   = (plan.wallDecalCount > 0 && decalChance > 0.0f) ? (1 + gSat) : 0;
        for (i = 0; i < totalWall; i++) {
            trace_t tr;
            vec3_t  traceDir, end;
            float   rMult = 1.0f, aMult = 1.0f;
            int     allowRun = 0;
            if (decalChance < 1.0f && CG_SofiaBlood_RandFloat01(&s_sofiaRngState) >= decalChance) {
                continue;
            }

            CG_SofiaBlood_BuildConeDir(exitDir, plan.wallConeAnglesDeg[i], plan.wallConeAzimuthDeg[i], traceDir);
            VectorMA(pos, plan.traceDistance, traceDir, end);
            CG_Trace(&tr, pos, vec3_origin, vec3_origin, end, ENTITYNUM_NONE, MASK_MARK, qfalse, qtrue, "CG_SofiaBloodWall");

            if (tr.fraction < 1.0f && !tr.startsolid &&
                CG_SofiaBlood_EvalSurface(tr.surfaceFlags, &rMult, &aMult, &allowRun)) {
                float              attRad, attAlpha, extraSpread;
                sofia_blood_pool_t wallPool = CG_SofiaBlood_SelectWallPool(prof.tier, tr.fraction, i > 0);
                qhandle_t          shader   = CG_SofiaBlood_PickPoolShader(wallPool, NULL);

                CG_SofiaBlood_ComputeWallTransfer(
                    tr.fraction, plan.wallDecalRadii[i], 0.90f, &attRad, &attAlpha, &extraSpread
                );
                if (shader) {
                    float finalRad = attRad * rMult;
                    CG_ImpactMark(
                        shader, tr.endpos, tr.plane.normal,
                        CG_SofiaBlood_RandRange(&s_sofiaRngState, 0.0f, 360.0f),
                        finalRad, finalRad, 0.96f, 0.88f, 0.88f, attAlpha * aMult,
                        (s_cg_sofiaBloodTime && s_cg_sofiaBloodTime->value > 0.0f) ? qtrue : qfalse,
                        qfalse, qtrue, qfalse, 0.5f, 0.5f
                    );
                }
            }
        }
    }

    /* 5. Floor / snow / terrain splatters below target */
    for (i = 0; i < plan.floorDecalCount; i++) {
        trace_t tr;
        vec3_t  start, end;
        float   rMult = 1.0f, aMult = 1.0f;
        float   decalChance = s_cg_sofiaBloodDecalChance ? s_cg_sofiaBloodDecalChance->value : 1.0f;
        int     allowRun = 0;
        if (decalChance <= 0.0f || (decalChance < 1.0f && CG_SofiaBlood_RandFloat01(&s_sofiaRngState) >= decalChance)) {
            continue;
        }

        VectorCopy(pos, start);
        start[0] += plan.floorScatterX[i];
        start[1] += plan.floorScatterY[i];
        VectorCopy(start, end);
        end[2] -= 104.0f;
        CG_Trace(&tr, start, vec3_origin, vec3_origin, end, ENTITYNUM_NONE, MASK_MARK, qfalse, qtrue, "CG_SofiaBloodFloor");

        if (tr.fraction < 1.0f && !tr.startsolid &&
            CG_SofiaBlood_EvalSurface(tr.surfaceFlags, &rMult, &aMult, &allowRun)) {
            qhandle_t shader = CG_SofiaBlood_PickPoolShader(SOFIA_BLOOD_POOL_SOAK, NULL);
            if (shader) {
                float finalRad = plan.floorDecalRadii[i] * rMult;
                float roll     = CG_SofiaBlood_RandRange(&s_sofiaRngState, 0.0f, 360.0f);
                if (tr.surfaceFlags & (SURF_SNOW | SURF_DIRT | SURF_MUD | SURF_GRASS | SURF_SAND | SURF_FOLIAGE)) {
                    CG_SofiaBlood_PushTerrainDecal(shader, tr.endpos, tr.plane.normal, finalRad, roll, 0.92f * aMult, worldLight);
                } else {
                    CG_ImpactMark(
                        shader, tr.endpos, tr.plane.normal, roll,
                        finalRad, finalRad, 0.96f, 0.88f, 0.88f, 0.92f * aMult,
                        (s_cg_sofiaBloodTime && s_cg_sofiaBloodTime->value > 0.0f) ? qtrue : qfalse,
                        qfalse, qtrue, qfalse, 0.5f, 0.5f
                    );
                }
            }
        }
    }

    /* 6. Delayed secondary gravity drips */
    if (gDrip > 0) {
        int dripCount = 2 + (int)(CG_SofiaBlood_NextRandU32(&s_sofiaRngState) % 3);
        CG_SofiaBlood_DripQueuePush(
            &s_sofiaDripQueue, pos, cg.time, dripCount, 12.0f * prof.decalScale * scale, worldLight
        );
    }

    /* 7. Restrained point-blank peripheral camera lens flecks */
    if (s_cg_sofiaBloodLens && s_cg_sofiaBloodLens->integer) {
        vec3_t toImp;
        float  dist;
        VectorSubtract(pos, cg.refdef.vieworg, toImp);
        dist = VectorNormalize(toImp);
        if (CG_SofiaBlood_ShouldTriggerLensFleck(
                dist, DotProduct(toImp, cg.refdef.viewaxis[0]),
                CG_SofiaBlood_IsZoomedOrOptic(), prof.tier)) {
            if ((cg.time - s_lastLensTimeMs) < 180) {
                /* Refresh existing active flecks instead of stacking */
                for (i = 0; i < MAX_SOFIA_LENS_FLECKS; i++) {
                    if (s_sofiaLensFlecks[i].duration > 0 && cg.time - s_sofiaLensFlecks[i].startTime < s_sofiaLensFlecks[i].duration) {
                        s_sofiaLensFlecks[i].startTime = cg.time;
                    }
                }
            } else {
                int   count   = 2 + (int)(CG_SofiaBlood_NextRandU32(&s_sofiaRngState) % 3);
                float baseSec = (s_cg_sofiaBloodLensTime && s_cg_sofiaBloodLensTime->value > 0.0f)
                                    ? s_cg_sofiaBloodLensTime->value
                                    : 1.8f;
                int   baseMs;
                if (baseSec < 0.4f) baseSec = 0.4f;
                if (baseSec > 6.0f) baseSec = 6.0f;
                baseMs           = (int)(baseSec * 1000.0f);
                s_lastLensTimeMs = cg.time;
                for (i = 0; i < count; i++) {
                    sofiaLensFleck_t *f = &s_sofiaLensFlecks[s_sofiaLensFleckHead % MAX_SOFIA_LENS_FLECKS];
                    s_sofiaLensFleckHead++;
                    f->startTime = cg.time;
                    f->duration  = baseMs + (int)(CG_SofiaBlood_NextRandU32(&s_sofiaRngState) % 400);
                    CG_SofiaBlood_GeneratePeripheralFleckPos(&s_sofiaRngState, &f->normX, &f->normY);
                    f->sizePx    = CG_SofiaBlood_RandRange(&s_sofiaRngState, 0.26f, 0.40f) * scale;
                    f->maxAlpha  = CG_SofiaBlood_ClampLensAlpha(scale);
                    s_lastLensVariant = CG_SofiaBlood_PickShaderVariant(
                        SOFIA_BLOOD_LENS_VARIANTS, s_lastLensVariant, &s_sofiaRngState
                    );
                    f->variant = s_lastLensVariant;
                }
            }
        }
    }
}

#endif /* USE_SOFIA_BLOOD */
