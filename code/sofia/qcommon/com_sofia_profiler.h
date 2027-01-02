#ifndef COM_SOFIA_PROFILER_H
#define COM_SOFIA_PROFILER_H

#include "../sofia_config.h"
#include "../../qcommon/q_shared.h"
#include "com_sofia_profiler_math.h"

#ifdef __cplusplus
extern "C" {
#endif

#define SOFIA_PROF_SNAPSHOT_HIST   128
#define SOFIA_PROF_SNAPSHOT_STALLS 8
#define SOFIA_PROF_SNAPSHOT_FILES  10

typedef struct {
	int      enabled;
	int      historyCount;
	int      zoneCount;
	int      frameHistCount;
	int      stallCount;
	int      fileEventCount;
	uint64_t totalStalls;
	uint64_t majFltTotal;
	uint64_t totalFileEvents;
	uint64_t audioDrops;
	float    stallThresholdMs;
	float    avgFps;
	float    low1Fps;
	float    low01Fps;
	float    wallAvgMs;
	float    wallP99Ms;
	float    wallMaxMs;
	float    gpuAvgMs;
	float    gpuP95Ms;
	float    gpuP99Ms;
	float    gpuMaxMs;
	float    latestRssMb;
	float    latestHunkFreeMb;
	float    minFltAvg;
	float    ioAvgKb;
	float    ioMaxKb;
	float    ioAvgCalls;
	struct {
		const char *name;
		float       avgMs;
		float       p95Ms;
		float       p99Ms;
		float       maxMs;
		float       avgCalls;
		float       pctFrame;
	} zones[SOFIA_PROF_ZONE_COUNT];
	float    frameHistMs[SOFIA_PROF_SNAPSHOT_HIST];
	struct {
		int         frameNumber;
		float       totalMs;
		float       gpuMs;
		float       ioKb;
		float       slowestFileMs;
		uint32_t    majFlt;
		const char *cause;
		char        mapName[SOFIA_PROF_NAME_LEN];
		char        slowestFile[SOFIA_PROF_NAME_LEN];
	} stalls[SOFIA_PROF_SNAPSHOT_STALLS];
	struct {
		int     frameNumber;
		float   durationMs;
		float   sizeKb;
		uint8_t fromPk3;
		char    filename[SOFIA_PROF_NAME_LEN];
	} fileEvents[SOFIA_PROF_SNAPSHOT_FILES];
} sofiaProfSnapshot_t;

#if USE_SOFIA_PROFILER
void Com_SofiaProfiler_Init( void );
void Com_SofiaProfiler_Shutdown( void );
qboolean Com_SofiaProfiler_IsEnabled( void );
int64_t Com_SofiaProfiler_NowNs( void );
void Com_SofiaProfiler_BeginFrame( void );
void Com_SofiaProfiler_EndFrame( int frameNumber );
void Com_SofiaProfiler_BeginZone( sofiaProfZone_t zone );
void Com_SofiaProfiler_EndZone( sofiaProfZone_t zone );
void Com_SofiaProfiler_RecordGpuNs( int64_t gpuNs );
void Com_SofiaProfiler_RecordStorageRead( uint32_t durationUs, uint32_t bytes, qboolean fromPk3, const char *filename );
void Com_SofiaProfiler_SetAudioDropCounter( uint64_t (*counter)(void) );
qboolean Com_SofiaProfiler_GetSnapshot( void *outSnap, int snapSize );

#define SOFIA_PROF_BEGIN( z ) Com_SofiaProfiler_BeginZone( z )
#define SOFIA_PROF_END( z ) Com_SofiaProfiler_EndZone( z )
#else
static inline void Com_SofiaProfiler_Init( void ) {}
static inline void Com_SofiaProfiler_Shutdown( void ) {}
static inline qboolean Com_SofiaProfiler_IsEnabled( void ) { return qfalse; }
static inline int64_t Com_SofiaProfiler_NowNs( void ) { return 0; }
static inline void Com_SofiaProfiler_BeginFrame( void ) {}
static inline void Com_SofiaProfiler_EndFrame( int frameNumber ) { (void)frameNumber; }
static inline void Com_SofiaProfiler_BeginZone( sofiaProfZone_t zone ) { (void)zone; }
static inline void Com_SofiaProfiler_EndZone( sofiaProfZone_t zone ) { (void)zone; }
static inline void Com_SofiaProfiler_RecordGpuNs( int64_t gpuNs ) { (void)gpuNs; }
static inline void Com_SofiaProfiler_RecordStorageRead( uint32_t durationUs, uint32_t bytes, qboolean fromPk3, const char *filename ) { (void)durationUs; (void)bytes; (void)fromPk3; (void)filename; }
static inline void Com_SofiaProfiler_SetAudioDropCounter( uint64_t (*counter)(void) ) { (void)counter; }
static inline qboolean Com_SofiaProfiler_GetSnapshot( void *outSnap, int snapSize ) { (void)outSnap; (void)snapSize; return qfalse; }

#define SOFIA_PROF_BEGIN( z ) ( (void)0 )
#define SOFIA_PROF_END( z ) ( (void)0 )
#endif

#ifdef __cplusplus
}
#endif

#endif /* COM_SOFIA_PROFILER_H */
