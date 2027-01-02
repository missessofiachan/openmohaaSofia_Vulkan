#ifndef SOFIA_WEAPON_REGISTRY_H
#define SOFIA_WEAPON_REGISTRY_H

#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef enum {
    SOFIA_WEAPON_NONE = 0,

    /* Pistols & Revolvers */
    SOFIA_WEAPON_WEBLEY,
    SOFIA_WEAPON_COLT45,
    SOFIA_WEAPON_NAGANT_REVOLVER,
    SOFIA_WEAPON_BERETTA_M1934,
    SOFIA_WEAPON_HISTANDARD_HDM,
    SOFIA_WEAPON_WALTHER_P38,

    /* Submachine Guns */
    SOFIA_WEAPON_THOMPSON,
    SOFIA_WEAPON_STEN,
    SOFIA_WEAPON_MP40,
    SOFIA_WEAPON_MOSCHETTO,
    SOFIA_WEAPON_PPSH41,

    /* Rifles, Carbines & Sniper Rifles */
    SOFIA_WEAPON_DELISLE,
    SOFIA_WEAPON_CARCANO,
    SOFIA_WEAPON_LEE_ENFIELD,
    SOFIA_WEAPON_ENFIELD_SNIPER,
    SOFIA_WEAPON_G43,
    SOFIA_WEAPON_KAR98K,
    SOFIA_WEAPON_KAR98K_SNIPER,
    SOFIA_WEAPON_SVT40,
    SOFIA_WEAPON_M1_GARAND,
    SOFIA_WEAPON_SPRINGFIELD,
    SOFIA_WEAPON_MOSIN,

    /* Assault Rifles & Light Machine Guns */
    SOFIA_WEAPON_BREDA30,
    SOFIA_WEAPON_STG44,
    SOFIA_WEAPON_FG42,
    SOFIA_WEAPON_VICKERS_BERTHIER,
    SOFIA_WEAPON_BAR,

    /* Shotguns */
    SOFIA_WEAPON_TRENCHGUN,

    /* Mounted / Vehicle MGs & Autocannons */
    SOFIA_WEAPON_MG42,
    SOFIA_WEAPON_BREDA38,
    SOFIA_WEAPON_M1919_30CAL,
    SOFIA_WEAPON_DTM,
    SOFIA_WEAPON_FLAK_20MM,
    SOFIA_WEAPON_PZB41
} sofiaWeaponId_t;

static inline char SofiaWeaponRegistry_ToLower(char c)
{
    if (c >= 'A' && c <= 'Z') {
        return (char)(c + ('a' - 'A'));
    }
    return c;
}

static inline int SofiaWeaponRegistry_ContainsCI(const char *haystack, const char *needle)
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
            if (SofiaWeaponRegistry_ToLower(haystack[i + j]) != SofiaWeaponRegistry_ToLower(needle[j])) {
                break;
            }
        }
        if (needle[j] == '\0') {
            return 1;
        }
    }
    return 0;
}

static inline int SofiaWeaponRegistry_IsWordSep(char c)
{
    return c == '\0' || c == '/' || c == '\\' || c == '.' || c == '_' || c == '-' || c == ' ';
}

static inline int SofiaWeaponRegistry_ContainsTokenCI(const char *haystack, const char *token)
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
        if (i > 0 && !SofiaWeaponRegistry_IsWordSep(haystack[i - 1])) {
            continue;
        }
        for (j = 0; j < tlen; j++) {
            if (haystack[i + j] == '\0') {
                return 0;
            }
            if (SofiaWeaponRegistry_ToLower(haystack[i + j]) != SofiaWeaponRegistry_ToLower(token[j])) {
                break;
            }
        }
        if (j == tlen && SofiaWeaponRegistry_IsWordSep(haystack[i + j])) {
            return 1;
        }
    }
    return 0;
}

