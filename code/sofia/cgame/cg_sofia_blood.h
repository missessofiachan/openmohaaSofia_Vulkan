#ifndef CG_SOFIA_BLOOD_H
#define CG_SOFIA_BLOOD_H

#include "../sofia_config.h"
#include "../../qcommon/q_shared.h"

#ifdef __cplusplus
extern "C" {
#endif

#if USE_SOFIA_BLOOD
void CG_SofiaBlood_RegisterCvars(void);
void CG_SofiaBlood_RegisterMedia(void);
void CG_SofiaBlood_Reset(void);
void CG_SofiaBlood_SpawnImpact(const vec3_t pos, const vec3_t norm, int large);
void CG_SofiaBlood_AddMist(void);
void CG_SofiaBlood_Draw2D(void);
void CG_SofiaStamina_Draw2D(void);
#else
static inline void CG_SofiaBlood_RegisterCvars(void) {}
static inline void CG_SofiaBlood_RegisterMedia(void) {}
static inline void CG_SofiaBlood_Reset(void) {}
static inline void CG_SofiaBlood_SpawnImpact(const vec3_t pos, const vec3_t norm, int large)
{
    (void)pos;
    (void)norm;
    (void)large;
}
static inline void CG_SofiaBlood_AddMist(void) {}
static inline void CG_SofiaBlood_Draw2D(void) {}
void CG_SofiaStamina_Draw2D(void);
#endif

#ifdef __cplusplus
}
#endif

#endif /* CG_SOFIA_BLOOD_H */
