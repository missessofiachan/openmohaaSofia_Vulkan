#ifndef SND_SOFIA_ACOUSTICS_H
#define SND_SOFIA_ACOUSTICS_H

#include "../sofia_config.h"
#include "../../qcommon/q_shared.h"
#include "snd_sofia_acoustics_math.h"

/* Read-only snapshot of Phase 1's 5-ray occlusion probe for zero-extra-trace diffraction */
typedef struct {
	qboolean valid;
	qboolean centerBlocked;
	vec3_t probePos[4];
	float probeClear[4];
} sofiaOcclusionProbe_t;

#ifdef __cplusplus
extern "C" {
#endif

#if USE_SOFIA_AUDIO
void S_SofiaAcoustics_Init( void *alcDevice );
void S_SofiaAcoustics_Shutdown( void );
void S_SofiaAcoustics_ResetSession( void );

int S_SofiaAcoustics_AppendContextAttribs( void *alcDevice, int *attribs, int count, int maxCount );
void S_SofiaAcoustics_Frame( float dt );

sofiaSoundRole_t S_SofiaAcoustics_ClassifySound( const char *soundName, qboolean is2D, qboolean isLooping );
void S_SofiaAcoustics_OnSourceStart( int srcSlot, unsigned int alSource, sofiaSoundRole_t role,
									 qboolean is2D, qboolean isLooping,
									 const vec3_t srcOrigin, const vec3_t listenerOrigin,
									 float coordScale, float *inOutPitch, float *inOutGain );
void S_SofiaAcoustics_OnSourceStop( int srcSlot, unsigned int alSource );

void S_SofiaAcoustics_UpdateSourcePosition( int srcSlot, const vec3_t trueOrigin,
											const sofiaOcclusionProbe_t *probe,
											float dt, vec3_t outVirtualOrigin );
void S_SofiaAcoustics_ModulateDirect( sofiaSoundRole_t role, qboolean is2D, float distQuake,
									  float occlusionGainHF, float *outFinalGainHF,
									  float *outConcussionGainMult );
#else
static inline void S_SofiaAcoustics_Init( void *alcDevice ) { (void)alcDevice; }
static inline void S_SofiaAcoustics_Shutdown( void ) {}
static inline void S_SofiaAcoustics_ResetSession( void ) {}
static inline int S_SofiaAcoustics_AppendContextAttribs( void *alcDevice, int *attribs, int count, int maxCount ) { (void)alcDevice; (void)attribs; (void)maxCount; return count; }
static inline void S_SofiaAcoustics_Frame( float dt ) { (void)dt; }
static inline sofiaSoundRole_t S_SofiaAcoustics_ClassifySound( const char *soundName, qboolean is2D, qboolean isLooping ) { (void)soundName; (void)is2D; (void)isLooping; return SOFIA_ROLE_DEFAULT; }
static inline void S_SofiaAcoustics_OnSourceStart( int srcSlot, unsigned int alSource, sofiaSoundRole_t role, qboolean is2D, qboolean isLooping, const vec3_t srcOrigin, const vec3_t listenerOrigin, float coordScale, float *inOutPitch, float *inOutGain ) { (void)srcSlot; (void)alSource; (void)role; (void)is2D; (void)isLooping; (void)srcOrigin; (void)listenerOrigin; (void)coordScale; (void)inOutPitch; (void)inOutGain; }
static inline void S_SofiaAcoustics_OnSourceStop( int srcSlot, unsigned int alSource ) { (void)srcSlot; (void)alSource; }
static inline void S_SofiaAcoustics_UpdateSourcePosition( int srcSlot, const vec3_t trueOrigin, const sofiaOcclusionProbe_t *probe, float dt, vec3_t outVirtualOrigin ) { (void)srcSlot; (void)probe; (void)dt; VectorCopy( trueOrigin, outVirtualOrigin ); }
static inline void S_SofiaAcoustics_ModulateDirect( sofiaSoundRole_t role, qboolean is2D, float distQuake, float occlusionGainHF, float *outFinalGainHF, float *outConcussionGainMult ) { (void)role; (void)is2D; (void)distQuake; if ( outFinalGainHF ) *outFinalGainHF = occlusionGainHF; if ( outConcussionGainMult ) *outConcussionGainMult = 1.0f; }
#endif

#ifdef __cplusplus
}
#endif

#endif /* SND_SOFIA_ACOUSTICS_H */
