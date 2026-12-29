#include "../sofia_config.h"
#if USE_SOFIA_DISCORD

#include "../../client/client.h"
#include "cl_sofia_discord.h"
#include "cl_sofia_discord_tables_mohaa.h"

#ifndef _WIN32
#include <errno.h>
#include <pthread.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <sys/time.h>
#include <sys/un.h>
#include <time.h>
#include <unistd.h>

#define DISCORD_APP_ID           "1587360674919751773"
#define DISCORD_OP_HANDSHAKE     0u
#define DISCORD_OP_FRAME         1u
#define DISCORD_OP_CLOSE         2u
#define RPC_SOCKET_TIMEOUT_MS    1500
#define RPC_MIN_SEND_INTERVAL_MS 4000

static cvar_t *cl_sofiaDiscordRPC        = NULL;
static cvar_t *cl_sofiaDiscordEmojis     = NULL;
static cvar_t *cl_sofiaDiscordTimerMode  = NULL;
static cvar_t *cl_sofiaDiscordShowServer     = NULL;
static cvar_t *cl_sofiaDiscordHistoricalNo4T = NULL;
static cvar_t *cl_sofiaRpcState          = NULL;

static pthread_t       s_rpcThread;
static pthread_mutex_t s_rpcMutex = PTHREAD_MUTEX_INITIALIZER;
static qboolean        s_rpcThreadStarted = qfalse;
static volatile int    s_rpcStop = 0;
static int             s_rpcLastPollMs = 0;

static int64_t s_sessionStartEpoch = 0;
static int64_t s_matchStartEpoch   = 0;
static char    s_lastMapNorm[64]   = "";
static int     s_lastConnState     = -1;

static sofiaDiscordSnapshot_t s_pendingSnap;
static int64_t                s_pendingEpoch = 0;
static int                    s_pendingDirty = 0;

static int64_t SofiaDiscord_MonotonicMs( void ) {
    struct timespec ts;
    clock_gettime( CLOCK_MONOTONIC, &ts );
    return (int64_t)ts.tv_sec * 1000LL + (int64_t)( ts.tv_nsec / 1000000LL );
}

static int SofiaDiscord_WriteFrame( int fd, uint32_t opcode, const char *json ) {
    uint32_t len = (uint32_t)strlen( json );
    uint8_t  hdr[8];
    hdr[0] = (uint8_t)( opcode & 0xFF );
    hdr[1] = (uint8_t)( ( opcode >> 8 ) & 0xFF );
    hdr[2] = (uint8_t)( ( opcode >> 16 ) & 0xFF );
    hdr[3] = (uint8_t)( ( opcode >> 24 ) & 0xFF );
    hdr[4] = (uint8_t)( len & 0xFF );
    hdr[5] = (uint8_t)( ( len >> 8 ) & 0xFF );
    hdr[6] = (uint8_t)( ( len >> 16 ) & 0xFF );
    hdr[7] = (uint8_t)( ( len >> 24 ) & 0xFF );

    if ( send( fd, hdr, 8, MSG_NOSIGNAL ) != 8 ) {
        return -1;
    }
    if ( len > 0 && send( fd, json, len, MSG_NOSIGNAL ) != (ssize_t)len ) {
        return -1;
    }
    return 0;
}

static int SofiaDiscord_ConnectIPC( void ) {
    const char *runtimeDir = getenv( "XDG_RUNTIME_DIR" );
    const char *tmpDir     = runtimeDir && runtimeDir[0] ? runtimeDir : "/tmp";
    int         i;

    for ( i = 0; i < 10; i++ ) {
        struct sockaddr_un addr;
        struct timeval     tv;
        int                fd = socket( AF_UNIX, SOCK_STREAM | SOCK_CLOEXEC, 0 );
        if ( fd < 0 ) {
            continue;
        }
        tv.tv_sec  = RPC_SOCKET_TIMEOUT_MS / 1000;
        tv.tv_usec = ( RPC_SOCKET_TIMEOUT_MS % 1000 ) * 1000;
        setsockopt( fd, SOL_SOCKET, SO_RCVTIMEO, &tv, sizeof( tv ) );
        setsockopt( fd, SOL_SOCKET, SO_SNDTIMEO, &tv, sizeof( tv ) );

        memset( &addr, 0, sizeof( addr ) );
        addr.sun_family = AF_UNIX;
        snprintf( addr.sun_path, sizeof( addr.sun_path ), "%s/discord-ipc-%d", tmpDir, i );

        if ( connect( fd, (struct sockaddr *)&addr, sizeof( addr ) ) == 0 ) {
            char handshake[128];
            char rxBuf[512];
            snprintf( handshake, sizeof( handshake ), "{\"v\":1,\"client_id\":\"%s\"}", DISCORD_APP_ID );
            if ( SofiaDiscord_WriteFrame( fd, DISCORD_OP_HANDSHAKE, handshake ) == 0 ) {
                recv( fd, rxBuf, sizeof( rxBuf ), 0 );
                return fd;
            }
        }
        close( fd );
    }
    return -1;
}

