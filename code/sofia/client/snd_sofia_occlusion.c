#include "../sofia_config.h"
#include "../../qcommon/surfaceflags.h"
#if USE_SOFIA_AUDIO

#ifdef USE_OPENAL

#include "snd_sofia_occlusion.h"
#include "snd_sofia_occlusion_math.h"
#include "client.h"
#include "../qcommon/cm_public.h"

#define SOFIA_OCC_MAX_SOURCES 256
#define SOFIA_OCC_MAX_BMODELS 128
#define SOFIA_OCC_CACHE_TTL_MS 250
#define SOFIA_OCC_MOVE_THRESH_SQ ( 12.0f * 12.0f )
#define SOFIA_OCC_MIN_DIST 32.0f
#define SOFIA_OCC_PROBE_OFFSET 24.0f
#define SOFIA_OCC_DEBUG_INTERVAL 500

static cvar_t *s_sofiaOcclusion = NULL;
static cvar_t *s_sofiaOcclusionStrength = NULL;
static cvar_t *s_sofiaOcclusionDoors = NULL;
static cvar_t *s_sofiaHRTF = NULL;
static cvar_t *s_sofiaOcclusionDebug = NULL;

typedef struct {
	ALuint filter;
	qboolean hasFilter;
	qboolean filterAttached;
	float currentOcc;
	float targetOcc;
	float lastGain;
	float lastGainHF;
	int lastTraceTime;
	vec3_t lastListenerPos;
	vec3_t lastSourcePos;
	int lastSourceEntNum;
	uint32_t lastBmodelGen;
	qboolean cacheValid;
	sofiaOcclusionProbe_t lastProbe;
} sofiaOccSlot_t;

typedef struct {
	int entityNum;
	clipHandle_t model;
	vec3_t origin;
	vec3_t angles;
} sofiaOccBmodel_t;

static sofiaOccSlot_t g_occSlots[SOFIA_OCC_MAX_SOURCES];
static int g_occNumSlots = 0;
static qboolean g_occEFXAvailable = qfalse;
static qboolean g_occPrevEnabled = qtrue;

static sofiaOccBmodel_t g_occBmodels[SOFIA_OCC_MAX_BMODELS];
static int g_occNumBmodels = 0;
static uint32_t g_occBmodelHash = 0;
static uint32_t g_occBmodelGen = 1;

static int g_occDebugActiveCount = 0;
static float g_occDebugSum = 0.0f;
static int g_occNextDebugPrint = 0;

static void SofiaOcc_SetBmodelHash( uint32_t hash ) {
	if ( hash != g_occBmodelHash ) {
		g_occBmodelHash = hash;
		g_occBmodelGen++;
	}
}

void S_SofiaOcc_RegisterCvars( void ) {
	s_sofiaOcclusion = Cvar_Get( "s_sofiaOcclusion", "1", CVAR_ARCHIVE );
	s_sofiaOcclusionStrength = Cvar_Get( "s_sofiaOcclusionStrength", "0.25", CVAR_ARCHIVE );
	s_sofiaOcclusionDoors = Cvar_Get( "s_sofiaOcclusionDoors", "1", CVAR_ARCHIVE );
	s_sofiaHRTF = Cvar_Get( "s_sofiaHRTF", "1", CVAR_ARCHIVE );
	s_sofiaOcclusionDebug = Cvar_Get( "s_sofiaOcclusionDebug", "0", CVAR_ARCHIVE );
}

qboolean S_SofiaOcc_BuildContextAttrs( ALCdevice *device, ALCint *attrs, int maxAttrs ) {
	int idx = 0;

	if ( !device || !attrs || maxAttrs < 3 ) {
		return qfalse;
	}
	if ( s_sofiaHRTF && qalcIsExtensionPresent( device, "ALC_SOFT_HRTF" ) && idx + 2 < maxAttrs ) {
		attrs[idx++] = ALC_HRTF_SOFT;
		attrs[idx++] = s_sofiaHRTF->integer ? ALC_TRUE : ALC_FALSE;
	}
	if ( qalcIsExtensionPresent( device, "ALC_EXT_EFX" ) && idx + 2 < maxAttrs ) {
		attrs[idx++] = ALC_MAX_AUXILIARY_SENDS;
		attrs[idx++] = 1;
	}
	if ( idx == 0 ) {
		return qfalse;
	}
	attrs[idx] = 0;
	return qtrue;
}

