#ifndef CG_SOFIA_ZOOM_H
#define CG_SOFIA_ZOOM_H

#include "../../qcommon/q_shared.h"

#ifdef __cplusplus
extern "C" {
#endif

void  CG_SofiaSimpleZoom_RegisterCvars(void);
void  CG_SofiaSimpleZoom_Reset(void);
void  CG_SofiaSimpleZoom_Update(float dtSec);
float CG_SofiaSimpleZoom_GetFrac(void);
float CG_SofiaSimpleZoom_ApplyFov(float baseCameraFov);
float CG_SofiaSimpleZoom_ComputeSensitivity(float curFovY, float baseFovY);
void  CG_SofiaSimpleZoom_ApplyViewmodelMovement(vec3_t vSway, vec3_t vExtraOffset);
float CG_SofiaSimpleZoom_GetSpreadMult(void);

#ifdef __cplusplus
}
#endif

#endif /* CG_SOFIA_ZOOM_H */
