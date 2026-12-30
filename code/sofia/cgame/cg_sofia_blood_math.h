#ifndef CG_SOFIA_BLOOD_MATH_H
#define CG_SOFIA_BLOOD_MATH_H

#include <math.h>
#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* Surface flag mirrors (match code/qcommon/surfaceflags.h) */
#ifndef SURF_SKY
#define SURF_SKY 0x4
#endif
#ifndef SURF_NOIMPACT
#define SURF_NOIMPACT 0x10
#endif
#ifndef SURF_NOMARKS
#define SURF_NOMARKS 0x20
#endif
#ifndef SURF_NODRAW
#define SURF_NODRAW 0x80
#endif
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
#ifndef SURF_GLASS
#define SURF_GLASS 0x400000
#endif
#ifndef SURF_GRAVEL
#define SURF_GRAVEL 0x800000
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

#define SOFIA_BLOOD_MAX_WALL_DECALS 4
#define SOFIA_BLOOD_MAX_FLOOR_DECALS 2
#define SOFIA_BLOOD_MAX_DRIPS 16
#define SOFIA_BLOOD_SPRAY_TIGHT 0
#define SOFIA_BLOOD_SPRAY_EXIT_JET 1
#define SOFIA_BLOOD_SPRAY_WIDE_BURST 2
#define SOFIA_BLOOD_POOL_VARIANTS 4
#define SOFIA_BLOOD_LENS_VARIANTS 8

typedef enum {
    SOFIA_BLOOD_POOL_PRIMARY = 0,
    SOFIA_BLOOD_POOL_STREAK,
    SOFIA_BLOOD_POOL_CLUSTER,
    SOFIA_BLOOD_POOL_SOAK,
    SOFIA_BLOOD_POOL_PUFF,
    SOFIA_BLOOD_POOL_COUNT
} sofia_blood_pool_t;

typedef enum {
    SOFIA_BLOOD_TIER_DEFAULT = 0,
    SOFIA_BLOOD_TIER_LIGHT,
    SOFIA_BLOOD_TIER_HEAVY,
    SOFIA_BLOOD_TIER_SHOTGUN,
    SOFIA_BLOOD_TIER_ORDNANCE
} sofia_blood_tier_t;

typedef struct {
    sofia_blood_tier_t tier;
    float decalScale;
    float mistScale;
    float traceScale;
    float clothDustRatio;
    int   minWallDecals;
    int   maxWallDecals;
    float floorSplashChance;
    float dripChance;
    float sprayWeightTight;
    float sprayWeightJet;
    float sprayWeightBurst;
} sofia_blood_weapon_profile_t;

typedef struct {
    int   wallDecalCount;
    float wallDecalRadii[SOFIA_BLOOD_MAX_WALL_DECALS];
    float wallConeAnglesDeg[SOFIA_BLOOD_MAX_WALL_DECALS];
    float wallConeAzimuthDeg[SOFIA_BLOOD_MAX_WALL_DECALS];
    int   floorDecalCount;
    float floorDecalRadii[SOFIA_BLOOD_MAX_FLOOR_DECALS];
    float floorScatterX[SOFIA_BLOOD_MAX_FLOOR_DECALS];
    float floorScatterY[SOFIA_BLOOD_MAX_FLOOR_DECALS];
    int   sprayArchetype;
    int   mistPuffCount;
    int   dropletCount;
    int   spawnClothDust;
    int   queueDrip;
    float traceDistance;
    float mistRadiusScale;
    float mistAlphaScale;
    int   isArterialRoll;
} sofia_blood_impact_plan_t;

typedef struct {
    int   active;
    float pos[3];
    int   nextDripTime;
    int   remainingDrips;
    float baseScale;
    float lightRgb[3];
} sofia_blood_drip_entry_t;

typedef struct {
    sofia_blood_drip_entry_t entries[SOFIA_BLOOD_MAX_DRIPS];
    int head;
} sofia_blood_drip_queue_t;

typedef struct {
    int   windowStartMs;
    float anchorPos[3];
    int   mistUsed;
    int   dustUsed;
    int   satelliteUsed;
    int   dripUsed;
} sofia_blood_burst_throttle_t;

/* --------------------------------------------------------------------------
 * Existing Compatibility Helpers
 * -------------------------------------------------------------------------- */

static inline float CG_SofiaBlood_ClampScale(float scale)
{
    if (!(scale > 0.0f)) {
        return 1.0f;
    }
    if (scale < 0.25f) {
        return 0.25f;
    }
    if (scale > 3.0f) {
        return 3.0f;
    }
    return scale;
}

static inline float CG_SofiaBlood_ComputeMistRadius(float startSize, float endSize, float t)
{
    if (t < 0.0f) {
        t = 0.0f;
    }
    if (t > 1.0f) {
        t = 1.0f;
    }
    return startSize + (endSize - startSize) * t;
}

static inline uint8_t CG_SofiaBlood_ComputeMistAlphaByte(float maxAlpha, float t)
{
    float inv;
    float alpha;
    int   val;

    if (t < 0.0f) {
        t = 0.0f;
    }
    if (t > 1.0f) {
        t = 1.0f;
    }
    inv   = 1.0f - t;
    alpha = maxAlpha * inv * inv;
    val   = (int)(alpha * 255.0f);
    if (val <= 0) {
        return 0;
    }
    if (val >= 255) {
        return 255;
    }
    return (uint8_t)val;
}

static inline float CG_SofiaBlood_ComputeGravityDrop(float dtSec)
{
    if (dtSec <= 0.0f) {
        return 0.0f;
    }
    return 45.0f * dtSec * dtSec;
}

/* --------------------------------------------------------------------------
 * Seedable PRNG & Variant Selection
 * -------------------------------------------------------------------------- */

static inline uint32_t CG_SofiaBlood_NextRandU32(uint32_t *state)
{
    uint32_t x = *state;
    if (x == 0u) {
        x = 0x9E3779B9u;
    }
    x ^= x << 13;
    x ^= x >> 17;
    x ^= x << 5;
    *state = x;
    return x;
}

static inline float CG_SofiaBlood_RandFloat01(uint32_t *state)
{
    return (float)(CG_SofiaBlood_NextRandU32(state) & 0x00FFFFFFu) / 16777216.0f;
}

static inline float CG_SofiaBlood_RandRange(uint32_t *state, float lo, float hi)
{
    return lo + (hi - lo) * CG_SofiaBlood_RandFloat01(state);
}

static inline int CG_SofiaBlood_PickShaderVariant(int numVariants, int lastVariant, uint32_t *rngState)
{
    int idx;
    if (numVariants <= 1) {
        return 0;
    }
    idx = (int)(CG_SofiaBlood_NextRandU32(rngState) % (uint32_t)numVariants);
    if (idx == lastVariant) {
        idx = (idx + 1 + (int)(CG_SofiaBlood_NextRandU32(rngState) % (uint32_t)(numVariants - 1))) % numVariants;
    }
    return idx;
}

