#ifndef SOFIA_ACOUSTIC_SHARED_MATH_H
#define SOFIA_ACOUSTIC_SHARED_MATH_H

#include <math.h>

/* Guard surface flags so this header can be unit-tested standalone */
#ifndef SURF_METAL
#define SURF_METAL 0x8000
#endif
#ifndef SURF_WOOD
#define SURF_WOOD 0x4000
#endif
#ifndef SURF_GLASS
#define SURF_GLASS 0x400000
#endif

#define SOFIA_OCC_NUM_PROBES 5

static inline int SofiaAudio_IsFinite( float v ) {
	return isfinite( v ) ? 1 : 0;
}

static inline float SofiaAudio_Clamp( float v, float lo, float hi ) {
	if ( !SofiaAudio_IsFinite( v ) ) {
		return lo;
	}
	if ( v < lo ) {
		return lo;
	}
	if ( v > hi ) {
		return hi;
	}
	return v;
}

static inline float SofiaAudio_Clamp01( float v ) {
	return SofiaAudio_Clamp( v, 0.0f, 1.0f );
}

static inline float SofiaOcc_MaterialWeight( int surfaceFlags ) {
	if ( surfaceFlags & SURF_GLASS ) {
		return 0.35f;
	}
	if ( surfaceFlags & SURF_WOOD ) {
		return 0.65f;
	}
	if ( surfaceFlags & SURF_METAL ) {
		return 0.85f;
	}
	return 1.00f;
}

static inline float SofiaOcc_AggregateProbes( const float probeHits[SOFIA_OCC_NUM_PROBES] ) {
	static const float weights[SOFIA_OCC_NUM_PROBES] = { 0.40f, 0.15f, 0.15f, 0.15f, 0.15f };
	float total = 0.0f;
	int i;

	if ( !probeHits ) {
		return 0.0f;
	}
	for ( i = 0; i < SOFIA_OCC_NUM_PROBES; i++ ) {
		total += weights[i] * SofiaAudio_Clamp01( probeHits[i] );
	}
	return SofiaAudio_Clamp01( total );
}

static inline void SofiaAudio_CalcDiffractionOffset(
	const float srcPos[3],
	int centerBlocked,
	const float probePos[4][3],
	const float probeClear[4],
	float maxShift,
	float outOffset[3] ) {
	float sumX = 0.0f, sumY = 0.0f, sumZ = 0.0f;
	float weightSum = 0.0f;
	float lenSq, len, scale;
	int i;

	if ( !outOffset ) {
		return;
	}
	outOffset[0] = 0.0f;
	outOffset[1] = 0.0f;
	outOffset[2] = 0.0f;

	if ( !centerBlocked || !srcPos || !probePos || !probeClear ||
		 !SofiaAudio_IsFinite( maxShift ) || maxShift <= 0.0f ) {
		return;
	}

	for ( i = 0; i < 4; i++ ) {
		float w = SofiaAudio_Clamp01( probeClear[i] );
		if ( w > 0.01f ) {
			float dx = probePos[i][0] - srcPos[0];
			float dy = probePos[i][1] - srcPos[1];
			float dz = probePos[i][2] - srcPos[2];
			if ( SofiaAudio_IsFinite( dx ) && SofiaAudio_IsFinite( dy ) && SofiaAudio_IsFinite( dz ) ) {
				sumX += dx * w;
				sumY += dy * w;
				sumZ += dz * w;
				weightSum += w;
			}
		}
	}

	if ( weightSum <= 0.01f ) {
		return;
	}

	sumX /= weightSum;
	sumY /= weightSum;
	sumZ /= weightSum;

	lenSq = sumX * sumX + sumY * sumY + sumZ * sumZ;
	if ( lenSq <= 0.0001f ) {
		return;
	}
	len = sqrtf( lenSq );
	scale = ( len > maxShift ) ? ( maxShift / len ) : 1.0f;

	outOffset[0] = sumX * scale;
	outOffset[1] = sumY * scale;
	outOffset[2] = sumZ * scale;
}

#endif /* SOFIA_ACOUSTIC_SHARED_MATH_H */
