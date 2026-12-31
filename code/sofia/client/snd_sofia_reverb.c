#include "../sofia_config.h"
#include "../../qcommon/surfaceflags.h"
#if USE_SOFIA_AUDIO

#ifdef USE_OPENAL

#include "snd_sofia_reverb.h"
#include "snd_sofia_reverb_math.h"
#include "client.h"
#include "../qcommon/cm_public.h"

#define SOFIA_REV_MAX_SOURCES 256
#define SOFIA_REV_RAYS_PER_FRAME 3
#define SOFIA_REV_UPLOAD_MS 100
#define SOFIA_REV_IDLE_INTERVAL_MS 500
#define SOFIA_REV_MOVE_THRESH_SQ ( 16.0f * 16.0f )
#define SOFIA_REV_TELEPORT_THRESH_SQ ( 256.0f * 256.0f )
#define SOFIA_REV_DEBUG_MS 500

static cvar_t *s_sofiaReverb = NULL;
static cvar_t *s_sofiaReverbStrength = NULL;
static cvar_t *s_sofiaReverbDebug = NULL;

typedef struct {
	ALuint sendFilter;
	qboolean hasFilter;
	qboolean sendAttached;
	float lastSendGain;
	float lastSendGainHF;
} sofiaRevSlot_t;

static sofiaRevSlot_t g_revSlots[SOFIA_REV_MAX_SOURCES];
static int g_revNumSlots = 0;

static ALuint g_revEffect = 0;
static ALuint g_revAuxSlot = 0;
static qboolean g_revIsEAX = qfalse;
static qboolean g_revAvailable = qfalse;
static qboolean g_revPrevEnabled = qtrue;

static sofiaRevProbe_t g_revProbes[SOFIA_REV_NUM_RAYS];
static int g_revProbeCursor = 0;
static vec3_t g_revRayDirs[SOFIA_REV_NUM_RAYS];
static qboolean g_revDirsInit = qfalse;

static sofiaRevEnv_t g_revSmoothedEnv = { 0.0f, 0.25f, 0.22f };
static sofiaRevParams_t g_revLastUploaded;
static qboolean g_revHasUploaded = qfalse;
static float g_revLastAuxGain = -1.0f;
static int g_revNextUploadMs = 0;
static int g_revNextDebugMs = 0;
static vec3_t g_revLastListenerPos;
static int g_revLastSubmerged = 0;
static int g_revLastProbeMs = 0;
static qboolean g_revHasProbed = qfalse;
static char g_revOverrideMap[MAX_QPATH];
static sofiaRevOverride_t g_revOverride;

static void SofiaRev_LoadMapOverride( void ) {
	const char *map = Cvar_VariableString( "mapname" );
	char path[MAX_QPATH];
	char data[4097];
	fileHandle_t file = 0;
	long length;

	if ( !map ) map = "";
	if ( !strncmp( map, g_revOverrideMap, sizeof( g_revOverrideMap ) - 1 ) ) return;
	Q_strncpyz( g_revOverrideMap, map, sizeof( g_revOverrideMap ) );
	memset( &g_revOverride, 0, sizeof( g_revOverride ) );
	if ( !*map ) return;
	if ( !SofiaRev_ValidMapName( map ) ||
		 strlen( map ) + sizeof( "sofia/reverb/.cfg" ) > sizeof( path ) ) {
		Com_Printf( "Sofia Audio: Invalid map name for reverb override.\n" );
		return;
	}
	Com_sprintf( path, sizeof( path ), "sofia/reverb/%s.cfg", map );
	length = FS_FOpenFileRead( path, &file, qfalse, qtrue );
	if ( !file ) return;
	if ( length < 0 || length > 4096 ) {
		Com_Printf( "Sofia Audio: Invalid reverb override %s.\n", path );
		FS_FCloseFile( file );
		return;
	}
	if ( FS_Read( data, (size_t)length, file ) != (size_t)length ) {
		Com_Printf( "Sofia Audio: Failed to read reverb override %s.\n", path );
		FS_FCloseFile( file );
		return;
	}
	FS_FCloseFile( file );
	data[length] = '\0';
	if ( memchr( data, '\0', (size_t)length ) || !SofiaRev_ParseOverride( data, &g_revOverride ) ) {
		Com_Printf( "Sofia Audio: Invalid reverb override %s.\n", path );
	} else {
		Com_Printf( "Sofia Audio: Loaded reverb override %s.\n", path );
	}
}