void S_SofiaOcc_LogHRTFStatus( ALCdevice *device ) {
	ALCint enabled = 0, status = 0;
	if ( !device || !qalcIsExtensionPresent( device, "ALC_SOFT_HRTF" ) ) {
		return;
	}
	qalcGetIntegerv( device, ALC_HRTF_STATUS_SOFT, 1, &status );
	qalcGetIntegerv( device, ALC_HRTF_SOFT, 1, &enabled );
	Com_Printf( "Sofia Audio: OpenAL Soft HRTF %s (status %d)\n",
				enabled ? "enabled" : "disabled", status );
}

void S_SofiaOcc_Init( ALCdevice *device, int maxSources ) {
	int i;
	ALenum err;

	memset( g_occSlots, 0, sizeof( g_occSlots ) );
	g_occNumSlots = 0;
	g_occEFXAvailable = qfalse;
	g_occBmodelHash = 0;
	g_occBmodelGen = 1;
	g_occPrevEnabled = ( s_sofiaOcclusion && s_sofiaOcclusion->integer ) ? qtrue : qfalse;

	if ( !device || maxSources <= 0 ) {
		return;
	}

	if ( maxSources > SOFIA_OCC_MAX_SOURCES ) {
		maxSources = SOFIA_OCC_MAX_SOURCES;
	}

	if ( !qalcIsExtensionPresent( device, "ALC_EXT_EFX" ) ) {
		Com_Printf( "Sofia Audio: ALC_EXT_EFX not present, using gain fallback\n" );
		return;
	}

	if ( !S_SofiaEFX_LoadFilters() ) {
		Com_Printf( "Sofia Audio: EFX filter symbols unavailable, using gain fallback\n" );
		S_SofiaOcc_Shutdown();
		return;
	}

	qalGetError();
	for ( i = 0; i < maxSources; i++ ) {
		ALuint f = 0;
		g_sofiaEFX.GenFilters( 1, &f );
		err = qalGetError();
		if ( err != AL_NO_ERROR || f == 0 ) {
			break;
		}
		g_sofiaEFX.Filteri( f, AL_FILTER_TYPE, AL_FILTER_LOWPASS );
		err = qalGetError();
		if ( err != AL_NO_ERROR ) {
			g_sofiaEFX.DeleteFilters( 1, &f );
			qalGetError();
			break;
		}
		g_sofiaEFX.Filterf( f, AL_LOWPASS_GAIN, 1.0f );
		g_sofiaEFX.Filterf( f, AL_LOWPASS_GAINHF, 1.0f );
		qalGetError();

		g_occSlots[i].filter = f;
		g_occSlots[i].hasFilter = qtrue;
		g_occSlots[i].lastGain = 1.0f;
		g_occSlots[i].lastGainHF = 1.0f;
		g_occNumSlots++;
	}

	if ( g_occNumSlots == 0 ) {
		Com_Printf( "Sofia Audio: Failed to allocate EFX filters, using gain fallback\n" );
		S_SofiaOcc_Shutdown();
		return;
	}

	g_occEFXAvailable = qtrue;
	Com_Printf( "Sofia Audio: EFX occlusion initialized (%d low-pass filters)\n", g_occNumSlots );
}

void S_SofiaOcc_Shutdown( void ) {
	int i;

	if ( qalGetError ) {
		qalGetError();
	}

	if ( g_sofiaEFX.DeleteFilters && g_sofiaEFX.IsFilter ) {
		for ( i = 0; i < g_occNumSlots; i++ ) {
			if ( g_occSlots[i].hasFilter && g_occSlots[i].filter != 0 ) {
				if ( g_sofiaEFX.IsFilter( g_occSlots[i].filter ) ) {
					g_sofiaEFX.DeleteFilters( 1, &g_occSlots[i].filter );
				}
			}
		}
	}

	if ( qalGetError ) {
		qalGetError();
	}

	memset( g_occSlots, 0, sizeof( g_occSlots ) );
	g_occNumSlots = 0;
	g_occEFXAvailable = qfalse;
	S_SofiaEFX_Unload();
}