/* --------------------------------------------------------------------------
 * Case-Insensitive String Helpers & Weapon-Tier Classifier
 * -------------------------------------------------------------------------- */

static inline char CG_SofiaBlood_ToLower(char c)
{
    if (c >= 'A' && c <= 'Z') {
        return (char)(c + ('a' - 'A'));
    }
    return c;
}

static inline int CG_SofiaBlood_ContainsCI(const char *haystack, const char *needle)
{
    size_t i, j;
    if (!haystack || !needle || !needle[0]) {
        return 0;
    }
    for (i = 0; haystack[i] != '\0'; i++) {
        for (j = 0; needle[j] != '\0'; j++) {
            if (haystack[i + j] == '\0') {
                return 0;
            }
            if (CG_SofiaBlood_ToLower(haystack[i + j]) != CG_SofiaBlood_ToLower(needle[j])) {
                break;
            }
        }
        if (needle[j] == '\0') {
            return 1;
        }
    }
    return 0;
}

static inline int CG_SofiaBlood_IsWordSep(char c)
{
    return c == '\0' || c == '/' || c == '\\' || c == '.' || c == '_' || c == '-' || c == ' ';
}

static inline int CG_SofiaBlood_ContainsTokenCI(const char *haystack, const char *token)
{
    size_t i, j, tlen;
    if (!haystack || !token || !token[0]) {
        return 0;
    }
    tlen = 0;
    while (token[tlen] != '\0') {
        tlen++;
    }
    for (i = 0; haystack[i] != '\0'; i++) {
        if (i > 0 && !CG_SofiaBlood_IsWordSep(haystack[i - 1])) {
            continue;
        }
        for (j = 0; j < tlen; j++) {
            if (haystack[i + j] == '\0') {
                return 0;
            }
            if (CG_SofiaBlood_ToLower(haystack[i + j]) != CG_SofiaBlood_ToLower(token[j])) {
                break;
            }
        }
        if (j == tlen && CG_SofiaBlood_IsWordSep(haystack[i + j])) {
            return 1;
        }
    }
    return 0;
}

static inline sofia_blood_pool_t CG_SofiaBlood_SelectWallPool(
    sofia_blood_tier_t tier,
    float              traceFraction,
    int                isSatellite)
{
    if (tier == SOFIA_BLOOD_TIER_SHOTGUN || traceFraction >= 0.65f) {
        return SOFIA_BLOOD_POOL_CLUSTER;
    }
    if (tier == SOFIA_BLOOD_TIER_HEAVY || tier == SOFIA_BLOOD_TIER_ORDNANCE ||
        traceFraction >= 0.35f || isSatellite) {
        return SOFIA_BLOOD_POOL_STREAK;
    }
    return SOFIA_BLOOD_POOL_PRIMARY;
}

static inline sofia_blood_weapon_profile_t CG_SofiaBlood_MakeProfile(sofia_blood_tier_t tier)
{
    sofia_blood_weapon_profile_t p;
    p.tier = tier;
    switch (tier) {
    case SOFIA_BLOOD_TIER_LIGHT:
        p.decalScale        = 0.72f;
        p.mistScale         = 0.70f;
        p.traceScale        = 0.65f;
        p.clothDustRatio    = 0.85f;
        p.minWallDecals     = 0;
        p.maxWallDecals     = 2;
        p.floorSplashChance = 0.35f;
        p.dripChance        = 0.15f;
        p.sprayWeightTight  = 0.62f;
        p.sprayWeightJet    = 0.28f;
        p.sprayWeightBurst  = 0.10f;
        break;
    case SOFIA_BLOOD_TIER_HEAVY:
        p.decalScale        = 1.20f;
        p.mistScale         = 1.20f;
        p.traceScale        = 1.40f;
        p.clothDustRatio    = 0.65f;
        p.minWallDecals     = 1;
        p.maxWallDecals     = 3;
        p.floorSplashChance = 0.65f;
        p.dripChance        = 0.55f;
        p.sprayWeightTight  = 0.18f;
        p.sprayWeightJet    = 0.62f;
        p.sprayWeightBurst  = 0.20f;
        break;
    case SOFIA_BLOOD_TIER_SHOTGUN:
        p.decalScale        = 0.58f;
        p.mistScale         = 0.52f;
        p.traceScale        = 0.85f;
        p.clothDustRatio    = 0.55f;
        p.minWallDecals     = 0;
        p.maxWallDecals     = 2;
        p.floorSplashChance = 0.40f;
        p.dripChance        = 0.45f;
        p.sprayWeightTight  = 0.15f;
        p.sprayWeightJet    = 0.25f;
        p.sprayWeightBurst  = 0.60f;
        break;
    case SOFIA_BLOOD_TIER_ORDNANCE:
        p.decalScale        = 1.40f;
        p.mistScale         = 1.35f;
        p.traceScale        = 1.40f;
        p.clothDustRatio    = 0.50f;
        p.minWallDecals     = 2;
        p.maxWallDecals     = 4;
        p.floorSplashChance = 0.85f;
        p.dripChance        = 0.75f;
        p.sprayWeightTight  = 0.10f;
        p.sprayWeightJet    = 0.25f;
        p.sprayWeightBurst  = 0.65f;
        break;
    case SOFIA_BLOOD_TIER_DEFAULT:
    default:
        p.tier              = SOFIA_BLOOD_TIER_DEFAULT;
        p.decalScale        = 1.00f;
        p.mistScale         = 1.00f;
        p.traceScale        = 1.00f;
        p.clothDustRatio    = 0.65f;
        p.minWallDecals     = 1;
        p.maxWallDecals     = 2;
        p.floorSplashChance = 0.50f;
        p.dripChance        = 0.30f;
        p.sprayWeightTight  = 0.34f;
        p.sprayWeightJet    = 0.36f;
        p.sprayWeightBurst  = 0.30f;
        break;
    }
    return p;
}