static void SofiaRev_InitRayDirs( void ) {
	int i;
	if ( g_revDirsInit ) {
		return;
	}
	/* 8 horizontal +10 deg pitch rays (45 deg yaw steps) */
	for ( i = 0; i < 8; i++ ) {
		float yaw = (float)i * ( (float)M_PI * 0.25f );
		float pitch = 10.0f * ( (float)M_PI / 180.0f );
		float cp = cosf( pitch );
		g_revRayDirs[i][0] = cosf( yaw ) * cp;
		g_revRayDirs[i][1] = sinf( yaw ) * cp;
		g_revRayDirs[i][2] = sinf( pitch );
	}
	/* 4 upper diagonal rays (+45 deg pitch) */
	for ( i = 0; i < 4; i++ ) {
		float yaw = ( (float)i + 0.5f ) * ( (float)M_PI * 0.5f );
		float pitch = 45.0f * ( (float)M_PI / 180.0f );
		float cp = cosf( pitch );
		g_revRayDirs[8 + i][0] = cosf( yaw ) * cp;
		g_revRayDirs[8 + i][1] = sinf( yaw ) * cp;
		g_revRayDirs[8 + i][2] = sinf( pitch );
	}
	/* 1 straight up, 1 straight down */
	VectorSet( g_revRayDirs[12], 0.0f, 0.0f, 1.0f );
	VectorSet( g_revRayDirs[13], 0.0f, 0.0f, -1.0f );
	g_revDirsInit = qtrue;
}

static void SofiaRev_UploadParams( const sofiaRevParams_t *p ) {
	const sofiaRevParams_t *prev = &g_revLastUploaded;
	qboolean full = !g_revHasUploaded;

	if ( !g_revAvailable || g_revEffect == 0 || g_revAuxSlot == 0 ) {
		return;
	}

#define REV_SETF( param, field ) \
	do { \
		if ( full || fabsf( p->field - prev->field ) > 0.002f ) { \
			g_sofiaEFX.Effectf( g_revEffect, ( param ), p->field ); \
		} \
	} while ( 0 )

	if ( g_revIsEAX ) {
		REV_SETF( AL_EAXREVERB_DENSITY, density );
		REV_SETF( AL_EAXREVERB_DIFFUSION, diffusion );
		REV_SETF( AL_EAXREVERB_GAIN, gain );
		REV_SETF( AL_EAXREVERB_GAINHF, gainHF );
		REV_SETF( AL_EAXREVERB_GAINLF, gainLF );
		REV_SETF( AL_EAXREVERB_DECAY_TIME, decayTime );
		REV_SETF( AL_EAXREVERB_DECAY_HFRATIO, decayHFRatio );
		REV_SETF( AL_EAXREVERB_REFLECTIONS_GAIN, reflectionsGain );
		REV_SETF( AL_EAXREVERB_REFLECTIONS_DELAY, reflectionsDelay );
		REV_SETF( AL_EAXREVERB_LATE_REVERB_GAIN, lateReverbGain );
		REV_SETF( AL_EAXREVERB_LATE_REVERB_DELAY, lateReverbDelay );
		REV_SETF( AL_EAXREVERB_AIR_ABSORPTION_GAINHF, airAbsorptionGainHF );
		REV_SETF( AL_EAXREVERB_ROOM_ROLLOFF_FACTOR, roomRolloffFactor );
		REV_SETF( AL_EAXREVERB_MODULATION_DEPTH, modulationDepth );
		REV_SETF( AL_EAXREVERB_ECHO_DEPTH, echoDepth );
	} else {
		REV_SETF( AL_REVERB_DENSITY, density );
		REV_SETF( AL_REVERB_DIFFUSION, diffusion );
		REV_SETF( AL_REVERB_GAIN, gain );
		REV_SETF( AL_REVERB_GAINHF, gainHF );
		REV_SETF( AL_REVERB_DECAY_TIME, decayTime );
		REV_SETF( AL_REVERB_DECAY_HFRATIO, decayHFRatio );
		REV_SETF( AL_REVERB_REFLECTIONS_GAIN, reflectionsGain );
		REV_SETF( AL_REVERB_REFLECTIONS_DELAY, reflectionsDelay );
		REV_SETF( AL_REVERB_LATE_REVERB_GAIN, lateReverbGain );
		REV_SETF( AL_REVERB_LATE_REVERB_DELAY, lateReverbDelay );
		REV_SETF( AL_REVERB_AIR_ABSORPTION_GAINHF, airAbsorptionGainHF );
		REV_SETF( AL_REVERB_ROOM_ROLLOFF_FACTOR, roomRolloffFactor );
	}
#undef REV_SETF

	if ( full ) {
		g_sofiaEFX.AuxSloti( g_revAuxSlot, AL_EFFECTSLOT_EFFECT, (ALint)g_revEffect );
	}
	if ( full || fabsf( g_revLastAuxGain - 1.0f ) > 0.002f ) {
		g_sofiaEFX.AuxSlotf( g_revAuxSlot, AL_EFFECTSLOT_GAIN, 1.0f );
		g_revLastAuxGain = 1.0f;
	}
	qalGetError();
}

