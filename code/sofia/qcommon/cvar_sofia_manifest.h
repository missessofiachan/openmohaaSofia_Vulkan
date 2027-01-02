#ifndef CVAR_SOFIA_MANIFEST_H
#define CVAR_SOFIA_MANIFEST_H

#include "../sofia_config.h"
#include "../../qcommon/q_shared.h"
#include "../../qcommon/qcommon.h"
#include "../game/g_sofia_health.h"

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
    { "cl_renderer",          "vulkan", CVAR_ARCHIVE | CVAR_LATCH, "Renderer backend (vulkan / opengl1)" },
#if USE_SOFIA_QOL
    { "com_microFramePacing", "1", CVAR_ARCHIVE, "0/1: Microsecond hybrid frame pacing" },
    { "com_maxfps",           "85", CVAR_ARCHIVE, "0=uncapped, 1-1000: FPS limit (e.g. 142 for 144Hz G-Sync)" },
#endif
#if USE_SOFIA_PROFILER
    { "sofia_profiler",       "1", CVAR_ARCHIVE, "0/1: Lightweight frame/GPU/stall profiler (sofia_prof, sofia_stalls, sofia_prof_dump)" },
    { "sofia_profiler_stall_ms", "16.6", CVAR_ARCHIVE, "Frame time threshold in ms to record a stall" },
    { "sofia_profiler_stall_log", "0", CVAR_ARCHIVE, "0/1: Print stall lines to console in real time" },
    { "sofia_profiler_log",   "1", CVAR_ARCHIVE, "0/1: Write periodic summaries and stalls to sofia_perf.log" },
#endif
#if USE_SOFIA_PK3CACHE
    { "fs_pk3Cache",          "1", CVAR_ARCHIVE, "0/1: Disk cache (pk3cache.dat) for .pk3 central directories" },
#endif
#if USE_SOFIA_AUDIO
    { "s_sofiaResampler",     "2", CVAR_ARCHIVE, "0-4: OpenAL Soft source resampler (0=default, 1=Linear, 2=Cubic, 3=BSinc12, 4=BSinc24)" },
    { "s_sofiaLoopPhaseLock", "1", CVAR_ARCHIVE, "0/1: Phase-lock OpenAL ambient loops on range/PVS re-entry" },
    { "s_sofiaHotplug",       "1", CVAR_ARCHIVE, "0/1: Auto-reopen OpenAL Soft device on disconnect/output switch" },
    { "s_sofiaLimiter",       "1", CVAR_ARCHIVE, "0/1: ALC_OUTPUT_LIMITER_SOFT soft output limiter" },
    { "s_sofiaOcclusion",     "1", CVAR_ARCHIVE, "0/1: 5-ray OpenAL EFX low-pass occlusion" },
    { "s_sofiaOcclusionStrength", "0.25", CVAR_ARCHIVE, "0.0-1.5: Occlusion low-pass damping strength" },
    { "s_sofiaOcclusionDoors", "1", CVAR_ARCHIVE, "0/1: Trace dynamic doors in occlusion" },
    { "s_sofiaOcclusionDebug", "0", CVAR_ARCHIVE, "0/1: Print occlusion diagnostics" },
    { "s_sofiaHRTF",          "1", CVAR_ARCHIVE, "0/1: OpenAL Soft HRTF binaural spatialization" },
    { "s_sofiaReverb",        "1", CVAR_ARCHIVE, "0/1: 14-ray geometry-driven EAXREVERB" },
    { "s_sofiaReverbStrength", "1.0", CVAR_ARCHIVE, "0.0-1.5: Reverb wet gain multiplier" },
    { "s_sofiaReverbDebug",   "0", CVAR_ARCHIVE, "0/1: Print reverb diagnostics" },
    { "s_sofiaAirAbsorption", "1", CVAR_ARCHIVE, "0/1: Distance HF air absorption" },
    { "s_sofiaDiffraction",   "1", CVAR_ARCHIVE, "0/1: Virtual doorway/corner diffraction" },
    { "s_sofiaMicroVar",      "1", CVAR_ARCHIVE, "0/1: Anti-repetition pitch/gain micro-variation" },
    { "s_sofiaSourceRadius",  "1", CVAR_ARCHIVE, "0/1: Volumetric AL_SOFT_source_radius" },
    { "s_sofiaBlastDuck",     "1", CVAR_ARCHIVE, "0/1: Blast concussion ducking" },
    { "s_sofiaVoiceClarity",  "0", CVAR_ARCHIVE, "0/1: Modest dialogue volume boost after combat sounds" },
    { "s_sofiaTinnitus",      "0", CVAR_ARCHIVE, "0/1: Brief high-frequency muffling after close explosions" },
