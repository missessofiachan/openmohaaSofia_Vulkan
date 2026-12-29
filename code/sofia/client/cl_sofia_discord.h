#ifndef CL_SOFIA_DISCORD_H
#define CL_SOFIA_DISCORD_H

#include "../sofia_config.h"

#ifdef __cplusplus
extern "C" {
#endif

#if USE_SOFIA_DISCORD
void CL_SofiaDiscordInit( void );
void CL_SofiaDiscordTick( void );
void CL_SofiaDiscordShutdown( void );
#else
static inline void CL_SofiaDiscordInit( void ) {}
static inline void CL_SofiaDiscordTick( void ) {}
static inline void CL_SofiaDiscordShutdown( void ) {}
#endif

#ifdef __cplusplus
}
#endif

#endif /* CL_SOFIA_DISCORD_H */