void S_SofiaRev_RegisterCvars( void ) {
	s_sofiaReverb = Cvar_Get( "s_sofiaReverb", "1", CVAR_ARCHIVE );
	s_sofiaReverbStrength = Cvar_Get( "s_sofiaReverbStrength", "1.0", CVAR_ARCHIVE );
	s_sofiaReverbDebug = Cvar_Get( "s_sofiaReverbDebug", "0", CVAR_ARCHIVE );
}

void S_SofiaRev_Init( ALCdevice *device, int maxSources ) {
	int i;
	ALenum err;

	memset( g_revSlots, 0, sizeof( g_revSlots ) );
	g_revNumSlots = 0;
	g_revEffect = 0;
	g_revAuxSlot = 0;
	g_revIsEAX = qfalse;
	g_revAvailable = qfalse;
	g_revHasUploaded = qfalse;
	g_revLastAuxGain = -1.0f;
	g_revHasProbed = qfalse;
	g_revOverrideMap[0] = '\0';
	memset( &g_revOverride, 0, sizeof( g_revOverride ) );
	g_revLastAuxGain = -1.0f;
	g_revNextUploadMs = 0;
	g_revNextDebugMs = 0;
	g_revProbeCursor = 0;
	g_revHasProbed = qfalse;
	g_revLastSubmerged = 0;
	g_revLastProbeMs = 0;
	VectorClear( g_revLastListenerPos );
	memset( g_revProbes, 0, sizeof( g_revProbes ) );
	g_revPrevEnabled = ( s_sofiaReverb && s_sofiaReverb->integer ) ? qtrue : qfalse;

	SofiaRev_InitRayDirs();

	if ( !device || maxSources <= 0 || !qalSource3i ) {
		return;
	}
	if ( maxSources > SOFIA_REV_MAX_SOURCES ) {
		maxSources = SOFIA_REV_MAX_SOURCES;
	}
	if ( !qalcIsExtensionPresent( device, "ALC_EXT_EFX" ) ) {
		return;
	}

	if ( !S_SofiaEFX_LoadEffects() ) {
		Com_Printf( "Sofia Audio: EFX reverb symbols unavailable, reverb disabled\n" );
		S_SofiaRev_Shutdown();
		return;
	}

	qalGetError();
	g_sofiaEFX.GenEffects( 1, &g_revEffect );
	err = qalGetError();
	if ( err != AL_NO_ERROR || g_revEffect == 0 ) {
		S_SofiaRev_Shutdown();
		return;
	}

	g_sofiaEFX.Effecti( g_revEffect, AL_EFFECT_TYPE, AL_EFFECT_EAXREVERB );
	err = qalGetError();
	if ( err == AL_NO_ERROR ) {
		g_revIsEAX = qtrue;
	} else {
		g_sofiaEFX.Effecti( g_revEffect, AL_EFFECT_TYPE, AL_EFFECT_REVERB );
		err = qalGetError();
		if ( err != AL_NO_ERROR ) {
			Com_Printf( "Sofia Audio: Neither EAXREVERB nor REVERB supported, reverb disabled\n" );
			S_SofiaRev_Shutdown();
			return;
		}
		g_revIsEAX = qfalse;
	}

	g_sofiaEFX.GenAuxSlots( 1, &g_revAuxSlot );
	err = qalGetError();
	if ( err != AL_NO_ERROR || g_revAuxSlot == 0 ) {
		S_SofiaRev_Shutdown();
		return;
	}

	g_sofiaEFX.AuxSloti( g_revAuxSlot, AL_EFFECTSLOT_EFFECT, (ALint)g_revEffect );
	err = qalGetError();
	if ( err != AL_NO_ERROR ) {
		S_SofiaRev_Shutdown();
		return;
	}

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

		g_revSlots[i].sendFilter = f;
		g_revSlots[i].hasFilter = qtrue;
		g_revSlots[i].lastSendGain = 1.0f;
		g_revSlots[i].lastSendGainHF = 1.0f;
		g_revNumSlots++;
	}

	if ( g_revNumSlots == 0 ) {
		S_SofiaRev_Shutdown();
		return;
	}

	g_revAvailable = qtrue;
	Com_Printf( "Sofia Audio: EFX %s reverb initialized (%d send filters)\n",
				g_revIsEAX ? "EAXREVERB" : "REVERB", g_revNumSlots );
}

