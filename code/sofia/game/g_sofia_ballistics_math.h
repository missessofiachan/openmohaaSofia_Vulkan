#ifndef G_SOFIA_BALLISTICS_MATH_H
#define G_SOFIA_BALLISTICS_MATH_H

#include "../qcommon/sofia_weapon_registry.h"
#include <math.h>

#ifdef __cplusplus
extern "C" {
#endif

/* Surface flag mirrors (match code/qcommon/surfaceflags.h) */
#ifndef SURF_WOOD
#define SURF_WOOD 0x4000
#endif
#ifndef SURF_METAL
#define SURF_METAL 0x8000
#endif
#ifndef SURF_ROCK
#define SURF_ROCK 0x10000
#endif
#ifndef SURF_DIRT
#define SURF_DIRT 0x20000
#endif
#ifndef SURF_GRILL
#define SURF_GRILL 0x40000
#endif
#ifndef SURF_GRASS
#define SURF_GRASS 0x80000
#endif
#ifndef SURF_MUD
#define SURF_MUD 0x100000
#endif
#ifndef SURF_PUDDLE
#define SURF_PUDDLE 0x200000
#endif
#ifndef SURF_GLASS
#define SURF_GLASS 0x400000
#endif
#ifndef SURF_SAND
#define SURF_SAND 0x1000000
#endif
#ifndef SURF_FOLIAGE
#define SURF_FOLIAGE 0x2000000
#endif
#ifndef SURF_SNOW
#define SURF_SNOW 0x4000000
#endif
#ifndef SURF_PAPER
#define SURF_PAPER 0x2000
#endif
#ifndef CONTENTS_WATER
#define CONTENTS_WATER 0x0020
#endif
#ifndef CONTENTS_CLAYPIDGEON
#define CONTENTS_CLAYPIDGEON 0x0080
#endif

static inline int SofiaBallistics_ContinuePastShootableTrigger(
    int contents, const float impact[3], const float velocity[3], float nextPos[3])
{
    float speed;
    if (!(contents & CONTENTS_CLAYPIDGEON)) {
        return 0;
    }
    speed = sqrtf(velocity[0] * velocity[0] + velocity[1] * velocity[1] + velocity[2] * velocity[2]);
    if (!(speed > 0.0f)) {
        return 0;
    }
    nextPos[0] = impact[0] + velocity[0] * (4.0f / speed);
    nextPos[1] = impact[1] + velocity[1] * (4.0f / speed);
    nextPos[2] = impact[2] + velocity[2] * (4.0f / speed);
    return 1;
}

static inline int SofiaBallistics_ContinuePastThinHit(
    int contents, int surfaceFlags, const float impact[3], const float velocity[3], float nextPos[3])
{
    float speed;
    if (!(contents & (CONTENTS_CLAYPIDGEON | CONTENTS_WATER)) &&
        !(surfaceFlags & (SURF_GLASS | SURF_FOLIAGE | SURF_PAPER | SURF_PUDDLE))) {
        return 0;
    }
    speed = sqrtf(velocity[0] * velocity[0] + velocity[1] * velocity[1] + velocity[2] * velocity[2]);
    if (!(speed > 0.0f)) {
        return 0;
    }
    nextPos[0] = impact[0] + velocity[0] * (4.0f / speed);
    nextPos[1] = impact[1] + velocity[1] * (4.0f / speed);
    nextPos[2] = impact[2] + velocity[2] * (4.0f / speed);
    return 1;
}

typedef struct {
    int   isBallistic;
    float muzzleSpeed;
    float gravityScale;
    float dragCoeff;
    float maxLifeSec;
    float zeroDist;
    int   isSubsonic;
    int   pelletCount;
    float spreadScale;
    float falloffStartDist;
    float falloffEndDist;
    float minDamageRatio;
    float penetrationPower;
    float baseMoaRad;
    float bloomPerShot;
    float bloomMaxRad;
    float bloomRecoveryRate;
    int   tracerCadence;
} sofiaBallisticProfile_t;

static inline sofiaBallisticProfile_t SofiaBallistics_MakeProfile(
    int   isBallistic,
    float muzzleSpeed,
    float gravityScale,
    float dragCoeff,
    float maxLifeSec,
    float zeroDist,
    int   isSubsonic,
    int   pelletCount,
    float spreadScale,
    float falloffStartDist,
    float falloffEndDist,
    float minDamageRatio,
    float penetrationPower,
    float baseMoaRad,
    float bloomPerShot,
    float bloomMaxRad,
    float bloomRecoveryRate,
    int   tracerCadence)
{
    sofiaBallisticProfile_t p;
    p.isBallistic       = isBallistic;
    p.muzzleSpeed       = muzzleSpeed;
    p.gravityScale      = gravityScale;
    p.dragCoeff         = dragCoeff;
    p.maxLifeSec        = maxLifeSec;
    p.zeroDist          = zeroDist;
    p.isSubsonic        = isSubsonic;
    p.pelletCount       = pelletCount;
    p.spreadScale       = spreadScale;
    p.falloffStartDist  = falloffStartDist;
    p.falloffEndDist    = falloffEndDist;
    p.minDamageRatio    = minDamageRatio;
    p.penetrationPower  = penetrationPower;
    p.baseMoaRad        = baseMoaRad;
    p.bloomPerShot      = bloomPerShot;
    p.bloomMaxRad       = bloomMaxRad;
    p.bloomRecoveryRate = bloomRecoveryRate;
    p.tracerCadence     = tracerCadence;
    return p;
}

static inline sofiaBallisticProfile_t SofiaBallistics_GetWeaponProfile(sofiaWeaponId_t id)
{
    switch (id) {
    /* --- Pistols & Revolvers --- */
    case SOFIA_WEAPON_WEBLEY:
        return SofiaBallistics_MakeProfile(1, 4200.0f, 0.68f, 0.200f, 1.05f, 550.0f, 1, 1, 1.00f, 750.0f, 2500.0f, 0.50f, 0.28f, 0.0045f, 0.32f, 0.022f, 3.8f, 0);
    case SOFIA_WEAPON_COLT45:
        return SofiaBallistics_MakeProfile(1, 4800.0f, 0.64f, 0.190f, 1.10f, 600.0f, 1, 1, 1.00f, 850.0f, 2700.0f, 0.52f, 0.32f, 0.0040f, 0.30f, 0.020f, 4.0f, 0);
    case SOFIA_WEAPON_NAGANT_REVOLVER:
        return SofiaBallistics_MakeProfile(1, 5000.0f, 0.62f, 0.190f, 1.10f, 600.0f, 1, 1, 1.00f, 850.0f, 2700.0f, 0.50f, 0.30f, 0.0040f, 0.28f, 0.019f, 4.0f, 0);
    case SOFIA_WEAPON_BERETTA_M1934:
        return SofiaBallistics_MakeProfile(1, 5200.0f, 0.62f, 0.200f, 1.05f, 550.0f, 1, 1, 1.00f, 750.0f, 2400.0f, 0.48f, 0.25f, 0.0042f, 0.26f, 0.018f, 4.2f, 0);
    case SOFIA_WEAPON_HISTANDARD_HDM:
        return SofiaBallistics_MakeProfile(1, 5400.0f, 0.55f, 0.180f, 1.15f, 700.0f, 1, 1, 0.90f, 950.0f, 2800.0f, 0.55f, 0.24f, 0.0030f, 0.20f, 0.014f, 4.5f, 0);
    case SOFIA_WEAPON_WALTHER_P38:
        return SofiaBallistics_MakeProfile(1, 6200.0f, 0.56f, 0.175f, 1.15f, 650.0f, 0, 1, 1.00f, 900.0f, 2800.0f, 0.52f, 0.34f, 0.0038f, 0.28f, 0.019f, 4.2f, 0);

    /* --- Submachine Guns --- */
    case SOFIA_WEAPON_THOMPSON:
        return SofiaBallistics_MakeProfile(1, 5600.0f, 0.58f, 0.180f, 1.20f, 700.0f, 1, 1, 1.00f, 1050.0f, 3200.0f, 0.54f, 0.36f, 0.0045f, 0.16f, 0.026f, 3.6f, 0);
    case SOFIA_WEAPON_STEN:
        return SofiaBallistics_MakeProfile(1, 6400.0f, 0.52f, 0.170f, 1.20f, 750.0f, 0, 1, 1.00f, 1100.0f, 3400.0f, 0.52f, 0.36f, 0.0048f, 0.16f, 0.026f, 3.6f, 0);
    case SOFIA_WEAPON_MP40:
        return SofiaBallistics_MakeProfile(1, 7200.0f, 0.50f, 0.165f, 1.25f, 800.0f, 0, 1, 1.00f, 1200.0f, 3600.0f, 0.54f, 0.38f, 0.0044f, 0.15f, 0.024f, 3.8f, 0);
    case SOFIA_WEAPON_MOSCHETTO:
        return SofiaBallistics_MakeProfile(1, 7600.0f, 0.48f, 0.155f, 1.30f, 850.0f, 0, 1, 0.95f, 1300.0f, 3800.0f, 0.55f, 0.40f, 0.0038f, 0.14f, 0.022f, 3.9f, 0);
    case SOFIA_WEAPON_PPSH41:
        return SofiaBallistics_MakeProfile(1, 8800.0f, 0.44f, 0.145f, 1.35f, 900.0f, 0, 1, 1.00f, 1400.0f, 4000.0f, 0.55f, 0.42f, 0.0046f, 0.12f, 0.028f, 3.5f, 0);

    /* --- Rifles, Carbines & Sniper Rifles --- */
    case SOFIA_WEAPON_DELISLE:
        return SofiaBallistics_MakeProfile(1, 4400.0f, 0.55f, 0.160f, 1.40f, 800.0f, 1, 1, 0.90f, 1100.0f, 3200.0f, 0.60f, 0.36f, 0.0020f, 0.15f, 0.012f, 4.5f, 0);
    case SOFIA_WEAPON_CARCANO:
        return SofiaBallistics_MakeProfile(1, 14000.0f, 0.28f, 0.060f, 2.00f, 1600.0f, 0, 1, 1.00f, 2800.0f, 6800.0f, 0.78f, 0.80f, 0.0014f, 0.12f, 0.012f, 4.5f, 5);
    case SOFIA_WEAPON_LEE_ENFIELD:
        return SofiaBallistics_MakeProfile(1, 14800.0f, 0.26f, 0.056f, 2.10f, 1800.0f, 0, 1, 1.00f, 3100.0f, 7200.0f, 0.80f, 0.84f, 0.0013f, 0.12f, 0.012f, 4.5f, 5);
    case SOFIA_WEAPON_ENFIELD_SNIPER:
        return SofiaBallistics_MakeProfile(1, 18000.0f, 0.20f, 0.044f, 2.50f, 2500.0f, 0, 1, 1.00f, 4800.0f, 9200.0f, 0.88f, 0.90f, 0.0008f, 0.10f, 0.010f, 4.8f, 0);
    case SOFIA_WEAPON_G43:
        return SofiaBallistics_MakeProfile(1, 16200.0f, 0.23f, 0.050f, 2.25f, 2200.0f, 0, 1, 1.00f, 4000.0f, 8500.0f, 0.85f, 0.86f, 0.0014f, 0.22f, 0.018f, 3.6f, 5);
    case SOFIA_WEAPON_KAR98K:
        return SofiaBallistics_MakeProfile(1, 15200.0f, 0.26f, 0.054f, 2.10f, 1800.0f, 0, 1, 1.00f, 3200.0f, 7500.0f, 0.80f, 0.86f, 0.0012f, 0.12f, 0.012f, 4.5f, 5);
    case SOFIA_WEAPON_KAR98K_SNIPER:
        return SofiaBallistics_MakeProfile(1, 18500.0f, 0.19f, 0.042f, 2.50f, 2600.0f, 0, 1, 1.00f, 5000.0f, 9500.0f, 0.88f, 0.92f, 0.0008f, 0.10f, 0.010f, 4.8f, 0);
    case SOFIA_WEAPON_SVT40:
        return SofiaBallistics_MakeProfile(1, 16800.0f, 0.22f, 0.048f, 2.25f, 2200.0f, 0, 1, 1.00f, 4200.0f, 8800.0f, 0.86f, 0.88f, 0.0012f, 0.22f, 0.018f, 3.6f, 0);
    case SOFIA_WEAPON_M1_GARAND:
        return SofiaBallistics_MakeProfile(1, 16000.0f, 0.25f, 0.052f, 2.10f, 1800.0f, 0, 1, 1.00f, 3300.0f, 7600.0f, 0.80f, 0.86f, 0.0014f, 0.24f, 0.020f, 3.6f, 5);
    case SOFIA_WEAPON_SPRINGFIELD:
        return SofiaBallistics_MakeProfile(1, 19500.0f, 0.18f, 0.040f, 2.50f, 2800.0f, 0, 1, 1.00f, 5200.0f, 10000.0f, 0.90f, 0.95f, 0.0007f, 0.10f, 0.010f, 4.8f, 0);
    case SOFIA_WEAPON_MOSIN:
        return SofiaBallistics_MakeProfile(1, 16200.0f, 0.25f, 0.052f, 2.15f, 1800.0f, 0, 1, 1.00f, 3400.0f, 7800.0f, 0.82f, 0.88f, 0.0012f, 0.12f, 0.012f, 4.5f, 5);

    /* --- Assault Rifles & Light Machine Guns --- */
    case SOFIA_WEAPON_BREDA30:
        return SofiaBallistics_MakeProfile(1, 12500.0f, 0.34f, 0.075f, 1.80f, 1200.0f, 0, 1, 1.00f, 2100.0f, 5500.0f, 0.68f, 0.76f, 0.0032f, 0.18f, 0.032f, 3.0f, 4);
    case SOFIA_WEAPON_STG44:
        return SofiaBallistics_MakeProfile(1, 12500.0f, 0.34f, 0.085f, 1.70f, 1200.0f, 0, 1, 1.00f, 1900.0f, 5000.0f, 0.68f, 0.70f, 0.0030f, 0.16f, 0.026f, 3.5f, 5);
    case SOFIA_WEAPON_FG42:
        return SofiaBallistics_MakeProfile(1, 14500.0f, 0.28f, 0.062f, 1.90f, 1500.0f, 0, 1, 1.00f, 2400.0f, 6200.0f, 0.72f, 0.84f, 0.0028f, 0.18f, 0.030f, 3.2f, 4);
    case SOFIA_WEAPON_VICKERS_BERTHIER:
        return SofiaBallistics_MakeProfile(1, 14200.0f, 0.30f, 0.064f, 1.90f, 1400.0f, 0, 1, 1.00f, 2400.0f, 6200.0f, 0.72f, 0.84f, 0.0030f, 0.17f, 0.030f, 3.1f, 4);
    case SOFIA_WEAPON_BAR:
        return SofiaBallistics_MakeProfile(1, 15200.0f, 0.28f, 0.060f, 1.90f, 1500.0f, 0, 1, 1.00f, 2500.0f, 6500.0f, 0.74f, 0.86f, 0.0030f, 0.18f, 0.032f, 3.0f, 4);

    /* --- Shotgun (12-Gauge 00 Buckshot) --- */
    case SOFIA_WEAPON_TRENCHGUN:
        return SofiaBallistics_MakeProfile(1, 7800.0f, 0.55f, 0.280f, 0.80f, 0.0f, 0, 8, 1.00f, 500.0f, 1800.0f, 0.40f, 0.25f, 0.0120f, 0.15f, 0.018f, 3.5f, 0);

    /* --- Mounted / Vehicle MGs & Autocannons --- */
    case SOFIA_WEAPON_MG42:
        return SofiaBallistics_MakeProfile(1, 15500.0f, 0.26f, 0.055f, 2.20f, 1800.0f, 0, 1, 1.00f, 3400.0f, 8000.0f, 0.78f, 0.88f, 0.0026f, 0.08f, 0.020f, 3.8f, 3);
    case SOFIA_WEAPON_BREDA38:
        return SofiaBallistics_MakeProfile(1, 15500.0f, 0.26f, 0.055f, 2.20f, 1800.0f, 0, 1, 1.00f, 3400.0f, 8000.0f, 0.78f, 0.88f, 0.0024f, 0.08f, 0.018f, 3.8f, 3);
    case SOFIA_WEAPON_M1919_30CAL:
        return SofiaBallistics_MakeProfile(1, 16200.0f, 0.25f, 0.052f, 2.25f, 1800.0f, 0, 1, 1.00f, 3600.0f, 8200.0f, 0.80f, 0.90f, 0.0024f, 0.08f, 0.018f, 3.8f, 3);
    case SOFIA_WEAPON_DTM:
        return SofiaBallistics_MakeProfile(1, 16000.0f, 0.25f, 0.052f, 2.25f, 1800.0f, 0, 1, 1.00f, 3500.0f, 8200.0f, 0.80f, 0.90f, 0.0025f, 0.08f, 0.018f, 3.8f, 3);
    case SOFIA_WEAPON_FLAK_20MM:
        return SofiaBallistics_MakeProfile(1, 18000.0f, 0.22f, 0.042f, 2.60f, 2200.0f, 0, 1, 1.00f, 4800.0f, 10000.0f, 0.85f, 0.96f, 0.0022f, 0.06f, 0.016f, 4.0f, 2);
    case SOFIA_WEAPON_PZB41:
        return SofiaBallistics_MakeProfile(1, 21000.0f, 0.18f, 0.035f, 2.80f, 2500.0f, 0, 1, 1.00f, 5500.0f, 11000.0f, 0.90f, 1.00f, 0.0012f, 0.08f, 0.010f, 4.5f, 2);

    /* --- Non-Hitscan Fallback for Unrecognized/Custom Bullet Weapons --- */
    case SOFIA_WEAPON_NONE:
    default:
        return SofiaBallistics_MakeProfile(1, 14000.0f, 0.30f, 0.065f, 2.00f, 1500.0f, 0, 1, 1.00f, 2600.0f, 6500.0f, 0.75f, 0.75f, 0.0030f, 0.15f, 0.022f, 3.5f, 4);
    }
}

/* --------------------------------------------------------------------------
 * Trajectory, Drag, Zeroing & Pellet Spread Math
 * -------------------------------------------------------------------------- */

static inline void SofiaBallistics_Step(
    float       pos[3],
    float       vel[3],
    float       dt,
    float       gravity,
    float       gravityScale,
    float       dragCoeff,
    float       outNextPos[3])
{
    float speed, dragFactor, dvz;
    if (!pos || !vel || !outNextPos || !(dt > 0.0f)) {
        if (pos && outNextPos) {
            outNextPos[0] = pos[0];
            outNextPos[1] = pos[1];
            outNextPos[2] = pos[2];
        }
        return;
    }
    if (dt > 0.025f) {
        dt = 0.025f;
    }
    speed = sqrtf(vel[0] * vel[0] + vel[1] * vel[1] + vel[2] * vel[2]);
    if (speed > 1.0f && dragCoeff > 0.0f) {
        dragFactor = expf(-dragCoeff * dt);
        if (dragFactor < 0.5f) {
            dragFactor = 0.5f;
        }
        vel[0] *= dragFactor;
        vel[1] *= dragFactor;
        vel[2] *= dragFactor;
    }
    dvz           = gravity * gravityScale * dt;
    outNextPos[0] = pos[0] + vel[0] * dt;
    outNextPos[1] = pos[1] + vel[1] * dt;
    outNextPos[2] = pos[2] + (vel[2] - 0.5f * dvz) * dt;
    vel[2] -= dvz;
}

static inline float SofiaBallistics_DamageScale(float currentSpeed, float muzzleSpeed, float minDamageRatio)
{
    float ratio, energyScale;
    if (!(muzzleSpeed > 1.0f) || !(currentSpeed >= 0.0f)) {
        return 1.0f;
    }
    if (minDamageRatio < 0.1f) {
        minDamageRatio = 0.1f;
    }
    if (minDamageRatio > 1.0f) {
        minDamageRatio = 1.0f;
    }
    ratio = currentSpeed / muzzleSpeed;
    if (ratio >= 1.0f) {
        return 1.0f;
    }
    energyScale = 0.5f * ratio + 0.5f * (ratio * ratio);
    return (energyScale < minDamageRatio) ? minDamageRatio : energyScale;
}

static inline float SofiaBallistics_DistanceDamageScale(
    float distTraveled,
    float falloffStartDist,
    float falloffEndDist,
    float minDamageRatio)
{
    float t, smooth;
    if (minDamageRatio < 0.1f) {
        minDamageRatio = 0.1f;
    }
    if (minDamageRatio > 1.0f) {
        minDamageRatio = 1.0f;
    }
    if (!(distTraveled > 0.0f) || distTraveled <= falloffStartDist || !(falloffEndDist > falloffStartDist)) {
        return 1.0f;
    }
    if (distTraveled >= falloffEndDist) {
        return minDamageRatio;
    }
    t      = (distTraveled - falloffStartDist) / (falloffEndDist - falloffStartDist);
    smooth = t * t * (3.0f - 2.0f * t);
    return 1.0f - smooth * (1.0f - minDamageRatio);
}

static inline float SofiaBallistics_CalcZeroOffsetZ(
    float muzzleSpeed,
    float gravity,
    float gravityScale,
    float zeroDist)
{
    float t;
    if (!(muzzleSpeed > 1.0f) || !(zeroDist > 0.0f) || !(gravity > 0.0f) || !(gravityScale > 0.0f)) {
        return 0.0f;
    }
    t = zeroDist / muzzleSpeed;
    return 0.5f * gravity * gravityScale * t * t;
}

static inline void SofiaBallistics_ConvergeDir(
    const float muzzlePos[3],
    const float aimPoint[3],
    const float fallbackForward[3],
    float       outDir[3])
{
    float dx, dy, dz, lenSq, len;
    if (!outDir) {
        return;
    }
    if (!muzzlePos || !aimPoint) {
        if (fallbackForward) {
            outDir[0] = fallbackForward[0];
            outDir[1] = fallbackForward[1];
            outDir[2] = fallbackForward[2];
        } else {
            outDir[0] = 1.0f;
            outDir[1] = 0.0f;
            outDir[2] = 0.0f;
        }
        return;
    }
    dx    = aimPoint[0] - muzzlePos[0];
    dy    = aimPoint[1] - muzzlePos[1];
    dz    = aimPoint[2] - muzzlePos[2];
    lenSq = dx * dx + dy * dy + dz * dz;
    if (lenSq <= 16.0f) {
        if (fallbackForward) {
            outDir[0] = fallbackForward[0];
            outDir[1] = fallbackForward[1];
            outDir[2] = fallbackForward[2];
        } else {
            outDir[0] = 1.0f;
            outDir[1] = 0.0f;
            outDir[2] = 0.0f;
        }
        return;
    }
    len       = sqrtf(lenSq);
    outDir[0] = dx / len;
    outDir[1] = dy / len;
    outDir[2] = dz / len;
}

static inline void SofiaBallistics_ApplyPelletSpread(
    const float baseDir[3],
    const float right[3],
    const float up[3],
    float       spreadRad,
    float       rx,
    float       ry,
    float       outDir[3])
{
    float x, y, z, lenSq, len;
    if (!outDir) {
        return;
    }
    if (!baseDir || !right || !up || !isfinite(spreadRad) || !isfinite(rx) || !isfinite(ry)) {
        outDir[0] = baseDir ? baseDir[0] : 1.0f;
        outDir[1] = baseDir ? baseDir[1] : 0.0f;
        outDir[2] = baseDir ? baseDir[2] : 0.0f;
        return;
    }
    if (spreadRad < 0.0f) spreadRad = 0.0f;
    if (spreadRad > 0.35f) spreadRad = 0.35f;
    x     = baseDir[0] + right[0] * (rx * spreadRad) + up[0] * (ry * spreadRad);
    y     = baseDir[1] + right[1] * (rx * spreadRad) + up[1] * (ry * spreadRad);
    z     = baseDir[2] + right[2] * (rx * spreadRad) + up[2] * (ry * spreadRad);
    lenSq = x * x + y * y + z * z;
    if (lenSq <= 0.0001f) {
        outDir[0] = baseDir[0];
        outDir[1] = baseDir[1];
        outDir[2] = baseDir[2];
        return;
    }
    len       = sqrtf(lenSq);
    outDir[0] = x / len;
    outDir[1] = y / len;
    outDir[2] = z / len;
}

/* --------------------------------------------------------------------------
 * Dynamic Bloom & Recoil Dispersion Math
 * -------------------------------------------------------------------------- */

static inline float SofiaBallistics_DecayBloom(float currentBloom, float recoveryRate, float dtSec)
{
    float res;
    if (currentBloom <= 0.0f || dtSec <= 0.0f) {
        return (currentBloom < 0.0f) ? 0.0f : currentBloom;
    }
    if (recoveryRate <= 0.0f) {
        return currentBloom;
    }
    res = currentBloom * expf(-recoveryRate * dtSec);
    return (res < 0.001f) ? 0.0f : res;
}

static inline float SofiaBallistics_AddBloom(float currentBloom, float bloomPerShot)
{
    float next = currentBloom + bloomPerShot;
    if (next < 0.0f) return 0.0f;
    if (next > 1.0f) return 1.0f;
    return next;
}

static inline float SofiaBallistics_ComputeSpreadRad(
    const sofiaBallisticProfile_t *prof,
    float                          bloom01,
    float                          horizSpeed,
    int                            isCrouched,
    int                            isZoomed,
    int                            isAirborne,
    int                            isTurret)
{
    float base;
    float stanceMult = 1.0f;
    float moveAdd    = 0.0f;

    if (!prof) {
        return 0.003f;
    }
    if (bloom01 < 0.0f) bloom01 = 0.0f;
    if (bloom01 > 1.0f) bloom01 = 1.0f;
    if (horizSpeed < 0.0f) horizSpeed = 0.0f;

    base = prof->baseMoaRad + bloom01 * prof->bloomMaxRad;

    if (isTurret) {
        stanceMult = 0.85f;
    } else if (isAirborne) {
        stanceMult = 2.10f;
    } else if (isZoomed) {
        stanceMult = (horizSpeed < 40.0f) ? 0.30f : 0.75f;
    } else if (isCrouched) {
        stanceMult = 0.78f;
    }

    if (horizSpeed > 20.0f && !isTurret) {
        float speedNorm = horizSpeed / 250.0f;
        if (speedNorm > 1.4f) {
            speedNorm = 1.4f;
        }
        moveAdd = speedNorm * 0.012f;
    }

    return base * stanceMult + moveAdd;
}

/* --------------------------------------------------------------------------
 * Surface-Aware Material Penetration & Shallow-Angle Ricochet
 * -------------------------------------------------------------------------- */

static inline int SofiaBallistics_EvalPenetration(
    int    surfaceFlags,
    float  penetrationPower,
    float  curSpeed,
    float *outMaxDepth,
    float *outSpeedMult,
    float *outDmgMult)
{
    if (curSpeed < 1200.0f || penetrationPower <= 0.0f) {
        return 0;
    }

    if (surfaceFlags & (SURF_GLASS | SURF_FOLIAGE | SURF_PAPER | SURF_PUDDLE)) {
        if (outMaxDepth)  *outMaxDepth  = 48.0f;
        if (outSpeedMult) *outSpeedMult = 0.98f;
        if (outDmgMult)   *outDmgMult   = 0.96f;
        return 1;
    }

    if (surfaceFlags & SURF_GRILL) {
        if (penetrationPower < 0.20f) {
            return 0;
        }
        if (outMaxDepth)  *outMaxDepth  = 16.0f;
        if (outSpeedMult) *outSpeedMult = 0.95f;
        if (outDmgMult)   *outDmgMult   = 0.90f;
        return 1;
    }

    if (surfaceFlags & SURF_WOOD) {
        if (penetrationPower < 0.35f) {
            return 0;
        }
        if (outMaxDepth)  *outMaxDepth  = 8.0f + 24.0f * penetrationPower;
        if (outSpeedMult) *outSpeedMult = 0.80f + 0.12f * penetrationPower;
        if (outDmgMult)   *outDmgMult   = 0.75f + 0.15f * penetrationPower;
        return 1;
    }

    if (surfaceFlags & (SURF_DIRT | SURF_SNOW | SURF_GRASS | SURF_SAND | SURF_MUD)) {
        if (penetrationPower < 0.65f) {
            return 0;
        }
        if (outMaxDepth)  *outMaxDepth  = 12.0f * penetrationPower;
        if (outSpeedMult) *outSpeedMult = 0.75f;
        if (outDmgMult)   *outDmgMult   = 0.72f;
        return 1;
    }

    if (surfaceFlags & SURF_METAL) {
        if (penetrationPower < 0.80f) {
            return 0;
        }
        if (outMaxDepth)  *outMaxDepth  = 4.0f + 8.0f * penetrationPower;
        if (outSpeedMult) *outSpeedMult = 0.72f;
        if (outDmgMult)   *outDmgMult   = 0.68f;
        return 1;
    }

    /* SURF_ROCK / concrete stops small arms */
    return 0;
}

static inline int SofiaBallistics_EvalRicochet(
    const float dir[3],
    const float normal[3],
    int         surfaceFlags,
    float       curSpeed,
    float       outReflDir[3],
    float      *outNewSpeed)
{
    float dot, absDot, len;
    if (!dir || !normal || !outReflDir || curSpeed < 1800.0f) {
        return 0;
    }
    if (!(surfaceFlags & (SURF_METAL | SURF_ROCK | SURF_GRILL))) {
        return 0;
    }

    dot    = dir[0] * normal[0] + dir[1] * normal[1] + dir[2] * normal[2];
    absDot = (dot < 0.0f) ? -dot : dot;
    /* Grazing angle <= ~20 deg from surface tangent: sin(20 deg) ~= 0.342 */
    if (dot >= 0.0f || absDot > 0.342f) {
        return 0;
    }

    outReflDir[0] = dir[0] - 2.0f * dot * normal[0];
    outReflDir[1] = dir[1] - 2.0f * dot * normal[1];
    outReflDir[2] = dir[2] - 2.0f * dot * normal[2];
    len = sqrtf(outReflDir[0] * outReflDir[0] + outReflDir[1] * outReflDir[1] + outReflDir[2] * outReflDir[2]);
    if (len < 1e-4f) {
        return 0;
    }
    outReflDir[0] /= len;
    outReflDir[1] /= len;
    outReflDir[2] /= len;

    if (outNewSpeed) {
        *outNewSpeed = curSpeed * 0.55f;
    }
    return 1;
}

#ifdef __cplusplus
}
#endif

#endif /* G_SOFIA_BALLISTICS_MATH_H */
