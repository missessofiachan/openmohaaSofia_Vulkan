#include "../sofia_config.h"
#if USE_SOFIA_AUDIO

#ifdef USE_OPENAL

#include "snd_sofia_efx.h"
#include "client.h"

sofiaEFXProcs_t g_sofiaEFX;
static int g_efxRefCount = 0;

qboolean S_SofiaEFX_LoadFilters( void ) {
	if ( !g_sofiaEFX.GenFilters ) {
		g_sofiaEFX.GenFilters = (LPALGENFILTERS_SOFIA)qalGetProcAddress( "alGenFilters" );
		g_sofiaEFX.DeleteFilters = (LPALDELETEFILTERS_SOFIA)qalGetProcAddress( "alDeleteFilters" );
		g_sofiaEFX.IsFilter = (LPALISFILTER_SOFIA)qalGetProcAddress( "alIsFilter" );
		g_sofiaEFX.Filteri = (LPALFILTERI_SOFIA)qalGetProcAddress( "alFilteri" );
		g_sofiaEFX.Filterf = (LPALFILTERF_SOFIA)qalGetProcAddress( "alFilterf" );
	}
	if ( !g_sofiaEFX.GenFilters || !g_sofiaEFX.DeleteFilters || !g_sofiaEFX.IsFilter ||
		 !g_sofiaEFX.Filteri || !g_sofiaEFX.Filterf ) {
		return qfalse;
	}
	g_efxRefCount++;
	return qtrue;
}

qboolean S_SofiaEFX_LoadEffects( void ) {
	if ( !S_SofiaEFX_LoadFilters() ) {
		return qfalse;
	}
	if ( !g_sofiaEFX.GenEffects ) {
		g_sofiaEFX.GenEffects = (LPALGENEFFECTS_SOFIA)qalGetProcAddress( "alGenEffects" );
		g_sofiaEFX.DeleteEffects = (LPALDELETEEFFECTS_SOFIA)qalGetProcAddress( "alDeleteEffects" );
		g_sofiaEFX.IsEffect = (LPALISEFFECT_SOFIA)qalGetProcAddress( "alIsEffect" );
		g_sofiaEFX.Effecti = (LPALEFFECTI_SOFIA)qalGetProcAddress( "alEffecti" );
		g_sofiaEFX.Effectf = (LPALEFFECTF_SOFIA)qalGetProcAddress( "alEffectf" );

		g_sofiaEFX.GenAuxSlots = (LPALGENAUXEFFECTSLOTS_SOFIA)qalGetProcAddress( "alGenAuxiliaryEffectSlots" );
		g_sofiaEFX.DeleteAuxSlots = (LPALDELETEAUXEFFECTSLOTS_SOFIA)qalGetProcAddress( "alDeleteAuxiliaryEffectSlots" );
		g_sofiaEFX.IsAuxSlot = (LPALISAUXEFFECTSLOT_SOFIA)qalGetProcAddress( "alIsAuxiliaryEffectSlot" );
		g_sofiaEFX.AuxSloti = (LPALAUXEFFECTSLOTI_SOFIA)qalGetProcAddress( "alAuxiliaryEffectSloti" );
		g_sofiaEFX.AuxSlotf = (LPALAUXEFFECTSLOTF_SOFIA)qalGetProcAddress( "alAuxiliaryEffectSlotf" );
	}
	if ( !g_sofiaEFX.GenEffects || !g_sofiaEFX.DeleteEffects || !g_sofiaEFX.IsEffect ||
		 !g_sofiaEFX.Effecti || !g_sofiaEFX.Effectf ||
		 !g_sofiaEFX.GenAuxSlots || !g_sofiaEFX.DeleteAuxSlots || !g_sofiaEFX.IsAuxSlot ||
		 !g_sofiaEFX.AuxSloti || !g_sofiaEFX.AuxSlotf ) {
		S_SofiaEFX_Unload();
		return qfalse;
	}
	return qtrue;
}

void S_SofiaEFX_Unload( void ) {
	if ( g_efxRefCount > 0 ) {
		g_efxRefCount--;
	}
	if ( g_efxRefCount == 0 ) {
		Com_Memset( &g_sofiaEFX, 0, sizeof( g_sofiaEFX ) );
	}
}

qboolean S_SofiaEFX_CreateLowpassFilter( ALuint *outFilter ) {
	ALuint f = 0;
	if ( !outFilter || !g_sofiaEFX.GenFilters || !g_sofiaEFX.DeleteFilters ||
		 !g_sofiaEFX.IsFilter || !g_sofiaEFX.Filteri || !g_sofiaEFX.Filterf ) {
		return qfalse;
	}
	qalGetError();
	g_sofiaEFX.GenFilters( 1, &f );
	if ( qalGetError() != AL_NO_ERROR || f == 0 || !g_sofiaEFX.IsFilter( f ) ) {
		return qfalse;
	}
	g_sofiaEFX.Filteri( f, AL_FILTER_TYPE, AL_FILTER_LOWPASS );
	if ( qalGetError() != AL_NO_ERROR ) {
		g_sofiaEFX.DeleteFilters( 1, &f );
		return qfalse;
	}
	g_sofiaEFX.Filterf( f, AL_LOWPASS_GAIN, 1.0f );
	g_sofiaEFX.Filterf( f, AL_LOWPASS_GAINHF, 1.0f );
	*outFilter = f;
	return qtrue;
}

void S_SofiaEFX_DeleteFilter( ALuint *filter ) {
	if ( filter && *filter != 0 && g_sofiaEFX.DeleteFilters && g_sofiaEFX.IsFilter ) {
		if ( g_sofiaEFX.IsFilter( *filter ) ) {
			g_sofiaEFX.DeleteFilters( 1, filter );
		}
		*filter = 0;
	}
}

#endif /* USE_OPENAL */

#else
typedef int sofia_snd_efx_empty_tu;
#endif