static inline sofia_blood_weapon_profile_t CG_SofiaBlood_ProfileForWeapon(const char *weaponName)
{
    if (!weaponName || !weaponName[0]) {
        return CG_SofiaBlood_MakeProfile(SOFIA_BLOOD_TIER_DEFAULT);
    }

    /* 1. Utility / Non-lethal / Smoke exclusions (must precede grenade/breda/nebel) */
    if (CG_SofiaBlood_ContainsCI(weaponName, "smoke") ||
        CG_SofiaBlood_ContainsCI(weaponName, "m18") ||
        CG_SofiaBlood_ContainsCI(weaponName, "rdg") ||
        CG_SofiaBlood_ContainsCI(weaponName, "nebelhandgranate") ||
        CG_SofiaBlood_ContainsCI(weaponName, "nebelkerze") ||
        CG_SofiaBlood_ContainsCI(weaponName, "binoc") ||
        CG_SofiaBlood_ContainsCI(weaponName, "spy camera") ||
        CG_SofiaBlood_ContainsCI(weaponName, "camera") ||
        CG_SofiaBlood_ContainsCI(weaponName, "papers") ||
        CG_SofiaBlood_ContainsCI(weaponName, "id_papers") ||
        CG_SofiaBlood_ContainsCI(weaponName, "minedetector") ||
        CG_SofiaBlood_ContainsCI(weaponName, "mine_detector") ||
        CG_SofiaBlood_ContainsCI(weaponName, "minensuchgerat") ||
        CG_SofiaBlood_ContainsCI(weaponName, "minesweep") ||
        CG_SofiaBlood_ContainsCI(weaponName, "detector") ||
        CG_SofiaBlood_ContainsCI(weaponName, "detonator") ||
        CG_SofiaBlood_ContainsCI(weaponName, "unarmed")) {
        return CG_SofiaBlood_MakeProfile(SOFIA_BLOOD_TIER_DEFAULT);
    }

    /* 2. Shotgun */
    if (CG_SofiaBlood_ContainsCI(weaponName, "shotgun") ||
        CG_SofiaBlood_ContainsCI(weaponName, "trench") ||
        CG_SofiaBlood_ContainsCI(weaponName, "m12") ||
        CG_SofiaBlood_ContainsCI(weaponName, "winchester")) {
        return CG_SofiaBlood_MakeProfile(SOFIA_BLOOD_TIER_SHOTGUN);
    }

    /* 3. Collision-sensitive exact/prefix matches */
    if (CG_SofiaBlood_ContainsCI(weaponName, "nagant_revolver") ||
        CG_SofiaBlood_ContainsCI(weaponName, "nagant revolver") ||
        CG_SofiaBlood_ContainsCI(weaponName, "nagantrev") ||
        CG_SofiaBlood_ContainsCI(weaponName, "revolver") ||
        CG_SofiaBlood_ContainsCI(weaponName, "delisle") ||
        CG_SofiaBlood_ContainsCI(weaponName, "de lisle")) {
        return CG_SofiaBlood_MakeProfile(SOFIA_BLOOD_TIER_LIGHT);
    }

    if (CG_SofiaBlood_ContainsCI(weaponName, "kar98_mortar") ||
        CG_SofiaBlood_ContainsCI(weaponName, "kar98mortar") ||
        CG_SofiaBlood_ContainsCI(weaponName, "gewehrgranate") ||
        CG_SofiaBlood_ContainsCI(weaponName, "bombabreda")) {
        return CG_SofiaBlood_MakeProfile(SOFIA_BLOOD_TIER_ORDNANCE);
    }

    if (CG_SofiaBlood_ContainsCI(weaponName, "mp44") ||
        CG_SofiaBlood_ContainsCI(weaponName, "stg44") ||
        CG_SofiaBlood_ContainsCI(weaponName, "stg 44") ||
        CG_SofiaBlood_ContainsCI(weaponName, "fg42") ||
        CG_SofiaBlood_ContainsCI(weaponName, "fg 42") ||
        CG_SofiaBlood_ContainsCI(weaponName, "mg42") ||
        CG_SofiaBlood_ContainsCI(weaponName, "30cal") ||
        CG_SofiaBlood_ContainsCI(weaponName, ".30 cal") ||
        CG_SofiaBlood_ContainsCI(weaponName, ".42 cal") ||
        CG_SofiaBlood_ContainsCI(weaponName, "m1919") ||
        CG_SofiaBlood_ContainsCI(weaponName, "dtm") ||
        CG_SofiaBlood_ContainsCI(weaponName, "shermanturretmini") ||
        CG_SofiaBlood_ContainsCI(weaponName, "shermanturrethatch") ||
        CG_SofiaBlood_ContainsCI(weaponName, "abturretmini")) {
        return CG_SofiaBlood_MakeProfile(SOFIA_BLOOD_TIER_HEAVY);
    }

    /* 4. Explosives, Rockets, Mortars, Anti-Tank & Heavy Cannons */
    if (CG_SofiaBlood_ContainsCI(weaponName, "m2frag") ||
        CG_SofiaBlood_ContainsCI(weaponName, "fraggrenade") ||
        CG_SofiaBlood_ContainsCI(weaponName, "frag grenade") ||
        CG_SofiaBlood_ContainsCI(weaponName, "steilhandgranate") ||
        CG_SofiaBlood_ContainsCI(weaponName, "stielhandgranate") ||
        CG_SofiaBlood_ContainsCI(weaponName, "mills") ||
        CG_SofiaBlood_ContainsCI(weaponName, "f1_grenade") ||
        CG_SofiaBlood_ContainsCI(weaponName, "f1 grenade") ||
        CG_SofiaBlood_ContainsCI(weaponName, "f1grenade") ||
        CG_SofiaBlood_ContainsCI(weaponName, "russian_f1") ||
        CG_SofiaBlood_ContainsCI(weaponName, "bomba") ||
        CG_SofiaBlood_ContainsCI(weaponName, "landmine") ||
        CG_SofiaBlood_ContainsCI(weaponName, "gr_w_mine") ||
        CG_SofiaBlood_ContainsCI(weaponName, "us_w_mine") ||
        CG_SofiaBlood_ContainsCI(weaponName, "grenade") ||
        CG_SofiaBlood_ContainsCI(weaponName, "bazooka") ||
        CG_SofiaBlood_ContainsCI(weaponName, "panzerschreck") ||
        CG_SofiaBlood_ContainsCI(weaponName, "piat") ||
        CG_SofiaBlood_ContainsCI(weaponName, "granatwerfer") ||
        CG_SofiaBlood_ContainsCI(weaponName, "granwerf") ||
        CG_SofiaBlood_ContainsCI(weaponName, "nebelwerfer") ||
        CG_SofiaBlood_ContainsCI(weaponName, "panzerwerfer") ||
        CG_SofiaBlood_ContainsCI(weaponName, "mortar") ||
        CG_SofiaBlood_ContainsCI(weaponName, "howitzer") ||
        CG_SofiaBlood_ContainsCI(weaponName, "flak88") ||
        CG_SofiaBlood_ContainsCI(weaponName, "flak 88") ||
        CG_SofiaBlood_ContainsCI(weaponName, "20mmflak") ||
        CG_SofiaBlood_ContainsCI(weaponName, "aagun") ||
        CG_SofiaBlood_ContainsCI(weaponName, "aa gun") ||
        CG_SofiaBlood_ContainsCI(weaponName, "flakvierling") ||
        CG_SofiaBlood_ContainsCI(weaponName, "flak38") ||
        CG_SofiaBlood_ContainsCI(weaponName, "pzb41") ||
        CG_SofiaBlood_ContainsCI(weaponName, "spzb41") ||
        CG_SofiaBlood_ContainsCI(weaponName, "halftrack_at") ||
        CG_SofiaBlood_ContainsCI(weaponName, "bohler") ||
        CG_SofiaBlood_ContainsCI(weaponName, "modello 37") ||
        CG_SofiaBlood_ContainsCI(weaponName, "usemodello37") ||
        CG_SofiaBlood_ContainsCI(weaponName, "15cm") ||
        CG_SofiaBlood_ContainsCI(weaponName, "it_w_k5") ||
        CG_SofiaBlood_ContainsCI(weaponName, "cannone") ||
        CG_SofiaBlood_ContainsCI(weaponName, "obice") ||
        CG_SofiaBlood_ContainsCI(weaponName, "cannon") ||
        CG_SofiaBlood_ContainsCI(weaponName, "shermanturretmain") ||
        CG_SofiaBlood_ContainsCI(weaponName, "abturretmain") ||
        CG_SofiaBlood_ContainsCI(weaponName, "carrop40") ||
        CG_SofiaBlood_ContainsCI(weaponName, "churchill")) {
        return CG_SofiaBlood_MakeProfile(SOFIA_BLOOD_TIER_ORDNANCE);
    }

    /* 5. Light: Pistols, Revolvers, SMGs, Melee Bash */
    if (CG_SofiaBlood_ContainsCI(weaponName, "colt45") ||
        CG_SofiaBlood_ContainsCI(weaponName, "colt 45") ||
        CG_SofiaBlood_ContainsCI(weaponName, "m1911") ||
        CG_SofiaBlood_ContainsCI(weaponName, "p38") ||
        CG_SofiaBlood_ContainsCI(weaponName, "walther") ||
        CG_SofiaBlood_ContainsCI(weaponName, "silencedpistol") ||
        CG_SofiaBlood_ContainsCI(weaponName, "histandard") ||
        CG_SofiaBlood_ContainsCI(weaponName, "hi-standard") ||
        CG_SofiaBlood_ContainsCI(weaponName, "webley") ||
        CG_SofiaBlood_ContainsCI(weaponName, "beretta") ||
        CG_SofiaBlood_ContainsCI(weaponName, "thompson") ||
        CG_SofiaBlood_ContainsCI(weaponName, "mp40") ||
        CG_SofiaBlood_ContainsCI(weaponName, "sten") ||
        CG_SofiaBlood_ContainsCI(weaponName, "ppsh") ||
        CG_SofiaBlood_ContainsCI(weaponName, "moschetto") ||
        CG_SofiaBlood_ContainsCI(weaponName, "melee") ||
        CG_SofiaBlood_ContainsCI(weaponName, "bash") ||
        CG_SofiaBlood_ContainsCI(weaponName, "pistolwhip")) {
        return CG_SofiaBlood_MakeProfile(SOFIA_BLOOD_TIER_LIGHT);
    }

    /* 6. Heavy: Rifles, Snipers, LMGs */
    if (CG_SofiaBlood_ContainsCI(weaponName, "garand") ||
        CG_SofiaBlood_ContainsCI(weaponName, "kar98") ||
        CG_SofiaBlood_ContainsCI(weaponName, "mauser") ||
        CG_SofiaBlood_ContainsCI(weaponName, "springfield") ||
        CG_SofiaBlood_ContainsCI(weaponName, "enfield") ||
        CG_SofiaBlood_ContainsCI(weaponName, "l42a1") ||
        CG_SofiaBlood_ContainsCI(weaponName, "mosin") ||
        CG_SofiaBlood_ContainsCI(weaponName, "nagant") ||
        CG_SofiaBlood_ContainsCI(weaponName, "g43") ||
        CG_SofiaBlood_ContainsCI(weaponName, "g 43") ||
        CG_SofiaBlood_ContainsCI(weaponName, "gewehr") ||
        CG_SofiaBlood_ContainsCI(weaponName, "svt") ||
        CG_SofiaBlood_ContainsCI(weaponName, "carcano") ||
        CG_SofiaBlood_ContainsCI(weaponName, "vickers") ||
        CG_SofiaBlood_ContainsCI(weaponName, "breda") ||
        CG_SofiaBlood_ContainsTokenCI(weaponName, "bar")) {
        return CG_SofiaBlood_MakeProfile(SOFIA_BLOOD_TIER_HEAVY);
    }

    return CG_SofiaBlood_MakeProfile(SOFIA_BLOOD_TIER_DEFAULT);
}