void S_SofiaRev_Shutdown( void ) {
	int i;

	if ( qalGetError ) {
		qalGetError();
	}

	if ( g_sofiaEFX.AuxSloti && g_revAuxSlot != 0 ) {
		g_sofiaEFX.AuxSloti( g_revAuxSlot, AL_EFFECTSLOT_EFFECT, AL_EFFECT_NULL );
	}

	if ( g_sofiaEFX.DeleteFilters && g_sofiaEFX.IsFilter ) {
		for ( i = 0; i < g_revNumSlots; i++ ) {
			if ( g_revSlots[i].hasFilter && g_revSlots[i].sendFilter != 0 ) {
				if ( g_sofiaEFX.IsFilter( g_revSlots[i].sendFilter ) ) {
					g_sofiaEFX.DeleteFilters( 1, &g_revSlots[i].sendFilter );
				}
			}
		}
	}

	if ( g_sofiaEFX.DeleteAuxSlots && g_sofiaEFX.IsAuxSlot && g_revAuxSlot != 0 ) {
		if ( g_sofiaEFX.IsAuxSlot( g_revAuxSlot ) ) {
			g_sofiaEFX.DeleteAuxSlots( 1, &g_revAuxSlot );
		}
	}

	if ( g_sofiaEFX.DeleteEffects && g_sofiaEFX.IsEffect && g_revEffect != 0 ) {
		if ( g_sofiaEFX.IsEffect( g_revEffect ) ) {
			g_sofiaEFX.DeleteEffects( 1, &g_revEffect );
		}
	}

	if ( qalGetError ) {
		qalGetError();
	}

	memset( g_revSlots, 0, sizeof( g_revSlots ) );
	g_revNumSlots = 0;
	g_revEffect = 0;
	g_revAuxSlot = 0;
	g_revIsEAX = qfalse;
	g_revAvailable = qfalse;
	g_revHasUploaded = qfalse;
	g_revLastAuxGain = -1.0f;
	g_revHasProbed = qfalse;
	S_SofiaEFX_Unload();
}

qboolean S_SofiaRev_IsEnabled( void ) {
	return ( g_revAvailable && s_sofiaReverb && s_sofiaReverb->integer ) ? qtrue : qfalse;
}

qboolean S_SofiaRev_GetSkyRatio( float *skyRatio ) {
	if ( !skyRatio || !S_SofiaRev_IsEnabled() || !g_revHasProbed ) {
		return qfalse;
	}
	*skyRatio = g_revSmoothedEnv.skyRatio;
	return qtrue;
}

qboolean S_SofiaRev_CheckDisabledTransition( void ) {
	qboolean enabled = ( s_sofiaReverb && s_sofiaReverb->integer ) ? qtrue : qfalse;
	qboolean turnedOff = ( g_revPrevEnabled && !enabled ) ? qtrue : qfalse;
	g_revPrevEnabled = enabled;
	return turnedOff;
}

