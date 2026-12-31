#ifndef COM_SOFIA_PROFILER_H
#define COM_SOFIA_PROFILER_H

#include "../sofia_config.h"
#include "../../qcommon/q_shared.h"
#include "com_sofia_profiler_math.h"

#ifdef __cplusplus
extern "C" {
#endif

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

#define SOFIA_PROF_BEGIN( z ) ( (void)0 )
#define SOFIA_PROF_END( z ) ( (void)0 )
#endif

#ifdef __cplusplus
}
#endif

#endif /* COM_SOFIA_PROFILER_H */