/* --------------------------------------------------------------------------
 * Organic Randomized Impact Planner
 * -------------------------------------------------------------------------- */

static inline void CG_SofiaBlood_PlanImpact(
    const sofia_blood_weapon_profile_t *prof,
    float                               masterScale,
    int                                 largeFlag,
    uint32_t                           *rngState,
    sofia_blood_impact_plan_t          *outPlan)
{
    float clampedScale;
    float baseDecal;
    float hitMod;
    float rRoll;
    int   span;
    int   i;

    if (!prof || !rngState || !outPlan) {
        return;
    }

    clampedScale = CG_SofiaBlood_ClampScale(masterScale);
    baseDecal    = (largeFlag ? 24.0f : 17.0f) * prof->decalScale * clampedScale;

    /* Occasional arterial vs glancing roll */
    rRoll = CG_SofiaBlood_RandFloat01(rngState);
    outPlan->isArterialRoll = 0;
    hitMod = 1.0f;
    if (prof->tier != SOFIA_BLOOD_TIER_SHOTGUN && rRoll < 0.12f) {
        outPlan->isArterialRoll = 1;
        hitMod = CG_SofiaBlood_RandRange(rngState, 1.20f, 1.28f);
    } else if (rRoll > 0.86f) {
        hitMod = CG_SofiaBlood_RandRange(rngState, 0.68f, 0.82f);
    }

    span = prof->maxWallDecals - prof->minWallDecals;
    outPlan->wallDecalCount = prof->minWallDecals + (span > 0 ? (int)(CG_SofiaBlood_NextRandU32(rngState) % (uint32_t)(span + 1)) : 0);
    if (outPlan->isArterialRoll && outPlan->wallDecalCount < SOFIA_BLOOD_MAX_WALL_DECALS) {
        outPlan->wallDecalCount++;
    }
    if (outPlan->wallDecalCount < 0) {
        outPlan->wallDecalCount = 0;
    }
    if (outPlan->wallDecalCount > SOFIA_BLOOD_MAX_WALL_DECALS) {
        outPlan->wallDecalCount = SOFIA_BLOOD_MAX_WALL_DECALS;
    }

    for (i = 0; i < SOFIA_BLOOD_MAX_WALL_DECALS; i++) {
        if (i == 0) {
            outPlan->wallDecalRadii[i]     = baseDecal * hitMod * CG_SofiaBlood_RandRange(rngState, 0.85f, 1.15f);
            outPlan->wallConeAnglesDeg[i]  = CG_SofiaBlood_RandRange(rngState, 0.0f, 4.5f);
            outPlan->wallConeAzimuthDeg[i] = CG_SofiaBlood_RandRange(rngState, 0.0f, 360.0f);
        } else {
            float satMult = CG_SofiaBlood_RandRange(rngState, 0.35f, 0.68f);
            float jitter  = CG_SofiaBlood_RandRange(rngState, 0.72f, 1.28f);
            outPlan->wallDecalRadii[i]     = baseDecal * hitMod * satMult * jitter;
            outPlan->wallConeAnglesDeg[i]  = CG_SofiaBlood_RandRange(rngState, 8.0f, 28.0f);
            outPlan->wallConeAzimuthDeg[i] = CG_SofiaBlood_RandRange(rngState, 0.0f, 360.0f);
        }
    }

    outPlan->floorDecalCount = 0;
    if (CG_SofiaBlood_RandFloat01(rngState) < prof->floorSplashChance) {
        outPlan->floorDecalCount = 1;
        if (prof->tier == SOFIA_BLOOD_TIER_ORDNANCE || (outPlan->isArterialRoll && CG_SofiaBlood_RandFloat01(rngState) < 0.55f)) {
            outPlan->floorDecalCount = 2;
        }
    }
    for (i = 0; i < SOFIA_BLOOD_MAX_FLOOR_DECALS; i++) {
        outPlan->floorDecalRadii[i] = baseDecal * CG_SofiaBlood_RandRange(rngState, 0.70f, 1.10f) * (i == 0 ? 1.0f : 0.65f);
        outPlan->floorScatterX[i]   = CG_SofiaBlood_RandRange(rngState, -16.0f, 16.0f);
        outPlan->floorScatterY[i]   = CG_SofiaBlood_RandRange(rngState, -16.0f, 16.0f);
    }

    /* Spray archetype */
    {
        float wRoll = CG_SofiaBlood_RandFloat01(rngState);
        if (wRoll < prof->sprayWeightTight) {
            outPlan->sprayArchetype = SOFIA_BLOOD_SPRAY_TIGHT;
        } else if (wRoll < prof->sprayWeightTight + prof->sprayWeightJet) {
            outPlan->sprayArchetype = SOFIA_BLOOD_SPRAY_EXIT_JET;
        } else {
            outPlan->sprayArchetype = SOFIA_BLOOD_SPRAY_WIDE_BURST;
        }
    }

    if (outPlan->sprayArchetype == SOFIA_BLOOD_SPRAY_TIGHT) {
        outPlan->mistPuffCount = (prof->tier == SOFIA_BLOOD_TIER_SHOTGUN) ? 1 : 2;
        outPlan->dropletCount  = 1;
    } else if (outPlan->sprayArchetype == SOFIA_BLOOD_SPRAY_EXIT_JET) {
        outPlan->mistPuffCount = 3 + (CG_SofiaBlood_NextRandU32(rngState) & 1);
        outPlan->dropletCount  = 2;
    } else {
        outPlan->mistPuffCount = (prof->tier == SOFIA_BLOOD_TIER_SHOTGUN) ? 2 : 3;
        outPlan->dropletCount  = 3 + (int)(CG_SofiaBlood_NextRandU32(rngState) % 3);
    }

    outPlan->spawnClothDust  = (CG_SofiaBlood_RandFloat01(rngState) < prof->clothDustRatio) ? 1 : 0;
    outPlan->queueDrip       = (outPlan->isArterialRoll || CG_SofiaBlood_RandFloat01(rngState) < prof->dripChance) ? 1 : 0;
    outPlan->traceDistance   = 112.0f * prof->traceScale;
    outPlan->mistRadiusScale = prof->mistScale * clampedScale;
    outPlan->mistAlphaScale  = (largeFlag ? 1.0f : 0.90f);
}

