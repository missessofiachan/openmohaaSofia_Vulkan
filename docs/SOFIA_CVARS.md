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
| `r_sofiaViewmodelFov` | `0` | `0` / `50`–`115` | Independent Vulkan viewmodel FOV (`0` = match world `cg_fov`). |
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

## Health

These server-side settings apply across all three games and can be changed without restarting the map. The SP/MP switches default to `1`, while regeneration and overheal default to `0` to preserve vanilla behavior.

| CVar | Default | Description |
| :--- | :---: | :--- |
| `g_sofiaHealthSP` | `1` | Allow Sofia health features in single-player. |
| `g_sofiaHealthMP` | `1` | Allow Sofia health features in multiplayer. |
| `g_sofiaHealthRegen` | `0` | `0` = off; `1` = regenerate toward the cap; `2` = regenerate to the next segment. Human players only; health pickups remain available. |
| `g_sofiaOverheal` | `0` | `1` lets health pickups raise health to 200% of maximum. |
| `g_sofiaHealthDelay` | `2.5` | Delay after damage, in seconds (`0`–`30`); applied on damage or reset. |
| `g_sofiaHealthCap` | `100` | Full-mode cap as a percentage of maximum health (`1`–`100`). |
| `g_sofiaHealthSegment` | `20` | Segment size as a percentage of maximum health (`1`–`100`). |
| `g_sofiaHealthRate` | `0` | `0` = tiered rates; otherwise percentage of maximum health per second (`1`–`100`). |
| `g_sofiaHealthOnlyStill` | `0` | `1` requires horizontal speed under 5 game units/second. |
| `g_sofiaHealthStillMult` | `1` | Regeneration rate multiplier while still (`0`–`5`). |
| `g_sofiaHealthCrouchMult` | `1` | Regeneration rate multiplier while crouched or prone (`0`–`5`); stacks with the stillness multiplier. |
| `g_sofiaHealthSound` | `0` | Play a private local medkit sound on each successful regeneration tick. |
| `g_sofiaHealthVisual` | `0` | Show a subtle green pulse on successful regeneration, without replacing damage or cinematic fades. |
| `g_sofiaOverhealDecay` | `-1` | `-1` = follow `g_sofiaOverheal`; `0` = off; `1` = decay excess health even when pickup overheal is off. |
| `g_sofiaOverhealDecayRate` | `1` | Percentage of maximum health removed per decay tick (`0`–`100`). |
| `g_sofiaOverhealDecayInterval` | `1` | Seconds between decay ticks (`0.1`–`60`). |

Regeneration and overheal scale with maximum health. After loading a save, regeneration waits again rather than changing the save format. Sound feedback uses a server-sent local `play` command and may be blocked by clients that filter server commands.

The host/server can run `sofia_health_preset <name>` to enable regeneration and set a complete tuning profile:

| Name | Mode | Cap / segment | Rate (%/s) | Delay (s) | Decay |
| :--- | :--- | :--- | :--- | :--- | :--- |
| `rtcw` | Full | 100% | Tiered | 2.5 | Follow overheal |
| `powertrip` | Full | 100% | 15 | 2 | Off |
| `casual` | Full | 50% | 10 | 3 | Off |
| `balanced` | Full | 25% | 5 | 5 | Off |
| `tough` | Full | 20% | 2 | 5 | Off |
| `hardcore` | Full | 15% | 1 | 7 | Off |
| `wolfenstein` | Segmented | 20% | 5 | 5 | On |
| `quake` | Segmented | 25% | 5 | 3 | Off |
| `cod` | Full | 100% | 20 | 5 | Off |

Presets reset movement modifiers and decay rate/interval, but leave the SP/MP switches, pickup overheal and feedback preferences unchanged. Turn regeneration off again with `g_sofiaHealthRegen 0`; `g_sofiaOverhealDecay 0` separately disables any independently enabled decay.

## Sofia AI

These settings are shared across expansions. The SP and MP master switches are independent; the remaining switches apply where each feature is integrated.

| CVar | Default | Description |
| :--- | :---: | :--- |
| `g_sofiaAiMP` | `1` | Enable Sofia AI for multiplayer bots. |
| `g_sofiaAiSP` | `1` | Enable Sofia AI for single-player actors. |
| `g_sofiaAiAim` | `1` | Enable Sofia AI aiming. |
| `g_sofiaAiPerception` | `1` | Enable perception and memory. |
| `g_sofiaAiTactics` | `1` | Enable combat tactics. |
| `g_sofiaAiStuck` | `1` | Enable stuck recovery. |
| `g_sofiaAiSquad` | `1` | Enable squad coordination. |
| `g_sofiaAiReactionMs` | `220` | Base sight reaction delay in milliseconds. |
| `g_sofiaAiMemoryMs` | `4500` | Target memory duration in milliseconds. |
| `g_sofiaAiSuppression` | `1` | Enable suppression. |
| `g_sofiaAiGrenadeFlush` | `1` | Enable grenade coordination. |
| `g_sofiaAiBallisticLead` | `1` | Enable ballistic lead. |
| `g_sofiaAiDebug` | `0` | Enable AI debug output. |
| `g_sofiaAiHardcore` | `0` | `0–4`: Sofia AI difficulty/hardcore scaling profile. |
| `g_sofiaDynamicScripting` | `1` | `0/1`: Enable adaptive AI playbook weighting. |
| `g_sofiaDirector` | `1` | `0/1`: Enable AI Director combat pacing state machine. |
| `g_sofiaMorale` | `1` | `0/1`: Enable AI morale, shock, and casualty reactions. |
| `g_sofiaRoomPlanner` | `1` | `0/1`: Enable doorway/portal graph tactical room planner. |
| `g_sofiaAiTelemetry` | `0` | `0/1`: Enable AI telemetry ring buffer and periodic JSONL snapshots. |