static void *SofiaDiscord_Worker( void *arg ) {
    int                    fd = -1;
    sofiaDiscordSnapshot_t curSnap;
    int64_t                curEpoch = 0;
    int                    hasSnap = 0;
    sofiaDiscordPresence_t lastSent;
    int64_t                lastSentEpoch = -1;
    int64_t                lastSendMs    = 0;
    int                    haveLastSent  = 0;
    (void)arg;

    memset( &curSnap, 0, sizeof( curSnap ) );
    memset( &lastSent, 0, sizeof( lastSent ) );

    while ( !s_rpcStop ) {
        pthread_mutex_lock( &s_rpcMutex );
        if ( s_pendingDirty ) {
            curSnap        = s_pendingSnap;
            curEpoch       = s_pendingEpoch;
            s_pendingDirty = 0;
            hasSnap        = 1;
        }
        pthread_mutex_unlock( &s_rpcMutex );

        if ( fd < 0 ) {
            fd = SofiaDiscord_ConnectIPC();
            if ( fd >= 0 ) {
                haveLastSent = 0;
            }
        }

        if ( fd >= 0 && hasSnap ) {
            sofiaDiscordPresence_t pres;
            int64_t                nowMs = SofiaDiscord_MonotonicMs();
            int                    changed;

            SofiaDiscord_FormatPresence( &curSnap, &pres );
            changed = !haveLastSent || curEpoch != lastSentEpoch ||
                      memcmp( &pres, &lastSent, sizeof( pres ) ) != 0;

            if ( changed && ( !haveLastSent || ( nowMs - lastSendMs ) >= RPC_MIN_SEND_INTERVAL_MS ) ) {
                char payload[2048];
                if ( SofiaDiscord_BuildPayload( &pres, (int)getpid(), curEpoch, payload, sizeof( payload ) ) > 0 ) {
                    if ( SofiaDiscord_WriteFrame( fd, DISCORD_OP_FRAME, payload ) != 0 ) {
                        close( fd );
                        fd = -1;
                    } else {
                        lastSent      = pres;
                        lastSentEpoch = curEpoch;
                        lastSendMs    = nowMs;
                        haveLastSent  = 1;
                    }
                }
            }
        }

        usleep( 500000 );
    }

    if ( fd >= 0 ) {
        SofiaDiscord_WriteFrame( fd, DISCORD_OP_CLOSE, "{}" );
        close( fd );
    }
    return NULL;
}

extern "C" void CL_SofiaDiscordInit( void ) {
    cl_sofiaDiscordRPC        = Cvar_Get( "cl_sofiaDiscordRPC", "1", CVAR_ARCHIVE );
    cl_sofiaDiscordEmojis     = Cvar_Get( "cl_sofiaDiscordEmojis", "1", CVAR_ARCHIVE );
    cl_sofiaDiscordTimerMode  = Cvar_Get( "cl_sofiaDiscordTimerMode", "1", CVAR_ARCHIVE );
    cl_sofiaDiscordShowServer     = Cvar_Get( "cl_sofiaDiscordShowServer", "1", CVAR_ARCHIVE );
    cl_sofiaDiscordHistoricalNo4T = Cvar_Get( "cl_sofiaDiscordHistoricalNo4T", "1", CVAR_ARCHIVE );
    cl_sofiaRpcState          = Cvar_Get( "cl_sofiaRpcState", "MENU", CVAR_ROM );

    s_sessionStartEpoch = (int64_t)time( NULL );
    s_matchStartEpoch   = s_sessionStartEpoch;
    s_lastMapNorm[0]    = '\0';
    s_lastConnState     = -1;

    if ( !s_rpcThreadStarted ) {
        s_rpcStop = 0;
        if ( pthread_create( &s_rpcThread, NULL, SofiaDiscord_Worker, NULL ) == 0 ) {
            s_rpcThreadStarted = qtrue;
        }
    }
}