#endif
#if USE_SOFIA_DISCORD
    { "cl_sofiaDiscordRPC",   "1", CVAR_ARCHIVE, "0/1: Off-thread Discord Rich Presence" },
    { "cl_sofiaDiscordEmojis", "1", CVAR_ARCHIVE, "0/1: Enable curated Unicode emojis in Discord Rich Presence" },
    { "cl_sofiaDiscordTimerMode", "1", CVAR_ARCHIVE, "0=session elapsed timer, 1=reset timer per map/match" },
    { "cl_sofiaDiscordShowServer", "1", CVAR_ARCHIVE, "0/1: Show sanitized MP server hostname in Discord Rich Presence" },
#endif
    { "r_ext_texture_filter_anisotropic", "1", CVAR_ARCHIVE | CVAR_LATCH, "0/1: Enable anisotropic texture filtering" },
    { "r_ext_max_anisotropy", "16", CVAR_ARCHIVE | CVAR_LATCH, "1-16: Maximum anisotropic filtering level" },
    { "r_mipLodBias",         "-0.35", CVAR_ARCHIVE, "-2.0..2.0: Mipmap LOD bias for sharper textures" },
    { "r_ext_multisample",    "0", CVAR_ARCHIVE | CVAR_LATCH, "0/2/4/8: Hardware MSAA sample count (default 0; TODO: fix MSAA+A2C)" },
    { "r_alphaToCoverage",    "0", CVAR_ARCHIVE, "0/1: Alpha-to-coverage smoothing for foliage/fences under MSAA (default 0)" },
    { "r_sofiaRenderScale",   "1.0", CVAR_ARCHIVE, "0.5-2.0: Vulkan internal 3D render scale (supersampling/downsampling)" },
    { "r_sofiaViewmodelFov",  "0", CVAR_ARCHIVE, "0=match world FOV, 50-115: Independent Vulkan viewmodel FOV" },
    { "r_sofiaViewDistScale", "1.25", CVAR_ARCHIVE, "1.0-8.0: Vulkan outdoor fog/view-distance multiplier (1.0=vanilla)" },
    { "r_sofiaPopInFix",      "1", CVAR_ARCHIVE, "0/1: Pad farplane culling past fog and relax terrain/model LOD pop-in" },
    { "r_sofiaNoVis",         "-1", CVAR_ARCHIVE, "-1/0/1: Bypass BSP PVS leaf culling (-1=auto at >=2.0x, 0=off, 1=on)" },
    { "r_sofiaSoftParticles", "1", CVAR_ARCHIVE, "0/1: Vulkan depth-aware soft particles (smooth fade against world/models)" },
    { "r_sofiaSoftParticleRange", "24.0", CVAR_ARCHIVE, "4.0-128.0: Soft particle linear depth fade distance in world units" },
    { "r_hdr",                "1", CVAR_ARCHIVE, "0/1: Vulkan 16-bit HDR offscreen scene target with 8-bit dithering" },
