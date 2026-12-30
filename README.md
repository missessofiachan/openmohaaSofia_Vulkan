# OpenMoHAA

[![Build](https://github.com/openmoh/openmohaa/actions/workflows/branches-build.yml/badge.svg?branch=main)](https://github.com/openmoh/openmohaa/actions/workflows/branches-build.yml) [![Release](https://img.shields.io/github/v/release/openmoh/openmohaa)](https://github.com/openmoh/openmohaa/releases) [![Downloads](https://img.shields.io/github/downloads/openmoh/openmohaa/total)](https://github.com/openmoh/openmohaa/releases)

![License](https://img.shields.io/github/license/openmoh/openmohaa) ![Commits](https://img.shields.io/github/commit-activity/t/openmoh/openmohaa)

![Discord](https://img.shields.io/discord/596049712579215361?logo=discord&logoColor=white&color=5865F2)

![logo](misc/openmohaa-text-sm.png)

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

### Engine, Input & Quality of Life

- **Microsecond Frame Pacing (`com_microFramePacing 1`):** Hybrid microsecond wait loop in `Com_Frame()` using `Sys_Microseconds()` to eliminate 1 ms timer quantization stutter on 144/240 Hz displays.
- **Native SDL3 (`3.4.22`) & Raw Mouse Coalescing:** Full migration from SDL2 to SDL3 with `SDL_WINDOW_HIGH_PIXEL_DENSITY` (Wayland HiDPI 4K), borderless desktop fullscreen, `SDL_HINT_MOUSE_RELATIVE_SYSTEM_SCALE "0"`, per-frame `SDL_EVENT_MOUSE_MOTION` coalescing, and sub-pixel remainder accumulation (`mouseFracX`/`mouseFracY`).
- **Unified Linux Home Directory (`~/.openmohaa`):** Stores configs (`omconfig.cfg`, `autoexec.cfg`, `sofia_cvars.cfg`), custom `.pk3` mods (`main/`, `mainta/`, `maintt/`), saves, screenshots, `pk3cache.dat`, and `vkpipelines.bin` in one place (overrideable via `+set fs_homepath <dir>`).
- **Cross-Expansion Shared Config (`~/.openmohaa/main/sofia_cvars.cfg`):** Persists Sofia CVars in `BASEGAME` (`main/`) and executes before renderer init so `cl_renderer` and latched renderer CVars stay synced across Allied Assault, Spearhead, and Breakthrough.
- **PK3 Central-Directory Cache (`fs_pk3Cache 1`):** Caches `.pk3` central-directory metadata and FNV-1a checksums in `~/.openmohaa/pk3cache.dat` across all three campaigns.
- **Raised Engine Limits:** `MAX_FOUND_FILES 0x4000`, `MAX_CVARS 4096`, `FILE_HASH_SIZE 1024`.
- **Frame, Stall & GPU Profiler (`sofia_profiler 1`):** Lightweight frame-time, stall, and Vulkan GPU timestamp profiler writing summaries to `sofia_perf.log`, with console commands `sofia_prof`, `sofia_stalls`, `sofia_prof_dump`, and `sofia_prof_reset`.
- **Enhanced Console `TAB` Autocomplete (`uiconsole.cpp`):** Handles optional leading `/` or `\`, completes longest common prefix, lists all matching commands and CVars with current values in both `UIConsole` and `UIDMConsole` on first `TAB`, and cycles through matches on repeated presses.
- **Realistic Blood FX (`cg_sofiaBlood 1`, `cg_sofiaBloodScale 1.0`, `cg_sofiaBloodTime 120`, (WIP)`cg_sofiaBloodFootprints 1`, `cg_sofiaBloodPoolChance 2.0`, `cg_sofiaBloodDecalChance 2.0`, `cg_sofiaBloodLens 1`, `cg_sofiaBloodLensTime 1.8`):** Weapon-tier ballistics across `main`, `mainta`, and `maintt` (pistols/SMGs, rifles/snipers/LMGs/mounted MGs, shotgun, ordnance) with 5 categorized `512x512` RGBA sprite pools (`primary`, `streak`, `cluster`, `soak`, `puff`), procedural weathered WWII boot-sole decals (`boot_left`/`boot_right`), and `lens_01..08` non-circular peripheral droplet flecks in `zzzz_sofia_blood.pk3` via `tools/gen_sofia_blood_pk3.py`, anti-repeat shader rotation, distance-attenuated wall transfer, surface-aware snow/dirt vs. stone/metal scaling, world-lit crimson modulation, entry-side cloth/dust micro-puffs, high-drag exit mist & falling droplets, delayed gravity drips, slow-expanding stair/ledge-safe corpse blood pools (`24`-slot ring buffer), restrained 4–6 step fading blood footprints when walking through fresh corpse pools (with immediate water wash-off), and restrained point-blank peripheral lens flecks (suppressed when zoomed/scoped).
- **Non-Hitscan Realistic Ballistics (`g_sofiaBallistics 1`, `g_sofiaBallisticsPlayer 1`, `g_sofiaBallisticsAI 1`):** Replaces 100% of hitscan bullet attacks across `main`, `mainta`, and `maintt` (handheld weapons, mounted/vehicle MGs, AA/Flakvierling, PzB41) using a zero-alloc, savegame-safe server bullet pool (`768` slots, sub-stepped `<= 0.025s`) sharing the canonical `sofia_weapon_registry.h` table with Discord RPC. Features historically calibrated WWII muzzle velocities (`~17.5 u/s` per `m/s`), gravity drop, battle zeroing, exponential aerodynamic drag, velocity-scaled damage falloff, dynamic stance/movement/ADS/sustained-fire bloom (`g_sofiaBallisticsBloom 1`), surface-aware material penetration & shallow-angle ricochet (`g_sofiaBallisticsPenetration 1`), physical tracers (`g_sofiaBallisticsTracers 1`), and a live dynamic spread crosshair (`cg_sofiaCrosshairSpread 1`, `cg_sofiaCrosshairColor 1` green on friendly / red on enemy).
- **Discord Rich Presence (`cl_sofiaDiscordRPC 1`):** Off-thread IPC showing expansion (`Allied Assault` / `Spearhead` / `Breakthrough`), mission name, difficulty, and HP %.
- **World-Space Overlay (`cg_sofiaObjectiveOverlay 1`, `cg_sofiaNavOverlay 1`):** Projects active objectives (using exact localized HUD names from `CS_OBJECTIVES`) and `ENTRY`/`EXIT` navigation markers into 2D screen space with distance, scale, alpha, focus-only, offscreen dots, and optional LOS filtering (`cg_sofiaOverlayMaxDist`, `cg_sofiaOverlayScale`, `cg_sofiaOverlayAlpha`, `cg_sofiaOverlayFocusOnly`, `cg_sofiaOverlayShowDist`, `cg_sofiaOverlayOffscreen`, `cg_sofiaOverlayLOS`).
- **Historical WWII Weapon Names on HUD (`cl_uistd.cpp`):** Displays full historical WWII designations (e.g. `Karabiner 98k (Zf.39)`, `StG 44`, `Colt M1911A1`, `Lee-Enfield No. 4 (T)`) on the in-game HUD while keeping `CS_WEAPONS` intact.

### Audio (OpenAL Soft)

- **Sofia EFX Spatial Acoustics:** Off-thread terrain-aware raytraced occlusion (`s_sofiaOcclusion`), EAXREVERB room acoustics (`s_sofiaReverb`), HRTF spatialization (`s_sofiaHRTF`), edge diffraction (`s_sofiaDiffraction`), air absorption (`s_sofiaAirAbsorption`), micro-variation (`s_sofiaMicroVar`), source radius (`s_sofiaSourceRadius`), and blast ducking (`s_sofiaBlastDuck`).
- **Cubic / BSinc24 Resampling (`s_sofiaResampler 2`):** Live-updatable `AL_SOFT_source_resampler` presets (`0`=default, `1`=Linear, `2`=Cubic, `3`=BSinc12, `4`=BSinc24) for 22 kHz WWII gunshots and voices.
- **Loop Phase-Lock (`s_sofiaLoopPhaseLock 1`):** Restores wall-clock `AL_SEC_OFFSET` when ambient loops re-enter audible range.
- **Device Hot-Plug (`s_sofiaHotplug 1`):** Automatic `ALC_SOFT_reopen_device` recovery on output switch/disconnect, plus the manual `s_sofia_reopen` console command.
- **Soft Output Limiter (`s_sofiaLimiter 1`):** Enables `ALC_OUTPUT_LIMITER_SOFT` on context creation.

### Build, Modularity & Testing (`./build.sh`)

Containerized Fedora Distrobox pipeline (`CMake` + `Ninja` + `mold` + `sccache`) with static `mimalloc` v3.7.2, static `zlib-ng` (`ZLIB_COMPAT=ON`), 2-pass PGO (`m1l1`), clean GOG staging (`OPENMOHAA_INSTALL_DIR`), `$ORIGIN/lib` bundling + `patchelf` (excluding host ICDs `libvulkan.so.1` and `libGL.so.1`), and host `ldd` portability checks.

All 7 Sofia subsystems can be toggled cleanly at compile time via CMake options (`USE_SOFIA_AUDIO`, `USE_SOFIA_DISCORD`, `USE_SOFIA_PROFILER`, `USE_SOFIA_BLOOD`, `USE_SOFIA_PK3CACHE`, `USE_SOFIA_QOL`, `USE_SOFIA_BALLISTICS`) and are verified by CTest plus 9 standalone unit test suites (`tests/test_sofia_*.c`).

```bash
./build.sh             # Full 2-pass PGO build + GOG staging
./build.sh --no-pgo    # Fast incremental build (~4s)
```

Supported flags: `--no-pgo`, `--pgo`, `--clang` (`-flto=thin`), `--portable` (`-march=x86-64-v3`), `--clean`, `--no-stage`, `--test`, `--sanitizers` (ASan + UBSan), `--compile-db`, `--tidy`, `--format-check`, `-v`/`--verbose`.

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
- Submit an [issue](https://github.com/openmoh/openmohaa/issues) on GitHub (use the template).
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
  - 🔧 [Setting up bots](docs/markdown/02-running/01-running.md#Playing-with-bots)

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

## Third party librairies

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

## Resources

- 🔗 [GitHub Repository](https://github.com/openmoh/openmohaa/)
- 🌐 [MOH-DB](https://www.moh-db.com/)
- 🕹️ [333networks](https://333networks.com/)
- 📂 [ModDB](https://www.moddb.com/games/medal-of-honor-allied-assault)
- 📂 [GameBanana](https://gamebanana.com/games/720)
- 💬 [Join us on Discord](https://discord.gg/NYtH58R)