#ifndef CG_SOFIA_BLOOD_INTERNAL_H
#define CG_SOFIA_BLOOD_INTERNAL_H

#include "cg_sofia_blood.h"

#if USE_SOFIA_BLOOD

#include "cg_sofia_blood_math.h"
#include "../../cgame/cg_local.h"

extern cvar_t            *g_cg_sofiaBlood;
extern cvar_t            *g_cg_sofiaBloodScale;
extern cvar_t            *g_cg_sofiaBloodTime;
extern cvar_t            *g_cg_sofiaBloodLens;
extern cvar_t            *g_cg_sofiaBloodLensTime;
extern cvar_t            *g_cg_sofiaBloodFootprints;
extern cvar_t            *g_cg_sofiaBloodPoolChance;
extern cvar_t            *g_cg_sofiaBloodDecalChance;

extern qhandle_t          g_sofiaBloodPools[SOFIA_BLOOD_POOL_COUNT][SOFIA_BLOOD_POOL_VARIANTS];
extern qhandle_t          g_sofiaLensShaders[SOFIA_BLOOD_LENS_VARIANTS];
extern qhandle_t          g_sofiaBootShaders[2];

extern sofia_blood_tier_t g_sofiaLastWoundTier;
extern uint32_t           g_sofiaRngState;
extern int                g_sofiaLastPoolVariant[SOFIA_BLOOD_POOL_COUNT];

qhandle_t CG_SofiaBlood_PickPoolShader(sofia_blood_pool_t pool, int *outVariant);
void      CG_SofiaBlood_SampleWorldLight(const vec3_t pos, float outLight[3]);
int       CG_SofiaBlood_IsZoomedOrOptic(void);
void      CG_SofiaBlood_BuildConeDir(const vec3_t baseDir, float coneDeg, float azimDeg, vec3_t outDir);

/* Particles (cg_sofia_blood_particles.cpp) */
void CG_SofiaBloodParticles_Reset(void);
void CG_SofiaBloodParticles_BurstAcquire(
    const vec3_t pos, int reqMist, int reqDust, int reqSat, int reqDrip,
    int *outMist, int *outDust, int *outSat, int *outDrip);
void CG_SofiaBloodParticles_SpawnImpact(
    const vec3_t pos, const vec3_t norm, const vec3_t exitDir,
    const sofia_blood_impact_plan_t *plan, float scale,
    const float bloodRgb[3], const float dustRgb[3],
    int gMist, int gDust);
void CG_SofiaBloodParticles_AddToScene(void);

/* Decals & Drips (cg_sofia_blood_decals.cpp) */
void CG_SofiaBloodDecals_Reset(void);
void CG_SofiaBloodDecals_SpawnImpact(
    const vec3_t pos, const vec3_t exitDir,
    const sofia_blood_weapon_profile_t *prof,
    const sofia_blood_impact_plan_t *plan,
    float scale, const float worldLight[3], int gSat, int gDrip);
void CG_SofiaBloodDecals_StepAndRender(void);

/* Corpse Pools (cg_sofia_blood_pools.cpp) */
void CG_SofiaBloodPools_Reset(void);
void CG_SofiaBloodPools_UpdateAndRender(void);
int  CG_SofiaBloodPools_IsPlayerInFreshPool(const vec3_t playerPos, int onGround, int inWater);

/* Footprints (cg_sofia_blood_footprints.cpp) */
void CG_SofiaBloodFootprints_Reset(void);
void CG_SofiaBloodFootprints_UpdateAndRender(void);

/* Lens Flecks (cg_sofia_blood_lens.cpp) */
void CG_SofiaBloodLens_Reset(void);
void CG_SofiaBloodLens_OnImpact(const vec3_t pos, sofia_blood_tier_t tier, float scale);
void CG_SofiaBloodLens_Draw2D(void);

#endif /* USE_SOFIA_BLOOD */

#endif /* CG_SOFIA_BLOOD_INTERNAL_H */