#if USE_SOFIA_BLOOD
    { "cg_sofiaBlood",        "1", CVAR_ARCHIVE, "0/1: Blood splatter decals on walls and floors from flesh impacts" },
    { "cg_sofiaBloodScale",   "1.0", CVAR_ARCHIVE, "0.25-3.0: Blood splatter decal size multiplier" },
    { "cg_sofiaBloodTime",    "120", CVAR_ARCHIVE, "0=infinite (stay until pool eviction), >0=exact lifetime in seconds" },
    { "cg_sofiaBloodLens",    "1", CVAR_ARCHIVE, "0/1: Restrained CQB peripheral camera-lens blood flecks" },
    { "cg_sofiaBloodLensTime", "1.8", CVAR_ARCHIVE, "0.4-6.0: Camera-lens blood fleck fade duration in seconds" },
    { "cg_sofiaBloodFootprints", "1", CVAR_ARCHIVE, "0/1: Restrained WWII blood footprints when stepping in fresh corpse blood pools" },
    { "cg_sofiaBloodPoolChance", "2.0", CVAR_ARCHIVE, "0.0-2.0: Corpse blood pool spawn probability multiplier (0=off, 2.0=always)" },
    { "cg_sofiaBloodDecalChance", "2.0", CVAR_ARCHIVE, "0.0-2.0: Wall/floor blood decal spawn probability multiplier (0=off, 2.0=always)" },
    { "cg_sofiaObjectiveOverlay", "1", CVAR_ARCHIVE, "0/1: World-space objective markers using exact HUD objective names" },
    { "cg_sofiaNavOverlay",       "1", CVAR_ARCHIVE, "0/1: World-space ENTRY/EXIT navigation markers" },
    { "cg_sofiaOverlayMaxDist",   "200.0", CVAR_ARCHIVE, "Max distance in meters for overlay markers (0=unlimited)" },
    { "cg_sofiaOverlayScale",     "1.0", CVAR_ARCHIVE, "0.5-2.5: World-space overlay scale multiplier" },
    { "cg_sofiaOverlayAlpha",     "0.85", CVAR_ARCHIVE, "0.1-1.5: World-space overlay alpha multiplier" },
    { "cg_sofiaOverlayFocusOnly", "0", CVAR_ARCHIVE, "0/1: Show label pill only for the marker nearest crosshair" },
    { "cg_sofiaOverlayShowDist",  "1", CVAR_ARCHIVE, "0/1: Show distance in meters on overlay labels" },
    { "cg_sofiaOverlayOffscreen", "1", CVAR_ARCHIVE, "0/1: Clamp offscreen marker dots to screen edges" },
    { "cg_sofiaOverlayLOS",       "0", CVAR_ARCHIVE, "0/1: Hide overlay markers occluded by solid world geometry" },
#endif
#if USE_SOFIA_BALLISTICS
    { "cg_sofiaCrosshairSpread", "1", CVAR_ARCHIVE, "0/1: Dynamic tactical crosshair showing real-time ballistic spread and bloom" },
    { "cg_sofiaCrosshairColor",  "1", CVAR_ARCHIVE, "0/1: Color dynamic crosshair green on friendly and red on enemy (0=neutral)" },
    { "g_sofiaBallistics",    "1", CVAR_ARCHIVE, "0/1: Non-hitscan realistic ballistics for players, AI, and turrets" },
    { "g_sofiaBallisticsPlayer", "1", CVAR_ARCHIVE, "0/1: Enable non-hitscan ballistics for player and player-operated turrets" },
    { "g_sofiaBallisticsAI",  "1", CVAR_ARCHIVE, "0/1: Enable non-hitscan ballistics for AI/NPCs and AI-operated turrets" },
    { "g_sofiaBallisticsBloom", "1", CVAR_ARCHIVE, "0/1: Dynamic movement, stance, ADS, and sustained-fire bloom" },
    { "g_sofiaBallisticsPenetration", "1", CVAR_ARCHIVE, "0/1: Surface-aware material penetration and shallow-angle ricochet" },
    { "g_sofiaBallisticsTracers", "1", CVAR_ARCHIVE, "0/1: Physical bullet flight tracer streaks" },
