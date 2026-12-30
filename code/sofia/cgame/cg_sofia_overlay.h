#ifndef CG_SOFIA_OVERLAY_H
#define CG_SOFIA_OVERLAY_H

#include "../sofia_config.h"

#ifdef __cplusplus
extern "C" {
#endif

#if USE_SOFIA_OVERLAY
void CG_SofiaOverlay_RegisterCvars(void);
void CG_SofiaOverlay_Reset(void);
void CG_SofiaOverlay_ParseMarkers(void);
void CG_SofiaOverlay_Draw(void);
#else
static inline void CG_SofiaOverlay_RegisterCvars(void) {}
static inline void CG_SofiaOverlay_Reset(void) {}
static inline void CG_SofiaOverlay_ParseMarkers(void) {}
static inline void CG_SofiaOverlay_Draw(void) {}
#endif

#ifdef __cplusplus
}
#endif

#endif /* CG_SOFIA_OVERLAY_H */
