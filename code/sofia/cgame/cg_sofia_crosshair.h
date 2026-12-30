#ifndef CG_SOFIA_CROSSHAIR_H
#define CG_SOFIA_CROSSHAIR_H

#include "../sofia_config.h"
#include "../../qcommon/q_shared.h"

#ifdef __cplusplus
extern "C" {
#endif

#if USE_SOFIA_BALLISTICS
void     CG_SofiaCrosshair_RegisterCvars(void);
void     CG_SofiaCrosshair_Reset(void);
qboolean CG_SofiaCrosshair_Draw(int targetRelation);
#else
static inline void CG_SofiaCrosshair_RegisterCvars(void) {}
static inline void CG_SofiaCrosshair_Reset(void) {}
static inline qboolean CG_SofiaCrosshair_Draw(int targetRelation)
{
    (void)targetRelation;
    return qfalse;
}
#endif

#ifdef __cplusplus
}
#endif

#endif /* CG_SOFIA_CROSSHAIR_H */