qboolean S_SofiaOcc_IsEFXAvailable( void ) {
	return g_occEFXAvailable;
}

qboolean S_SofiaOcc_IsEnabled( void ) {
	return ( s_sofiaOcclusion && s_sofiaOcclusion->integer ) ? qtrue : qfalse;
}

qboolean S_SofiaOcc_CheckDisabledTransition( void ) {
	qboolean enabled = S_SofiaOcc_IsEnabled();
	qboolean turnedOff = ( g_occPrevEnabled && !enabled ) ? qtrue : qfalse;
	g_occPrevEnabled = enabled;
	return turnedOff;
}

void S_SofiaOcc_DetachSource( int srcIndex, ALuint alSource ) {
	sofiaOccSlot_t *slot;
	if ( srcIndex < 0 || srcIndex >= SOFIA_OCC_MAX_SOURCES ) {
		return;
	}
	slot = &g_occSlots[srcIndex];
	if ( g_occEFXAvailable && alSource != 0 ) {
		qalSourcei( alSource, AL_DIRECT_FILTER, AL_FILTER_NULL );
	}
	if ( g_occEFXAvailable && slot->hasFilter ) {
		g_sofiaEFX.Filterf( slot->filter, AL_LOWPASS_GAIN, 1.0f );
		g_sofiaEFX.Filterf( slot->filter, AL_LOWPASS_GAINHF, 1.0f );
	}
	slot->lastGain = 1.0f;
	slot->lastGainHF = 1.0f;
	slot->filterAttached = qfalse;
	slot->currentOcc = 0.0f;
	slot->targetOcc = 0.0f;
	slot->lastTraceTime = 0;
	slot->cacheValid = qfalse;
	slot->lastProbe.valid = qfalse;
}

float S_SofiaOcc_GetCurrentOcclusion( int srcIndex ) {
	if ( !S_SofiaOcc_IsEnabled() || srcIndex < 0 || srcIndex >= SOFIA_OCC_MAX_SOURCES ) {
		return 0.0f;
	}
	return g_occSlots[srcIndex].currentOcc;
}

qboolean S_SofiaOcc_GetProbe( int srcIndex, sofiaOcclusionProbe_t *outProbe ) {
	if ( !outProbe || !S_SofiaOcc_IsEnabled() || srcIndex < 0 || srcIndex >= SOFIA_OCC_MAX_SOURCES ) {
		return qfalse;
	}
	if ( !g_occSlots[srcIndex].lastProbe.valid ) {
		return qfalse;
	}
	*outProbe = g_occSlots[srcIndex].lastProbe;
	return qtrue;
}

float S_SofiaOcc_GetCurrentGainHF( int srcIndex ) {
	if ( !g_occEFXAvailable || srcIndex < 0 || srcIndex >= SOFIA_OCC_MAX_SOURCES ) {
		return 1.0f;
	}
	return g_occSlots[srcIndex].lastGainHF;
}

void S_SofiaOcc_SetDirectGainHF( int srcIndex, ALuint alSource, float gainHF ) {
	sofiaOccSlot_t *slot;
	float clamped;

	if ( !g_occEFXAvailable || srcIndex < 0 || srcIndex >= SOFIA_OCC_MAX_SOURCES || alSource == 0 ) {
		return;
	}
	slot = &g_occSlots[srcIndex];
	if ( !slot->hasFilter ) {
		return;
	}
	clamped = SofiaOcc_Clamp( gainHF, 0.05f, 1.0f );
	if ( !slot->filterAttached && clamped >= 0.998f ) {
		return;
	}
	if ( !slot->filterAttached ) {
		g_sofiaEFX.Filterf( slot->filter, AL_LOWPASS_GAIN, 1.0f );
		slot->lastGain = 1.0f;
	}
	if ( !slot->filterAttached || fabsf( clamped - slot->lastGainHF ) > 0.002f ) {
		g_sofiaEFX.Filterf( slot->filter, AL_LOWPASS_GAINHF, clamped );
		slot->lastGainHF = clamped;
	}
	if ( !slot->filterAttached ) {
		qalSourcei( alSource, AL_DIRECT_FILTER, (ALint)slot->filter );
		slot->filterAttached = qtrue;
	}
}