## Sofia Stealth

| CVar | Default | Description |
| :--- | :---: | :--- |
| `g_sofiaStealth` | `1` | `0/1`: Enable Sofia stealth vision, suspicion, and acoustic hearing (automatically bypassed for disguises, scripted sequences, disabled AI, and active combat). |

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
| `s_sofiaOcclusionDebug` | `0` | `0` / `1` | Print occlusion diagnostics to the console. |
| `s_sofiaHRTF` | `1` | `0` / `1` | OpenAL Soft HRTF binaural spatialization. |
| `s_sofiaReverb` | `1` | `0` / `1` | 14-ray geometry-driven EAXREVERB. |
| `s_sofiaReverbStrength` | `1.0` | `0.0`–`1.5` | Reverb wet gain multiplier. |
| `s_sofiaReverbDebug` | `0` | `0` / `1` | Print reverb diagnostics to the console. |
| `s_sofiaAirAbsorption` | `1` | `0` / `1` | Distance HF air absorption. |
| `s_sofiaDiffraction` | `1` | `0` / `1` | Virtual doorway/corner diffraction. |
| `s_sofiaMicroVar` | `1` | `0` / `1` | Anti-repetition pitch/gain micro-variation. |
| `s_sofiaSourceRadius` | `1` | `0` / `1` | Volumetric `AL_SOFT_source_radius`. |
| `s_sofiaBlastDuck` | `1` | `0` / `1` | Blast concussion ducking. |
| `s_sofiaVoiceClarity` | `0` | `0` / `1` | Boost recognized dialogue by 20% if it starts within four seconds of a recognized gunshot or explosion. Applies to new sounds; no equalization. |
| `s_sofiaTinnitus` | `0` | `0` / `1` | Brief, decaying high-frequency muffling for 3D sounds after nearby recognized explosions. |

## Discord Rich Presence

| CVar | Default | Range / Values | Description |
| :--- | :--- | :--- | :--- |
| `cl_sofiaDiscordRPC` | `1` | `0` / `1` | Off-thread Discord Rich Presence. |
| `cl_sofiaDiscordEmojis` | `1` | `0` / `1` | Enable curated Unicode emojis in Discord Rich Presence. |
| `cl_sofiaDiscordTimerMode` | `1` | `0` / `1` | `0`=session elapsed timer, `1`=reset timer per map/match. |
| `cl_sofiaDiscordShowServer` | `1` | `0` / `1` | Show sanitized MP server hostname in Discord Rich Presence. |

## Simple Zoom (Focus Aim)

Bind `+sofia_zoom` (hold/toggle) or `sofia_zoom_toggle` to smoothly zoom in with non-scoped firearms (rifles, SMGs, pistols, shotguns, LMGs) without affecting `+attacksecondary` melee or native sniper scopes.

| CVar | Default | Range / Values | Description |
| :--- | :--- | :--- | :--- |
| `g_sofiaSimpleZoom` | `1` | `0` / `1` / `2` | `0` = off (vanilla), `1` = dedicated `+sofia_zoom` / `sofia_zoom_toggle` only, `2` = dedicated + right-click (`+attacksecondary` on eligible non-scoped firearms; bind `sofia_melee` for rifle-butt/pistol-whip melee). |
| `cg_sofiaZoomHold` | `1` | `0` / `1` | `1` = hold-to-zoom, `0` = toggle-to-zoom for `+sofia_zoom`. |
| `cg_sofiaZoomFovScale` | `0.72` | `0.45`–`0.95` | Target FOV multiplier relative to base `cg_fov`. |
| `cg_sofiaZoomSpeed` | `10.0` | `2.0`–`30.0` | Smooth FPS-independent FOV and viewmodel interpolation speed. |
| `cg_sofiaZoomSensScale` | `1.0` | `0.25`–`2.0` | Extra mouse sensitivity multiplier on top of focal-length scaling. |
| `cg_sofiaZoomViewmodel` | `1` | `0` / `1` | `1` = subtle shoulder-aim viewmodel tuck and reduced sway. |
| `g_sofiaZoomSpreadMult` | `0.75` | `0.35`–`1.0` | Spread multiplier while simple-zoomed (non-scoped firearms). |
| `g_sofiaZoomMoveMult` | `0.80` | `0.50`–`1.0` | Movement speed multiplier while simple-zoomed. |
