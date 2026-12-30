#include "cg_sofia_blood_internal.h"

#if USE_SOFIA_BLOOD

cvar_t            *g_cg_sofiaBlood            = NULL;
cvar_t            *g_cg_sofiaBloodScale       = NULL;
cvar_t            *g_cg_sofiaBloodTime        = NULL;
cvar_t            *g_cg_sofiaBloodLens        = NULL;
cvar_t            *g_cg_sofiaBloodLensTime    = NULL;
cvar_t            *g_cg_sofiaBloodFootprints  = NULL;
cvar_t            *g_cg_sofiaBloodPoolChance  = NULL;
cvar_t            *g_cg_sofiaBloodDecalChance = NULL;

qhandle_t          g_sofiaBloodPools[SOFIA_BLOOD_POOL_COUNT][SOFIA_BLOOD_POOL_VARIANTS];
qhandle_t          g_sofiaLensShaders[SOFIA_BLOOD_LENS_VARIANTS];
qhandle_t          g_sofiaBootShaders[2];

sofia_blood_tier_t g_sofiaLastWoundTier = SOFIA_BLOOD_TIER_DEFAULT;
uint32_t           g_sofiaRngState      = 0x5A17C3B1u;
int                g_sofiaLastPoolVariant[SOFIA_BLOOD_POOL_COUNT] = {-1, -1, -1, -1, -1};

static int  s_lastLocalFireTime = -10000;
static int  s_lastVMAnimChanged = -1;
static char s_lastLocalFireWeapon[64];

qhandle_t CG_SofiaBlood_PickPoolShader(sofia_blood_pool_t pool, int *outVariant)
{
    int variant = CG_SofiaBlood_PickShaderVariant(
        SOFIA_BLOOD_POOL_VARIANTS, g_sofiaLastPoolVariant[pool], &g_sofiaRngState
    );
    g_sofiaLastPoolVariant[pool] = variant;
    if (outVariant) {
        *outVariant = variant;
    }
    return g_sofiaBloodPools[pool][variant];
}

void CG_SofiaBlood_SampleWorldLight(const vec3_t pos, float outLight[3])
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

int CG_SofiaBlood_IsZoomedOrOptic(void)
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

void CG_SofiaBlood_BuildConeDir(const vec3_t baseDir, float coneDeg, float azimDeg, vec3_t outDir)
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

extern "C" void CG_SofiaBlood_RegisterCvars(void)
{
    g_cg_sofiaBlood            = cgi.Cvar_Get("cg_sofiaBlood", "1", CVAR_ARCHIVE);
    g_cg_sofiaBloodScale       = cgi.Cvar_Get("cg_sofiaBloodScale", "1.0", CVAR_ARCHIVE);
    g_cg_sofiaBloodTime        = cgi.Cvar_Get("cg_sofiaBloodTime", "120", CVAR_ARCHIVE);
    g_cg_sofiaBloodLens        = cgi.Cvar_Get("cg_sofiaBloodLens", "1", CVAR_ARCHIVE);
    g_cg_sofiaBloodLensTime    = cgi.Cvar_Get("cg_sofiaBloodLensTime", "1.8", CVAR_ARCHIVE);
    g_cg_sofiaBloodFootprints  = cgi.Cvar_Get("cg_sofiaBloodFootprints", "1", CVAR_ARCHIVE);
    g_cg_sofiaBloodPoolChance  = cgi.Cvar_Get("cg_sofiaBloodPoolChance", "2.0", CVAR_ARCHIVE);
    g_cg_sofiaBloodDecalChance = cgi.Cvar_Get("cg_sofiaBloodDecalChance", "2.0", CVAR_ARCHIVE);
}

extern "C" void CG_SofiaBlood_Reset(void)
{
    CG_SofiaBloodParticles_Reset();
    CG_SofiaBloodDecals_Reset();
    CG_SofiaBloodPools_Reset();
    CG_SofiaBloodFootprints_Reset();
    CG_SofiaBloodLens_Reset();
    g_sofiaLastWoundTier     = SOFIA_BLOOD_TIER_DEFAULT;
    s_lastLocalFireTime      = -10000;
    s_lastVMAnimChanged      = -1;
    s_lastLocalFireWeapon[0] = '\0';
}

