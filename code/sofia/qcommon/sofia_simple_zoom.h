#ifndef SOFIA_SIMPLE_ZOOM_H
#define SOFIA_SIMPLE_ZOOM_H

#include "sofia_weapon_registry.h"
#include <math.h>

#ifdef __cplusplus
extern "C" {
#endif

static inline float SofiaSimpleZoom_ClampFloat(float v, float minV, float maxV)
{
    if (v < minV) {
        return minV;
    }
    if (v > maxV) {
        return maxV;
    }
    return v;
}

static inline float SofiaSimpleZoom_ClampFovScale(float v)
{
    return SofiaSimpleZoom_ClampFloat(v, 0.45f, 0.95f);
}

static inline float SofiaSimpleZoom_ClampSpeed(float v)
{
    return SofiaSimpleZoom_ClampFloat(v, 2.0f, 30.0f);
}

static inline float SofiaSimpleZoom_ClampSensScale(float v)
{
    return SofiaSimpleZoom_ClampFloat(v, 0.25f, 2.0f);
}

static inline float SofiaSimpleZoom_ClampSpreadMult(float v)
{
    return SofiaSimpleZoom_ClampFloat(v, 0.35f, 1.0f);
}

static inline float SofiaSimpleZoom_ClampMoveMult(float v)
{
    return SofiaSimpleZoom_ClampFloat(v, 0.50f, 1.0f);
}

static inline float SofiaSimpleZoom_ClampViewmodelFov(float v)
{
    if (v <= 0.0f) {
        return 0.0f;
    }
    return SofiaSimpleZoom_ClampFloat(v, 50.0f, 115.0f);
}

static inline int SofiaSimpleZoom_IsWeaponIdEligible(sofiaWeaponId_t wid)
{
    switch (wid) {
    /* Pistols & Revolvers */
    case SOFIA_WEAPON_WEBLEY:
    case SOFIA_WEAPON_COLT45:
    case SOFIA_WEAPON_NAGANT_REVOLVER:
    case SOFIA_WEAPON_BERETTA_M1934:
    case SOFIA_WEAPON_HISTANDARD_HDM:
    case SOFIA_WEAPON_WALTHER_P38:
    /* Submachine Guns */
    case SOFIA_WEAPON_THOMPSON:
    case SOFIA_WEAPON_STEN:
    case SOFIA_WEAPON_MP40:
    case SOFIA_WEAPON_MOSCHETTO:
    case SOFIA_WEAPON_PPSH41:
    /* Non-scoped Rifles & Carbines */
    case SOFIA_WEAPON_DELISLE:
    case SOFIA_WEAPON_CARCANO:
    case SOFIA_WEAPON_LEE_ENFIELD:
    case SOFIA_WEAPON_G43:
    case SOFIA_WEAPON_KAR98K:
    case SOFIA_WEAPON_SVT40:
    case SOFIA_WEAPON_M1_GARAND:
    case SOFIA_WEAPON_MOSIN:
    /* Assault Rifles & Light Machine Guns */
    case SOFIA_WEAPON_BREDA30:
    case SOFIA_WEAPON_STG44:
    case SOFIA_WEAPON_FG42:
    case SOFIA_WEAPON_VICKERS_BERTHIER:
    case SOFIA_WEAPON_BAR:
    /* Shotguns */
    case SOFIA_WEAPON_TRENCHGUN:
        return 1;
    default:
        return 0;
    }
}

static inline int SofiaSimpleZoom_ContainsExcludedKeyword(const char *name)
{
    if (!name || !name[0]) {
        return 0;
    }
    if (SofiaWeaponRegistry_ContainsCI(name, "sniper") ||
        SofiaWeaponRegistry_ContainsCI(name, "scoped") ||
        SofiaWeaponRegistry_ContainsCI(name, "scope") ||
        SofiaWeaponRegistry_ContainsCI(name, "binoc") ||
        SofiaWeaponRegistry_ContainsCI(name, "grenade") ||
        SofiaWeaponRegistry_ContainsCI(name, "bazooka") ||
        SofiaWeaponRegistry_ContainsCI(name, "panzer") ||
        SofiaWeaponRegistry_ContainsCI(name, "mine") ||
        SofiaWeaponRegistry_ContainsCI(name, "papers") ||
        SofiaWeaponRegistry_ContainsCI(name, "camera") ||
        SofiaWeaponRegistry_ContainsCI(name, "detonator") ||
        SofiaWeaponRegistry_ContainsCI(name, "satchel") ||
        SofiaWeaponRegistry_ContainsCI(name, "explosive")) {
        return 1;
    }
    return 0;
}

static inline int SofiaSimpleZoom_IsWeaponEligible(
    const char *weaponName,
    const char *modelName,
    int         hasNativeZoom,
    int         isInventoryItem,
    int         isTurret,
    int         isGrenadeOrExplosive)
{
    sofiaWeaponId_t wid;

    if (hasNativeZoom || isInventoryItem || isTurret || isGrenadeOrExplosive) {
        return 0;
    }
    if (SofiaSimpleZoom_ContainsExcludedKeyword(weaponName) ||
        SofiaSimpleZoom_ContainsExcludedKeyword(modelName)) {
        return 0;
    }

    wid = SofiaWeaponRegistry_ResolveId(weaponName);
    if (wid == SOFIA_WEAPON_NONE && modelName && modelName[0]) {
        wid = SofiaWeaponRegistry_ResolveId(modelName);
    }
    return SofiaSimpleZoom_IsWeaponIdEligible(wid);
}

static inline int SofiaSimpleZoom_CanBeActive(
    int cvarEnabled,
    int isHumanPlayer,
    int isDead,
    int isSpectator,
    int isCinematicOrIntermission,
    int isOnLadderOrNonWalk,
    int isInVehicle,
    int isOnTurret,
    int isNativeZoomed,
    int isSprinting,
    int isSliding,
    int isReloadingOrSwitching,
    int weaponEligible)
{
    if (!cvarEnabled || !isHumanPlayer || isDead || isSpectator ||
        isCinematicOrIntermission || isOnLadderOrNonWalk || isInVehicle ||
        isOnTurret || isNativeZoomed || isSprinting || isSliding ||
        isReloadingOrSwitching || !weaponEligible) {
        return 0;
    }
    return 1;
}

static inline float SofiaSimpleZoom_StepFrac(
    float curFrac,
    float targetFrac,
    float speed,
    float dtSec,
    int   snapImmediate)
{
    float clampedTarget = SofiaSimpleZoom_ClampFloat(targetFrac, 0.0f, 1.0f);
    float clampedSpeed;
    float clampedDt;
    float alpha;
    float next;

    if (snapImmediate) {
        return clampedTarget;
    }

    clampedSpeed = SofiaSimpleZoom_ClampSpeed(speed);
    clampedDt    = SofiaSimpleZoom_ClampFloat(dtSec, 0.0f, 0.1f);
    if (clampedDt <= 0.0f) {
        return SofiaSimpleZoom_ClampFloat(curFrac, 0.0f, 1.0f);
    }

    alpha = 1.0f - expf(-clampedSpeed * clampedDt);
    next  = curFrac + (clampedTarget - curFrac) * alpha;

    if (clampedTarget <= 0.0f && next < 1e-4f) {
        next = 0.0f;
    } else if (clampedTarget >= 1.0f && next > 1.0f - 1e-4f) {
        next = 1.0f;
    }
    return SofiaSimpleZoom_ClampFloat(next, 0.0f, 1.0f);
}

static inline float SofiaSimpleZoom_ComputeFov(float baseFov, float fovScale, float zoomFrac)
{
    float scale = SofiaSimpleZoom_ClampFovScale(fovScale);
    float z     = SofiaSimpleZoom_ClampFloat(zoomFrac, 0.0f, 1.0f);
    return baseFov * (1.0f - z + z * scale);
}

static inline float SofiaSimpleZoom_ComputeSensMult(
    float curFovDeg,
    float baseFovDeg,
    float sensScale,
    float zoomFrac)
{
    float z     = SofiaSimpleZoom_ClampFloat(zoomFrac, 0.0f, 1.0f);
    float scale = SofiaSimpleZoom_ClampSensScale(sensScale);
    float baseRad;
    float curRad;
    float focalRatio;

    if (baseFovDeg <= 1.0f || curFovDeg <= 1.0f || z <= 0.0f) {
        return 1.0f;
    }

    baseRad    = baseFovDeg * (3.14159265358979323846f / 180.0f);
    curRad     = curFovDeg * (3.14159265358979323846f / 180.0f);
    focalRatio = tanf(curRad * 0.5f) / tanf(baseRad * 0.5f);
    return focalRatio * (1.0f + z * (scale - 1.0f));
}

static inline float SofiaSimpleZoom_LerpSpreadMult(float spreadMult, float zoomFrac)
{
    float z = SofiaSimpleZoom_ClampFloat(zoomFrac, 0.0f, 1.0f);
    float m = SofiaSimpleZoom_ClampSpreadMult(spreadMult);
    return 1.0f + z * (m - 1.0f);
}

static inline void SofiaSimpleZoom_ComputeViewmodelTuck(float zoomFrac, int enabled, float outOfs[3])
{
    float z;
    if (!outOfs) {
        return;
    }
    if (!enabled || zoomFrac <= 0.0f) {
        outOfs[0] = 0.0f;
        outOfs[1] = 0.0f;
        outOfs[2] = 0.0f;
        return;
    }
    z         = SofiaSimpleZoom_ClampFloat(zoomFrac, 0.0f, 1.0f);
    outOfs[0] = 1.2f * z;
    outOfs[1] = 1.1f * z;
    outOfs[2] = -0.55f * z;
}

#ifdef __cplusplus
}
#endif

#endif /* SOFIA_SIMPLE_ZOOM_H */