#endif
    { "g_sofiaHealthSP", "1", CVAR_ARCHIVE, "0/1: Enable Sofia health features in single-player" },
    { "g_sofiaHealthMP", "1", CVAR_ARCHIVE, "0/1: Enable Sofia health features in multiplayer" },
    { "g_sofiaHealthRegen", "0", CVAR_ARCHIVE, "0=off, 1=full health regeneration, 2=20-percent segments (players only)" },
    { "g_sofiaOverheal", "0", CVAR_ARCHIVE, "0/1: Health pickups allow up to 200% health, decaying toward normal" },
    { "g_sofiaHealthDelay", "2.5", CVAR_ARCHIVE, "0-30: Seconds after damage before regeneration" },
    { "g_sofiaHealthCap", "100", CVAR_ARCHIVE, "1-100: Full-mode regeneration cap as percent of maximum health" },
    { "g_sofiaHealthSegment", "20", CVAR_ARCHIVE, "1-100: Segment size as percent of maximum health" },
    { "g_sofiaHealthRate", "0", CVAR_ARCHIVE, "0=tiered rate; 1-100=percent of maximum health per second" },
    { "g_sofiaHealthOnlyStill", "0", CVAR_ARCHIVE, "0/1: Regenerate only while standing still" },
    { "g_sofiaHealthStillMult", "1", CVAR_ARCHIVE, "0-5: Regeneration multiplier while standing still" },
    { "g_sofiaHealthCrouchMult", "1", CVAR_ARCHIVE, "0-5: Regeneration multiplier while crouched or prone" },
    { "g_sofiaHealthSound", "0", CVAR_ARCHIVE, "0/1: Play a local sound on regeneration" },
    { "g_sofiaHealthVisual", "0", CVAR_ARCHIVE, "0/1: Show a brief green screen tint on regeneration" },
    { "g_sofiaOverhealDecay", "-1", CVAR_ARCHIVE, "-1=follow overheal pickups, 0=off, 1=decay independently" },
    { "g_sofiaOverhealDecayRate", "1", CVAR_ARCHIVE, "0-100: Percent of maximum health lost per decay tick" },
    { "g_sofiaOverhealDecayInterval", "1", CVAR_ARCHIVE, "0.1-60: Seconds between overheal decay ticks" },
#if USE_SOFIA_AI
    { "g_sofiaAiMP", "1", CVAR_ARCHIVE, "0/1: Enable Sofia AI for multiplayer bots" },
    { "g_sofiaAiSP", "1", CVAR_ARCHIVE, "0/1: Enable Sofia AI for single-player actors" },
    { "g_sofiaAiAim", "1", CVAR_ARCHIVE, "0/1: Enable Sofia AI aiming" },
    { "g_sofiaAiPerception", "1", CVAR_ARCHIVE, "0/1: Enable Sofia AI perception and memory" },
    { "g_sofiaAiTactics", "1", CVAR_ARCHIVE, "0/1: Enable Sofia AI combat tactics" },
    { "g_sofiaAiStuck", "1", CVAR_ARCHIVE, "0/1: Enable Sofia AI stuck recovery" },
    { "g_sofiaAiSquad", "1", CVAR_ARCHIVE, "0/1: Enable Sofia AI squad coordination" },
    { "g_sofiaAiReactionMs", "220", CVAR_ARCHIVE, "Base sight reaction delay in milliseconds" },
    { "g_sofiaAiMemoryMs", "4500", CVAR_ARCHIVE, "Target memory duration in milliseconds" },
    { "g_sofiaAiSuppression", "1", CVAR_ARCHIVE, "0/1: Enable Sofia AI suppression" },
    { "g_sofiaAiGrenadeFlush", "1", CVAR_ARCHIVE, "0/1: Enable Sofia AI grenade coordination" },
    { "g_sofiaAiBallisticLead", "1", CVAR_ARCHIVE, "0/1: Enable Sofia AI ballistic lead" },
    { "g_sofiaAiDebug", "0", CVAR_ARCHIVE, "0/1: Enable Sofia AI debug output" },
    { "g_sofiaAiHardcore", "0", CVAR_ARCHIVE, "0-4: Sofia AI difficulty/hardcore scaling profile" },
    { "g_sofiaDynamicScripting", "1", CVAR_ARCHIVE, "0/1: Enable adaptive AI playbook weighting" },
    { "g_sofiaDirector", "1", CVAR_ARCHIVE, "0/1: Enable AI Director combat pacing state machine" },
    { "g_sofiaMorale", "1", CVAR_ARCHIVE, "0/1: Enable AI morale, shock, and casualty reactions" },
    { "g_sofiaRoomPlanner", "1", CVAR_ARCHIVE, "0/1: Enable doorway/portal graph tactical room planner" },
    { "g_sofiaAiTelemetry", "0", CVAR_ARCHIVE, "0/1: Enable AI telemetry ring buffer and periodic JSONL snapshots" },
