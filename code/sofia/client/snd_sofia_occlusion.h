#ifndef SND_SOFIA_OCCLUSION_H
#define SND_SOFIA_OCCLUSION_H

#include "../sofia_config.h"
#include "snd_sofia_efx.h"
#include "snd_sofia_acoustics.h"

#ifdef __cplusplus
extern "C" {
#endif

#if USE_SOFIA_AUDIO
void S_SofiaOcc_RegisterCvars( void );
qboolean S_SofiaOcc_BuildContextAttrs( ALCdevice *device, ALCint *attrs, int maxAttrs );
void S_SofiaOcc_LogHRTFStatus( ALCdevice *device );

void S_SofiaOcc_Init( ALCdevice *device, int maxSources );
void S_SofiaOcc_Shutdown( void );

qboolean S_SofiaOcc_IsEFXAvailable( void );
qboolean S_SofiaOcc_IsEnabled( void );
qboolean S_SofiaOcc_CheckDisabledTransition( void );

void S_SofiaOcc_BeginFrame( int nowMs );
void S_SofiaOcc_EndFrame( int nowMs );

void S_SofiaOcc_DetachSource( int srcIndex, ALuint alSource );
float S_SofiaOcc_GetCurrentOcclusion( int srcIndex );
qboolean S_SofiaOcc_GetProbe( int srcIndex, sofiaOcclusionProbe_t *outProbe );
float S_SofiaOcc_GetCurrentGainHF( int srcIndex );
void S_SofiaOcc_SetDirectGainHF( int srcIndex, ALuint alSource, float gainHF );

float S_SofiaOcc_OnSourceStart( int srcIndex, ALuint alSource,
								const vec3_t listenerPos, const vec3_t sourcePos,
								int sourceEntNum, int listenerEntNum,
								qboolean isExempt, int inWater, int nowMs );

float S_SofiaOcc_UpdateSource( int srcIndex, ALuint alSource,
							   const vec3_t listenerPos, const vec3_t sourcePos,
							   int sourceEntNum, int listenerEntNum,
							   qboolean isExempt, int inWater,
							   int nowMs, float dt );
#else
static inline void S_SofiaOcc_RegisterCvars( void ) {}
static inline qboolean S_SofiaOcc_BuildContextAttrs( ALCdevice *device, ALCint *attrs, int maxAttrs ) { (void)device; (void)attrs; (void)maxAttrs; return qfalse; }
static inline void S_SofiaOcc_LogHRTFStatus( ALCdevice *device ) { (void)device; }
static inline void S_SofiaOcc_Init( ALCdevice *device, int maxSources ) { (void)device; (void)maxSources; }
static inline void S_SofiaOcc_Shutdown( void ) {}
static inline qboolean S_SofiaOcc_IsEFXAvailable( void ) { return qfalse; }
static inline qboolean S_SofiaOcc_IsEnabled( void ) { return qfalse; }
static inline qboolean S_SofiaOcc_CheckDisabledTransition( void ) { return qfalse; }
static inline void S_SofiaOcc_BeginFrame( int nowMs ) { (void)nowMs; }
static inline void S_SofiaOcc_EndFrame( int nowMs ) { (void)nowMs; }
static inline void S_SofiaOcc_DetachSource( int srcIndex, ALuint alSource ) { (void)srcIndex; (void)alSource; }
static inline float S_SofiaOcc_GetCurrentOcclusion( int srcIndex ) { (void)srcIndex; return 0.0f; }
static inline qboolean S_SofiaOcc_GetProbe( int srcIndex, sofiaOcclusionProbe_t *outProbe ) { (void)srcIndex; (void)outProbe; return qfalse; }
static inline float S_SofiaOcc_GetCurrentGainHF( int srcIndex ) { (void)srcIndex; return 1.0f; }
static inline void S_SofiaOcc_SetDirectGainHF( int srcIndex, ALuint alSource, float gainHF ) { (void)srcIndex; (void)alSource; (void)gainHF; }
static inline float S_SofiaOcc_OnSourceStart( int srcIndex, ALuint alSource, const vec3_t listenerPos, const vec3_t sourcePos, int sourceEntNum, int listenerEntNum, qboolean isExempt, int inWater, int nowMs ) { (void)srcIndex; (void)alSource; (void)listenerPos; (void)sourcePos; (void)sourceEntNum; (void)listenerEntNum; (void)isExempt; (void)inWater; (void)nowMs; return 1.0f; }
static inline float S_SofiaOcc_UpdateSource( int srcIndex, ALuint alSource, const vec3_t listenerPos, const vec3_t sourcePos, int sourceEntNum, int listenerEntNum, qboolean isExempt, int inWater, int nowMs, float dt ) { (void)srcIndex; (void)alSource; (void)listenerPos; (void)sourcePos; (void)sourceEntNum; (void)listenerEntNum; (void)isExempt; (void)inWater; (void)nowMs; (void)dt; return 1.0f; }
#endif

#ifdef __cplusplus
}
#endif

#endif /* SND_SOFIA_OCCLUSION_H */
