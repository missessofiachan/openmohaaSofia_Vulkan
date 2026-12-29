#ifndef CVAR_SOFIA_MANIFEST_H
#define CVAR_SOFIA_MANIFEST_H

#include "../../qcommon/q_shared.h"
#include "../../qcommon/qcommon.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct {
    const char *name;
    const char *defaultValue;
    int         flags;
    const char *description;
} sofiaCvarEntry_t;

static const sofiaCvarEntry_t s_sofiaCvarManifest[] = {
    { "com_microFramePacing", "1", CVAR_ARCHIVE, "0/1: Microsecond hybrid frame pacing" },
    { "fs_pk3Cache",          "1", CVAR_ARCHIVE, "0/1: Disk cache (pk3cache.dat) for .pk3 central directories" },
    { "s_sofiaResampler",     "2", CVAR_ARCHIVE, "0-4: OpenAL Soft source resampler (0=default, 1=Linear, 2=Cubic, 3=BSinc12, 4=BSinc24)" },
    { "s_sofiaLoopPhaseLock", "1", CVAR_ARCHIVE, "0/1: Phase-lock OpenAL ambient loops on range/PVS re-entry" },
    { "s_sofiaHotplug",       "1", CVAR_ARCHIVE, "0/1: Auto-reopen OpenAL Soft device on disconnect/output switch" },
    { "s_sofiaLimiter",       "1", CVAR_ARCHIVE, "0/1: ALC_OUTPUT_LIMITER_SOFT soft output limiter" },
    { "cl_sofiaDiscordRPC",   "1", CVAR_ARCHIVE, "0/1: Off-thread Discord Rich Presence" },
    { "r_ext_texture_filter_anisotropic", "1", CVAR_ARCHIVE | CVAR_LATCH, "0/1: Enable anisotropic texture filtering" },
    { "r_ext_max_anisotropy", "16", CVAR_ARCHIVE | CVAR_LATCH, "1-16: Maximum anisotropic filtering level" },
    { "r_mipLodBias",         "-0.35", CVAR_ARCHIVE, "-2.0..2.0: Mipmap LOD bias for sharper textures" },
    { "r_ext_multisample",    "4", CVAR_ARCHIVE | CVAR_LATCH, "0/2/4/8: Hardware MSAA sample count" },
    { "r_alphaToCoverage",    "1", CVAR_ARCHIVE, "0/1: Alpha-to-coverage smoothing for foliage/fences under MSAA" },
    { "s_sofiaOcclusion",     "1", CVAR_ARCHIVE, "0/1: 5-ray OpenAL EFX low-pass occlusion" },
    { "s_sofiaOcclusionStrength", "0.25", CVAR_ARCHIVE, "0.0-1.5: Occlusion low-pass damping strength" },
    { "s_sofiaOcclusionDoors", "1", CVAR_ARCHIVE, "0/1: Trace dynamic doors in occlusion" },
    { "s_sofiaHRTF",          "1", CVAR_ARCHIVE, "0/1: OpenAL Soft HRTF binaural spatialization" },
    { "s_sofiaReverb",        "1", CVAR_ARCHIVE, "0/1: 14-ray geometry-driven EAXREVERB" },
    { "s_sofiaReverbStrength", "1.0", CVAR_ARCHIVE, "0.0-1.5: Reverb wet gain multiplier" },
    { "s_sofiaAirAbsorption", "1", CVAR_ARCHIVE, "0/1: Distance HF air absorption" },
    { "s_sofiaDiffraction",   "1", CVAR_ARCHIVE, "0/1: Virtual doorway/corner diffraction" },
    { "s_sofiaMicroVar",      "1", CVAR_ARCHIVE, "0/1: Anti-repetition pitch/gain micro-variation" },
    { "s_sofiaSourceRadius",  "1", CVAR_ARCHIVE, "0/1: Volumetric AL_SOFT_source_radius" },
    { "s_sofiaBlastDuck",     "1", CVAR_ARCHIVE, "0/1: Blast concussion ducking" },
};

static inline void Cvar_RegisterSofiaDefaults( void ) {
    size_t i;
    for ( i = 0; i < sizeof( s_sofiaCvarManifest ) / sizeof( s_sofiaCvarManifest[0] ); i++ ) {
        Cvar_Get( s_sofiaCvarManifest[i].name, s_sofiaCvarManifest[i].defaultValue, s_sofiaCvarManifest[i].flags );
    }
}

static inline void Cvar_WriteSofiaVariables( void ) {
    char         path[MAX_OSPATH];
    const char  *homePath = Cvar_VariableString( "fs_homeconfigpath" );
    if ( !homePath || !homePath[0] ) {
        homePath = Cvar_VariableString( "fs_homepath" );
    }
    FILE        *f;
    size_t       i;

    if ( !homePath || !homePath[0] ) {
        return;
    }

    Com_sprintf( path, sizeof( path ), "%s%c%s%csofia_cvars.cfg", homePath, PATH_SEP, BASEGAME, PATH_SEP );
    FS_CreatePath( path );
    f = fopen( path, "wb" );
    if ( !f ) {
        return;
    }

    fprintf( f, "// Sofia Edition — Shared Cross-Expansion CVars (main / mainta / maintt)\n" );
    for ( i = 0; i < sizeof( s_sofiaCvarManifest ) / sizeof( s_sofiaCvarManifest[0] ); i++ ) {
        const char *val = Cvar_VariableString( s_sofiaCvarManifest[i].name );
        fprintf( f, "seta %s \"%s\" // %s\n",
            s_sofiaCvarManifest[i].name,
            val ? val : s_sofiaCvarManifest[i].defaultValue,
            s_sofiaCvarManifest[i].description );
    }
    fclose( f );
}

#ifdef __cplusplus
}
#endif

#endif /* CVAR_SOFIA_MANIFEST_H */