static void CG_SofiaBlood_EnsureMedia(void)
{
    static const char *s_poolNames[SOFIA_BLOOD_POOL_COUNT] = {
        "primary", "streak", "cluster", "soak", "puff"
    };
    int pool, v;
    if (g_sofiaBloodPools[SOFIA_BLOOD_POOL_PRIMARY][0]) {
        return;
    }
    for (pool = 0; pool < SOFIA_BLOOD_POOL_COUNT; pool++) {
        for (v = 0; v < SOFIA_BLOOD_POOL_VARIANTS; v++) {
            g_sofiaBloodPools[pool][v] = cgi.R_RegisterShader(
                va("sofia_blood_%s_%02d", s_poolNames[pool], v + 1)
            );
        }
    }
    for (v = 0; v < SOFIA_BLOOD_LENS_VARIANTS; v++) {
        const char *sname = va("sofia_blood_lens_%02d", v + 1);
        g_sofiaLensShaders[v] = cgi.R_RegisterShaderNoMip(sname);
        if (!g_sofiaLensShaders[v]) {
            g_sofiaLensShaders[v] = cgi.R_RegisterShader(sname);
        }
    }
    g_sofiaBootShaders[0] = cgi.R_RegisterShader("sofia_blood_boot_l");
    g_sofiaBootShaders[1] = cgi.R_RegisterShader("sofia_blood_boot_r");
}

extern "C" void CG_SofiaBlood_RegisterMedia(void)
{
    memset(g_sofiaBloodPools, 0, sizeof(g_sofiaBloodPools));
    memset(g_sofiaLensShaders, 0, sizeof(g_sofiaLensShaders));
    memset(g_sofiaBootShaders, 0, sizeof(g_sofiaBootShaders));
    CG_SofiaBlood_EnsureMedia();
    CG_SofiaBlood_Reset();
}

extern "C" void CG_SofiaBlood_AddMist(void)
{
    if (!g_cg_sofiaBlood) {
        CG_SofiaBlood_RegisterCvars();
    }
    CG_SofiaBlood_EnsureMedia();
    if (!g_cg_sofiaBlood || !g_cg_sofiaBlood->integer || !g_sofiaBloodPools[SOFIA_BLOOD_POOL_PUFF][0]) {
        return;
    }

    CG_SofiaBlood_UpdateLocalFireTracker();
    CG_SofiaBloodPools_UpdateAndRender();
    CG_SofiaBloodFootprints_UpdateAndRender();
    CG_SofiaBloodDecals_StepAndRender();
    CG_SofiaBloodParticles_AddToScene();
}

extern "C" void CG_SofiaBlood_Draw2D(void)
{
    CG_SofiaBloodLens_Draw2D();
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

    if (!g_cg_sofiaBlood) {
        CG_SofiaBlood_RegisterCvars();
    }
    CG_SofiaBlood_EnsureMedia();
    if (!g_cg_sofiaBlood || !g_cg_sofiaBlood->integer) {
        return;
    }
    if (!g_sofiaBloodPools[SOFIA_BLOOD_POOL_PRIMARY][0]) {
        return;
    }

    scale = CG_SofiaBlood_ClampScale(g_cg_sofiaBloodScale ? g_cg_sofiaBloodScale->value : 1.0f);
    prof  = CG_SofiaBlood_AttributeWeaponProfile(pos);
    g_sofiaLastWoundTier = prof.tier;
    CG_SofiaBlood_PlanImpact(&prof, scale, large, &g_sofiaRngState, &plan);

    CG_SofiaBloodParticles_BurstAcquire(
        pos, plan.mistPuffCount, plan.spawnClothDust,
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

    CG_SofiaBloodParticles_SpawnImpact(pos, norm, exitDir, &plan, scale, bloodRgb, dustRgb, gMist, gDust);
    CG_SofiaBloodDecals_SpawnImpact(pos, exitDir, &prof, &plan, scale, worldLight, gSat, gDrip);
    CG_SofiaBloodLens_OnImpact(pos, prof.tier, scale);
}

#endif /* USE_SOFIA_BLOOD */
