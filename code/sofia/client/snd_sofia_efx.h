#ifndef SND_SOFIA_EFX_H
#define SND_SOFIA_EFX_H

#include "../sofia_config.h"
#include "../../client/qal.h"

/* Guard EFX / HRTF constants in case <AL/efx.h> or <AL/alext.h> are not included */
#ifndef AL_DIRECT_FILTER
#define AL_DIRECT_FILTER 0x20005
#endif
#ifndef AL_AUXILIARY_SEND_FILTER
#define AL_AUXILIARY_SEND_FILTER 0x20006
#endif
#ifndef AL_FILTER_TYPE
#define AL_FILTER_TYPE 0x8001
#endif
#ifndef AL_FILTER_NULL
#define AL_FILTER_NULL 0x0000
#endif
#ifndef AL_FILTER_LOWPASS
#define AL_FILTER_LOWPASS 0x0001
#endif
#ifndef AL_LOWPASS_GAIN
#define AL_LOWPASS_GAIN 0x0001
#endif
#ifndef AL_LOWPASS_GAINHF
#define AL_LOWPASS_GAINHF 0x0002
#endif
#ifndef AL_EFFECT_TYPE
#define AL_EFFECT_TYPE 0x8001
#endif
#ifndef AL_EFFECT_NULL
#define AL_EFFECT_NULL 0x0000
#endif
#ifndef AL_EFFECT_REVERB
#define AL_EFFECT_REVERB 0x0001
#endif
#ifndef AL_EFFECT_EAXREVERB
#define AL_EFFECT_EAXREVERB 0x8000
#endif
#ifndef AL_EFFECTSLOT_EFFECT
#define AL_EFFECTSLOT_EFFECT 0x0001
#endif
#ifndef AL_EFFECTSLOT_GAIN
#define AL_EFFECTSLOT_GAIN 0x0002
#endif
#ifndef AL_EFFECTSLOT_NULL
#define AL_EFFECTSLOT_NULL 0x0000
#endif
#ifndef ALC_HRTF_SOFT
#define ALC_HRTF_SOFT 0x1992
#endif
#ifndef ALC_HRTF_STATUS_SOFT
#define ALC_HRTF_STATUS_SOFT 0x1993
#endif
#ifndef ALC_HRTF_ENABLED_SOFT
#define ALC_HRTF_ENABLED_SOFT 0x0001
#endif
#ifndef ALC_MAX_AUXILIARY_SENDS
#define ALC_MAX_AUXILIARY_SENDS 0x20003
#endif

typedef void( AL_APIENTRY *LPALGENFILTERS_SOFIA )( ALsizei n, ALuint *filters );
typedef void( AL_APIENTRY *LPALDELETEFILTERS_SOFIA )( ALsizei n, const ALuint *filters );
typedef ALboolean( AL_APIENTRY *LPALISFILTER_SOFIA )( ALuint filter );
typedef void( AL_APIENTRY *LPALFILTERI_SOFIA )( ALuint filter, ALenum param, ALint value );
typedef void( AL_APIENTRY *LPALFILTERF_SOFIA )( ALuint filter, ALenum param, ALfloat value );

typedef void( AL_APIENTRY *LPALGENEFFECTS_SOFIA )( ALsizei n, ALuint *effects );
typedef void( AL_APIENTRY *LPALDELETEEFFECTS_SOFIA )( ALsizei n, const ALuint *effects );
typedef ALboolean( AL_APIENTRY *LPALISEFFECT_SOFIA )( ALuint effect );
typedef void( AL_APIENTRY *LPALEFFECTI_SOFIA )( ALuint effect, ALenum param, ALint value );
typedef void( AL_APIENTRY *LPALEFFECTF_SOFIA )( ALuint effect, ALenum param, ALfloat value );

typedef void( AL_APIENTRY *LPALGENAUXEFFECTSLOTS_SOFIA )( ALsizei n, ALuint *slots );
typedef void( AL_APIENTRY *LPALDELETEAUXEFFECTSLOTS_SOFIA )( ALsizei n, const ALuint *slots );
typedef ALboolean( AL_APIENTRY *LPALISAUXEFFECTSLOT_SOFIA )( ALuint slot );
typedef void( AL_APIENTRY *LPALAUXEFFECTSLOTI_SOFIA )( ALuint slot, ALenum param, ALint value );
typedef void( AL_APIENTRY *LPALAUXEFFECTSLOTF_SOFIA )( ALuint slot, ALenum param, ALfloat value );

typedef struct {
	LPALGENFILTERS_SOFIA GenFilters;
	LPALDELETEFILTERS_SOFIA DeleteFilters;
	LPALISFILTER_SOFIA IsFilter;
	LPALFILTERI_SOFIA Filteri;
	LPALFILTERF_SOFIA Filterf;

	LPALGENEFFECTS_SOFIA GenEffects;
	LPALDELETEEFFECTS_SOFIA DeleteEffects;
	LPALISEFFECT_SOFIA IsEffect;
	LPALEFFECTI_SOFIA Effecti;
	LPALEFFECTF_SOFIA Effectf;

	LPALGENAUXEFFECTSLOTS_SOFIA GenAuxSlots;
	LPALDELETEAUXEFFECTSLOTS_SOFIA DeleteAuxSlots;
	LPALISAUXEFFECTSLOT_SOFIA IsAuxSlot;
	LPALAUXEFFECTSLOTI_SOFIA AuxSloti;
	LPALAUXEFFECTSLOTF_SOFIA AuxSlotf;
} sofiaEFXProcs_t;

#if USE_SOFIA_AUDIO
extern sofiaEFXProcs_t g_sofiaEFX;

qboolean S_SofiaEFX_LoadFilters( void );
qboolean S_SofiaEFX_LoadEffects( void );
void S_SofiaEFX_Unload( void );
qboolean S_SofiaEFX_CreateLowpassFilter( ALuint *outFilter );
void S_SofiaEFX_DeleteFilter( ALuint *filter );
#else
static sofiaEFXProcs_t g_sofiaEFX;
static inline qboolean S_SofiaEFX_LoadFilters( void ) { return qfalse; }
static inline qboolean S_SofiaEFX_LoadEffects( void ) { return qfalse; }
static inline void S_SofiaEFX_Unload( void ) {}
static inline qboolean S_SofiaEFX_CreateLowpassFilter( ALuint *outFilter ) { (void)outFilter; return qfalse; }
static inline void S_SofiaEFX_DeleteFilter( ALuint *filter ) { (void)filter; }
#endif

#endif /* SND_SOFIA_EFX_H */
