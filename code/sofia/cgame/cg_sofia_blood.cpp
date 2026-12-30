#include "cg_sofia_blood.h"

#if USE_SOFIA_BLOOD

#include "cg_sofia_blood_math.h"
#include "../qcommon/sofia_weapon_registry.h"
#include "../../cgame/cg_local.h"

#define MAX_SOFIA_BLOOD_MIST 96
#define MAX_SOFIA_LENS_FLECKS 12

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

static cvar_t                      *s_cg_sofiaBlood;
static cvar_t                      *s_cg_sofiaBloodScale;
static cvar_t                      *s_cg_sofiaBloodTime;
static cvar_t                      *s_cg_sofiaBloodLens;
static cvar_t                      *s_cg_sofiaBloodLensTime;
static qhandle_t                    s_sofiaBloodPools[SOFIA_BLOOD_POOL_COUNT][SOFIA_BLOOD_POOL_VARIANTS];
static qhandle_t                    s_sofiaLensShaders[SOFIA_BLOOD_LENS_VARIANTS];
static sofiaBloodMist_t             s_sofiaBloodMist[MAX_SOFIA_BLOOD_MIST];
static int                          s_sofiaBloodMistHead;
static sofiaLensFleck_t             s_sofiaLensFlecks[MAX_SOFIA_LENS_FLECKS];
static int                          s_sofiaLensFleckHead;
static sofia_blood_drip_queue_t     s_sofiaDripQueue;
static sofia_blood_burst_throttle_t s_sofiaBurstThrottle;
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
    s_cg_sofiaBloodTime  = cgi.Cvar_Get("cg_sofiaBloodTime", "15", CVAR_ARCHIVE);
    s_cg_sofiaBloodLens     = cgi.Cvar_Get("cg_sofiaBloodLens", "1", CVAR_ARCHIVE);
    s_cg_sofiaBloodLensTime = cgi.Cvar_Get("cg_sofiaBloodLensTime", "1.8", CVAR_ARCHIVE);
}

extern "C" void CG_SofiaBlood_Reset(void)
{
    memset(s_sofiaBloodMist, 0, sizeof(s_sofiaBloodMist));
    s_sofiaBloodMistHead = 0;
    memset(s_sofiaLensFlecks, 0, sizeof(s_sofiaLensFlecks));
    s_sofiaLensFleckHead = 0;
    CG_SofiaBlood_DripQueueReset(&s_sofiaDripQueue);
    memset(&s_sofiaBurstThrottle, 0, sizeof(s_sofiaBurstThrottle));
    s_lastLocalFireTime      = -10000;
    s_lastLensTimeMs         = -10000;
    s_lastLensVariant        = -1;
    s_lastVMAnimChanged      = -1;
    s_lastLocalFireWeapon[0] = '\0';
}

extern "C" void CG_SofiaBlood_RegisterMedia(void)
{
    static const char *s_poolNames[SOFIA_BLOOD_POOL_COUNT] = {
        "primary", "streak", "cluster", "soak", "puff"
    };
    int pool, v;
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
    CG_SofiaBlood_Reset();
}

extern "C" void CG_SofiaBlood_AddMist(void)
{
    int        i;
    polyVert_t verts[4];
    vec3_t     right, up;

    if (!s_cg_sofiaBlood || !s_cg_sofiaBlood->integer || !s_sofiaBloodPools[SOFIA_BLOOD_POOL_PUFF][0]) {
        return;
    }

    CG_SofiaBlood_UpdateLocalFireTracker();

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
    float w, h, cx, cy, halfMin;

    if (!s_cg_sofiaBlood || !s_cg_sofiaBlood->integer || !s_cg_sofiaBloodLens || !s_cg_sofiaBloodLens->integer || !cg.snap) {
        return;
    }
    if (CG_SofiaBlood_IsZoomedOrOptic()) {
        return;
    }

    w       = (float)cgs.glconfig.vidWidth;
    h       = (float)cgs.glconfig.vidHeight;
    cx      = w * 0.5f;
    cy      = h * 0.5f;
    halfMin = (w < h ? w : h) * 0.5f;

    for (i = 0; i < MAX_SOFIA_LENS_FLECKS; i++) {
        const sofiaLensFleck_t *f = &s_sofiaLensFlecks[i];
        int                     elapsed;
        float                   t, alpha;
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

        col[0] = 0.92f;
        col[1] = 0.84f;
        col[2] = 0.84f;
        col[3] = alpha;

        cgi.R_SetColor(col);
        cgi.R_DrawStretchPic(
            cx + f->normX * halfMin - f->sizePx * 0.5f,
            cy + f->normY * halfMin - f->sizePx * 0.5f,
            f->sizePx,
            f->sizePx,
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

    if (!s_cg_sofiaBlood || !s_cg_sofiaBlood->integer) {
        return;
    }
    if (!s_sofiaBloodPools[SOFIA_BLOOD_POOL_PRIMARY][0]) {
        return;
    }

    scale = CG_SofiaBlood_ClampScale(s_cg_sofiaBloodScale ? s_cg_sofiaBloodScale->value : 1.0f);
    prof  = CG_SofiaBlood_AttributeWeaponProfile(pos);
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
        int totalWall = (plan.wallDecalCount > 0) ? (1 + gSat) : 0;
        for (i = 0; i < totalWall; i++) {
            trace_t tr;
            vec3_t  traceDir, end;
            float   rMult = 1.0f, aMult = 1.0f;
            int     allowRun = 0;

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
        int     allowRun = 0;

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
                CG_ImpactMark(
                    shader, tr.endpos, tr.plane.normal,
                    CG_SofiaBlood_RandRange(&s_sofiaRngState, 0.0f, 360.0f),
                    finalRad, finalRad, 0.96f, 0.88f, 0.88f, 0.92f * aMult,
                    (s_cg_sofiaBloodTime && s_cg_sofiaBloodTime->value > 0.0f) ? qtrue : qfalse,
                    qfalse, qtrue, qfalse, 0.5f, 0.5f
                );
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
                    f->sizePx    = CG_SofiaBlood_RandRange(&s_sofiaRngState, 96.0f, 160.0f) * scale;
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