#endif
#if USE_SOFIA_STEALTH
    { "g_sofiaStealth", "1", CVAR_ARCHIVE, "0/1: Enable Sofia stealth vision, suspicion, and acoustic hearing" },
#endif
    { "g_airespawn", "0", CVAR_ARCHIVE, "0=off, 1=respawn once, N>0=respawn N times, -1=infinite" },
    { "g_airespawn_time", "15", CVAR_ARCHIVE, "Respawn delay in seconds (<=0 uses difficulty default: 25/20/15s)" },
    { "g_reinforce_mult", "1", CVAR_ARCHIVE, "Enemy spawn multiplier (1=normal, 2=double, 3=triple, max +6 clones)" },
    { "g_sofiaSprint", "1", CVAR_ARCHIVE, "0/1: Enable Sofia sprint and stamina (replaces vanilla auto-sprint)" },
    { "g_sofiaSprintMult", "1.4", CVAR_ARCHIVE, "Speed multiplier while sprinting" },
    { "g_sofiaStaminaMax", "20", CVAR_ARCHIVE, "Maximum stamina pool in seconds" },
    { "g_sofiaStaminaDrain", "1.0", CVAR_ARCHIVE, "Stamina seconds drained per second of sprinting" },
    { "g_sofiaStaminaRegen", "0.5", CVAR_ARCHIVE, "Stamina seconds regained per second when not sprinting (1.5x still/crouch)" },
    { "g_sofiaStaminaJumpCost", "2.0", CVAR_ARCHIVE, "Stamina seconds drained per jump" },
    { "cl_sofiaShiftSprint", "1", CVAR_ARCHIVE, "0/1: Shift (+speed) sprints instead of walking" },
    { "cg_sofiaStaminaBar", "1", CVAR_ARCHIVE, "0/1: Show HUD stamina bar when stamina is below 100%" },
    { "g_sofiaSlide", "1", CVAR_ARCHIVE, "0/1: Enable crouch-slide while sprinting" },
    { "g_sofiaSlideSpeedMult", "1.75", CVAR_ARCHIVE, "Initial slide speed multiplier (relative to sv_runspeed)" },
    { "g_sofiaSlideDuration", "0.75", CVAR_ARCHIVE, "Slide duration in seconds" },
    { "g_sofiaSlideCooldown", "0.6", CVAR_ARCHIVE, "Cooldown in seconds between slides" },
    { "g_sofiaSlideStaminaCost", "3.0", CVAR_ARCHIVE, "Stamina seconds consumed when starting a slide" },
    { "g_sofiaReloadCancel", "1", CVAR_ARCHIVE, "0=off (vanilla), 1=cancel reload on weapon switch, 2=switch + sprint + single-shell fire" },
    { "g_sofiaSimpleZoom", "1", CVAR_ARCHIVE, "0=off (vanilla), 1=dedicated +sofia_zoom only, 2=dedicated + right-click (bind sofia_melee for melee)" },
    { "cg_sofiaZoomHold", "1", CVAR_ARCHIVE, "1=hold-to-zoom, 0=toggle-to-zoom for +sofia_zoom" },
    { "cg_sofiaZoomFovScale", "0.72", CVAR_ARCHIVE, "0.45-0.95: Target FOV multiplier relative to base cg_fov" },
    { "cg_sofiaZoomSpeed", "10.0", CVAR_ARCHIVE, "2.0-30.0: Smooth FOV and viewmodel zoom interpolation speed" },
    { "cg_sofiaZoomSensScale", "1.0", CVAR_ARCHIVE, "0.25-2.0: Extra mouse sensitivity multiplier on top of focal-length scaling" },
    { "cg_sofiaZoomViewmodel", "1", CVAR_ARCHIVE, "0=FOV zoom only, 1=subtle shoulder-aim viewmodel tuck and reduced sway" },
    { "g_sofiaZoomSpreadMult", "0.75", CVAR_ARCHIVE, "0.35-1.0: Spread multiplier while simple-zoomed (non-scoped firearms)" },
    { "g_sofiaZoomMoveMult", "0.80", CVAR_ARCHIVE, "0.50-1.0: Movement speed multiplier while simple-zoomed" },
};

