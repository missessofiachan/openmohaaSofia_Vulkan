#ifndef G_SOFIA_STEALTH_H
#define G_SOFIA_STEALTH_H

#include "../sofia_config.h"
#include "../../qcommon/q_shared.h"

#ifdef __cplusplus
extern "C" {
#endif

#if USE_SOFIA_STEALTH
void     G_SofiaStealth_Init(void);
void     G_SofiaStealth_Reset(void);
void     G_SofiaStealth_Tick(void);
qboolean G_SofiaStealth_FilterSight(int srcEntNum, int destEntNum, qboolean rawVisible);
float    G_SofiaStealth_ScaleAudibleRange(int srcEntNum, const float pos[3], int eventType, float baseRange);
void     G_SofiaStealth_OnPlayerFire(int weaponId);
void     G_SofiaStealth_OnGunfire(int shooterEntNum, const float muzzlePos[3], int weaponId);
void     G_SofiaStealth_OnDistractionLure(const float impactPos[3], int surfFlags, float baseRadius);
void     G_SofiaStealth_SetPlayerLight(float light01);
qboolean G_SofiaStealth_IsPlayerInShadowOrSilent(int playerEntNum);
float    G_SofiaStealth_GetSuspicion(int entNum);
#else
static inline void     G_SofiaStealth_Init(void) {}
static inline void     G_SofiaStealth_Reset(void) {}
static inline void     G_SofiaStealth_Tick(void) {}
static inline qboolean G_SofiaStealth_FilterSight(int srcEntNum, int destEntNum, qboolean rawVisible) { (void)srcEntNum; (void)destEntNum; return rawVisible; }
static inline float    G_SofiaStealth_ScaleAudibleRange(int srcEntNum, const float pos[3], int eventType, float baseRange) { (void)srcEntNum; (void)pos; (void)eventType; return baseRange; }
static inline void     G_SofiaStealth_OnPlayerFire(int weaponId) { (void)weaponId; }
static inline void     G_SofiaStealth_OnGunfire(int shooterEntNum, const float muzzlePos[3], int weaponId) { (void)shooterEntNum; (void)muzzlePos; (void)weaponId; }
static inline void     G_SofiaStealth_OnDistractionLure(const float impactPos[3], int surfFlags, float baseRadius) { (void)impactPos; (void)surfFlags; (void)baseRadius; }
static inline void     G_SofiaStealth_SetPlayerLight(float light01) { (void)light01; }
static inline qboolean G_SofiaStealth_IsPlayerInShadowOrSilent(int playerEntNum) { (void)playerEntNum; return qfalse; }
static inline float    G_SofiaStealth_GetSuspicion(int entNum) { (void)entNum; return 0.0f; }
#endif

#ifdef __cplusplus
}
#endif

#endif /* G_SOFIA_STEALTH_H */
