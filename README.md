# OpenMoHAA — Sofia Edition

[![Build](https://github.com/openmoh/openmohaa/actions/workflows/branches-build.yml/badge.svg?branch=main)](https://github.com/openmoh/openmohaa/actions/workflows/branches-build.yml) [![Release](https://img.shields.io/github/v/release/openmoh/openmohaa)](https://github.com/openmoh/openmohaa/releases) [![Downloads](https://img.shields.io/github/downloads/openmoh/openmohaa/total)](https://github.com/openmoh/openmohaa/releases)

![License](https://img.shields.io/github/license/openmoh/openmohaa) ![Commits](https://img.shields.io/github/commit-activity/t/openmoh/openmohaa)

![Discord](https://img.shields.io/discord/596049712579215361?logo=discord&logoColor=white&color=5865F2)

![logo](misc/openmohaa-text-sm.png)

The badges above refer to the upstream OpenMoHAA project, not this fork.

## Sofia Edition Enhancements & Build Pipeline

A modernized Linux-first fork of OpenMoHAA featuring a native Vulkan renderer, SDL3 input, OpenAL Soft spatial acoustics, and a containerized PGO build pipeline. See [docs/SOFIA_CVARS.md](docs/SOFIA_CVARS.md) for the full CVar reference. **Sister project:** [RealRTCW Sofia Edition (Vulkan)](https://github.com/missessofiachan/RealRTCWSofiaEdition_Vulkan).

### View-Distance & Pop-In Comparison

| OpenGL1 (Vanilla 1.0x Fog) | Vulkan (`r_sofiaViewDistScale 8.0` + `r_sofiaPopInFix 1` + `r_sofiaNoVis -1` + Reversed-Z) |
| :---: | :---: |
| ![OpenGL1 1.0x Vanilla Fog](docs/assets/images/sofia/opengl1_viewdist_1x.jpg) | ![Vulkan 8.0x View Distance](docs/assets/images/sofia/vulkan_viewdist_8x.jpg) |
| ![OpenGL1 1.0x Town](docs/assets/images/sofia/opengl1_town_1x.jpg) | ![Vulkan 8.0x Town](docs/assets/images/sofia/vulkan_town_8x.jpg) |

### Graphics (Vulkan Default + OpenGL1 Fallback)

- **Native Vulkan Renderer (`cl_renderer "vulkan"` default, automatic `opengl1` fallback):** Built as `renderer_vulkan.so` with dynamic SDL3 Vulkan loading (no hard `libvulkan.so.1` or `libGL.so.1` dependency), shared SDL3 window lifecycle (`sdl_window.c`), and embedded SPIR-V shaders. Supports full 2D UI/console/fonts/RoQ cinematics, 3D BSP/lightmaps/terrain/sky portals/farplane fog, TIKI skeletal and static models, decals, and MoHAA FX/flares.
- **Reversed-Z 32-Bit Floating-Point Depth:** Uses `D32_SFLOAT_S8_UINT` / `D32_SFLOAT` to eliminate long-range Z-fighting on terrain, distant architecture, and decals.
- **Safe View-Distance Expansion & Pop-In Fix (`r_sofiaViewDistScale 1.25`, `r_sofiaPopInFix 1`, `r_sofiaNoVis -1`):** Scales outdoor distance fog (`1.0` to `8.0` clamped) and far clip without breaking 3D sky portals or indoor maps. Pads farplane culling past the fog wall, relaxes terrain/static-model/TIKI LOD pop-in, auto-bypasses BSP PVS leaf culling at `>= 2.0x`, and raises Vulkan ring-buffer (`32 MB` VB / `8 MB` IB) and static-model surface (`16384`) limits.
- **16-Bit HDR + 8-Bit Dithering & Live Wayland Gamma (`r_hdr 1`):** Renders to an offscreen `RGBA16F` 3D scene target and composites to the native swapchain with live `r_gamma` and interleaved-gradient-noise (IGN) dithering.
- **Depth-Aware Soft Particles (`r_sofiaSoftParticles 1`, `r_sofiaSoftParticleRange 24.0`):** Resolves 1x or MSAA scene depth to `R32_SFLOAT` linear eye-space depth between opaque and particle passes so smoke, explosions, dust, and `cg_sofiaBlood` hit mist fade smoothly against world geometry.
- **Live Supersampling / Render Scale (`r_sofiaRenderScale 1.0`):** Scales internal 3D resolution (`0.5` to `2.0`) while keeping 2D HUD, menus, and console at native display resolution.
- **16x Anisotropic Filtering & Negative LOD Bias:** Applies `r_ext_texture_filter_anisotropic 1`, `r_ext_max_anisotropy 16`, and `r_mipLodBias -0.35` to both standard and compressed `.dds` textures.
- **MSAA + Alpha-to-Coverage (`r_ext_multisample 0`, `r_alphaToCoverage 0`):** Available on both Vulkan and OpenGL1 (disabled by default; see [docs/TODO.md](docs/TODO.md)).
- **Disk Pipeline Cache (`~/.openmohaa/vkpipelines.bin`) & GPU Timestamps:** UUID/checksum-validated atomic Vulkan pipeline cache with per-frame GPU pass timing wired into `sofia_profiler`.
- **Modern Resolution Modes:** Added `r_mode 12` (`1920x1080`), `r_mode 13` (`2560x1440`), and `r_mode 14` (`3840x2160`).

### Vulkan Post-Processing, Shadows & Live `[F10]` Control Panel

All post-processing, lighting, and shadow passes are written in **Slang** (`code/renderervk/shaders/*.slang`) with 1:1 `glslc`-embedded SPIR-V shaders, leaving all 1:1 OpenGL-parity 3D world/BSP/TIKI shaders untouched and completing before native-resolution 2D HUD, console, and ImGui rendering.

- **Live Dear ImGui Control Panel (`[F10]`):** SDL3 + Vulkan overlay (`code/sofia/renderervk/vk_sofia_imgui.*`) featuring:
  - **Sofia Settings:** Grouped live CVar controls with one-click `sofia_save_cvars` persistence.
  - **Campaign & Level Loader:** Chapter and individual map picker across *Allied Assault*, *Spearhead*, and *Breakthrough*.
  - **Bot Match:** 1-click MP bot match setup from the main menu across *Allied Assault*, *Spearhead*, and *Breakthrough* with automatic `dm/`/`obj/`/`lib/` map paths, game mode and match rules (`g_gametype`, `sv_numbots`, `sv_maxbots`, `sv_maxclients`, `fraglimit`, `timelimit`, `roundlimit`, `g_teamdamage`), skill presets, all `g_bot_*` combat CVars, and `g_sofiaAiMP` toggles.
  - **Shader & Graphics:** Live post-process, shadow, and atmosphere tuning with per-map persistence in `~/.openmohaa/main/sofia_tonemap.ini` and a one-click **A/B Vanilla 1:1 Bypass** toggle.
  - **Diagnostics & Profiler (+ Mini HUD Overlay):** Live per-shader Vulkan GPU timestamp costs (`Total`, `3D Scene`, `Auto-Exposure`, `AO/SSGI`, `Bloom`, `God Rays`, `Shadows`, `Tonemap`, `FXAA/SMAA`, `FSR 1.0 EASU`, `CAS/Lens`, `2D HUD/ImGui`), all 11 CPU profiler zones, CPU/GPU frame-time graphs, live/peak RSS, page faults, `FS_ReadFileEx` storage I/O, recent frame stalls (`sofia_stalls`), slow file loads (`sofia_prof_files`), and a click-through corner HUD overlay.
- **Multi-Mode HDR Tonemapping & Grading:** Live-switchable `Vanilla Clamp` (1:1 baseline), `Extended Reinhard`, `ACES Fitted`, `AgX`, and `Khronos PBR Neutral` with blend strength, exposure (EV), contrast, saturation, lift, per-map RGB tint, and linear/gamma space toggle.
- **Compute Auto-Exposure (Eye Adaptation):** 2-pass log-luminance histogram compute pipeline (`auto_exposure_hist.comp` + `auto_exposure_adapt.comp`) with percentile trimming, separate adapt-up / adapt-down speeds, key value, min/max exposure clamps, instant map-load reset, and EV compensation.
- **5-Mip Dual-Filter HDR Bloom & Anamorphic Streaks:** 13-tap Karis anti-firefly prefilter + 9-tap tent upsample (`RGBA16F` 5-mip chain) plus zero-extra-pass **Anamorphic Bloom Streaks** (horizontal stretch, vertical tightness, highlight threshold boost, spectral chroma tails, Hybrid/Pure modes, and `Off` / `Subtle WWII` / `Panavision Blue` / `Paranormal` presets).
- **Ambient Occlusion & Horizon-Based SSGI:** Live-switchable `Off`, `SSAO` (hemisphere), `GTAO` (horizon-based), and `GTAO + SSGI` (4-mip `RGBA16F` prefiltered radiance pyramid + MRT horizon-delta diffuse color bounce + separable/À-Trous depth-aware denoiser, Jimenez colored multi-bounce, lightmap highlight protection, `RF_DEPTHHACK` viewmodel cutoff, and debug views), with a **Pre-Translucent AO/SSGI Split** (`ao_composite.slang` / `ao_composite.frag`, `"Hide Behind Smoke / Translucents"` enabled by default, live `Opaque | Translucent/Smoke` surface counter, and `AO Composite (Pre-Trans)` GPU profiler pass) so explosion smoke, grenade smoke, fire, and particles cleanly occlude wall AO and SSGI.
- **Unified Shadow System (`Off` / `SSCS` / `Entity Atlas` / `Sun CSM` / `Hybrid`):**
  - **Sun CSM + PCSS:** 3-cascade `2048×2048` `D32_SFLOAT` texel-snapped orthographic cascades with IGN-rotated Vogel-disk PCSS/PCF, optional static BSP world casting, and normal-offset bias.
  - **Lightgrid-Driven Dynamic Entity Shadow Atlas:** `2048×2048` (16-tile) depth atlas with temporally smoothed lightgrid directions and minimum elevation clamping for indoor/roofed entities.
  - **Screen-Space Contact Shadows (SSCS):** Thickness-windowed raymarching with optional depth-aware denoising.
  - **Non-Destructive Built-In Shadow Suppression:** Automatically suppresses vanilla stencil shadow volumes, planar projection shadows, and `markShadow` blob decals while Slang shadows are active without modifying saved `cg_shadows` on disk (restored immediately when set to `Off` or via A/B Vanilla Bypass).
  - **Lightmap-Protected Compositing:** Prevents already-dark baked BSP areas from turning pitch black.
- **Atmosphere (Aerial Perspective / Height Fog & God Rays):** Closed-form exponential height fog (`AtmosphereUBO`) with skybox horizon haze, Mie sun in-scattering, drifting 2-octave mist noise, and `Auto` / `Manual` / `Fixed UV` sun modes, plus quarter-res depth-masked **Screen-Space God Rays** with IGN jitter.
- **Anti-Aliasing, AMD FidelityFX FSR 1.0 & Final Lens/Film Pass:** Live-switchable `FXAA 3.11` and 3-pass `SMAA 1x` (with vendored LUTs), **AMD FidelityFX FSR 1.0 EASU** spatial upscaling (with `r_sofiaRenderScale` presets `59%`–`125%`, automatically bypassed at `100%` / SSAA), **FidelityFX CAS** (9-tap) or **FSR 1.0 RCAS** (5-tap with denoise), resolution-independent **Radial Chromatic Aberration** (with center deadzone and optional **CA Pulse on Player Hit**), **Vignette**, **35mm Film Grain** (mono/colored + highlight protection), and final **8-bit IGN Dithering**.
  - **Field of View & Viewmodel FOV (`cg_fov`, `r_sofiaViewmodelFov`):** Live `[F10]` ImGui sliders for World FOV (`65`–`120°` with `80`/`90`/`100`/`110` presets) and independent Vulkan Viewmodel FOV (`0` = match world, or `50`–`115°` via reversed-Z `RF_DEPTHHACK` projection).

### Engine, Input & Quality of Life

- **Microsecond Frame Pacing (`com_microFramePacing 1`):** Hybrid microsecond wait loop in `Com_Frame()` using `Sys_Microseconds()` to eliminate 1 ms timer quantization stutter on 144/240 Hz displays.
- **Native SDL3 & Raw Mouse Coalescing:** SDL3 input with `SDL_WINDOW_HIGH_PIXEL_DENSITY` (Wayland HiDPI 4K), borderless desktop fullscreen, `SDL_HINT_MOUSE_RELATIVE_SYSTEM_SCALE "0"`, per-frame `SDL_EVENT_MOUSE_MOTION` coalescing, and sub-pixel remainder accumulation (`mouseFracX`/`mouseFracY`).
- **Unified Linux Home Directory (`~/.openmohaa`):** Stores configs (`omconfig.cfg`, `autoexec.cfg`, `sofia_cvars.cfg`), custom `.pk3` mods (`main/`, `mainta/`, `maintt/`), saves, screenshots, `pk3cache.dat`, and `vkpipelines.bin` in one place (overrideable via `+set fs_homepath <dir>`).
- **Cross-Expansion Shared Config (`~/.openmohaa/main/sofia_cvars.cfg`):** Persists Sofia CVars in labeled categories in `BASEGAME` (`main/`) using atomic `.tmp` + rename saves, latched-CVar preservation, and startup-settled clobber protection across Allied Assault, Spearhead (`mainta`), and Breakthrough (`maintt`), while keeping `cl_renderer` intact on transient `opengl1` fallback (`cl_renderer_active`, `cl_renderer_fallback_reason`).
- **PK3 Central-Directory Cache (`fs_pk3Cache 1`):** Caches `.pk3` central-directory metadata and FNV-1a checksums in `~/.openmohaa/pk3cache.dat` across all three campaigns.
- **Raised Engine Limits:** `MAX_FOUND_FILES 0x4000`, `MAX_CVARS 4096`, `FILE_HASH_SIZE 1024`.
- **Frame, Stall & GPU Profiler (`sofia_profiler 1`):** Lightweight frame-time, stall, and Vulkan GPU timestamp profiler writing summaries to `sofia_perf.log`, with console commands `sofia_prof`, `sofia_stalls`, `sofia_prof_dump`, and `sofia_prof_reset`.
- **Enhanced Console `TAB` Autocomplete (`uiconsole.cpp`):** Handles optional leading `/` or `\`, completes longest common prefix, lists all matching commands and CVars with current values in both `UIConsole` and `UIDMConsole` on first `TAB`, and cycles through matches on repeated presses.
- **Realistic Blood FX (`cg_sofiaBlood 1`, `cg_sofiaBloodScale 1.0`, `cg_sofiaBloodTime 120`, (WIP)`cg_sofiaBloodFootprints 1`, `cg_sofiaBloodPoolChance 2.0`, `cg_sofiaBloodDecalChance 2.0`, `cg_sofiaBloodLens 1`, `cg_sofiaBloodLensTime 1.8`):** Weapon-tier ballistics across `main`, `mainta`, and `maintt` (pistols/SMGs, rifles/snipers/LMGs/mounted MGs, shotgun, ordnance) with 5 categorized `512x512` RGBA sprite pools (`primary`, `streak`, `cluster`, `soak`, `puff`), procedural weathered WWII boot-sole decals (`boot_left`/`boot_right`), and `lens_01..08` non-circular peripheral droplet flecks in `zzzz_sofia_blood.pk3` via `tools/gen_sofia_blood_pk3.py`, anti-repeat shader rotation, distance-attenuated wall transfer, surface-aware snow/dirt vs. stone/metal scaling, world-lit crimson modulation, entry-side cloth/dust micro-puffs, high-drag exit mist & falling droplets, delayed gravity drips, slow-expanding stair/ledge-safe corpse blood pools (`24`-slot ring buffer), restrained 4–6 step fading blood footprints when walking through fresh corpse pools (with immediate water wash-off), and restrained point-blank peripheral lens flecks (suppressed when zoomed/scoped).
- **Non-Hitscan Realistic Ballistics (`g_sofiaBallistics 1`, `g_sofiaBallisticsPlayer 1`, `g_sofiaBallisticsAI 1`):** Routes eligible bullet attacks across `main`, `mainta`, and `maintt` through a zero-alloc, savegame-safe server bullet pool (`768` slots, sub-stepped `<= 0.025s`); attacks that cannot use it fall back to the original path. It covers handheld and mounted weapons and includes WWII muzzle velocities, gravity drop, battle zeroing, drag, distance-based full-damage plateaus with smoothstep falloff floors and thin-surface (glass/grill/wood) passthrough, movement and stance bloom (`g_sofiaBallisticsBloom 1`), material penetration and ricochet (`g_sofiaBallisticsPenetration 1`), tracers (`g_sofiaBallisticsTracers 1`), and a dynamic spread crosshair (`cg_sofiaCrosshairSpread 1`, `cg_sofiaCrosshairColor 1`).
- **Discord Rich Presence (`cl_sofiaDiscordRPC 1`):** Off-thread IPC showing expansion (`Allied Assault` / `Spearhead` / `Breakthrough`), mission name, difficulty, and HP %.
- **World-Space Overlay (`cg_sofiaObjectiveOverlay 1`, `cg_sofiaNavOverlay 1`):** Projects active objectives (using exact localized HUD names from `CS_OBJECTIVES`) and `ENTRY`/`EXIT` navigation markers into 2D screen space with distance, scale, alpha, focus-only, offscreen dots, and optional LOS filtering (`cg_sofiaOverlayMaxDist`, `cg_sofiaOverlayScale`, `cg_sofiaOverlayAlpha`, `cg_sofiaOverlayFocusOnly`, `cg_sofiaOverlayShowDist`, `cg_sofiaOverlayOffscreen`, `cg_sofiaOverlayLOS`).
- **Configurable Health:** Optional full or segmented regeneration (`g_sofiaHealthRegen`) and 200% pickup overheal (`g_sofiaOverheal`), with independent `g_sofiaHealthSP` / `g_sofiaHealthMP` switches, tuning, optional feedback, and `sofia_health_preset` profiles. Regeneration and overheal default off; see [health settings](docs/SOFIA_CVARS.md#health).
- **Sofia Sprint, Stamina & Crouch-Slide (`g_sofiaSprint 1`, `cl_sofiaShiftSprint 1`, `g_sofiaSlide 1`):** Replaces vanilla auto-sprint with Shift-to-sprint (`g_sofiaSprintMult 1.4`, works out-of-the-box even when `SHIFT` is unbound in Allied Assault `main` without overriding custom binds), FPS-independent per-command stamina timing (`g_sofiaStaminaMax 20`, `g_sofiaStaminaDrain 1.0`, `g_sofiaStaminaJumpCost 2.0`, `g_sofiaStaminaRegen 0.5` with `1.5×` still/crouch bonus), an auto-hiding HUD stamina bar (`cg_sofiaStaminaBar 1`), and sprint-to-crouch sliding (`g_sofiaSlideSpeedMult 1.75`, `g_sofiaSlideDuration 0.75`, `g_sofiaSlideCooldown 0.6`, `g_sofiaSlideStaminaCost 3.0`)—all tunable live via `[F10]` Dear ImGui sliders.
- **Reload Canceling (`g_sofiaReloadCancel 1`):** Allows interrupting active weapon reloads (`0` = vanilla locked reload, `1` = weapon switch/holster, `2` = switch + sprint + single-round fire once a shell is chambered) with strict ammo conservation, immediate OpenAL reload-sound cutoff (`S_OPENAL_StopSound`), and live `[F10]` ImGui selection.
- **Simple Zoom / Focus Aim (`g_sofiaSimpleZoom`, TODO / WIP):** Experimental RealRTCW-style shoulder-aim zoom (`+sofia_zoom`, `sofia_zoom_toggle`, mode `2` right-click, `sofia_melee`) — currently tagged TODO for in-game debugging.
- **Historical WWII Weapon Names:** The HUD and Discord share recognizable historical designations (e.g. `Maschinenpistole 40 (MP 40)` and `Sturmgewehr 44 (StG 44)`) across Allied Assault, Spearhead, and Breakthrough without changing `CS_WEAPONS`. Unrecognized HUD names retain their original game text.

### Sofia AI (Single-Player & Multiplayer)

Sofia AI adds aim smoothing, perception and memory, weapon tactics, stuck recovery, team coordination, Utility AI, expanding 8-sector squad belief, morale/shock hysteresis, AI Director pacing, dynamic scripting playbooks, a doorway/portal room planner, deterministic actor personas, near-miss suppression/pinning, and `g_sofiaAiHardcore` (`0–4`) difficulty scaling to multiplayer bots and selected single-player actor behavior. The shared core is under `code/sofia/ai/`; the engine integrations are guarded by `USE_SOFIA_AI`. The individual behaviors depend on the situation and do not replace every native behavior.

| Server CVar | Default | Purpose |
| :--- | :---: | :--- |
| `g_sofiaAiSP` / `g_sofiaAiMP` | `1` / `1` | Independent master switches for SP actors and MP bots. |
| `g_sofiaAiAim` | `1` | Aim smoothing and aim-related behavior. |
| `g_sofiaAiPerception` | `1` | Reaction delay and target memory. |
| `g_sofiaAiTactics` | `1` | Weapon and combat tactics. |
| `g_sofiaAiStuck` | `1` | Stuck recovery. |
| `g_sofiaAiSquad` | `1` | Team coordination and shared threats. |
| `g_sofiaAiSuppression` / `g_sofiaAiGrenadeFlush` | `1` / `1` | Suppression and coordinated grenade behavior where supported. |
| `g_sofiaAiBallisticLead` / `g_sofiaAiDebug` | `1` / `0` | Projectile lead and debug output. |
| `g_sofiaAiHardcore` | `0` | `0–4` difficulty/hardcore scaling (accuracy, reaction, suppression resist, awareness, aggression). |
| `g_sofiaDynamicScripting` / `g_sofiaDirector` | `1` / `1` | Adaptive 4-playbook weighting and combat pacing (`BUILD_UP` / `PEAK` / `RELAX`). |
| `g_sofiaMorale` / `g_sofiaRoomPlanner` | `1` / `1` | Morale/shock hysteresis and doorway/portal tactical room planner. |
| `g_sofiaAiTelemetry` | `0` | Ring buffer and periodic JSONL AI telemetry snapshots. |
| `g_airespawn` / `g_airespawn_time` | `0` / `15` | Enemy respawn count (`0` off, `N` times, `-1` infinite) and delay in seconds. |
| `g_reinforce_mult` | `1` | Enemy spawn multiplier (`1` normal, `2` double, `3` triple, max `+6` clones). |

`g_sofiaAiReactionMs` and `g_sofiaAiMemoryMs` tune reaction delay and memory. Grenade use is conditional: for example, MP bots need a suitable grenade and target, safe distance, and a clear enough friendly-fire path; enabling the CVar does not give them grenades or guarantee a throw.

SP aiming yields to scripted sequences, forced aims, mounted turrets, disabled AI, and unalerted disguise cases. Stuck recovery is limited to active combat pathing. These guards help preserve campaign behavior but do not replace in-game testing.

### Sofia Stealth

Sofia Stealth (`g_sofiaStealth 1`, guarded by `USE_SOFIA_STEALTH` in `code/sofia/sofia_config.h`) adds light-, stance-, and speed-based player visibility, a 180 u proximity anti-invisibility ramp, gradual suspicion buildup with 30 s de-escalation, silenced (`Hi-Standard HDM`, `De Lisle`) vs. heavy gunfire radii, surface-aware footstep noise, and 5-ray acoustic path diffraction (`code/sofia/game/g_sofia_stealth.*`).

**Campaign Guardrails:** Sight filtering is automatically bypassed whenever `g_sofiaStealth 0`, the target is not a player, the observer is not an `Actor`, AI is disabled (`!m_bDoAI`), a Morpheus `.scr` scripted sequence is active, the player is disguised (`m_bIsDisguised`), the actor is already in active combat (`THINKSTATE_ATTACK`), or both share a team. Audible range scaling only applies to non-disguised player `AI_EVENT_FOOTSTEP`, `AI_EVENT_WEAPON_FIRE`, and `AI_EVENT_MISC` events.

### Health quick start

Regeneration and pickup overheal are **off by default**. The `g_sofiaHealthSP` and `g_sofiaHealthMP` switches both default to `1` and independently allow the features in each mode. Regeneration applies to human players, not MP bots or SP actors.

Enter these on the host/server console:

```text
g_sofiaHealthRegen 1      // Full-mode regeneration
g_sofiaHealthRegen 2      // Segmented regeneration
g_sofiaHealthRegen 0      // Disable regeneration
g_sofiaOverheal 1          // Allow pickups up to 200% health
g_sofiaHealthSP 0         // Disable Sofia health features in SP
g_sofiaHealthMP 0         // Disable Sofia health features in MP
sofia_health_preset balanced  // Enable the balanced regen profile
```

By default, each hit delays regeneration for 2.5 seconds; it can resume during combat once the delay has elapsed. The default segmented size is 20% of maximum health, and overheal decays toward normal. Delay, cap, segment size, healing and decay rates, stillness and posture bonuses, and optional sound and screen-pulse feedback are configurable. Presets enable regeneration but leave the SP/MP switches, pickup overheal, and feedback preferences unchanged. See the [complete health settings and preset table](docs/SOFIA_CVARS.md#health).

### Audio (OpenAL Soft)

- **Sofia EFX Spatial Acoustics:** Raytraced occlusion (`s_sofiaOcclusion`), EAXREVERB room acoustics (`s_sofiaReverb`), HRTF spatialization (`s_sofiaHRTF`), edge diffraction (`s_sofiaDiffraction`), air absorption (`s_sofiaAirAbsorption`), source radius (`s_sofiaSourceRadius`), micro-variation (`s_sofiaMicroVar`), and blast ducking (`s_sofiaBlastDuck`). The audio worker is not yet connected to playback.
- **Optional dialogue clarity:** `s_sofiaVoiceClarity 1` modestly boosts recognized dialogue starting shortly after combat sounds; it defaults off.
- **Optional blast muffling:** `s_sofiaTinnitus 1` adds brief high-frequency attenuation after nearby explosions; it defaults off and requires OpenAL EFX.
- **Per-map reverb:** Optional data files can adjust wet gain and decay for individual maps; see the [format and limitations](docs/SOFIA_AUDIO_PORTING.md).
- **Cubic / BSinc24 Resampling (`s_sofiaResampler 2`):** Live-updatable `AL_SOFT_source_resampler` presets (`0`=default, `1`=Linear, `2`=Cubic, `3`=BSinc12, `4`=BSinc24) for 22 kHz WWII gunshots and voices.
- **Loop Phase-Lock (`s_sofiaLoopPhaseLock 1`):** Uses game time for `AL_SEC_OFFSET` when ambient loops re-enter audible range.
- **Device Hot-Plug (`s_sofiaHotplug 1`):** Debounced recovery after reported disconnects and default-output changes where the OpenAL implementation supports the corresponding event extensions; `s_sofia_reopen` manually selects the default output.
- **Soft Output Limiter (`s_sofiaLimiter 1`):** Enables `ALC_OUTPUT_LIMITER_SOFT` on context creation.

### Build, Modularity & Testing (`./build.sh`)

The Linux pipeline uses a Fedora Distrobox with CMake, Ninja, mold, and sccache. Static dependencies are pinned in [deps.versions](deps.versions): currently mimalloc 3.7.3 and zlib-ng 2.3.3 (`ZLIB_COMPAT=ON`). By default it performs a two-pass PGO build trained on `m1l1`, stages binaries to `OPENMOHAA_INSTALL_DIR`, bundles selected libraries with `$ORIGIN/lib` RPATHs, and checks host dependencies with `ldd`.

The CMake feature options `USE_SOFIA_AUDIO`, `USE_SOFIA_DISCORD`, `USE_SOFIA_PROFILER`, `USE_SOFIA_BLOOD`, `USE_SOFIA_PK3CACHE`, `USE_SOFIA_QOL`, `USE_SOFIA_BALLISTICS`, and `USE_SOFIA_AI` default to `ON`. `USE_SOFIA_OVERLAY` and `USE_SOFIA_STEALTH` are compile-time guards in `code/sofia/sofia_config.h`, not CMake options.

```bash
./build.sh                          # Two-pass PGO build and staging
./build.sh --no-pgo --no-stage --test  # Incremental build and tests; don't touch the install
./build.sh --sanitizers --no-stage --test  # ASan/UBSan build and tests; PGO disabled
./build.sh --no-pgo --test          # Build, test and stage after closing the game
```

`--test` runs CTest, the standalone C tests (`tests/test_sofia_*.c`), and the C++ AI tests (`tests/test_sofia_ai_*.cpp`). `--sanitizers` instruments the CMake build and C++ AI tests; the standalone C test loop still compiles without sanitizer flags.

**Staging replaces existing game binaries and the install's `lib/` directory.** Close the game first and set `OPENMOHAA_INSTALL_DIR` to the intended installation; the script's default is a machine-specific GOG path. Use `--no-pgo --no-stage` for a non-staging build; default PGO training expects a staged executable. `OPENMOHAA_DISTROBOX` selects the container (default `fedora`), and `PGO_MAP` / `PGO_DURATION` configure training.

Other flags: `--pgo`, `--clang` (ThinLTO), `--portable` (`-march=x86-64-v3`), `--clean`, `--compile-db`, `--tidy`, `--format-check`, `--check-deps`, `--update-deps`, `--allow-major`, `--update-container`, and `-v` / `--verbose`. `--update-container` upgrades packages and then continues the requested build; `--check-deps` and `--update-deps` exit after their dependency operation.

### Windows x64 portable build

From Linux, `./build-windows.sh` cross-builds native Windows executables and creates `dist/OpenMoHAA-Sofia-Windows-x64.zip`. It uses the Fedora Distrobox (`OPENMOHAA_DISTROBOX`, default `fedora`), MinGW-w64 C/C++, SDL3, OpenAL Soft, Vulkan headers, CMake, Ninja, Flex, Bison, `glslc`, Python, `zip`, and `unzip`. On Fedora the cross packages include `mingw64-gcc-c++`, `mingw64-SDL3`, `mingw64-openal-soft`, and `mingw64-vulkan-headers`.

The script requires the generated Sofia blood PK3 at `~/.openmohaa/main/zzzz_sofia_blood.pk3`; set `SOFIA_BLOOD_PK3` to use another copy. It refuses to overwrite an existing ZIP. `SOFIA_WINDOWS_BUILD_DIR`, `SOFIA_WINDOWS_OUTPUT_DIR`, and `SOFIA_WINDOWS_JOBS` optionally change its build directory, output directory, and parallelism.

Extract the ZIP into a **writable** installation containing your own Allied Assault game data. Original game PK3s are not included. The Sofia blood PK3 is included in `main/`; the portable executables write Sofia and game configs, saves, and downloaded PK3s inside the game directory instead of AppData. Configs are generated when the game runs. The normal non-portable Windows builds and Linux home paths are unchanged.

---

## What is OpenMoHAA?

OpenMoHAA is an open-source project aimed at preserving and enhancing **Medal of Honor: Allied Assault** (including Spearhead and Breakthrough expansions) by providing more features and bugfixes, across modern platforms and architectures.

Powered by [ioquake3](https://github.com/ioquake/ioq3) and the [F.A.K.K SDK](https://code.idtech.space/ritual/fakk2-sdk), OpenMoHAA provides:
- Full compatibility with the original game: assets, scripts and multiplayer
- Better support for modern systems
- Cross-platform support (Linux, Windows, macOS)
- Support for both single-player and multiplayer modes
- Includes all fixes from Spearhead 2.15 and Breakthrough 2.40b
- More fixes and features, such as bots and a ban system

*OpenMoHAA is an independent project and is not affiliated with or endorsed by Electronic Arts.*

## Getting started

- 📦 [Installing OpenMoHAA](docs/markdown/01-intro/01-installation.md)
- ▶️ [How to play: Launching the game, expansions & file locations](docs/markdown/02-running/01-running.md)
- ❓ [FAQ & Troubleshooting](docs/markdown/02-running/03-faq.md)
- 🌐 [Setting up a game server](docs/markdown/02-running/02-running-server.md)

## Reporting Issues

> [!NOTE]
> OpenMoHAA hasn't hit version 1.0.0 yet. Think of it like a beta build from the golden age of LAN parties. Features are being added, bugs are getting squashed, and more things are being tweaked. Things might change, break, or get even better over time.
>
> If that sounds like your kind of mission, gear up, frag some bots, and help level up OpenMoHAA!

If you encounter a bug or a problem, you can do one of the following:
- Submit a [Sofia Edition issue](https://github.com/missessofiachan/openmohaaSofia_Vulkan/issues) for this fork, or an [upstream issue](https://github.com/openmoh/openmohaa/issues) for an upstream problem.
- Join the [OpenMoHAA Discord](https://discord.gg/NYtH58R) for a quick help.

## Additional documentation

- 📖 [Documentation](https://openmoh.github.io/openmohaa)
- ⚙️ [Game settings & configuration](docs/markdown/03-configuration/01-configuration.md)
- 📝 [Code & Scripting reference](docs/markdown/04-coding/02-coding.md)
- 📜 [Contributing guidelines](CONTRIBUTING.md)

## Current state

- 🧰 [List of differences](docs/markdown/01-intro/04-differences.md)

### Single-player

The entire single-player campaign should work (Allied Assault, Spearhead and Breakthrough). If you encounter any bug, please create a new [GitHub issue](https://github.com/openmoh/openmohaa/issues) describing them.

### Multiplayer

- Almost fully stable
- All official game modes are supported, including those from Spearhead and Breakthrough:
  - Free-For-All
  - Team-Deathmatch
  - Round-based match
  - Objective match
  - Tug-of-War (Spearhead)
  - Liberation (Breakthrough)
- Popular mods like **Freeze-Tag** are supported
- Built-in bots for offline practice and for testing
  - 🔧 [Setting up bots](docs/markdown/03-configuration/01-configuration.md#bots)

You can host your own [OpenMoHAA server](docs/markdown/02-running/02-running-server.md#) or join others using OpenMoHAA.

## Screenshots

|                                                                                   |                                                                            |
|-----------------------------------------------------------------------------------|----------------------------------------------------------------------------|
| ![](docs/assets/images/v0.60.0-x86_64/mohdm1_1.png)                                      | ![](docs/assets/images/v0.60.0-x86_64/training_1.png)                               |
| ![](docs/assets/images/v0.60.0-x86_64/flughafen_1.png)                                   | ![](docs/assets/images/v0.60.0-x86_64/flughafen_2.png)                            |
| ![](docs/assets/images/v0.60.0-x86_64/mohdm2_1.png "Playing Freeze-Tag mode with bots")  | ![](docs/assets/images/v0.60.0-x86_64/training_3.png "Single-Player training")    |

*More screenshots [here](docs/assets/images)*

## Development & Compiling

- 💻 [Building from source](docs/markdown/04-coding/01-compiling.md)

## Third-party libraries

The following third party tools and libraries are used by the project

- [Flex](https://github.com/westes/flex)
- [Bison](https://savannah.gnu.org/projects/bison/)
- [SDL](http://www.libsdl.org/)
- [OpenAL](https://www.openal.org/)
- [LibMAD](http://www.underbit.com/products/mad/)
- [cURL](https://curl.se/)
- [Libogg](https://github.com/gcp/libogg)
- [Libvorbis](https://xiph.org/vorbis/)
- [Libopus](https://opus-codec.org/)
- [Dear ImGui](https://github.com/ocornut/imgui)
- [SMAA](https://github.com/iryoku/smaa)

## Resources

- 🔗 [Sofia Edition repository](https://github.com/missessofiachan/openmohaaSofia_Vulkan) · [Upstream OpenMoHAA](https://github.com/openmoh/openmohaa/)
- 🌐 [MOH-DB](https://www.moh-db.com/)
- 🕹️ [333networks](https://333networks.com/)
- 📂 [ModDB](https://www.moddb.com/games/medal-of-honor-allied-assault)
- 📂 [GameBanana](https://gamebanana.com/games/720)
- 💬 [Join us on Discord](https://discord.gg/NYtH58R)