/* --------------------------------------------------------------------------
 * Distance-Attenuated Wall Transfer & Surface-Material Awareness
 * -------------------------------------------------------------------------- */

static inline void CG_SofiaBlood_ComputeWallTransfer(
    float  traceFraction,
    float  baseRadius,
    float  baseAlpha,
    float *outRadius,
    float *outAlpha,
    float *outExtraSpreadDeg)
{
    float t = traceFraction;
    if (t < 0.0f) {
        t = 0.0f;
    }
    if (t > 1.0f) {
        t = 1.0f;
    }
    if (t < 0.30f) {
        if (outRadius)         *outRadius = baseRadius;
        if (outAlpha)          *outAlpha = baseAlpha;
        if (outExtraSpreadDeg) *outExtraSpreadDeg = 0.0f;
    } else {
        float u = (t - 0.30f) / 0.70f;
        if (outRadius)         *outRadius = baseRadius * (1.0f - 0.45f * u);
        if (outAlpha)          *outAlpha = baseAlpha * (1.0f - 0.25f * u);
        if (outExtraSpreadDeg) *outExtraSpreadDeg = 10.0f * u;
    }
}

static inline int CG_SofiaBlood_EvalSurface(
    int    surfaceFlags,
    float *outRadiusMult,
    float *outAlphaMult,
    int   *outAllowDripRun)
{
    if (surfaceFlags & (SURF_SKY | SURF_NOIMPACT | SURF_NODRAW | SURF_NOMARKS)) {
        if (outRadiusMult)   *outRadiusMult = 0.0f;
        if (outAlphaMult)    *outAlphaMult = 0.0f;
        if (outAllowDripRun) *outAllowDripRun = 0;
        return 0;
    }

    if (surfaceFlags & (SURF_SNOW | SURF_DIRT | SURF_MUD | SURF_GRASS | SURF_SAND | SURF_FOLIAGE)) {
        if (outRadiusMult)   *outRadiusMult = 1.12f;
        if (outAlphaMult)    *outAlphaMult = 0.96f;
        if (outAllowDripRun) *outAllowDripRun = 0;
        return 1;
    }

    if (outRadiusMult)   *outRadiusMult = 0.95f;
    if (outAlphaMult)    *outAlphaMult = 1.00f;
    if (outAllowDripRun) *outAllowDripRun = 1;
    return 1;
}

static inline void CG_SofiaBlood_ClampExitDir(const float inDir[3], float outDir[3])
{
    float x = inDir ? inDir[0] : 1.0f;
    float y = inDir ? inDir[1] : 0.0f;
    float z = inDir ? inDir[2] : 0.0f;
    float len;

    if (z > 0.20f) {
        z = 0.20f;
    } else if (z < -0.35f) {
        z = -0.35f;
    }
    len = sqrtf(x * x + y * y + z * z);
    if (len < 1e-4f) {
        outDir[0] = 1.0f;
        outDir[1] = 0.0f;
        outDir[2] = 0.0f;
        return;
    }
    outDir[0] = x / len;
    outDir[1] = y / len;
    outDir[2] = z / len;
}