void S_SofiaOcc_BeginFrame( int nowMs ) {
	int i;
	int numInlineModels;
	uint32_t hash = 2166136261u;

	(void)nowMs;
	g_occNumBmodels = 0;
	g_occDebugActiveCount = 0;
	g_occDebugSum = 0.0f;

	if ( !S_SofiaOcc_IsEnabled() || !s_sofiaOcclusionDoors || !s_sofiaOcclusionDoors->integer ) {
		SofiaOcc_SetBmodelHash( hash );
		return;
	}
	if ( clc.state != CA_ACTIVE || !cl.snap.valid ) {
		SofiaOcc_SetBmodelHash( hash );
		return;
	}

	numInlineModels = CM_NumInlineModels();
	if ( numInlineModels <= 1 ) {
		SofiaOcc_SetBmodelHash( hash );
		return;
	}

	for ( i = 0; i < cl.snap.numEntities && g_occNumBmodels < SOFIA_OCC_MAX_BMODELS; i++ ) {
		int idx = ( cl.snap.parseEntitiesNum + i ) & ( MAX_PARSE_ENTITIES - 1 );
		const entityState_t *es = &cl.parseEntities[idx];
		sofiaOccBmodel_t *bm;

		if ( es->solid != SOLID_BMODEL ) {
			continue;
		}
		if ( es->modelindex <= 0 || es->modelindex >= numInlineModels ) {
			continue;
		}

		bm = &g_occBmodels[g_occNumBmodels++];
		bm->entityNum = es->number;
		bm->model = CM_InlineModel( es->modelindex );
		VectorCopy( es->origin, bm->origin );
		VectorCopy( es->angles, bm->angles );

		hash = SofiaOcc_HashBmodel( hash, bm->entityNum, es->modelindex, bm->origin, bm->angles );
	}

	SofiaOcc_SetBmodelHash( hash );
}

void S_SofiaOcc_EndFrame( int nowMs ) {
	if ( !s_sofiaOcclusionDebug || !s_sofiaOcclusionDebug->integer ) {
		return;
	}
	if ( nowMs < g_occNextDebugPrint ) {
		return;
	}
	g_occNextDebugPrint = nowMs + SOFIA_OCC_DEBUG_INTERVAL;

	if ( g_occDebugActiveCount > 0 ) {
		Com_Printf( "SofiaOcc: EFX=%d active=%d avgOcc=%.2f bmodels=%d\n",
					g_occEFXAvailable ? 1 : 0,
					g_occDebugActiveCount,
					g_occDebugSum / (float)g_occDebugActiveCount,
					g_occNumBmodels );
	}
}

static float SofiaOcc_CastSingleProbe( const vec3_t start, const vec3_t end, int sourceEntNum ) {
	trace_t tr;
	float bestFrac;
	int bestSurfFlags;
	int i;

	CM_BoxTrace( &tr, start, end, vec3_origin, vec3_origin, 0, CONTENTS_SOLID, qfalse );
	bestFrac = tr.fraction;
	bestSurfFlags = tr.surfaceFlags;

	if ( tr.allsolid || tr.startsolid ) {
		return SofiaOcc_MaterialWeight( tr.surfaceFlags );
	}

	for ( i = 0; i < g_occNumBmodels; i++ ) {
		const sofiaOccBmodel_t *bm = &g_occBmodels[i];
		trace_t btr;

		if ( bm->entityNum == sourceEntNum ) {
			continue;
		}

		CM_TransformedBoxTrace( &btr, start, end, vec3_origin, vec3_origin,
								bm->model, CONTENTS_SOLID, bm->origin, bm->angles, qfalse );
		if ( btr.allsolid || btr.startsolid ) {
			return SofiaOcc_MaterialWeight( btr.surfaceFlags );
		}
		if ( btr.fraction < bestFrac ) {
			bestFrac = btr.fraction;
			bestSurfFlags = btr.surfaceFlags;
		}
	}

	if ( bestFrac < 1.0f ) {
		return SofiaOcc_MaterialWeight( bestSurfFlags );
	}
	return 0.0f;
}

