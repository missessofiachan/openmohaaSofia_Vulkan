#ifndef SND_SOFIA_WORKER_H
#define SND_SOFIA_WORKER_H

#include "../sofia_config.h"
#include "snd_sofia_worker_math.h"

#ifdef __cplusplus
extern "C" {
#endif

#if USE_SOFIA_AUDIO
void S_SofiaAcousticsWorker_Init( void );
void S_SofiaAcousticsWorker_Shutdown( void );
void S_SofiaAcousticsWorker_Pause( void );
void S_SofiaAcousticsWorker_Resume( void );
uint32_t S_SofiaAcousticsWorker_GetMapGen( void );
qboolean S_SofiaAcousticsWorker_TrySubmit( const sofiaAcousticJobPacket_t *job );
qboolean S_SofiaAcousticsWorker_TryConsume( sofiaAcousticResultPacket_t *outResult );
#else
static inline void S_SofiaAcousticsWorker_Init( void ) {}
static inline void S_SofiaAcousticsWorker_Shutdown( void ) {}
static inline void S_SofiaAcousticsWorker_Pause( void ) {}
static inline void S_SofiaAcousticsWorker_Resume( void ) {}
static inline uint32_t S_SofiaAcousticsWorker_GetMapGen( void ) { return 0; }
static inline qboolean S_SofiaAcousticsWorker_TrySubmit( const sofiaAcousticJobPacket_t *job ) { (void)job; return qfalse; }
static inline qboolean S_SofiaAcousticsWorker_TryConsume( sofiaAcousticResultPacket_t *outResult ) { (void)outResult; return qfalse; }
#endif

#ifdef __cplusplus
}
#endif

#endif /* SND_SOFIA_WORKER_H */