/* --------------------------------------------------------------------------
 * World-Lit Color Grounding & Aerodynamic Drag Physics
 * -------------------------------------------------------------------------- */

static inline void CG_SofiaBlood_ModulateWorldLight(
    float baseR,
    float baseG,
    float baseB,
    float lightR,
    float lightG,
    float lightB,
    float minFloor,
    float outRgb[3])
{
    float lr = lightR;
    float lg = lightG;
    float lb = lightB;

    if (minFloor < 0.05f) {
        minFloor = 0.05f;
    }
    if (lr < minFloor) lr = minFloor;
    if (lg < minFloor) lg = minFloor;
    if (lb < minFloor) lb = minFloor;
    if (lr > 1.0f) lr = 1.0f;
    if (lg > 1.0f) lg = 1.0f;
    if (lb > 1.0f) lb = 1.0f;

    outRgb[0] = baseR * lr;
    outRgb[1] = baseG * lg;
    outRgb[2] = baseB * lb;
}

static inline float CG_SofiaBlood_ComputeDragDisplacement(float initialSpeed, float dragCoeff, float dtSec)
{
    if (dtSec <= 0.0f) {
        return 0.0f;
    }
    if (dragCoeff <= 1e-4f) {
        return initialSpeed * dtSec;
    }
    return initialSpeed * (1.0f - expf(-dragCoeff * dtSec)) / dragCoeff;
}

static inline float CG_SofiaBlood_ComputeDropletGravityDrop(float dtSec, float gravity)
{
    if (dtSec <= 0.0f) {
        return 0.0f;
    }
    return 0.5f * gravity * dtSec * dtSec;
}

/* --------------------------------------------------------------------------
 * Delayed Gravity Drips Ring Buffer (Zero-Alloc)
 * -------------------------------------------------------------------------- */

static inline void CG_SofiaBlood_DripQueueReset(sofia_blood_drip_queue_t *q)
{
    int i;
    if (!q) {
        return;
    }
    q->head = 0;
    for (i = 0; i < SOFIA_BLOOD_MAX_DRIPS; i++) {
        q->entries[i].active = 0;
    }
}

static inline void CG_SofiaBlood_DripQueuePush(
    sofia_blood_drip_queue_t *q,
    const float               pos[3],
    int                       nowMs,
    int                       dripCount,
    float                     baseScale,
    const float               lightRgb[3])
{
    sofia_blood_drip_entry_t *e;
    if (!q || !pos || dripCount <= 0) {
        return;
    }
    e = &q->entries[q->head % SOFIA_BLOOD_MAX_DRIPS];
    q->head = (q->head + 1) % SOFIA_BLOOD_MAX_DRIPS;
    e->active         = 1;
    e->pos[0]         = pos[0];
    e->pos[1]         = pos[1];
    e->pos[2]         = pos[2];
    e->nextDripTime   = nowMs + 350;
    e->remainingDrips = dripCount;
    e->baseScale      = baseScale;
    e->lightRgb[0]    = lightRgb ? lightRgb[0] : 0.5f;
    e->lightRgb[1]    = lightRgb ? lightRgb[1] : 0.5f;
    e->lightRgb[2]    = lightRgb ? lightRgb[2] : 0.5f;
}

static inline int CG_SofiaBlood_DripQueueStep(
    sofia_blood_drip_queue_t *q,
    int                       nowMs,
    float                     outPos[3],
    float                    *outScale,
    float                     outLightRgb[3])
{
    int i;
    if (!q) {
        return 0;
    }
    for (i = 0; i < SOFIA_BLOOD_MAX_DRIPS; i++) {
        sofia_blood_drip_entry_t *e = &q->entries[i];
        if (!e->active || e->remainingDrips <= 0) {
            e->active = 0;
            continue;
        }
        if (nowMs >= e->nextDripTime) {
            if (outPos) {
                outPos[0] = e->pos[0];
                outPos[1] = e->pos[1];
                outPos[2] = e->pos[2];
            }
            if (outScale) {
                *outScale = e->baseScale;
            }
            if (outLightRgb) {
                outLightRgb[0] = e->lightRgb[0];
                outLightRgb[1] = e->lightRgb[1];
                outLightRgb[2] = e->lightRgb[2];
            }
            e->remainingDrips--;
            e->nextDripTime = nowMs + 280;
            if (e->remainingDrips <= 0) {
                e->active = 0;
            }
            return 1;
        }
    }
    return 0;
}

/* --------------------------------------------------------------------------
 * Point-Blank Peripheral Lens Flecks & Burst Throttle
 * -------------------------------------------------------------------------- */

static inline int CG_SofiaBlood_ShouldTriggerLensFleck(
    float              distToCam,
    float              forwardDot,
    int                isZoomed,
    sofia_blood_tier_t tier)
{
    if (isZoomed) {
        return 0;
    }
    if (distToCam <= 1.0f || distToCam >= 160.0f) {
        return 0;
    }
    if (forwardDot <= 0.35f) {
        return 0;
    }
    if (tier == SOFIA_BLOOD_TIER_HEAVY ||
        tier == SOFIA_BLOOD_TIER_SHOTGUN ||
        tier == SOFIA_BLOOD_TIER_ORDNANCE) {
        return 1;
    }
    return (distToCam < 56.0f) ? 1 : 0;
}

static inline float CG_SofiaBlood_ClampLensAlpha(float scale)
{
    float a = 0.68f * CG_SofiaBlood_ClampScale(scale);
    if (a < 0.45f) return 0.45f;
    if (a > 0.85f) return 0.85f;
    return a;
}

static inline void CG_SofiaBlood_GeneratePeripheralFleckPos(
    uint32_t *rngState,
    float    *outNormX,
    float    *outNormY)
{
    float ang = CG_SofiaBlood_RandRange(rngState, 0.0f, 6.2831853f);
    float rad = CG_SofiaBlood_RandRange(rngState, 0.72f, 0.94f);
    if (outNormX) {
        *outNormX = cosf(ang) * rad;
    }
    if (outNormY) {
        *outNormY = sinf(ang) * rad;
    }
}

