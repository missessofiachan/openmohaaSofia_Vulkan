#ifndef G_SOFIA_AI_H
#define G_SOFIA_AI_H

#include "../sofia_config.h"
#include "../../qcommon/q_shared.h"

#ifdef __cplusplus
extern "C" {
#endif

#if USE_SOFIA_AI
void     G_SofiaAI_Init(void);
void     G_SofiaAI_Reset(void);
void     G_SofiaAI_Tick(void);
void     G_SofiaAI_Shutdown(void);
void     G_SofiaAI_OnBulletTrace(int attackerNum, const float start[3], const float end[3]);
float    G_SofiaAI_GetSpreadMult(int entNum);
qboolean G_SofiaAI_IsPinned(int entNum);
qboolean G_SofiaAI_HasFriendlyInLineOfFire(int attackerNum, const float start[3], const float end[3]);
void     G_SofiaAI_QueueRadioAlert(int entNum, const float pos[3]);
void     G_SofiaAI_OnDamaged(int victimNum, int attackerNum);
void     G_SofiaAI_NotifyInterrupt(int entNum);
void     G_SofiaAI_SetAcousticCue(int entNum, const float apparentPos[3], const float incomingDir[3], int pathType);
void     G_SofiaAI_ClearAcousticCue(int entNum);
void     G_SofiaAI_ApplyMoveInput(int entNum, float dir[3], float *speed);
qboolean G_SofiaAI_IsReacting(int entNum);
void     G_SofiaAI_ApplyAimTracking(int entNum, const float muzzle[3], float end[3]);
void     G_SofiaAI_OnSightUpdate(int srcEntNum, int destEntNum, qboolean rawVisible);
void     G_SofiaAI_OnDeescalate(int entNum);
int      G_SofiaAI_GetHardcoreLevel(void);
float    G_SofiaAI_GetReactionScale(int entNum);
int      G_SofiaAI_GetMoraleBand(int entNum);
int      G_SofiaAI_GetLastAction(int entNum);
#else
static inline void     G_SofiaAI_Init(void) {}
static inline void     G_SofiaAI_Reset(void) {}
static inline void     G_SofiaAI_Tick(void) {}
static inline void     G_SofiaAI_Shutdown(void) {}
static inline void     G_SofiaAI_OnBulletTrace(int attackerNum, const float start[3], const float end[3]) { (void)attackerNum; (void)start; (void)end; }
static inline float    G_SofiaAI_GetSpreadMult(int entNum) { (void)entNum; return 1.0f; }
static inline qboolean G_SofiaAI_IsPinned(int entNum) { (void)entNum; return qfalse; }
static inline qboolean G_SofiaAI_HasFriendlyInLineOfFire(int attackerNum, const float start[3], const float end[3]) { (void)attackerNum; (void)start; (void)end; return qfalse; }
static inline void     G_SofiaAI_QueueRadioAlert(int entNum, const float pos[3]) { (void)entNum; (void)pos; }
static inline void     G_SofiaAI_OnDamaged(int victimNum, int attackerNum) { (void)victimNum; (void)attackerNum; }
static inline void     G_SofiaAI_NotifyInterrupt(int entNum) { (void)entNum; }
static inline void     G_SofiaAI_SetAcousticCue(int entNum, const float apparentPos[3], const float incomingDir[3], int pathType) { (void)entNum; (void)apparentPos; (void)incomingDir; (void)pathType; }
static inline void     G_SofiaAI_ClearAcousticCue(int entNum) { (void)entNum; }
static inline void     G_SofiaAI_ApplyMoveInput(int entNum, float dir[3], float *speed) { (void)entNum; (void)dir; (void)speed; }
static inline qboolean G_SofiaAI_IsReacting(int entNum) { (void)entNum; return qfalse; }
static inline void     G_SofiaAI_ApplyAimTracking(int entNum, const float muzzle[3], float end[3]) { (void)entNum; (void)muzzle; (void)end; }
static inline void     G_SofiaAI_OnSightUpdate(int srcEntNum, int destEntNum, qboolean rawVisible) { (void)srcEntNum; (void)destEntNum; (void)rawVisible; }
static inline void     G_SofiaAI_OnDeescalate(int entNum) { (void)entNum; }
static inline int      G_SofiaAI_GetHardcoreLevel(void) { return 0; }
static inline float    G_SofiaAI_GetReactionScale(int entNum) { (void)entNum; return 1.0f; }
static inline int      G_SofiaAI_GetMoraleBand(int entNum) { (void)entNum; return 0; }
static inline int      G_SofiaAI_GetLastAction(int entNum) { (void)entNum; return 0; }
#endif

#ifdef __cplusplus
}
#endif

#endif /* G_SOFIA_AI_H */