static float S_SofiaOcc_TraceOcclusion( const vec3_t listenerPos, const vec3_t sourcePos, int sourceEntNum, sofiaOcclusionProbe_t *outProbe ) {
	vec3_t dir, right, up, target;
	float dist, offsetDist;
	float probeHits[SOFIA_OCC_NUM_PROBES];

	if ( outProbe ) {
		outProbe->valid = qfalse;
	}

	if ( clc.state != CA_ACTIVE || CM_NumInlineModels() <= 0 ) {
		return 0.0f;
	}

	VectorSubtract( sourcePos, listenerPos, dir );
	dist = VectorNormalize( dir );
	if ( dist < SOFIA_OCC_MIN_DIST ) {
		return 0.0f;
	}

	PerpendicularVector( right, dir );
	CrossProduct( dir, right, up );
	VectorNormalize( up );

	offsetDist = ( dist < 64.0f ) ? ( SOFIA_OCC_PROBE_OFFSET * ( dist / 64.0f ) ) : SOFIA_OCC_PROBE_OFFSET;

	/* Probe 0: direct center ray */
	probeHits[0] = SofiaOcc_CastSingleProbe( listenerPos, sourcePos, sourceEntNum );

	/* Probes 1..4: perpendicular offsets around source */
	VectorMA( sourcePos, offsetDist, right, target );
	probeHits[1] = SofiaOcc_CastSingleProbe( listenerPos, target, sourceEntNum );
	if ( outProbe ) {
		VectorCopy( target, outProbe->probePos[0] );
		outProbe->probeClear[0] = 1.0f - probeHits[1];
	}

	VectorMA( sourcePos, -offsetDist, right, target );
	probeHits[2] = SofiaOcc_CastSingleProbe( listenerPos, target, sourceEntNum );
	if ( outProbe ) {
		VectorCopy( target, outProbe->probePos[1] );
		outProbe->probeClear[1] = 1.0f - probeHits[2];
	}

	VectorMA( sourcePos, offsetDist, up, target );
	probeHits[3] = SofiaOcc_CastSingleProbe( listenerPos, target, sourceEntNum );
	if ( outProbe ) {
		VectorCopy( target, outProbe->probePos[2] );
		outProbe->probeClear[2] = 1.0f - probeHits[3];
	}

	VectorMA( sourcePos, -offsetDist, up, target );
	probeHits[4] = SofiaOcc_CastSingleProbe( listenerPos, target, sourceEntNum );
	if ( outProbe ) {
		VectorCopy( target, outProbe->probePos[3] );
		outProbe->probeClear[3] = 1.0f - probeHits[4];
		outProbe->centerBlocked = ( probeHits[0] > 0.05f ) ? qtrue : qfalse;
		outProbe->valid = qtrue;
	}

	return SofiaOcc_AggregateProbes( probeHits );
}

static float SofiaOcc_ApplyToSource( int srcIndex, ALuint alSource, float occ, int inWater ) {
	sofiaOccSlot_t *slot = &g_occSlots[srcIndex];
	float strength = s_sofiaOcclusionStrength ? s_sofiaOcclusionStrength->value : 1.0f;

	if ( g_occEFXAvailable && slot->hasFilter && alSource != 0 ) {
		float gain, gainHF;
		SofiaOcc_CalcLowpassParams( occ, strength, inWater, &gain, &gainHF );

		if ( !slot->filterAttached || fabsf( gain - slot->lastGain ) > 0.002f ) {
			g_sofiaEFX.Filterf( slot->filter, AL_LOWPASS_GAIN, gain );
			slot->lastGain = gain;
		}
		if ( !slot->filterAttached || fabsf( gainHF - slot->lastGainHF ) > 0.002f ) {
			g_sofiaEFX.Filterf( slot->filter, AL_LOWPASS_GAINHF, gainHF );
			slot->lastGainHF = gainHF;
		}
		if ( !slot->filterAttached ) {
			qalSourcei( alSource, AL_DIRECT_FILTER, (ALint)slot->filter );
			slot->filterAttached = qtrue;
		}
		return 1.0f;
	}

	return SofiaOcc_CalcFallbackGainScale( occ, strength );
}