static inline void CG_SofiaBlood_BurstAcquire(
    sofia_blood_burst_throttle_t *throttle,
    int                           nowMs,
    const float                   pos[3],
    int                           reqMist,
    int                           reqDust,
    int                           reqSat,
    int                           reqDrip,
    int                          *outMist,
    int                          *outDust,
    int                          *outSat,
    int                          *outDrip)
{
    float dx, dy, dz, distSq;
    int   sameWindow = 0;

    if (!throttle || !pos) {
        if (outMist) *outMist = reqMist;
        if (outDust) *outDust = reqDust;
        if (outSat)  *outSat  = reqSat;
        if (outDrip) *outDrip = reqDrip;
        return;
    }

    dx = pos[0] - throttle->anchorPos[0];
    dy = pos[1] - throttle->anchorPos[1];
    dz = pos[2] - throttle->anchorPos[2];
    distSq = dx * dx + dy * dy + dz * dz;

    if ((nowMs - throttle->windowStartMs) >= 0 &&
        (nowMs - throttle->windowStartMs) <= 45 &&
        distSq <= (64.0f * 64.0f)) {
        sameWindow = 1;
    }

    if (!sameWindow) {
        throttle->windowStartMs = nowMs;
        throttle->anchorPos[0]  = pos[0];
        throttle->anchorPos[1]  = pos[1];
        throttle->anchorPos[2]  = pos[2];
        throttle->mistUsed      = 0;
        throttle->dustUsed      = 0;
        throttle->satelliteUsed = 0;
        throttle->dripUsed      = 0;
    }

    {
        int availMist = 8 - throttle->mistUsed;
        int availDust = 2 - throttle->dustUsed;
        int availSat  = 4 - throttle->satelliteUsed;
        int availDrip = 2 - throttle->dripUsed;

        int gMist = (reqMist < availMist) ? reqMist : (availMist > 0 ? availMist : 0);
        int gDust = (reqDust < availDust) ? reqDust : (availDust > 0 ? availDust : 0);
        int gSat  = (reqSat  < availSat)  ? reqSat  : (availSat  > 0 ? availSat  : 0);
        int gDrip = (reqDrip < availDrip) ? reqDrip : (availDrip > 0 ? availDrip : 0);

        throttle->mistUsed      += gMist;
        throttle->dustUsed      += gDust;
        throttle->satelliteUsed += gSat;
        throttle->dripUsed      += gDrip;

        if (outMist) *outMist = gMist;
        if (outDust) *outDust = gDust;
        if (outSat)  *outSat  = gSat;
        if (outDrip) *outDrip = gDrip;
    }
}

/* --------------------------------------------------------------------------
 * Restrained Corpse Blood Pools (Delayed, Slow, Stair/Ledge-Safe)
 * -------------------------------------------------------------------------- */

#define SOFIA_BLOOD_MAX_CORPSE_POOLS 24

typedef struct {
    int   shouldSpawn;
    float startDelaySec;
    float growDurationSec;
    float startRadius;
    float maxRadius;
    float targetAlpha;
    float rollDeg;
    int   soakVariant;
} sofia_blood_corpse_plan_t;

typedef struct {
    int   active;
    float radius;
    float alpha;
    float oxidation;
} sofia_blood_corpse_eval_t;

static inline void SofiaBlood_PlanCorpsePoolWithChance(
    sofia_blood_tier_t         tier,
    float                      bloodScale,
    float                      chanceMult,
    int                        lastSoakVariant,
    uint32_t                  *rngState,
    sofia_blood_corpse_plan_t *outPlan)
{
    float prob = 0.68f;
    float tierMaxLo = 14.0f, tierMaxHi = 20.0f;
    float clampedScale, mult;

    if (!outPlan || !rngState) {
        return;
    }

    switch (tier) {
    case SOFIA_BLOOD_TIER_LIGHT:    prob = 0.58f; tierMaxLo = 13.0f; tierMaxHi = 18.0f; break;
    case SOFIA_BLOOD_TIER_HEAVY:    prob = 0.82f; tierMaxLo = 16.0f; tierMaxHi = 22.0f; break;
    case SOFIA_BLOOD_TIER_SHOTGUN:  prob = 0.88f; tierMaxLo = 16.0f; tierMaxHi = 23.0f; break;
    case SOFIA_BLOOD_TIER_ORDNANCE: prob = 0.92f; tierMaxLo = 18.0f; tierMaxHi = 24.0f; break;
    case SOFIA_BLOOD_TIER_DEFAULT:
    default:                        prob = 0.68f; tierMaxLo = 14.0f; tierMaxHi = 20.0f; break;
    }

    mult = chanceMult;
    if (mult < 0.0f) mult = 0.0f;
    if (mult > 2.0f) mult = 2.0f;
    prob *= mult;
    if (prob > 1.0f) prob = 1.0f;

    if (CG_SofiaBlood_RandFloat01(rngState) >= prob) {
        outPlan->shouldSpawn     = 0;
        outPlan->startDelaySec   = 0.0f;
        outPlan->growDurationSec = 0.0f;
        outPlan->startRadius     = 0.0f;
        outPlan->maxRadius       = 0.0f;
        outPlan->targetAlpha     = 0.0f;
        outPlan->rollDeg         = 0.0f;
        outPlan->soakVariant     = 0;
        return;
    }

    clampedScale = CG_SofiaBlood_ClampScale(bloodScale);
    outPlan->shouldSpawn     = 1;
    outPlan->startDelaySec   = CG_SofiaBlood_RandRange(rngState, 1.2f, 2.5f);
    outPlan->growDurationSec = CG_SofiaBlood_RandRange(rngState, 6.0f, 12.0f);
    outPlan->startRadius     = CG_SofiaBlood_RandRange(rngState, 3.0f, 5.0f) * clampedScale;
    outPlan->maxRadius       = CG_SofiaBlood_RandRange(rngState, tierMaxLo, tierMaxHi) * clampedScale;
    if (outPlan->maxRadius > 32.0f) {
        outPlan->maxRadius = 32.0f;
    }
    if (outPlan->startRadius > outPlan->maxRadius * 0.5f) {
        outPlan->startRadius = outPlan->maxRadius * 0.5f;
    }
    outPlan->targetAlpha     = CG_SofiaBlood_RandRange(rngState, 0.78f, 0.86f);
    outPlan->rollDeg         = CG_SofiaBlood_RandRange(rngState, 0.0f, 360.0f);
    outPlan->soakVariant     = CG_SofiaBlood_PickShaderVariant(SOFIA_BLOOD_POOL_VARIANTS, lastSoakVariant, rngState);
}

static inline void SofiaBlood_PlanCorpsePool(
    sofia_blood_tier_t         tier,
    float                      bloodScale,
    int                        lastSoakVariant,
    uint32_t                  *rngState,
    sofia_blood_corpse_plan_t *outPlan)
{
    SofiaBlood_PlanCorpsePoolWithChance(tier, bloodScale, 1.0f, lastSoakVariant, rngState, outPlan);
}

