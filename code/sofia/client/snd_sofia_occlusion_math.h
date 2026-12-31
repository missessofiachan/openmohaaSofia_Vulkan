#ifndef SND_SOFIA_OCCLUSION_MATH_H
#define SND_SOFIA_OCCLUSION_MATH_H

#include "../common/sofia_acoustic_shared_math.h"
#include <stdint.h>
#include <string.h>

#define SOFIA_OCC_TRANSITION_SECONDS 0.10f
#define SOFIA_OCC_MIN_GAINHF 0.10f
#define SOFIA_OCC_MIN_GAIN 0.55f
#define SOFIA_OCC_FALLBACK_MIN_GAIN 0.45f

static inline uint32_t SofiaOcc_HashBmodel( uint32_t hash, int entityNum, int modelIndex,
											const float origin[3], const float angles[3] ) {
	uint32_t bits;
	int i;
	hash = ( hash ^ (uint32_t)entityNum ) * 16777619u;
	hash = ( hash ^ (uint32_t)modelIndex ) * 16777619u;
	for ( i = 0; i < 3; i++ ) {
		memcpy( &bits, &origin[i], sizeof( bits ) );
		hash = ( hash ^ bits ) * 16777619u;
		memcpy( &bits, &angles[i], sizeof( bits ) );
		hash = ( hash ^ bits ) * 16777619u;
	}
	return hash;
}

static inline float SofiaOcc_Clamp( float v, float lo, float hi ) {
	if ( !( v >= lo ) ) {
		return lo;
	}
	if ( v > hi ) {
		return hi;
	}
	return v;
}

static inline float SofiaOcc_Clamp01( float v ) {
	return SofiaOcc_Clamp( v, 0.0f, 1.0f );
}

static inline float SofiaOcc_ClampStrength( float s ) {
	return SofiaOcc_Clamp( s, 0.0f, 1.5f );
}

static inline float SofiaOcc_StepSmooth( float current, float target, float dt ) {
	float cur = SofiaOcc_Clamp01( current );
	float tgt = SofiaOcc_Clamp01( target );
	float step;

	if ( !( dt > 0.0f ) ) {
		return cur;
	}
	if ( dt > 0.5f ) {
		dt = 0.5f;
	}

	step = dt / SOFIA_OCC_TRANSITION_SECONDS;
	if ( tgt > cur ) {
		return cur + fminf( step, tgt - cur );
	}
	return cur - fminf( step, cur - tgt );
}

static inline void SofiaOcc_CalcLowpassParams( float occlusion, float strength, int inWater, float *outGain, float *outGainHF ) {
	float occ = SofiaOcc_Clamp01( occlusion );
	float str = SofiaOcc_ClampStrength( strength );
	float eff = SofiaOcc_Clamp01( occ * str );
	float gainHF = powf( SOFIA_OCC_MIN_GAINHF, eff );
	float gain = 1.0f - ( 1.0f - SOFIA_OCC_MIN_GAIN ) * eff;

	if ( inWater ) {
		gainHF = SofiaOcc_Clamp( gainHF * 0.35f, 0.05f, 1.0f );
		gain = SofiaOcc_Clamp( gain * 0.85f, 0.10f, 1.0f );
	}

	if ( outGain ) {
		*outGain = SofiaOcc_Clamp01( gain );
	}
	if ( outGainHF ) {
		*outGainHF = SofiaOcc_Clamp01( gainHF );
	}
}

static inline float SofiaOcc_CalcFallbackGainScale( float occlusion, float strength ) {
	float occ = SofiaOcc_Clamp01( occlusion );
	float str = SofiaOcc_ClampStrength( strength );
	float eff = SofiaOcc_Clamp01( occ * str );
	return SofiaOcc_Clamp01( 1.0f - ( 1.0f - SOFIA_OCC_FALLBACK_MIN_GAIN ) * eff );
}

static inline float SofiaOcc_DistSq3( const float a[3], const float b[3] ) {
	float dx = a[0] - b[0];
	float dy = a[1] - b[1];
	float dz = a[2] - b[2];
	return dx * dx + dy * dy + dz * dz;
}

static inline int SofiaOcc_ShouldRetrace(
	int cacheValid,
	int sourceEntNum,
	int cachedEntNum,
	unsigned int bmodelGen,
	unsigned int cachedBmodelGen,
	int nowMs,
	int lastTraceMs,
	int ttlMs,
	const float listenerPos[3],
	const float cachedListenerPos[3],
	float listenerThreshSq,
	const float sourcePos[3],
	const float cachedSourcePos[3],
	float sourceThreshSq ) {
	if ( !cacheValid || sourceEntNum != cachedEntNum || bmodelGen != cachedBmodelGen ) {
		return 1;
	}
	if ( nowMs < lastTraceMs || ( nowMs - lastTraceMs ) >= ttlMs ) {
		return 1;
	}
	if ( SofiaOcc_DistSq3( listenerPos, cachedListenerPos ) >= listenerThreshSq ) {
		return 1;
	}
	if ( SofiaOcc_DistSq3( sourcePos, cachedSourcePos ) >= sourceThreshSq ) {
		return 1;
	}
	return 0;
}

#endif /* SND_SOFIA_OCCLUSION_MATH_H */