float S_SofiaOcc_OnSourceStart( int srcIndex, ALuint alSource,
								const vec3_t listenerPos, const vec3_t sourcePos,
								int sourceEntNum, int listenerEntNum,
								qboolean isExempt, int inWater, int nowMs ) {
	sofiaOccSlot_t *slot;
	float occ;

	if ( srcIndex < 0 || srcIndex >= SOFIA_OCC_MAX_SOURCES ) {
		return 1.0f;
	}

	if ( isExempt ||
		 ( sourceEntNum >= 0 && sourceEntNum == listenerEntNum ) ) {
		S_SofiaOcc_DetachSource( srcIndex, alSource );
		return 1.0f;
	}

	slot = &g_occSlots[srcIndex];
	if ( !S_SofiaOcc_IsEnabled() ) {
		slot->currentOcc = 0.0f;
		slot->targetOcc = 0.0f;
		slot->cacheValid = qfalse;
		if ( inWater ) {
			return SofiaOcc_ApplyToSource( srcIndex, alSource, 0.0f, inWater );
		}
		S_SofiaOcc_DetachSource( srcIndex, alSource );
		return 1.0f;
	}
	occ = S_SofiaOcc_TraceOcclusion( listenerPos, sourcePos, sourceEntNum, &slot->lastProbe );
	slot->currentOcc = occ;
	slot->targetOcc = occ;
	slot->lastTraceTime = nowMs;
	VectorCopy( listenerPos, slot->lastListenerPos );
	VectorCopy( sourcePos, slot->lastSourcePos );
	slot->lastSourceEntNum = sourceEntNum;
	slot->lastBmodelGen = g_occBmodelGen;
	slot->cacheValid = qtrue;

	return SofiaOcc_ApplyToSource( srcIndex, alSource, occ, inWater );
}

float S_SofiaOcc_UpdateSource( int srcIndex, ALuint alSource,
							   const vec3_t listenerPos, const vec3_t sourcePos,
							   int sourceEntNum, int listenerEntNum,
							   qboolean isExempt, int inWater,
							   int nowMs, float dt ) {
	sofiaOccSlot_t *slot;

	if ( srcIndex < 0 || srcIndex >= SOFIA_OCC_MAX_SOURCES ) {
		return 1.0f;
	}

	if ( isExempt ||
		 ( sourceEntNum >= 0 && sourceEntNum == listenerEntNum ) ) {
		S_SofiaOcc_DetachSource( srcIndex, alSource );
		return 1.0f;
	}

	slot = &g_occSlots[srcIndex];
	if ( !S_SofiaOcc_IsEnabled() ) {
		slot->currentOcc = 0.0f;
		slot->targetOcc = 0.0f;
		slot->cacheValid = qfalse;
		if ( inWater ) {
			return SofiaOcc_ApplyToSource( srcIndex, alSource, 0.0f, inWater );
		}
		S_SofiaOcc_DetachSource( srcIndex, alSource );
		return 1.0f;
	}
	// shortcut: 250ms TTL & 12u move threshold, upgrade if fast-moving geometry needs tighter occlusion
	if ( SofiaOcc_ShouldRetrace(
			 slot->cacheValid ? 1 : 0,
			 sourceEntNum,
			 slot->lastSourceEntNum,
			 g_occBmodelGen,
			 slot->lastBmodelGen,
			 nowMs,
			 slot->lastTraceTime,
			 SOFIA_OCC_CACHE_TTL_MS,
			 listenerPos,
			 slot->lastListenerPos,
			 SOFIA_OCC_MOVE_THRESH_SQ,
			 sourcePos,
			 slot->lastSourcePos,
			 SOFIA_OCC_MOVE_THRESH_SQ ) ) {
		slot->targetOcc = S_SofiaOcc_TraceOcclusion( listenerPos, sourcePos, sourceEntNum, &slot->lastProbe );
		slot->lastTraceTime = nowMs;
		VectorCopy( listenerPos, slot->lastListenerPos );
		VectorCopy( sourcePos, slot->lastSourcePos );
		slot->lastSourceEntNum = sourceEntNum;
		slot->lastBmodelGen = g_occBmodelGen;
		slot->cacheValid = qtrue;
	}

	slot->currentOcc = SofiaOcc_StepSmooth( slot->currentOcc, slot->targetOcc, dt );

	g_occDebugActiveCount++;
	g_occDebugSum += slot->currentOcc;

	return SofiaOcc_ApplyToSource( srcIndex, alSource, slot->currentOcc, inWater );
}

#endif /* USE_OPENAL */

#else
typedef int sofia_snd_occlusion_empty_tu;
#endif
