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

#define DISCORD_APP_ID        "1587360674919751773"
#define DISCORD_OP_HANDSHAKE  0u
#define DISCORD_OP_FRAME      1u
#define DISCORD_OP_CLOSE      2u
#define RPC_SOCKET_TIMEOUT_MS 1500

static cvar_t *cl_sofiaDiscordRPC = NULL;
static cvar_t *cl_sofiaRpcState   = NULL;

static pthread_t       s_rpcThread;
static pthread_mutex_t s_rpcMutex = PTHREAD_MUTEX_INITIALIZER;
static qboolean        s_rpcThreadStarted = qfalse;
static volatile int    s_rpcStop = 0;
static int             s_rpcLastPollMs = 0;
static int64_t         s_rpcStartEpoch = 0;

static char s_pendingDetails[128] = "";
static char s_pendingState[128]   = "";
static int  s_pendingDirty        = 0;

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

static void SofiaDiscord_EscapeJson( const char *in, char *out, size_t outSize ) {
    size_t j = 0;
    if ( !out || outSize == 0 ) {
        return;
    }
    for ( ; in && *in && j + 2 < outSize; in++ ) {
        if ( *in == '"' || *in == '\\' ) {
            out[j++] = '\\';
        }
        out[j++] = *in;
    }
    out[j] = '\0';
}

static void *SofiaDiscord_Worker( void *arg ) {
    int  fd = -1;
    char lastDetails[128] = "";
    char lastState[128]   = "";
    (void)arg;

    while ( !s_rpcStop ) {
        char details[128];
        char state[128];
        int  dirty = 0;

        pthread_mutex_lock( &s_rpcMutex );
        if ( s_pendingDirty ) {
            Q_strncpyz( details, s_pendingDetails, sizeof( details ) );
            Q_strncpyz( state, s_pendingState, sizeof( state ) );
            s_pendingDirty = 0;
            dirty = 1;
        }
        pthread_mutex_unlock( &s_rpcMutex );

        if ( fd < 0 ) {
            fd = SofiaDiscord_ConnectIPC();
            if ( fd >= 0 ) {
                dirty = 1;
                Q_strncpyz( details, lastDetails[0] ? lastDetails : "MOHAA: Allied Assault", sizeof( details ) );
                Q_strncpyz( state, lastState[0] ? lastState : "Main Menu", sizeof( state ) );
            }
        }

        if ( fd >= 0 && dirty ) {
            char escDet[256], escSt[256], payload[1024];
            SofiaDiscord_EscapeJson( details, escDet, sizeof( escDet ) );
            SofiaDiscord_EscapeJson( state, escSt, sizeof( escSt ) );
            snprintf( payload, sizeof( payload ),
                "{\"cmd\":\"SET_ACTIVITY\",\"args\":{\"pid\":%d,\"activity\":{\"details\":\"%s\",\"state\":\"%s\",\"timestamps\":{\"start\":%lld}}},\"nonce\":\"1\"}",
                (int)getpid(), escDet, escSt, (long long)s_rpcStartEpoch );
            if ( SofiaDiscord_WriteFrame( fd, DISCORD_OP_FRAME, payload ) != 0 ) {
                close( fd );
                fd = -1;
            } else {
                Q_strncpyz( lastDetails, details, sizeof( lastDetails ) );
                Q_strncpyz( lastState, state, sizeof( lastState ) );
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
    cl_sofiaDiscordRPC = Cvar_Get( "cl_sofiaDiscordRPC", "1", CVAR_ARCHIVE );
    cl_sofiaRpcState   = Cvar_Get( "cl_sofiaRpcState", "MENU", CVAR_ROM );
    s_rpcStartEpoch    = (int64_t)time( NULL );

    if ( !s_rpcThreadStarted ) {
        s_rpcStop = 0;
        if ( pthread_create( &s_rpcThread, NULL, SofiaDiscord_Worker, NULL ) == 0 ) {
            s_rpcThreadStarted = qtrue;
        }
    }
}

extern "C" void CL_SofiaDiscordTick( void ) {
    int now;
    if ( !cl_sofiaDiscordRPC || !cl_sofiaDiscordRPC->integer ) {
        return;
    }
    now = Sys_Milliseconds();
    if ( now - s_rpcLastPollMs < 1000 ) {
        return;
    }
    s_rpcLastPollMs = now;

    int         targetGame = Cvar_VariableIntegerValue( "com_target_game" );
    const char *gameTitle  = SofiaDiscord_FormatGameTitle( targetGame );
    char        details[128];
    char        state[128];

    if ( clc.state == CA_ACTIVE ) {
        const char *mapRaw   = Cvar_VariableString( "mapname" );
        const char *mapTitle = SofiaDiscord_LookupMapTitle( mapRaw );
        const char *diff     = SofiaDiscord_FormatDifficulty( Cvar_VariableIntegerValue( "skill" ) );
        int         hp       = cl.snap.ps.stats[STAT_HEALTH];
        if ( hp < 0 ) hp = 0;

        Com_sprintf( details, sizeof( details ), "%s — %s", gameTitle, mapTitle );
        Com_sprintf( state, sizeof( state ), "%s · %d%% HP", diff, hp );
    } else {
        Q_strncpyz( details, gameTitle, sizeof( details ) );
        Q_strncpyz( state, "Main Menu", sizeof( state ) );
    }

    if ( cl_sofiaRpcState ) {
        Cvar_Set( "cl_sofiaRpcState", va( "%s | %s", details, state ) );
    }

    pthread_mutex_lock( &s_rpcMutex );
    if ( strcmp( s_pendingDetails, details ) != 0 || strcmp( s_pendingState, state ) != 0 ) {
        Q_strncpyz( s_pendingDetails, details, sizeof( s_pendingDetails ) );
        Q_strncpyz( s_pendingState, state, sizeof( s_pendingState ) );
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