static inline sofia_blood_corpse_eval_t SofiaBlood_EvalCorpsePool(
    float elapsedSec,
    float startDelaySec,
    float growDurationSec,
    float startRadius,
    float maxRadius,
    float targetAlpha)
{
    sofia_blood_corpse_eval_t ev;
    float                     t, ease;

    if (elapsedSec < startDelaySec || growDurationSec <= 0.0f) {
        ev.active    = 0;
        ev.radius    = 0.0f;
        ev.alpha     = 0.0f;
        ev.oxidation = 1.0f;
        return ev;
    }

    t = (elapsedSec - startDelaySec) / growDurationSec;
    if (t < 0.0f) t = 0.0f;
    if (t > 1.0f) t = 1.0f;

    ease = 1.0f - (1.0f - t) * (1.0f - t);
    ev.active    = 1;
    ev.radius    = startRadius + (maxRadius - startRadius) * ease;
    ev.alpha     = 0.12f + (targetAlpha - 0.12f) * sqrtf(t);
    if (ev.alpha > 0.88f) ev.alpha = 0.88f;
    ev.oxidation = 1.0f - 0.18f * t;
    return ev;
}

static inline int SofiaBlood_ValidatePoolFootprint(
    int         centerHit,
    int         centerSurfFlags,
    const float centerNormal[3],
    const float centerPos[3],
    const int   cornerHit[4],
    const float cornerNormalZ[4],
    const float cornerPosZ[4])
{
    int i;
    if (!centerHit || !centerNormal || !centerPos || !cornerHit || !cornerNormalZ || !cornerPosZ) {
        return 0;
    }
    if (centerSurfFlags & (SURF_SKY | SURF_NOIMPACT | SURF_NODRAW | SURF_NOMARKS)) {
        return 0;
    }
    if (centerNormal[2] < 0.85f) {
        return 0;
    }
    for (i = 0; i < 4; i++) {
        float dz;
        if (!cornerHit[i] || cornerNormalZ[i] < 0.85f) {
            return 0;
        }
        dz = cornerPosZ[i] - centerPos[2];
        if (dz < 0.0f) dz = -dz;
        if (dz > 3.5f) {
            return 0;
        }
    }
    return 1;
}

/* --------------------------------------------------------------------------
 * Restrained Blood Footprints (Fresh Corpse Pools Only)
 * -------------------------------------------------------------------------- */

#define SOFIA_BLOOD_MAX_FOOTPRINTS 32

static inline int SofiaBlood_CheckPoolStep(
    const float playerPos[3],
    int         onGround,
    int         inWater,
    const float poolPos[3],
    float       poolRadius,
    float       poolAgeSec,
    float       maxWetAgeSec)
{
    float dx, dy, dz, maxR;
    if (!playerPos || !poolPos || !onGround || inWater) {
        return 0;
    }
    if (poolRadius < 4.0f || poolAgeSec < 0.0f || poolAgeSec > maxWetAgeSec) {
        return 0;
    }
    dz = playerPos[2] - poolPos[2];
    if (dz < 0.0f) dz = -dz;
    if (dz > 28.0f) {
        return 0;
    }
    dx   = playerPos[0] - poolPos[0];
    dy   = playerPos[1] - poolPos[1];
    maxR = poolRadius + 10.0f;
    return (dx * dx + dy * dy) <= (maxR * maxR);
}

static inline float SofiaBlood_EvalFootprintStep(
    int   remainingSteps,
    int   isSoftSurface,
    float bloodScale,
    int  *outNextSteps)
{
    static const float kStepAlpha[7] = {0.0f, 0.14f, 0.22f, 0.34f, 0.48f, 0.62f, 0.78f};
    int                idx           = remainingSteps;
    int                nextSteps;
    float              alpha;

    if (idx <= 0) {
        if (outNextSteps) *outNextSteps = 0;
        return 0.0f;
    }
    if (idx > 6) idx = 6;

    alpha = kStepAlpha[idx] * CG_SofiaBlood_ClampScale(bloodScale);
    if (alpha > 0.85f) {
        alpha = 0.85f;
    }

    nextSteps = remainingSteps - (isSoftSurface && remainingSteps > 2 ? 2 : 1);
    if (nextSteps < 0) nextSteps = 0;
    if (outNextSteps) {
        *outNextSteps = nextSteps;
    }
    return alpha;
}

static inline void SofiaBlood_ComputeBootPose(
    const float playerOrigin[3],
    const float velXY[2],
    float       fallbackYawDeg,
    int         isRightFoot,
    float       bloodScale,
    uint32_t   *rngState,
    float       outPos[3],
    float      *outYawDeg,
    float      *outHalfSize)
{
    float speedSq, yawDeg, yawRad, splay, sideSign, rightX, rightY, halfSize;

    if (!playerOrigin || !velXY || !rngState || !outPos || !outYawDeg || !outHalfSize) {
        return;
    }

    speedSq = velXY[0] * velXY[0] + velXY[1] * velXY[1];
    if (speedSq >= 25.0f) {
        yawDeg = atan2f(velXY[1], velXY[0]) * (180.0f / 3.14159265f);
    } else {
        yawDeg = fallbackYawDeg;
    }

    yawRad   = yawDeg * (3.14159265f / 180.0f);
    sideSign = isRightFoot ? -1.0f : 1.0f;
    /* Perpendicular right/left vector in XY */
    rightX   = -sinf(yawRad);
    rightY   =  cosf(yawRad);

    outPos[0] = playerOrigin[0] + rightX * (5.2f * sideSign);
    outPos[1] = playerOrigin[1] + rightY * (5.2f * sideSign);
    outPos[2] = playerOrigin[2];

    splay      = (isRightFoot ? -4.0f : 4.0f) + CG_SofiaBlood_RandRange(rngState, -3.0f, 3.0f);
    *outYawDeg = yawDeg + splay;

    halfSize = CG_SofiaBlood_RandRange(rngState, 6.2f, 7.2f) *
               (0.85f + 0.15f * CG_SofiaBlood_ClampScale(bloodScale));
    if (halfSize > 9.5f) {
        halfSize = 9.5f;
    }
    *outHalfSize = halfSize;
}

static inline int SofiaBlood_ValidateBootSurface(
    int         centerHit,
    int         centerSurfFlags,
    const float centerNormal[3],
    const float centerPos[3],
    int         toeHit,
    float       toeNormalZ,
    float       toePosZ,
    int         heelHit,
    float       heelNormalZ,
    float       heelPosZ)
{
    float dzToe, dzHeel;
    if (!centerHit || !centerNormal || !centerPos || !toeHit || !heelHit) {
        return 0;
    }
    if (centerSurfFlags & (SURF_SKY | SURF_NOIMPACT | SURF_NODRAW | SURF_NOMARKS)) {
        return 0;
    }
    if (centerNormal[2] < 0.85f || toeNormalZ < 0.85f || heelNormalZ < 0.85f) {
        return 0;
    }
    dzToe = toePosZ - centerPos[2];
    if (dzToe < 0.0f) dzToe = -dzToe;
    dzHeel = heelPosZ - centerPos[2];
    if (dzHeel < 0.0f) dzHeel = -dzHeel;
    if (dzToe > 2.5f || dzHeel > 2.5f) {
        return 0;
    }
    return 1;
}

#ifdef __cplusplus
}
#endif

#endif /* CG_SOFIA_BLOOD_MATH_H */