static inline void Cvar_RegisterSofiaDefaults( void ) {
    size_t i;
    for ( i = 0; i < sizeof( s_sofiaCvarManifest ) / sizeof( s_sofiaCvarManifest[0] ); i++ ) {
        Cvar_Get( s_sofiaCvarManifest[i].name, s_sofiaCvarManifest[i].defaultValue, s_sofiaCvarManifest[i].flags );
    }
}

static inline void Cvar_SofiaHealthPreset_f( void ) {
    const sofiaHealthPreset_t *preset = SofiaHealth_FindPreset( Cmd_Argv( 1 ) );
    if ( Cmd_Argc() != 2 || !preset ) {
        Com_Printf( "Usage: sofia_health_preset <rtcw|powertrip|casual|balanced|tough|hardcore|wolfenstein|quake|cod>\n" );
        return;
    }
    Cvar_Set( "g_sofiaHealthCap", preset->cap );
    Cvar_Set( "g_sofiaHealthSegment", preset->segment );
    Cvar_Set( "g_sofiaHealthRate", preset->rate );
    Cvar_Set( "g_sofiaHealthDelay", preset->delay );
    Cvar_Set( "g_sofiaHealthOnlyStill", "0" );
    Cvar_Set( "g_sofiaHealthStillMult", "1" );
    Cvar_Set( "g_sofiaHealthCrouchMult", "1" );
    Cvar_Set( "g_sofiaOverhealDecay", preset->decay );
    Cvar_Set( "g_sofiaOverhealDecayRate", "1" );
    Cvar_Set( "g_sofiaOverhealDecayInterval", "1" );
    Cvar_Set( "g_sofiaHealthRegen", preset->mode );
    Com_Printf( "Sofia health preset: %s\n", preset->name );
}

static inline const char *Cvar_SofiaSection( const char *name ) {
    static const struct {
        const char *first;
        const char *title;
    } sections[] = {
        { "cl_renderer", "Engine" },
        { "sofia_profiler", "Profiler" },
        { "fs_pk3Cache", "File Cache" },
        { "s_sofiaResampler", "Audio" },
        { "cl_sofiaDiscordRPC", "Discord" },
        { "r_ext_texture_filter_anisotropic", "Graphics" },
        { "cg_sofiaBlood", "Blood and Overlays" },
        { "cg_sofiaCrosshairSpread", "Ballistics" },
        { "g_sofiaHealthSP", "Health" },
        { "g_sofiaAiMP", "Sofia AI" },
        { "g_airespawn", "AI Respawn and Reinforcements" },
        { "g_sofiaSprint", "Sprint and Stamina" },
        { "g_sofiaSimpleZoom", "Simple Zoom (Focus Aim)" },
    };
    size_t i;
    for ( i = 0; i < sizeof( sections ) / sizeof( sections[0] ); i++ ) {
        if ( !strcmp( name, sections[i].first ) ) {
            return sections[i].title;
        }
    }
    return NULL;
}

static qboolean s_sofiaCvarsStartupSettled = qfalse;

