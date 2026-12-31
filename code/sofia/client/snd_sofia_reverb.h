#ifndef SND_SOFIA_REVERB_H
#define SND_SOFIA_REVERB_H

#include "../sofia_config.h"
#include "snd_sofia_efx.h"

/* EAXREVERB & REVERB property constants */
#ifndef AL_EAXREVERB_DENSITY
#define AL_EAXREVERB_DENSITY 0x0001
#define AL_EAXREVERB_DIFFUSION 0x0002
#define AL_EAXREVERB_GAIN 0x0003
#define AL_EAXREVERB_GAINHF 0x0004
#define AL_EAXREVERB_GAINLF 0x0005
#define AL_EAXREVERB_DECAY_TIME 0x0006
#define AL_EAXREVERB_DECAY_HFRATIO 0x0007
#define AL_EAXREVERB_REFLECTIONS_GAIN 0x0009
#define AL_EAXREVERB_REFLECTIONS_DELAY 0x000A
#define AL_EAXREVERB_LATE_REVERB_GAIN 0x000C
#define AL_EAXREVERB_LATE_REVERB_DELAY 0x000D
#define AL_EAXREVERB_ECHO_DEPTH 0x0010
#define AL_EAXREVERB_MODULATION_DEPTH 0x0012
#define AL_EAXREVERB_AIR_ABSORPTION_GAINHF 0x0013
#define AL_EAXREVERB_ROOM_ROLLOFF_FACTOR 0x0016
#endif

#ifndef AL_REVERB_DENSITY
#define AL_REVERB_DENSITY 0x0001
#define AL_REVERB_DIFFUSION 0x0002
#define AL_REVERB_GAIN 0x0003
#define AL_REVERB_GAINHF 0x0004
#define AL_REVERB_DECAY_TIME 0x0005
#define AL_REVERB_DECAY_HFRATIO 0x0006
#define AL_REVERB_REFLECTIONS_GAIN 0x0007
#define AL_REVERB_REFLECTIONS_DELAY 0x0008
#define AL_REVERB_LATE_REVERB_GAIN 0x0009
#define AL_REVERB_LATE_REVERB_DELAY 0x000A
#define AL_REVERB_AIR_ABSORPTION_GAINHF 0x000B
#define AL_REVERB_ROOM_ROLLOFF_FACTOR 0x000C
#endif

#ifdef __cplusplus
extern "C" {
#endif

#if USE_SOFIA_AUDIO
void S_SofiaRev_RegisterCvars( void );
void S_SofiaRev_Init( ALCdevice *device, int maxSources );
void S_SofiaRev_Shutdown( void );

qboolean S_SofiaRev_IsEnabled( void );
qboolean S_SofiaRev_GetSkyRatio( float *skyRatio );
qboolean S_SofiaRev_CheckDisabledTransition( void );
void S_SofiaRev_ZeroSlotGain( void );

void S_SofiaRev_UpdateEnvironment( const vec3_t listenerPos, int inWater, int nowMs, float dt );
void S_SofiaRev_DetachSource( int srcIndex, ALuint alSource );
float S_SofiaRev_FootstepGainHF( const vec3_t origin );
void S_SofiaRev_UpdateSource( int srcIndex, ALuint alSource, float roleWeight, float occlusion, float materialGainHF );
#else
static inline void S_SofiaRev_RegisterCvars( void ) {}
static inline void S_SofiaRev_Init( ALCdevice *device, int maxSources ) { (void)device; (void)maxSources; }
static inline void S_SofiaRev_Shutdown( void ) {}
static inline qboolean S_SofiaRev_IsEnabled( void ) { return qfalse; }
static inline qboolean S_SofiaRev_GetSkyRatio( float *skyRatio ) { (void)skyRatio; return qfalse; }
static inline qboolean S_SofiaRev_CheckDisabledTransition( void ) { return qfalse; }
static inline void S_SofiaRev_ZeroSlotGain( void ) {}
static inline void S_SofiaRev_UpdateEnvironment( const vec3_t listenerPos, int inWater, int nowMs, float dt ) { (void)listenerPos; (void)inWater; (void)nowMs; (void)dt; }
static inline void S_SofiaRev_DetachSource( int srcIndex, ALuint alSource ) { (void)srcIndex; (void)alSource; }
static inline float S_SofiaRev_FootstepGainHF( const vec3_t origin ) { (void)origin; return 1.0f; }
static inline void S_SofiaRev_UpdateSource( int srcIndex, ALuint alSource, float roleWeight, float occlusion, float materialGainHF ) { (void)srcIndex; (void)alSource; (void)roleWeight; (void)occlusion; (void)materialGainHF; }
#endif

#ifdef __cplusplus
}
#endif

#endif /* SND_SOFIA_REVERB_H */