void S_SofiaRev_ZeroSlotGain( void ) {
	if ( g_revAvailable && g_sofiaEFX.AuxSlotf && g_revAuxSlot != 0 ) {
		g_sofiaEFX.AuxSlotf( g_revAuxSlot, AL_EFFECTSLOT_GAIN, 0.0f );
		g_revLastAuxGain = 0.0f;
		qalGetError();
	}
}

void S_SofiaRev_DetachSource( int srcIndex, ALuint alSource ) {
	sofiaRevSlot_t *slot;
	if ( srcIndex < 0 || srcIndex >= SOFIA_REV_MAX_SOURCES ) {
		return;
	}
	slot = &g_revSlots[srcIndex];
	if ( g_revAvailable && slot->sendAttached && alSource != 0 && qalSource3i ) {
		qalSource3i( alSource, AL_AUXILIARY_SEND_FILTER, AL_EFFECTSLOT_NULL, 0, AL_FILTER_NULL );
	}
	slot->sendAttached = qfalse;
}

void S_SofiaRev_UpdateEnvironment( const vec3_t listenerPos, int inWater, int nowMs, float dt ) {
	int i;
	int submerged;
	sofiaRevEnv_t targetEnv;
	sofiaRevParams_t params;
	float strength;

	if ( !S_SofiaRev_IsEnabled() ) {
		return;
	}

	if ( clc.state != CA_ACTIVE || CM_NumInlineModels() <= 0 ) {
		g_revHasProbed = qfalse;
		return;
	}
	SofiaRev_LoadMapOverride();

	submerged = ( inWater || ( CM_PointContents( listenerPos, 0 ) & CONTENTS_WATER ) ) ? 1 : 0;

	if ( !submerged ) {
		// shortcut: 500ms idle re-probe TTL, upgrade if dynamic world geometry changes reverb
		int probeMode = SofiaRev_ShouldProbe(
			g_revHasProbed ? 1 : 0,
			submerged,
			g_revLastSubmerged,
			nowMs,
			g_revLastProbeMs,
			SOFIA_REV_IDLE_INTERVAL_MS,
			listenerPos,
			g_revLastListenerPos,
			SOFIA_REV_MOVE_THRESH_SQ,
			SOFIA_REV_TELEPORT_THRESH_SQ );

		if ( probeMode > 0 ) {
			int numRays = ( probeMode == 2 ) ? SOFIA_REV_NUM_RAYS : SOFIA_REV_RAYS_PER_FRAME;
			for ( i = 0; i < numRays; i++ ) {
				int rayIdx = ( probeMode == 2 ) ? i : ( ( g_revProbeCursor + i ) % SOFIA_REV_NUM_RAYS );
				vec3_t end;
				trace_t tr;

				VectorMA( listenerPos, SOFIA_REV_MAX_DIST, g_revRayDirs[rayIdx], end );
				CM_BoxTrace( &tr, listenerPos, end, vec3_origin, vec3_origin, 0, CONTENTS_SOLID, qfalse );

				g_revProbes[rayIdx].hit = ( tr.fraction < 1.0f ) ? 1 : 0;
				g_revProbes[rayIdx].dist = tr.fraction * SOFIA_REV_MAX_DIST;
				g_revProbes[rayIdx].isSky = ( tr.surfaceFlags & SURF_SKY ) ? 1 : 0;
				g_revProbes[rayIdx].surfaceFlags = tr.surfaceFlags;
			}
			if ( probeMode == 2 ) {
				g_revProbeCursor = 0;
			} else {
				g_revProbeCursor = ( g_revProbeCursor + SOFIA_REV_RAYS_PER_FRAME ) % SOFIA_REV_NUM_RAYS;
			}
			VectorCopy( listenerPos, g_revLastListenerPos );
			g_revLastProbeMs = nowMs;
			g_revHasProbed = qtrue;
		}
		g_revLastSubmerged = 0;

		targetEnv = SofiaRev_ReduceDomeProbes( g_revProbes );
		g_revSmoothedEnv = SofiaRev_StepSmoothEnv( g_revSmoothedEnv, targetEnv, dt );
	} else {
		g_revLastSubmerged = 1;
	}

	strength = s_sofiaReverbStrength ? s_sofiaReverbStrength->value : 1.0f;
	params = SofiaRev_CalcParams( g_revSmoothedEnv, submerged, strength );
	if ( !submerged ) {
		if ( g_revOverride.hasWetScale ) {
			params.gain = SofiaRev_Clamp( params.gain * g_revOverride.wetScale, 0.0f, 1.0f );
		}
		if ( g_revOverride.hasDecaySeconds ) {
			params.decayTime = g_revOverride.decaySeconds;
		}
	}

	if ( !g_revHasUploaded || ( nowMs >= g_revNextUploadMs && SofiaRev_ParamsChanged( &params, &g_revLastUploaded, 0.004f ) ) ) {
		SofiaRev_UploadParams( &params );
		g_revLastUploaded = params;
		g_revHasUploaded = qtrue;
		g_revNextUploadMs = nowMs + SOFIA_REV_UPLOAD_MS;
	}

	if ( s_sofiaReverbDebug && s_sofiaReverbDebug->integer && nowMs >= g_revNextDebugMs ) {
		g_revNextDebugMs = nowMs + SOFIA_REV_DEBUG_MS;
		Com_Printf( "SofiaRev: sky=%.2f size=%.2f abs=%.2f decay=%.2fs gain=%.2f%s\n",
					g_revSmoothedEnv.skyRatio,
					g_revSmoothedEnv.roomSize,
					g_revSmoothedEnv.absorption,
					params.decayTime,
					params.gain,
					submerged ? " [WATER]" : "" );
	}
}