static inline void Cvar_SofiaSetStartupSettled( qboolean settled ) {
    s_sofiaCvarsStartupSettled = settled;
}

static inline qboolean Cvar_SofiaIsStartupSettled( void ) {
    return s_sofiaCvarsStartupSettled;
}

static inline qboolean Cvar_SofiaConfigPath( char *outPath, size_t outSize ) {
    const char *homePath = Cvar_VariableString( "fs_homeconfigpath" );
    if ( !homePath || !homePath[0] ) {
        homePath = Cvar_VariableString( "fs_homepath" );
    }
    if ( !homePath || !homePath[0] || !outPath || outSize == 0 ) {
        return qfalse;
    }
    Com_sprintf( outPath, outSize, "%s%c%s%csofia_cvars.cfg", homePath, PATH_SEP, BASEGAME, PATH_SEP );
    return qtrue;
}

static inline qboolean Cvar_SofiaConfigExists( void ) {
    char  path[MAX_OSPATH];
    FILE *f;
    long  len;

    if ( !Cvar_SofiaConfigPath( path, sizeof( path ) ) ) {
        return qfalse;
    }
    f = fopen( path, "rb" );
    if ( !f ) {
        return qfalse;
    }
    if ( fseek( f, 0, SEEK_END ) != 0 ) {
        fclose( f );
        return qfalse;
    }
    len = ftell( f );
    fclose( f );
    return ( len > 0 ) ? qtrue : qfalse;
}

static inline const char *Cvar_SofiaGetEffectiveValue( const char *name, const char *fallback ) {
    const char *val = Cvar_VariableLatchedString( name );
    if ( val && val[0] ) {
        return val;
    }
    val = Cvar_VariableString( name );
    if ( val && val[0] ) {
        return val;
    }
    return fallback;
}

static inline void Cvar_WriteSofiaVariables( void ) {
    char    path[MAX_OSPATH];
    char    tmpPath[MAX_OSPATH];
    FILE   *f;
    size_t  i;

    if ( !Cvar_SofiaConfigPath( path, sizeof( path ) ) ) {
        return;
    }

    if ( !s_sofiaCvarsStartupSettled && Cvar_SofiaConfigExists() ) {
        Com_Printf( "[Sofia CVars] Skipping write before startup settles (preserving %s)\n", path );
        return;
    }

    FS_CreatePath( path );
    Com_sprintf( tmpPath, sizeof( tmpPath ), "%s.tmp", path );
    f = fopen( tmpPath, "wb" );
    if ( !f ) {
        Com_Printf( "[Sofia CVars] Failed to open %s for writing\n", tmpPath );
        return;
    }

    fprintf( f, "// Sofia Edition — Shared Cross-Expansion CVars (main / mainta / maintt)\n" );
    for ( i = 0; i < sizeof( s_sofiaCvarManifest ) / sizeof( s_sofiaCvarManifest[0] ); i++ ) {
        const char *section = Cvar_SofiaSection( s_sofiaCvarManifest[i].name );
        const char *val = Cvar_SofiaGetEffectiveValue( s_sofiaCvarManifest[i].name, s_sofiaCvarManifest[i].defaultValue );
        if ( section ) {
            fprintf( f, "\n// --- %s ---\n", section );
        }
        fprintf( f, "seta %s \"%s\" // %s\n",
            s_sofiaCvarManifest[i].name,
            val,
            s_sofiaCvarManifest[i].description );
    }
    if ( ferror( f ) || fclose( f ) != 0 ) {
        remove( tmpPath );
        Com_Printf( "[Sofia CVars] Write error on %s, keeping existing config\n", path );
        return;
    }
    if ( rename( tmpPath, path ) != 0 ) {
        remove( tmpPath );
        Com_Printf( "[Sofia CVars] Failed to rename %s -> %s\n", tmpPath, path );
        return;
    }
    Com_Printf( "[Sofia CVars] Saved %s\n", path );
}

#ifdef __cplusplus
}
#endif

#endif /* CVAR_SOFIA_MANIFEST_H */