extern "C" void CL_SofiaDiscordTick( void ) {
    int                    now;
    sofiaDiscordSnapshot_t snap;
    char                   mapNorm[64];
    int64_t                epoch;
    int                    i;

    if ( !cl_sofiaDiscordRPC || !cl_sofiaDiscordRPC->integer ) {
        return;
    }
    now = Sys_Milliseconds();
    if ( now - s_rpcLastPollMs < 1000 ) {
        return;
    }
    s_rpcLastPollMs = now;

    memset( &snap, 0, sizeof( snap ) );
    snap.target_game = Cvar_VariableIntegerValue( "com_target_game" );
    snap.gametype    = Cvar_VariableIntegerValue( "g_gametype" );
    snap.skill       = Cvar_VariableIntegerValue( "skill" );
    snap.use_emojis  = ( cl_sofiaDiscordEmojis && cl_sofiaDiscordEmojis->integer ) ? 1 : 0;
    snap.show_server     = ( cl_sofiaDiscordShowServer && cl_sofiaDiscordShowServer->integer ) ? 1 : 0;
    snap.historical_no4t = ( cl_sofiaDiscordHistoricalNo4T && cl_sofiaDiscordHistoricalNo4T->integer ) ? 1 : 0;
    snap.is_paused   = Cvar_VariableIntegerValue( "cl_paused" ) ? 1 : 0;
    snap.max_clients = Cvar_VariableIntegerValue( "sv_maxclients" );

    SofiaDiscord_CopyStr( snap.mapname, sizeof( snap.mapname ), Cvar_VariableString( "mapname" ) );
    SofiaDiscord_CopyStr( snap.hostname, sizeof( snap.hostname ), Cvar_VariableString( "sv_hostname" ) );

    if ( clc.state == CA_ACTIVE ) {
        snap.conn_state     = 2;
        snap.health         = cl.snap.ps.stats[STAT_HEALTH];
        snap.vehicle_health = cl.snap.ps.stats[STAT_VEHICLE_HEALTH];
        snap.team           = cl.snap.ps.stats[STAT_TEAM];
        snap.kills          = cl.snap.ps.stats[STAT_KILLS];
        snap.is_dead        = ( cl.snap.ps.pm_type == PM_DEAD ) ? 1 : 0;
        snap.is_spectating  = ( cl.snap.ps.pm_flags & ( PMF_SPECTATING | PMF_SPECTATE_FOLLOW ) ) ? 1 : 0;
        snap.is_turret      = ( cl.snap.ps.pm_flags & PMF_TURRET ) ? 1 : 0;
        snap.is_vehicle     = ( snap.vehicle_health > 0 ) ? 1 : 0;

        {
            const char *msg = CL_ConfigString( CS_MESSAGE );
            if ( msg && msg[0] ) {
                SofiaDiscord_CopyStr( snap.world_message, sizeof( snap.world_message ), msg );
            }
        }
        {
            int wpnIdx = cl.snap.ps.activeItems[ITEM_WEAPON];
            if ( wpnIdx > 0 ) {
                const char *wpn = CL_ConfigString( CS_WEAPONS + wpnIdx );
                if ( wpn && wpn[0] ) {
                    SofiaDiscord_CopyStr( snap.weapon_raw, sizeof( snap.weapon_raw ), wpn );
                }
            }
        }
        if ( snap.gametype > 0 ) {
            int count = 0;
            for ( i = 0; i < MAX_CLIENTS; i++ ) {
                const char *cs = CL_ConfigString( CS_PLAYERS + i );
                if ( cs && cs[0] ) {
                    count++;
                }
            }
            snap.player_count = count;
        }
    } else if ( clc.state == CA_LOADING || clc.state == CA_PRIMED ) {
        snap.conn_state = 1;
    } else {
        snap.conn_state = 0;
    }

    SofiaDiscord_NormalizeMapName( snap.mapname, mapNorm, sizeof( mapNorm ) );
    if ( snap.conn_state != s_lastConnState ||
         ( snap.conn_state > 0 && strcmp( mapNorm, s_lastMapNorm ) != 0 ) ) {
        s_matchStartEpoch = (int64_t)time( NULL );
        s_lastConnState   = snap.conn_state;
        SofiaDiscord_CopyStr( s_lastMapNorm, sizeof( s_lastMapNorm ), mapNorm );
    }

    epoch = ( cl_sofiaDiscordTimerMode && cl_sofiaDiscordTimerMode->integer == 0 )
                ? s_sessionStartEpoch
                : s_matchStartEpoch;

    if ( cl_sofiaRpcState ) {
        sofiaDiscordPresence_t pres;
        SofiaDiscord_FormatPresence( &snap, &pres );
        Cvar_Set( "cl_sofiaRpcState", va( "%s | %s", pres.details, pres.state ) );
    }

    pthread_mutex_lock( &s_rpcMutex );
    if ( memcmp( &s_pendingSnap, &snap, sizeof( snap ) ) != 0 || s_pendingEpoch != epoch ) {
        s_pendingSnap  = snap;
        s_pendingEpoch = epoch;
        s_pendingDirty = 1;
    }
    pthread_mutex_unlock( &s_rpcMutex );
}

extern "C" void CL_SofiaDiscordShutdown( void ) {
    if ( s_rpcThreadStarted ) {
        s_rpcStop = 1;
        pthread_join( s_rpcThread, NULL );
        s_rpcThreadStarted = qfalse;
    }
}
#else
extern "C" void CL_SofiaDiscordInit( void ) {}
extern "C" void CL_SofiaDiscordTick( void ) {}
extern "C" void CL_SofiaDiscordShutdown( void ) {}
#endif

#endif /* USE_SOFIA_DISCORD */