static inline sofiaWeaponId_t SofiaWeaponRegistry_ResolveId(const char *rawName)
{
    if (!rawName || !rawName[0]) {
        return SOFIA_WEAPON_NONE;
    }

    /* 1. Utility, smoke & non-bullet exclusions */
    if (SofiaWeaponRegistry_ContainsCI(rawName, "smoke") ||
        SofiaWeaponRegistry_ContainsCI(rawName, "m18") ||
        SofiaWeaponRegistry_ContainsCI(rawName, "rdg") ||
        SofiaWeaponRegistry_ContainsCI(rawName, "nebelhandgranate") ||
        SofiaWeaponRegistry_ContainsCI(rawName, "nebelkerze") ||
        SofiaWeaponRegistry_ContainsCI(rawName, "binoc") ||
        SofiaWeaponRegistry_ContainsCI(rawName, "spy camera") ||
        SofiaWeaponRegistry_ContainsCI(rawName, "papers") ||
        SofiaWeaponRegistry_ContainsCI(rawName, "id_papers") ||
        SofiaWeaponRegistry_ContainsCI(rawName, "minedetector") ||
        SofiaWeaponRegistry_ContainsCI(rawName, "mine_detector") ||
        SofiaWeaponRegistry_ContainsCI(rawName, "minensuchgerat") ||
        SofiaWeaponRegistry_ContainsCI(rawName, "minesweep") ||
        SofiaWeaponRegistry_ContainsCI(rawName, "detonator") ||
        SofiaWeaponRegistry_ContainsCI(rawName, "unarmed")) {
        return SOFIA_WEAPON_NONE;
    }

    /* 2. Shotgun */
    if (SofiaWeaponRegistry_ContainsCI(rawName, "shotgun") ||
        SofiaWeaponRegistry_ContainsCI(rawName, "trench") ||
        SofiaWeaponRegistry_ContainsCI(rawName, "m12") ||
        SofiaWeaponRegistry_ContainsCI(rawName, "winchester")) {
        return SOFIA_WEAPON_TRENCHGUN;
    }

    /* 3. Collision-sensitive matches (order matters!) */
    if (SofiaWeaponRegistry_ContainsCI(rawName, "nagant_revolver") ||
        SofiaWeaponRegistry_ContainsCI(rawName, "nagant revolver") ||
        SofiaWeaponRegistry_ContainsCI(rawName, "nagantrev")) {
        return SOFIA_WEAPON_NAGANT_REVOLVER;
    }
    if (SofiaWeaponRegistry_ContainsCI(rawName, "webley")) {
        return SOFIA_WEAPON_WEBLEY;
    }
    if (SofiaWeaponRegistry_ContainsCI(rawName, "delisle") ||
        SofiaWeaponRegistry_ContainsCI(rawName, "de lisle")) {
        return SOFIA_WEAPON_DELISLE;
    }
    if (SofiaWeaponRegistry_ContainsCI(rawName, "bombabreda")) {
        return SOFIA_WEAPON_NONE;
    }
    if (SofiaWeaponRegistry_ContainsCI(rawName, "kar98sniper") ||
        SofiaWeaponRegistry_ContainsCI(rawName, "kar98 - sniper") ||
        ((SofiaWeaponRegistry_ContainsCI(rawName, "kar98") ||
          SofiaWeaponRegistry_ContainsCI(rawName, "kar 98")) &&
         SofiaWeaponRegistry_ContainsCI(rawName, "sniper"))) {
        return SOFIA_WEAPON_KAR98K_SNIPER;
    }
    if (SofiaWeaponRegistry_ContainsCI(rawName, "kar98_mortar") ||
        SofiaWeaponRegistry_ContainsCI(rawName, "kar98mortar") ||
        SofiaWeaponRegistry_ContainsCI(rawName, "gewehrgranate")) {
        return SOFIA_WEAPON_KAR98K;
    }
    if (SofiaWeaponRegistry_ContainsCI(rawName, "l42a1") ||
        SofiaWeaponRegistry_ContainsCI(rawName, "no. 4 (t)") ||
        SofiaWeaponRegistry_ContainsCI(rawName, "no. 4(t)") ||
        (SofiaWeaponRegistry_ContainsCI(rawName, "enfield") &&
         SofiaWeaponRegistry_ContainsCI(rawName, "sniper"))) {
        return SOFIA_WEAPON_ENFIELD_SNIPER;
    }
    if (SofiaWeaponRegistry_ContainsCI(rawName, "beretta m38") ||
        SofiaWeaponRegistry_ContainsCI(rawName, "beretta 38") ||
        SofiaWeaponRegistry_ContainsCI(rawName, "beretta model 38")) {
        return SOFIA_WEAPON_MOSCHETTO;
    }
    if (SofiaWeaponRegistry_ContainsCI(rawName, "mp44") ||
        SofiaWeaponRegistry_ContainsCI(rawName, "stg44") ||
        SofiaWeaponRegistry_ContainsCI(rawName, "stg 44")) {
        return SOFIA_WEAPON_STG44;
    }
    if (SofiaWeaponRegistry_ContainsCI(rawName, "fg42") ||
        SofiaWeaponRegistry_ContainsCI(rawName, "fg 42")) {
        return SOFIA_WEAPON_FG42;
    }
    if (SofiaWeaponRegistry_ContainsCI(rawName, "breda38") ||
        SofiaWeaponRegistry_ContainsCI(rawName, "breda_gun")) {
        return SOFIA_WEAPON_BREDA38;
    }
    if (SofiaWeaponRegistry_ContainsCI(rawName, "mg42") ||
        SofiaWeaponRegistry_ContainsCI(rawName, "kingsmgun") ||
        SofiaWeaponRegistry_ContainsCI(rawName, "tigersmgun") ||
        SofiaWeaponRegistry_ContainsCI(rawName, ".42 cal")) {
        return SOFIA_WEAPON_MG42;
    }
    if (SofiaWeaponRegistry_ContainsCI(rawName, "30cal") ||
        SofiaWeaponRegistry_ContainsCI(rawName, ".30 cal") ||
        SofiaWeaponRegistry_ContainsCI(rawName, "m1919") ||
        SofiaWeaponRegistry_ContainsCI(rawName, "shermanturretmini") ||
        SofiaWeaponRegistry_ContainsCI(rawName, "shermanturrethatch") ||
        SofiaWeaponRegistry_ContainsCI(rawName, "abturretmini")) {
        return SOFIA_WEAPON_M1919_30CAL;
    }
    if (SofiaWeaponRegistry_ContainsCI(rawName, "dtm")) {
        return SOFIA_WEAPON_DTM;
    }
    if (SofiaWeaponRegistry_ContainsCI(rawName, "aagun") ||
        SofiaWeaponRegistry_ContainsCI(rawName, "aa gun") ||
        SofiaWeaponRegistry_ContainsCI(rawName, "flakvierling") ||
        SofiaWeaponRegistry_ContainsCI(rawName, "flak38") ||
        SofiaWeaponRegistry_ContainsCI(rawName, "20mmflak")) {
        return SOFIA_WEAPON_FLAK_20MM;
    }
    if (SofiaWeaponRegistry_ContainsCI(rawName, "pzb41") ||
        SofiaWeaponRegistry_ContainsCI(rawName, "spzb41") ||
        SofiaWeaponRegistry_ContainsCI(rawName, "halftrack_at")) {
        return SOFIA_WEAPON_PZB41;
    }

    /* 4. Pistols & Revolvers */
    if (SofiaWeaponRegistry_ContainsCI(rawName, "colt45") ||
        SofiaWeaponRegistry_ContainsCI(rawName, "colt 45") ||
        SofiaWeaponRegistry_ContainsCI(rawName, "m1911")) {
        return SOFIA_WEAPON_COLT45;
    }
    if (SofiaWeaponRegistry_ContainsCI(rawName, "beretta")) {
        return SOFIA_WEAPON_BERETTA_M1934;
    }
    if (SofiaWeaponRegistry_ContainsCI(rawName, "silencedpistol") ||
        SofiaWeaponRegistry_ContainsCI(rawName, "silenced pistol") ||
        SofiaWeaponRegistry_ContainsCI(rawName, "histandard") ||
        SofiaWeaponRegistry_ContainsCI(rawName, "hi-standard") ||
        SofiaWeaponRegistry_ContainsCI(rawName, "high standard")) {
        return SOFIA_WEAPON_HISTANDARD_HDM;
    }
    if (SofiaWeaponRegistry_ContainsCI(rawName, "p38") ||
        SofiaWeaponRegistry_ContainsCI(rawName, "walther")) {
        return SOFIA_WEAPON_WALTHER_P38;
    }

    /* 5. Submachine Guns */
    if (SofiaWeaponRegistry_ContainsCI(rawName, "thompson")) {
        return SOFIA_WEAPON_THOMPSON;
    }
    if (SofiaWeaponRegistry_ContainsCI(rawName, "sten")) {
        return SOFIA_WEAPON_STEN;
    }
    if (SofiaWeaponRegistry_ContainsCI(rawName, "mp40") ||
        SofiaWeaponRegistry_ContainsCI(rawName, "mp41")) {
        return SOFIA_WEAPON_MP40;
    }
    if (SofiaWeaponRegistry_ContainsCI(rawName, "moschetto")) {
        return SOFIA_WEAPON_MOSCHETTO;
    }
    if (SofiaWeaponRegistry_ContainsCI(rawName, "ppsh")) {
        return SOFIA_WEAPON_PPSH41;
    }

    /* 6. Rifles, Snipers & LMGs */
    if (SofiaWeaponRegistry_ContainsCI(rawName, "carcano")) {
        return SOFIA_WEAPON_CARCANO;
    }
    if (SofiaWeaponRegistry_ContainsCI(rawName, "enfield")) {
        return SOFIA_WEAPON_LEE_ENFIELD;
    }
    if (SofiaWeaponRegistry_ContainsCI(rawName, "g43") ||
        SofiaWeaponRegistry_ContainsCI(rawName, "g 43") ||
        SofiaWeaponRegistry_ContainsCI(rawName, "gewehr 43")) {
        return SOFIA_WEAPON_G43;
    }
    if (SofiaWeaponRegistry_ContainsCI(rawName, "kar98") ||
        SofiaWeaponRegistry_ContainsCI(rawName, "mauser")) {
        return SOFIA_WEAPON_KAR98K;
    }
    if (SofiaWeaponRegistry_ContainsCI(rawName, "svt")) {
        return SOFIA_WEAPON_SVT40;
    }
    if (SofiaWeaponRegistry_ContainsCI(rawName, "garand")) {
        return SOFIA_WEAPON_M1_GARAND;
    }
    if (SofiaWeaponRegistry_ContainsCI(rawName, "springfield")) {
        return SOFIA_WEAPON_SPRINGFIELD;
    }
    if (SofiaWeaponRegistry_ContainsCI(rawName, "mosin") ||
        SofiaWeaponRegistry_ContainsCI(rawName, "nagant")) {
        return SOFIA_WEAPON_MOSIN;
    }
    if (SofiaWeaponRegistry_ContainsCI(rawName, "breda")) {
        return SOFIA_WEAPON_BREDA30;
    }
    if (SofiaWeaponRegistry_ContainsCI(rawName, "vickers") ||
        SofiaWeaponRegistry_ContainsTokenCI(rawName, "bren")) {
        return SOFIA_WEAPON_VICKERS_BERTHIER;
    }
    if (SofiaWeaponRegistry_ContainsTokenCI(rawName, "bar")) {
        return SOFIA_WEAPON_BAR;
    }

    return SOFIA_WEAPON_NONE;
}

#ifdef __cplusplus
}
#endif

#endif /* SOFIA_WEAPON_REGISTRY_H */