float S_SofiaRev_FootstepGainHF( const vec3_t origin ) {
	vec3_t start, end;
	trace_t tr;
	if ( !S_SofiaRev_IsEnabled() || clc.state != CA_ACTIVE || CM_NumInlineModels() <= 0 ) return 1.0f;
	VectorCopy( origin, start );
	VectorCopy( origin, end );
	start[2] += 12.0f;
	end[2] -= 48.0f;
	CM_BoxTrace( &tr, start, end, vec3_origin, vec3_origin, 0, CONTENTS_SOLID, qfalse );
	if ( tr.startsolid || tr.allsolid || tr.fraction >= 1.0f ) return 1.0f;
	return SofiaRev_FootstepMaterialGainHF( tr.surfaceFlags );
}

void S_SofiaRev_UpdateSource( int srcIndex, ALuint alSource, float roleWeight, float occlusion, float materialGainHF ) {
	sofiaRevSlot_t *slot;
	float sendGain, sendGainHF;

	if ( srcIndex < 0 || srcIndex >= SOFIA_REV_MAX_SOURCES || alSource == 0 ) {
		return;
	}

	if ( !S_SofiaRev_IsEnabled() || roleWeight <= 0.0f ) {
		S_SofiaRev_DetachSource( srcIndex, alSource );
		return;
	}

	slot = &g_revSlots[srcIndex];
	if ( !slot->hasFilter || g_revAuxSlot == 0 || !qalSource3i ) {
		return;
	}

	SofiaRev_CalcSendFilterParams( roleWeight, occlusion, &sendGain, &sendGainHF );
	sendGainHF *= SofiaRev_Clamp( materialGainHF, 0.0f, 1.0f );

	if ( !slot->sendAttached ||
		 fabsf( sendGain - slot->lastSendGain ) > 0.002f ||
		 fabsf( sendGainHF - slot->lastSendGainHF ) > 0.002f ) {
		g_sofiaEFX.Filterf( slot->sendFilter, AL_LOWPASS_GAIN, sendGain );
		g_sofiaEFX.Filterf( slot->sendFilter, AL_LOWPASS_GAINHF, sendGainHF );
		slot->lastSendGain = sendGain;
		slot->lastSendGainHF = sendGainHF;
	}

	if ( !slot->sendAttached ) {
		qalSource3i( alSource, AL_AUXILIARY_SEND_FILTER, (ALint)g_revAuxSlot, 0, (ALint)slot->sendFilter );
		slot->sendAttached = qtrue;
	}
}

#endif /* USE_OPENAL */

#else
typedef int sofia_snd_reverb_empty_tu;
#endif
