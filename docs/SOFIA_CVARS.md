# OpenMoHAA — Sofia Edition CVars

All Sofia Edition CVars are registered centrally in [cvar_sofia_manifest.h](file:///var/mnt/nvme-game-1/github/faa/openmohaaSofia_Vulkan/code/sofia/qcommon/cvar_sofia_manifest.h) and persisted to `~/.openmohaa/main/sofia_cvars.cfg` so settings stay synced across Allied Assault (`main`), Spearhead (`mainta`), and Breakthrough (`maintt`).

## Engine, Profiler & QoL

| CVar | Default | Range / Values | Description |
| :--- | :--- | :--- | :--- |
| `cl_renderer` | `vulkan` | `vulkan` / `opengl1` | Active renderer backend (latched). |
| `com_microFramePacing` | `1` | `0` / `1` | Microsecond hybrid frame pacing via `Sys_Microseconds()`. |
| `fs_pk3Cache` | `1` | `0` / `1` | Disk cache (`pk3cache.dat`) for `.pk3` central directories. |
| `sofia_profiler` | `1` | `0` / `1` | Lightweight frame/GPU/storage stall profiler (`sofia_prof`, `sofia_stalls`, `sofia_prof_dump`). |
| `sofia_profiler_stall_ms` | `16.6` | `> 0.0` | Frame time threshold in ms to record a stall. |
| `sofia_profiler_stall_log` | `0` | `0` / `1` | Print stall lines to console in real time. |
| `sofia_profiler_log` | `1` | `0` / `1` | Write periodic summaries and stalls to `sofia_perf.log`. |

## Graphics (Vulkan & OpenGL1)

| CVar | Default | Range / Values | Description |
| :--- | :--- | :--- | :--- |
| `r_hdr` | `1` | `0` / `1` | Vulkan 16-bit HDR offscreen scene target with 8-bit IGN dithering. |
| `r_sofiaRenderScale` | `1.0` | `0.5`–`2.0` | Vulkan internal 3D render scale (supersampling/downsampling). |
| `r_sofiaViewDistScale` | `1.25` | `1.0`–`8.0` | Vulkan outdoor fog/view-distance multiplier (`1.0` = vanilla). |
| `r_sofiaPopInFix` | `1` | `0` / `1` | Pad farplane culling past fog and relax terrain/model/curve LOD pop-in. |
| `r_sofiaNoVis` | `-1` | `-1` / `0` / `1` | Bypass BSP PVS leaf culling (`-1`=auto at `>= 2.0x`, `0`=off, `1`=on). |
| `r_sofiaSoftParticles` | `1` | `0` / `1` | Vulkan depth-aware soft particles (smooth fade against world/models). |
| `r_sofiaSoftParticleRange` | `24.0` | `4.0`–`128.0` | Soft particle linear depth fade distance in world units. |
| `r_ext_texture_filter_anisotropic` | `1` | `0` / `1` | Enable anisotropic texture filtering (latched). |
| `r_ext_max_anisotropy` | `16` | `1`–`16` | Maximum anisotropic filtering level (latched). |
| `r_mipLodBias` | `-0.35` | `-2.0`–`2.0` | Mipmap LOD bias for sharper textures. |
| `r_ext_multisample` | `0` | `0` / `2` / `4` / `8` | Hardware MSAA sample count (latched). |
| `r_alphaToCoverage` | `0` | `0` / `1` | Alpha-to-coverage smoothing for foliage/fences under MSAA. |

## Blood FX (`cg_sofiaBlood`)

| CVar | Default | Range / Values | Description |
| :--- | :--- | :--- | :--- |
| `cg_sofiaBlood` | `1` | `0` / `1` | Client-side blood splatter decals and red hit-mist puffs on flesh impacts. |
| `cg_sofiaBloodScale` | `1.0` | `0.25`–`3.0` | Blood splatter decal and hit-mist size multiplier. |
| `cg_sofiaBloodTime` | `120` | `0` / `> 0` | `0` = infinite (blood stays until mark pool eviction), `> 0` = exact lifetime in seconds. |
| `cg_sofiaBloodLens` | `1` | `0` / `1` | Restrained CQB peripheral camera-lens blood flecks. |
| `cg_sofiaBloodLensTime` | `1.8` | `0.4`–`6.0` | Camera-lens blood fleck fade duration in seconds. |
| `cg_sofiaBloodFootprints` | `1` | `0` / `1` | Restrained WWII blood footprints when stepping in fresh corpse blood pools. |
| `cg_sofiaBloodPoolChance` | `2.0` | `0.0`–`2.0` | Corpse blood pool spawn probability multiplier (`0` = off, `2.0` = always). |
| `cg_sofiaBloodDecalChance` | `2.0` | `0.0`–`2.0` | Wall/floor blood decal spawn probability multiplier (`0` = off, `2.0` = always). |

## World-Space Overlay (`USE_SOFIA_OVERLAY`)

| CVar | Default | Values | Description |
| :--- | :---: | :--- | :--- |
| `cg_sofiaObjectiveOverlay` | `1` | `0` / `1` | World-space objective markers using exact HUD objective names from `CS_OBJECTIVES`. |
| `cg_sofiaNavOverlay` | `1` | `0` / `1` | World-space `ENTRY` / `EXIT` navigation markers. |
| `cg_sofiaOverlayMaxDist` | `200.0` | `0+` | Max distance in meters for overlay markers (`0` = unlimited). |
| `cg_sofiaOverlayScale` | `1.0` | `0.5`–`2.5` | Overlay marker and label scale multiplier. |
| `cg_sofiaOverlayAlpha` | `0.85` | `0.1`–`1.5` | Overlay opacity multiplier. |
| `cg_sofiaOverlayFocusOnly` | `0` | `0` / `1` | Show label pill only for the marker nearest crosshair. |
| `cg_sofiaOverlayShowDist` | `1` | `0` / `1` | Append distance in meters to overlay labels. |
| `cg_sofiaOverlayOffscreen` | `1` | `0` / `1` | Show clamped dots at screen edges for offscreen markers. |
| `cg_sofiaOverlayLOS` | `0` | `0` / `1` | Hide markers occluded by solid world geometry. |
| `cg_sofiaCrosshairSpread` | `1` | `0` / `1` | Dynamic tactical crosshair showing real-time ballistic spread and bloom. |
| `cg_sofiaCrosshairColor` | `1` | `0` / `1` | Color dynamic crosshair green on friendly and red on enemy (`0` = neutral). |

## Ballistics (`g_sofiaBallistics`)

| CVar | Default | Range / Values | Description |
| :--- | :--- | :--- | :--- |
| `g_sofiaBallistics` | `1` | `0` / `1` | Non-hitscan realistic ballistics for players, AI, and turrets (`0` = vanilla hitscan). |
| `g_sofiaBallisticsPlayer` | `1` | `0` / `1` | Enable non-hitscan ballistics for player and player-operated turrets. |
| `g_sofiaBallisticsAI` | `1` | `0` / `1` | Enable non-hitscan ballistics for AI/NPCs and AI-operated turrets. |
| `g_sofiaBallisticsBloom` | `1` | `0` / `1` | Dynamic movement, stance, ADS, and sustained-fire bloom. |
| `g_sofiaBallisticsPenetration` | `1` | `0` / `1` | Surface-aware material penetration and shallow-angle ricochet. |
| `g_sofiaBallisticsTracers` | `1` | `0` / `1` | Physical bullet flight tracer streaks. |

## Audio (OpenAL Soft EFX)

| CVar | Default | Range / Values | Description |
| :--- | :--- | :--- | :--- |
| `s_sofiaResampler` | `2` | `0`–`4` | OpenAL Soft source resampler (`0`=default, `1`=Linear, `2`=Cubic, `3`=BSinc12, `4`=BSinc24). |
| `s_sofiaLoopPhaseLock` | `1` | `0` / `1` | Phase-lock OpenAL ambient loops on range/PVS re-entry. |
| `s_sofiaHotplug` | `1` | `0` / `1` | Auto-reopen OpenAL Soft device on disconnect/output switch. |
| `s_sofiaLimiter` | `1` | `0` / `1` | `ALC_OUTPUT_LIMITER_SOFT` soft output limiter. |
| `s_sofiaOcclusion` | `1` | `0` / `1` | 5-ray OpenAL EFX low-pass occlusion. |
| `s_sofiaOcclusionStrength` | `0.25` | `0.0`–`1.5` | Occlusion low-pass damping strength. |
| `s_sofiaOcclusionDoors` | `1` | `0` / `1` | Trace dynamic doors in occlusion. |
| `s_sofiaHRTF` | `1` | `0` / `1` | OpenAL Soft HRTF binaural spatialization. |
| `s_sofiaReverb` | `1` | `0` / `1` | 14-ray geometry-driven EAXREVERB. |
| `s_sofiaReverbStrength` | `1.0` | `0.0`–`1.5` | Reverb wet gain multiplier. |
| `s_sofiaAirAbsorption` | `1` | `0` / `1` | Distance HF air absorption. |
| `s_sofiaDiffraction` | `1` | `0` / `1` | Virtual doorway/corner diffraction. |
| `s_sofiaMicroVar` | `1` | `0` / `1` | Anti-repetition pitch/gain micro-variation. |
| `s_sofiaSourceRadius` | `1` | `0` / `1` | Volumetric `AL_SOFT_source_radius`. |
| `s_sofiaBlastDuck` | `1` | `0` / `1` | Blast concussion ducking. |

## Discord Rich Presence

| CVar | Default | Range / Values | Description |
| :--- | :--- | :--- | :--- |
| `cl_sofiaDiscordRPC` | `1` | `0` / `1` | Off-thread Discord Rich Presence. |
| `cl_sofiaDiscordEmojis` | `1` | `0` / `1` | Enable curated Unicode emojis in Discord Rich Presence. |
| `cl_sofiaDiscordTimerMode` | `1` | `0` / `1` | `0`=session elapsed timer, `1`=reset timer per map/match. |
| `cl_sofiaDiscordShowServer` | `1` | `0` / `1` | Show sanitized MP server hostname in Discord Rich Presence. |
