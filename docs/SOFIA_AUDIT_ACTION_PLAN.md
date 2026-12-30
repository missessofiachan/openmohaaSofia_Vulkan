# OpenMoHAA Sofia Edition — Code Audit & Action Plan

Comprehensive audit of every Sofia Edition subsystem in `openmohaaSofia_Vulkan`, listing **20+ concrete fixes** and **10+ improvements / new features** per subsystem.

**Priority Legend:**
- `[P0]` Critical / broken behavior / visual or gameplay regression
- `[P1]` High-value quality, parity, or edge-case fix
- `[P2]` Polish, edge-case hardening, or nice-to-have

**Difficulty Legend:**
- `[Easy]` < 30 min — isolated CVar, math, UI, or script tweak
- `[Medium]` 1–3 hours — multi-file subsystem fix or new gameplay/UI feature
- `[Hard]` Half-day+ — Vulkan pipeline, threading, AI/stealth, or engine architecture

## Recommended Execution Order (What To Do Next)

### Tier 1 — Quick Wins (`[Easy]`, < 30 min each)
- Separate MP Bots (`PlayerBot`) from human players in `g_sofia_ballistics.cpp` (`IsSubclassOfBot()` -> `g_sofiaBallisticsAI`).
- Hide `cg_sofia_overlay` & `cg_sofia_crosshair` during sniper zoom, scoreboard, intermission, and cutscenes.
- Strip `^1`/`^2` color codes and truncate long `CS_OBJECTIVES` labels; use real font width (`R_GetTextWidth`) for pills.
- Add Flatpak/Snap Discord IPC socket paths + JSON string escaping in `cl_sofia_discord.cpp`.
- Fix `gen_sofia_blood_pk3.py` Pillow 14 `getdata()` deprecation + add `cg_sofiaBloodPoolChance`/`DecalChance` unit tests.

### Tier 2 — High-Impact Mediums (`[Medium]`, 1–3 hrs each)
- Hook up `CG_SofiaOverlay_ParseMarkers()` + `g_sofia_overlay.cpp` for `trigger_changelevel` (`EXIT`) and spawn (`ENTRY`) nav markers.
- Per-entity `s_entLastTier[MAX_GENTITIES]` for blood wound tiers + graceful LRU fade-out on `s_corpsePools`.
- Crosshair QoL customization CVars (`cg_sofiaCrosshairSize`, `Thick`, `Dot`, `Alpha`, `Static`).
- Corner-peeking EFX occlusion smoothing + PipeWire hotplug debounce (`~250 ms`).
- `fs_pk3Cache` mtime/size invalidation + `test_sofia_compile_guards.c` coverage for `USE_SOFIA_OVERLAY` & `USE_SOFIA_BALLISTICS`.

### Tier 3 — Major Milestones (`[Hard]`, half-day+)
- Fix `r_ext_multisample` + `r_alphaToCoverage` MSAA resolve in `renderer_vulkan`.
- Implement `R_MarkFragments` heightmap terrain projection in `renderer_vulkan` + live scene-target rebuild.
- Progressive mip-pyramid Bloom (`r_bloom`), CAS sharpening (`r_vkSharpen`), and Reversed-Z SSAO (`r_ssao`).
- In-game Sofia Settings UI menu.


---

## 1. Vulkan Renderer & Graphics (`code/renderervk/`, `r_sofia*`)

### Fixes (20)
- [ ] `[P0]` `[Hard]` **Fix MSAA + Alpha-to-Coverage (`r_ext_multisample`, `r_alphaToCoverage`):** Resolve remaining MSAA resolve / foliage alpha-to-coverage artifacts so `r_ext_multisample` can be enabled safely by default across Vulkan and OpenGL1.
- [ ] `[P0]` `[Hard]` **Fix `R_MarkFragments` heightmap terrain projection:** Support projecting BSP/terrain mark fragments onto outdoor heightmap terrain patches so `CG_ImpactMark` works natively on hills, snow, and dirt without requiring `cgame` quad fallbacks.
- [ ] `[P1]` `[Hard]` **Live scene-target rebuild on `r_sofiaRenderScale` / `r_ext_multisample` change:** Recreate only offscreen scene targets and dependent pipelines (~50 ms) instead of requiring a full `vid_restart`.
- [ ] `[P1]` `[Hard]` **Wayland swapchain `VK_SUBOPTIMAL_KHR` / resize recovery:** Handle fractional HiDPI scale changes and compositor resize events without frame drops or validation warnings.
- [ ] `[P1]` `[Hard]` **`vkpipelines.bin` driver/UUID invalidation:** Ensure pipeline cache headers strictly validate GPU vendor/device/driver version and SPIR-V shader hashes on driver updates.
- [ ] `[P1]` `[Hard]` **Soft-particle depth resolve on MSAA (`r_sofiaSoftParticles`):** Verify `R32_SFLOAT` nearest-depth resolve when MSAA is active so smoke/blood mist never hard-clips against edges.
- [ ] `[P1]` `[Medium]` **`r_sofiaViewDistScale` 3D skybox portal isolation:** Ensure sky portal cameras never inherit scaled outdoor farplane distances that cause skybox geometry to clip into world geometry.
- [ ] `[P1]` `[Medium]` **`r_sofiaPopInFix` TIKI LOD & static-model bounds:** Verify bounding-sphere padding on large static props (vehicles, trees, bunkers) so they don't pop out at oblique camera angles.
- [ ] `[P1]` `[Easy]` **`r_sofiaNoVis -1` indoor performance guard:** Auto-disable PVS bypass inside tight indoor bunker/building maps where outdoor fog distance isn't active.
- [ ] `[P1]` `[Hard]` **16-bit HDR (`r_hdr 1`) + `r_gamma` clamping:** Prevent bright explosions/flares from wrapping or clipping harshly on Wayland HDR/sRGB swapchains.
- [ ] `[P2]` `[Hard]` **Dynamic light (`dlight`) buffer overflow guard:** Clamp/prioritize nearest lights when >32 dynamic lights are active in heavy Omaha/artillery scenes.
- [ ] `[P2]` `[Medium]` **Anisotropic filtering (`r_ext_max_anisotropy`) on `.dds` mipmaps:** Verify sampler state updates live when toggling `r_ext_texture_filter_anisotropic` without `vid_restart`.
- [ ] `[P2]` `[Medium]` **Negative mipmap LOD bias (`r_mipLodBias -0.35`) scaling:** Auto-adjust LOD bias proportionally when `r_sofiaRenderScale != 1.0` to avoid shimmering at supersampled resolutions.
- [ ] `[P2]` `[Medium]` **2D UI `R_DrawBox` / `R_DrawStretchPic` scissor clipping:** Ensure UI console, objective boxes, and overlay pills clip cleanly at non-4:3 ultrawide aspect ratios.
- [ ] `[P2]` `[Hard]` **RoQ cinematic playback aspect ratio:** Preserve 4:3/16:9 letterbox/pillarbox framing on ultrawide monitors without stretching.
- [ ] `[P2]` `[Easy]` **Vulkan GPU timestamp query reset:** Guard `vkCmdResetQueryPool` on first frame after `vid_restart` to prevent validation layer warnings.
- [ ] `[P2]` `[Medium]` **Debug/validation layer clean shutdown:** Ensure all staging buffers, descriptor pools, and command pools are destroyed in strict reverse order on `R_Shutdown`.
- [ ] `[P2]` `[Medium]` **Shader SPIR-V embedding reproducibility:** Pin deterministic ordering in `embed_shaders.py` so incremental builds don't relink `renderer_vulkan.so` unnecessarily.
- [ ] `[P2]` `[Easy]` **OpenGL1 fallback parity:** Ensure `cl_renderer "opengl1"` respects `r_mode 12/13/14` (1080p/1440p/4K) and `r_gamma` cleanly if Vulkan fails to initialize.
- [ ] `[P2]` `[Hard]` **Memory-mapped `vkpipelines.bin` atomic write:** Write to `.tmp` and `rename()` so a crash during shutdown never corrupts the pipeline cache.

### Improvements & New Features (10)
- [ ] `[P1]` `[Hard]` **Contrast Adaptive Sharpening (`r_vkSharpen`):** Add lightweight display-space CAS pass in the final composite shader for crisp 1080p/1440p/4K textures.
- [ ] `[P1]` `[Hard]` **Progressive Mip-Pyramid Bloom (`r_bloom`):** Add a 4–5 mip downsample/upsample bloom pass for muzzle flashes, lanterns, flares, and explosions.
- [ ] `[P1]` `[Hard]` **Reversed-Z SSAO (`r_ssao`):** Add optional screen-space ambient occlusion using the `D32_SFLOAT` depth buffer to ground indoor bunkers and crates.
- [ ] `[P1]` `[Hard]` **Per-pixel dynamic lights (`r_dlightMode`):** Extend radial HDR dynamic lighting to TIKI models, weapons, and world lightmaps.
- [ ] `[P2]` `[Hard]` **Filmic Tone Mapping (`r_tonemap`):** Optional ACES/AgX curve in the HDR composite pass.
- [ ] `[P2]` `[Hard]` **GPU-tested light flares (`r_flares`):** Depth-tested coronas for streetlamps, bunker sconces, and vehicle headlights.
- [ ] `[P2]` `[Medium]` **Screenshot PNG/JPG export:** Add `screenshotPNG` / `screenshotJPEG` using `stb_image_write` or `libpng` instead of only `.tga`.
- [ ] `[P2]` `[Medium]` **Frame-time / VRAM HUD (`r_sofiaStats`):** Compact Vulkan memory, draw-call, and GPU pass breakdown overlay.
- [ ] `[P2]` `[Hard]` **Underwater / heat-haze distortion:** Subtle screen-space refraction when submerged or near fire.
- [ ] `[P2]` `[Hard]` **Borderless fullscreen monitor selection (`r_monitor`):** Allow choosing target display on multi-monitor Wayland/X11 setups.

---

## 2. Realistic Blood FX (`code/sofia/cgame/cg_sofia_blood.*`, `tools/gen_sofia_blood_pk3.py`)

### Fixes (20)
- [ ] `[P0]` `[Medium]` **Finish `(WIP)` blood footprints (`cg_sofiaBloodFootprints`):** Verify left/right boot orientation, stride cadence, and visibility on all outdoor terrain and indoor floors.
- [ ] `[P0]` `[Medium]` **Prevent `s_lastWoundTier` cross-contamination:** Track per-entity last wound tier (`s_entLastTier[MAX_GENTITIES]`) instead of a single global `s_lastWoundTier` so simultaneous NPC-on-NPC and player kills don't steal each other's tier.
- [ ] `[P1]` `[Medium]` **`s_terrainDecals[]` wall-floor seam clipping:** Clip or shrink decals near sharp 90° wall-floor corners so large soak decals don't overhang into air.
- [ ] `[P1]` `[Medium]` **`s_corpsePools` multi-level vertical separation:** Include vertical `dz` in spatial deduplication (`< 20` units) so bodies on a second floor don't block pools directly below on the first floor.
- [ ] `[P1]` `[Medium]` **`s_corpsePools` graceful LRU eviction:** Fade out the oldest pool over `1.0s` before overwriting its slot instead of popping it out instantaneously.
- [ ] `[P1]` `[Easy]` **`CG_SofiaBlood_GetCorpseAnchor` culled-entity fallback:** Guard against stale `pREnt` transforms when a corpse is outside the camera frustum during its 0.9s settle window.
- [ ] `[P1]` `[Easy]` **`cg_sofiaBloodLens` ultrawide aspect-ratio clamping:** Keep peripheral lens flecks in the outer 15–20% corners on 21:9 / 32:9 monitors without drifting into the center.
- [ ] `[P1]` `[Medium]` **`cg_sofiaBloodLens` multi-hit refresh cap:** Cap continuous refresh duration so sustained SMG fire doesn't keep flecks pinned on screen indefinitely.
- [ ] `[P1]` `[Medium]` **`cg_sofiaBloodTime 0` (infinite) vs ring buffer:** Document/handle `s_terrainDecals` and `s_footprints` ring-buffer wraparound cleanly when `cg_sofiaBloodTime 0` is set.
- [ ] `[P1]` `[Easy]` **`cg_sofiaBloodPoolChance` / `cg_sofiaBloodDecalChance` clamping:** Clamp CVar values inside `cg_sofia_blood.cpp` to `[0.0, 2.0]` in case a user sets negative or huge values.
- [ ] `[P2]` `[Easy]` **`gen_sofia_blood_pk3.py` Pillow 14 deprecation:** Replace `img.convert("RGB").getdata()` with `get_flattened_data()` (or `tobytes()`).
- [ ] `[P2]` `[Medium]` **Footprint stair-riser edge case:** Add a lateral width check in `SofiaBlood_ValidateBootSurface` so boot prints don't hang off narrow catwalks.
- [ ] `[P2]` `[Medium]` **Water-surface blood skip:** Ensure `MASK_WATER` check in `CG_SofiaBlood_SpawnImpact` skips floor/pool decals when an enemy dies waist-deep in water (Omaha Beach surf).
- [ ] `[P2]` `[Easy]` **Demo playback / seek cleanup:** Call `CG_SofiaBlood_Reset()` on demo rewind/seek so old mist and pools don't linger at negative `cg.time - spawnTimeMs`.
- [ ] `[P2]` `[Easy]` **Savegame reload `cg.time` jump:** Clamp negative `ageMs` / `elapsed` in `s_corpsePools`, `s_terrainDecals`, and `s_footprints` if `cg.time` resets on quickload.
- [ ] `[P2]` `[Medium]` **Mounted turret (`PMF_TURRET`) attribution:** Verify `s_lastLocalFireWeapon` updates to `"mg42"` / `"30cal"` when firing mounted MGs instead of holding the previously equipped rifle.
- [ ] `[P2]` `[Medium]` **Explosive (`ORDNANCE`) exit direction:** Use radial vector from explosion center to victim when `norm` is nearly vertical so grenade splatters fan outward realistically.
- [ ] `[P2]` `[Medium]` **Cloth-dust puff on helmets/metal:** Suppress cloth-dust micro-puffs on `CGM_BULLET_7` / metal hits.
- [ ] `[P2]` `[Easy]` **Burst throttle spatial hash:** Reset `s_sofiaBurstThrottle` on `CG_SofiaBlood_Reset()` (already done) and ensure `windowStartMs` handles `cg.time` wrap cleanly.
- [ ] `[P2]` `[Easy]` **Unit test coverage for `cg_sofiaBloodPoolChance` & `cg_sofiaBloodDecalChance`:** Add explicit tests in `tests/test_sofia_blood_math.c` for `0.0`, `1.0`, and `2.0` multipliers.

### Improvements & New Features (10)
- [ ] `[P1]` `[Medium]` **Directional arterial squirt trails:** On `HEAVY` / `ORDNANCE` arterial rolls, spawn a short arc of 3–4 progressively smaller floor droplets along the exit vector.
- [ ] `[P1]` `[Hard]` **Water blood cloud bloom:** When an enemy is shot or dies in shallow water (`MASK_WATER`), spawn a slow-expanding dark crimson water-cloud tint instead of floor decals.
- [ ] `[P1]` `[Medium]` **Wall drip streaks:** On vertical hard-surface hits (`allowRun == 1`), slowly extend a thin downward streak below the primary wall splatter over `1.5–3.0s`.
- [ ] `[P2]` `[Medium]` **Headshot / helmet-pop bonus:** Detect `SFX_BHIT_HUMAN_UNIFORM_HARD` / high-Z impact for slightly sharper exit mist on headshots.
- [ ] `[P2]` `[Medium]` **NPC blood footprints (optional):** Allow nearby walking NPCs to pick up 2–3 faint boot smudges from fresh corpse pools.
- [ ] `[P2]` `[Medium]` **Snow melt/soak tinting:** Slightly warmer/richer crimson contrast specifically on `SURF_SNOW` (`m5l1`, Spearhead Ardennes).
- [ ] `[P2]` `[Medium]` **Per-tier `cg_sofiaBlood` debug overlay (`cg_sofiaBloodDebug`):** Optional dev readout showing attributed weapon tier, surface flags, and active pool/decal counts.
- [ ] `[P2]` `[Easy]` **Separate `cg_sofiaBloodMist` toggle:** Allow players to toggle hit mist independently of decals/pools.
- [ ] `[P2]` `[Medium]` **Distant LOD fade:** Skip spawning micro-droplets and cloth dust beyond `1200` units to save particle budget in sniper missions.
- [ ] `[P2]` `[Easy]` **PK3-free procedural fallback:** If `zzzz_sofia_blood.pk3` is missing, fall back gracefully to stock MoHAA blood shaders instead of returning early.

---

## 3. Non-Hitscan Ballistics & Dynamic Crosshair (`g_sofia_ballistics.*`, `cg_sofia_crosshair.*`, `sofia_weapon_registry.h`)

### Fixes (20)
- [ ] `[P0]` `[Medium]` **Separate MP Bots (`PlayerBot`) from Human Players:** Check `owner->IsSubclassOfBot()` (or `SVF_BOT`) in `g_sofia_ballistics.cpp` so MP bots use `g_sofiaBallisticsAI` instead of `g_sofiaBallisticsPlayer`.
- [ ] `[P1]` `[Hard]` **Client/server bloom sync on `cg_sofiaCrosshairSpread`:** Account for weapon fire-rate cooldown, reload state, and weapon-switch animations so client crosshair bloom doesn't drift from server spread.
- [ ] `[P1]` `[Medium]` **Crosshair hiding during cinematics/menus/dead:** Ensure `CG_SofiaCrosshair_Draw` suppresses cleanly when dead, spectating, or in letterbox cutscenes.
- [ ] `[P1]` `[Medium]` **Turret & vehicle MG muzzle convergence:** Verify `SofiaBallistics_ConvergeDir` when firing mounted MG42s / Jeep `.30 cal` so rounds don't hit the sandbag/jeep hood in front of the barrel.
- [ ] `[P1]` `[Medium]` **Thin-door & brushmodel penetration:** Ensure `G_Trace` exit-probe handles `SOLID_BMODEL` doors and shutters cleanly without double-damaging the same entity.
- [ ] `[P1]` `[Easy]` **Ricochet minimum speed & angle guard:** Prevent near-zero-velocity bullets from ricocheting multiple times in tight corners.
- [ ] `[P1]` `[Hard]` **Savegame mid-flight bullet pool cleanup:** Clear `s_sofiaBullets[]` and `s_bloomSlots[]` cleanly on `G_InitGame` / `G_LoadGame` so loaded saves never have ghost bullets.
- [ ] `[P1]` `[Medium]` **Dead-shooter `SafePtr` / entity validation:** Verify `attacker` resolution when the shooter dies mid-flight so kill credit and `meansofdeath` don't crash or misattribute.
- [ ] `[P1]` `[Medium]` **Shotgun pellet count parity across `main`/`mainta`/`maintt`:** Cross-check Trench Gun `.tik` `bulletcount` vs `SofiaBallistics_GetWeaponProfile`.
- [ ] `[P2]` `[Easy]` **AI velocity-lead clamping:** Cap AI lead prediction distance/speed so NPCs don't snipe sprinting players across Omaha Beach with 100% accuracy.
- [ ] `[P2]` `[Medium]` **Bullet pool (`768` slots) priority eviction:** Evict oldest/farthest bullet if `MAX_SOFIA_BULLETS` is ever reached during heavy MG42 firefights.
- [ ] `[P2]` `[Medium]` **Tracer cadence per weapon:** Ensure suppressed weapons (`Hi-Standard`, `De Lisle`) emit zero tracers while MGs/turrets emit realistic 1-in-4 tracers.
- [ ] `[P2]` `[Medium]` **Crosshair target-color (`cg_sofiaCrosshairColor`) range & smoke check:** Ensure enemy/friendly color trace respects `MASK_SHOT` and doesn't reveal enemies through opaque walls.
- [ ] `[P2]` `[Easy]` **Sub-stepping `dt` spike guard:** Clamp `level.frametime` in `G_SofiaBallistics_RunFrame` so a frame hitch doesn't cause huge single-step tunneling.
- [ ] `[P2]` `[Easy]` **Melee bash / pistol-whip bypass:** Ensure zero-range melee attacks never enter the ballistic projectile pool.
- [ ] `[P2]` `[Medium]` **Rifle-grenade / mortar secondary mode:** Verify `kar98_mortar` / `gewehrgranate` secondary fire uses native projectile launch while primary fire uses `KAR98K` ballistics.
- [ ] `[P2]` `[Easy]` **HiDPI crosshair tick scaling:** Clamp `tickLen` and `tickThick` cleanly at 720p, 1080p, 1440p, and 4K.
- [ ] `[P2]` `[Medium]` **Sniper zeroing (`zeroDist`) verification:** Confirm `Springfield`, `Kar98k Zf.39`, `SVT-40`, and `Enfield L42A1` hit dead-on at their calibrated zero distance.
- [ ] `[P2]` `[Medium]` **Water entry drag:** Increase aerodynamic drag sharply when a bullet's trace enters `CONTENTS_WATER` (Omaha Beach).
- [ ] `[P2]` `[Medium]` **Penetration sound & spark effect:** Emit distinct wood/metal/glass exit impact effects when a round punches through cover.

### Improvements & New Features (10)
- [ ] `[P1]` `[Easy]` **Crosshair QoL customization CVars:** Add `cg_sofiaCrosshairSize`, `cg_sofiaCrosshairThick`, `cg_sofiaCrosshairDot`, `cg_sofiaCrosshairAlpha`, and `cg_sofiaCrosshairStatic`.
- [ ] `[P1]` `[Medium]` **Supersonic crack / whiz-by audio:** Trigger a subtle client-side crack/whiz sound when an enemy supersonic bullet passes within `~96` units of the player camera.
- [ ] `[P1]` `[Medium]` **Ricochet spark & whine:** Spawn directional sparks and a metallic ricochet whine on shallow-angle stone/metal bounces.
- [ ] `[P2]` `[Easy]` **Hit-marker /armor feedback (optional):** Subtle, toggleable (`cg_sofiaHitMarker 0` default off) crisp tick on confirmed hits.
- [ ] `[P2]` `[Medium]` **Helmet-pop kinetic threshold:** Scale helmet knockoff chance with remaining bullet velocity/energy at impact.
- [ ] `[P2]` `[Medium]` **Ballistic windage (optional):** Gentle wind drift on long-range outdoor sniper maps (`m5l1`, `m3l1`).
- [ ] `[P2]` `[Medium]` **Weapon-inspect / zeroing HUD indicator:** Brief subtle HUD readout of current weapon caliber & zero distance on weapon switch.
- [ ] `[P2]` `[Medium]` **Penetration-kill feed / icon:** Distinct icon or log tag when a kill occurs through cover.
- [ ] `[P2]` `[Medium]` **Live ballistic debug trajectories (`g_sofiaBallisticsDebug`):** Draw temporary colored line segments (green=flight, yellow=penetration, red=ricochet) for testing.
- [ ] `[P2]` `[Easy]` **AI suppression reaction:** Notify nearby NPCs when player bullets snap/impact close to them even without a direct hit.

---

## 4. World-Space Overlay (`code/sofia/cgame/cg_sofia_overlay.*`)

### Fixes (20)
- [ ] `[P0]` `[Medium]` **Hook up `CG_SofiaOverlay_ParseMarkers()`:** Wire `sofiamarkers` server command in `cg_servercmds.c` and add `g_sofia_overlay.cpp` to scan `trigger_changelevel` (`EXIT`) and player spawn (`ENTRY`) entities so `cg_sofiaNavOverlay` actually populates markers!
- [ ] `[P1]` `[Medium]` **Use real font width for pill backgrounds:** Measure localized `line` with `cgi.R_GetTextWidth` (or font metrics) instead of `strlen(line) * 7.2f` so wide/narrow characters don't clip or leave huge gaps.
- [ ] `[P1]` `[Easy]` **Hide overlay during cutscenes, scoreboard, & sniper zoom:** Suppress `CG_SofiaOverlay_Draw()` when zoomed (`STAT_INZOOM <= 30`), in scoreboard, intermission, or letterbox cinematics.
- [ ] `[P1]` `[Easy]` **Truncate overly long HUD objective names:** Cap/ellipsize (`...`) objective labels past ~32–40 chars so long mission descriptions don't span half the screen.
- [ ] `[P1]` `[Medium]` **De-overlap / stack nearby markers:** Offset screen-space pills vertically when two objectives or exits project within `~20px` of each other.
- [ ] `[P1]` `[Medium]` **Highlight `OBJ_FLAG_CURRENT`:** Visually distinguish the active/primary objective (brighter accent/border) from secondary active objectives.
- [ ] `[P1]` `[Medium]` **Ultrawide & HiDPI scaling:** Scale `dotOut`, `dotIn`, `h`, and screen-edge margins (`18.0f`) by `cgs.uiHiResScale[0]` so 4K/1440p overlays match 1080p proportions.
- [ ] `[P1]` `[Easy]` **Offscreen directional chevron/clamp:** Clamp offscreen dots along the exact ray from screen center to projected edge rather than snapping to `±(halfW - 18)`.
- [ ] `[P2]` `[Easy]` **`CG_SofiaOverlay_Reset()` on level/demo change:** Verify `s_navMarkers` clears cleanly on map_restart and demo seek.
- [ ] `[P2]` `[Easy]` **Validate `CS_OBJECTIVES` `"loc"` parsing:** Guard against `(0, 0, 0)` or `"none"` objective locations cleanly.
- [ ] `[P2]` `[Easy]` **Strip color codes (`^1`, `^2`) from localized objective text:** Ensure any embedded Quake color escapes in `.loc` strings don't render literally.
- [ ] `[P2]` `[Easy]` **LOS trace skip entity:** Skip `cg.snap->ps.clientNum` and `MASK_SOLID` with `cliptoentities = qfalse` so friendly NPCs don't block `cg_sofiaOverlayLOS`.
- [ ] `[P2]` `[Medium]` **Smooth alpha fade near `cg_sofiaOverlayMaxDist`:** Fade out smoothly over the last `15m` instead of popping off at `distM > maxDist`.
- [ ] `[P2]` `[Easy]` **Reset `cgi.R_SetColor(NULL)` on early return:** Ensure color state is never left dirty.
- [ ] `[P2]` `[Easy]` **Zero-FOV guard:** Guard against `fov_x <= 0` or `fov_y <= 0` during camera transitions.
- [ ] `[P2]` `[Medium]` **Singleplayer vs Multiplayer gating:** Optionally disable or restrict `cg_sofiaNavOverlay` in competitive MP modes.
- [ ] `[P2]` `[Easy]` **`cvar_sofia_manifest.h` sync:** Verify all 9 overlay CVars serialize cleanly to `sofia_cvars.cfg`.
- [ ] `[P2]` `[Easy]` **Compile-guard test (`USE_SOFIA_OVERLAY 0`):** Add `USE_SOFIA_OVERLAY` to `tests/test_sofia_compile_guards.c`.
- [ ] `[P2]` `[Easy]` **In-game `cg_sofiaObjectiveOverlay` toggle:** Verify toggling `0/1` takes effect immediately without map reload.
- [ ] `[P2]` `[Medium]` **Vertical `ENTRY`/`EXIT` trigger center:** Use `(absmin + absmax) * 0.5f` for `trigger_changelevel` brush entities (whose `origin` is often `(0,0,0)`).

### Improvements & New Features (10)
- [ ] `[P1]` `[Medium]` **Hold-key quick-peek (`+sofia_overlay` / `TAB`):** Optional mode to show the overlay only while holding Objectives/Map key.
- [ ] `[P1]` `[Medium]` **Objective completion flash:** Brief green fade-out animation when an objective transitions to `OBJ_FLAG_COMPLETED`.
- [ ] `[P1]` `[Medium]` **Compass-bar integration:** Optional minimal ticks along the top compass/edge showing objective bearing.
- [ ] `[P2]` `[Medium]` **Distance-based auto-declutter:** Automatically collapse distant (`> 60m`) labels to dots while keeping near objectives labeled.
- [ ] `[P2]` `[Easy]` **Custom color CVars:** Allow players to customize Objective, Entry, and Exit accent colors.
- [ ] `[P2]` `[Medium]` **Vehicle / tank objective icon:** Distinct marker style when the objective target is a tank or AA gun.
- [ ] `[P2]` `[Medium]` **Elevation indicator (`▲` / `▼`):** Show a small up/down arrow when an objective is >4m above or below the player's floor.
- [ ] `[P2]` `[Easy]` **Demo / spectator toggle:** Allow hiding overlay during cinematic demo playback.
- [ ] `[P2]` `[Medium]` **Smooth screen-space interpolation:** Dampen marker jitter when strafing rapidly.
- [ ] `[P2]` `[Easy]` **Unit tests (`test_sofia_overlay.c`):** Add standalone unit tests for `CS_OBJECTIVES` parsing, projection math, and offscreen clamping.

---

## 5. OpenAL EFX Spatial Audio & Acoustics (`code/sofia/client/snd_sofia_*`)

### Fixes (20)
- [ ] `[P0]` `[Hard]` **Door/bmodel occlusion sync (`CM_RayTraceReadOnly`):** Verify dynamic `SOLID_BMODEL` doors update their collision state cleanly for the off-thread audio worker.
- [ ] `[P1]` `[Medium]` **Corner-peeking occlusion smoothing:** Smooth LPF cutoff transitions over `~80–120 ms` so peeking around a doorway doesn't cause an abrupt audio pop.
- [ ] `[P1]` `[Hard]` **`snd_sofia_worker` clean shutdown on `snd_restart`:** Drain and join the worker thread before tearing down OpenAL context or unloading `cm` world data.
- [ ] `[P1]` `[Medium]` **`s_sofiaHotplug` PulseAudio/PipeWire debounce:** Add a `~250 ms` debounce on device-switch events so rapid PipeWire profile changes don't trigger repeated `ALC_SOFT_reopen_device` calls.
- [ ] `[P1]` `[Easy]` **`s_sofiaLoopPhaseLock` pause/load drift:** Reset phase-lock timestamps on `CL_LoadGame` / pause so ambient loops don't jump awkwardly.
- [ ] `[P1]` `[Easy]` **EAXREVERB outdoor clamping (`m3l1`, `m5l1`):** Ensure huge outdoor maps with high sky-ray ratios keep reverb decay subtle and dry instead of sounding like a cavern.
- [ ] `[P1]` `[Easy]` **`s_sofiaBlastDuck` overlapping explosions:** Use max-hold + smooth exponential release instead of resetting ducking on each grenade.
- [ ] `[P1]` `[Easy]` **`s_sofiaResampler` fallback:** Gracefully fall back to `0` (default) when `AL_SOFT_source_resampler` is unavailable on system OpenAL.
- [ ] `[P2]` `[Hard]` **Terrain heightmap acoustic raytrace:** Verify `CM_RayTraceReadOnly` hits outdoor terrain ridges for accurate valley/hill occlusion.
- [ ] `[P2]` `[Hard]` **Worker queue overflow telemetry:** Track dropped raytrace requests in `sofia_profiler` instead of silently overwriting.
- [ ] `[P2]` `[Easy]` **HRTF (`s_sofiaHRTF`) live toggle:** Allow toggling HRTF without requiring `snd_restart`.
- [ ] `[P2]` `[Easy]` **2D UI / music / announcer bypass:** Ensure menu clicks, objective chimes, and briefing voices bypass 3D occlusion, reverb, and air absorption.
- [ ] `[P2]` `[Easy]` **Player own-gunshot / footstep bypass:** Never occlude the local player's own weapon or footsteps.
- [ ] `[P2]` `[Medium]` **Submerged (`MASK_WATER`) underwater LPF:** Apply consistent underwater muffling when the listener's head is below water.
- [ ] `[P2]` `[Medium]` **`s_sofiaMicroVar` pitch bounds:** Keep pitch micro-variation tight (`±2–3%`) on dialogue/voices so speech never sounds cartoonish.
- [ ] `[P2]` `[Hard]` **`s_sofiaDiffraction` CPU budget:** Cap diffraction rays per frame to keep audio worker latency under `1 ms`.
- [ ] `[P2]` `[Medium]` **`ALC_OUTPUT_LIMITER_SOFT` verification:** Log actual limiter status at startup in `S_AL_Init`.
- [ ] `[P2]` `[Easy]` **`s_sofia_reopen` command safety:** Guard against calling `s_sofia_reopen` before OpenAL device initialization.
- [ ] `[P2]` `[Hard]` **Memory barrier / atomics on worker ring:** Audit shared state between main thread and `snd_sofia_worker` under ThreadSanitizer.
- [ ] `[P2]` `[Medium]` **Spearhead / Breakthrough ambient loop parity:** Verify all `mainta`/`maintt` loop channels register phase-lock cleanly.

### Improvements & New Features (10)
- [ ] `[P1]` `[Medium]` **Distant gunfire bass-rolloff & echo:** Scale distant rifle/MG shots (`> 40m`) with realistic outdoor slapback echo and low-pass air absorption.
- [ ] `[P1]` `[Medium]` **Indoor/outdoor rain & wind muffling:** Automatically muffle weather loops (`m1l1`, `m5l1`) when stepping inside bunkers or buildings.
- [ ] `[P2]` `[Medium]` **Ear-ringing / tinnitus on close explosions (optional):** Brief, subtle high-frequency attenuation + fade-in after surviving a close grenade/artillery blast.
- [ ] `[P2]` `[Medium]` **Material-aware footstep reverb:** Slightly brighter early reflections on stone/metal corridors vs. snow/dirt.
- [ ] `[P2]` `[Easy]` **Headphone vs. Speaker preset (`s_sofiaAudioProfile`):** One-CVar preset switching HRTF + crossfeed + limiter tuning.
- [ ] `[P2]` `[Medium]` **Voice-over clarity boost:** Slight presence boost on squad/radio dialogue during heavy combat.
- [ ] `[P2]` `[Medium]` **Acoustic debug visualizer (`s_sofiaAcousticDebug`):** Draw occlusion/reverb ray hits and room-size readout in-game.
- [ ] `[P2]` `[Medium]` **Per-map reverb overrides:** Optional `.cfg` / table overrides for iconic spaces (churches, submarine pens, bunkers).
- [ ] `[P2]` `[Medium]` **Doppler effect on passing rockets/shells:** Subtle pitch shift on Bazooka/Panzerschreck/88mm flybys.
- [ ] `[P2]` `[Hard]` **Async `.wav`/`.mp3` preload:** Offload large ambient sound decoding to avoid frame hitches on level load.

---

## 6. Discord Rich Presence & Historical HUD Weapon Names (`cl_sofia_discord*`, `sofia_weapon_registry.h`)

### Fixes (20)
- [ ] `[P0]` `[Easy]` **Flatpak / Snap Discord IPC socket paths:** Probe `$XDG_RUNTIME_DIR/app/com.discordapp.Discord/discord-ipc-*` and `$XDG_RUNTIME_DIR/snap.discord/discord-ipc-*` in addition to `$XDG_RUNTIME_DIR/discord-ipc-*`.
- [ ] `[P1]` `[Easy]` **JSON string escaping:** Escape `"` and `\` in map names, server names, and weapon names before building the Discord IPC JSON payload.
- [ ] `[P1]` `[Medium]` **Reconnect backoff when Discord restarts:** Use exponential backoff (`4s -> 8s -> 16s -> 30s`) instead of polling every 4s when Discord isn't running.
- [ ] `[P1]` `[Medium]` **`cl_sofiaDiscordShowServer` privacy:** Mask/hide server IP/hostname when `g_password` / `sv_privatePassword` is set or on local LAN.
- [ ] `[P1]` `[Medium]` **Timer mode (`cl_sofiaDiscordTimerMode`) on pause:** Freeze or handle elapsed timer cleanly when sitting in main menu vs. active mission.
- [ ] `[P1]` `[Medium]` **Spearhead (`mainta`) & Breakthrough (`maintt`) map table audit:** Verify every mission `.bsp` name in `mainta` and `maintt` maps to a clean human-readable mission title.
- [ ] `[P2]` `[Easy]` **Custom mod map fallback:** Format unknown `.bsp` names cleanly (strip `dm/`/`obj/` prefixes, title-case) instead of showing raw filenames.
- [ ] `[P2]` `[Medium]` **Narrow/4:3 HUD weapon name truncation:** Ensure long historical weapon names fit cleanly in `cl_uistd.cpp` HUD boxes.
- [ ] `[P2]` `[Medium]` **Thread-safe shutdown:** Join `s_rpcThread` with a bounded timeout on `CL_Shutdown` so the client never hangs on exit if Discord IPC is blocked.
- [ ] `[P2]` `[Hard]` **Non-blocking `connect()`:** Use `O_NONBLOCK` or short timeout so a hung Discord socket never stalls the worker thread.
- [ ] `[P2]` `[Medium]` **Mounted turret weapon display:** Show `MG42 (Mounted)` / `Browning M1919 (.30 Cal)` when manning a turret.
- [ ] `[P2]` `[Medium]` **Spectator / dead state:** Report `"Spectating"` / `"KIA"` cleanly in `cl_sofiaRpcState`.
- [ ] `[P2]` `[Easy]` **Singleplayer difficulty display:** Verify `skill` CVar mapping (`Easy` / `Normal` / `Hard`) across all 3 campaigns.
- [ ] `[P2]` `[Easy]` **HP % clamping:** Clamp displayed HP% to `[0, 100]` when overhealed or dead.
- [ ] `[P2]` `[Easy]` **Emoji toggle (`cl_sofiaDiscordEmojis`) live update:** Force an immediate presence refresh when toggling `cl_sofiaDiscordEmojis`.
- [ ] `[P2]` `[Easy]` **Zero-allocation payload formatting:** Ensure `snprintf` return values are checked against buffer size to prevent truncated JSON.
- [ ] `[P2]` `[Medium]` **Windows/MinGW stub parity:** Keep `#ifdef _WIN32` / non-Linux stubs compiling cleanly if cross-compiled.
- [ ] `[P2]` `[Easy]` **`sofia_weapon_registry.h` duplicate-check:** Add a unit test asserting every `sofiaWeaponId_t` has a non-empty HUD name and valid ballistic profile.
- [ ] `[P2]` `[Medium]` **Menu state detection:** Distinguish `CA_DISCONNECTED` (Main Menu) from `CA_LOADING` (Loading Mission).
- [ ] `[P2]` `[Medium]` **`cl_sofiaDiscordRPC 0` immediate clear:** Send a clear-activity frame (`DISCORD_OP_FRAME` with null activity) before closing the socket when disabled live.

### Improvements & New Features (10)
- [ ] `[P1]` `[Medium]` **Campaign art / expansion icons:** Distinct Discord large-image keys for Allied Assault, Spearhead, and Breakthrough.
- [ ] `[P1]` `[Medium]` **Objective progress in RPC:** Show `"Objectives: 2/4"` in the Discord details line.
- [ ] `[P2]` `[Medium]` **MP game mode & score:** Show `TDM` / `Objective` / `FFA` and K/D or team score in multiplayer.
- [ ] `[P2]` `[Medium]` **Weapon icon / caliber tooltip on HUD:** Show caliber (e.g. `.30-06`, `7.92×57mm`) alongside the historical weapon name.
- [ ] `[P2]` `[Medium]` **Killstreak / accuracy summary:** Optional end-of-mission summary in console/HUD.
- [ ] `[P2]` `[Easy]` **Custom Discord App ID CVar:** Allow modders to override `DISCORD_APP_ID`.
- [ ] `[P2]` `[Medium]` **Steam / GOG playtime-safe idle detection:** Show `"Idle (Paused)"` when the game is paused for >60s.
- [ ] `[P2]` `[Medium]` **Rich Presence preview command (`cl_sofia_rpc_dump`):** Print the exact current JSON payload to console for debugging.
- [ ] `[P2]` `[Medium]` **Localization support:** Allow `.loc` overrides for historical weapon names if desired.
- [ ] `[P2]` `[Easy]` **Unit test for JSON escaping:** Add edge-case tests in `test_sofia_discord_rpc.c` for quotes, backslashes, and UTF-8.

---

## 7. Engine QoL, Profiler, PK3 Cache, SDL3 Input & Build Pipeline

### Fixes (20)
- [ ] `[P0]` `[Easy]` **Update `test_sofia_compile_guards.c`:** Add `USE_SOFIA_OVERLAY` and `USE_SOFIA_BALLISTICS` compile-off checks so `-DUSE_SOFIA_*=0` is verified.
- [ ] `[P1]` `[Easy]` **`sofia_cvars.cfg` default migration:** Handle cases where an existing `~/.openmohaa/main/sofia_cvars.cfg` has stale old defaults (e.g., `cg_sofiaBloodLens "0"` from an earlier build).
- [ ] `[P1]` `[Medium]` **`fs_pk3Cache` invalidation on modified `.pk3`:** Compare file `mtime` and `size` alongside filename in `pk3cache.dat` so rebuilding `zzzz_sofia_blood.pk3` always invalidates the cache.
- [ ] `[P1]` `[Hard]` **SDL3 Wayland relative-mouse Alt-Tab recovery:** Re-grab relative mouse mode cleanly when refocusing the window on Wayland/Hyprland/KDE/GNOME.
- [ ] `[P1]` `[Medium]` **`com_microFramePacing` laptop/VRR tuning:** Yield with `usleep`/`nanosleep` until the last `~200 µs` before spin-waiting to avoid burning 100% of one CPU core on laptops.
- [ ] `[P1]` `[Medium]` **`uiconsole.cpp` TAB autocomplete edge cases:** Handle quoted arguments and trailing spaces cleanly in both `UIConsole` and `UIDMConsole`.
- [ ] `[P2]` `[Easy]` **`sofia_profiler` Perfetto JSON escaping:** Escape zone/thread names in `sofia_prof_dump` so traces always load cleanly in `ui.perfetto.dev`.
- [ ] `[P2]` `[Easy]` **`sofia_profiler` ring-buffer wraparound:** Guard against torn reads if `sofia_prof_dump` runs while zones are actively recording.
- [ ] `[P2]` `[Medium]` **`Com_AutoHunkMegs` upper bound:** Verify `size_t` arithmetic on systems with >32 GB RAM doesn't overflow any legacy `int` hunk checks.
- [ ] `[P2]` `[Easy]` **Cross-expansion `sofia_cvars.cfg` write-back:** Ensure changing a Sofia CVar in `mainta` or `maintt` writes back to `main/sofia_cvars.cfg` immediately.
- [ ] `[P2]` `[Easy]` **`build.sh --test` compiler warning gate:** Treat new `-Wall` warnings in `code/sofia/` as errors in test mode.
- [ ] `[P2]` `[Medium]` **`build.sh` PGO training map:** Verify `m1l1` PGO training exits cleanly without hanging if audio/video devices are headless.
- [ ] `[P2]` `[Medium]` **Stale `lib/` pruning in GOG staging:** Prune old unused `.so`s from `GOG/lib/` just like RealRTCW's `build.sh` does.
- [ ] `[P2]` `[Easy]` **`tests/test_sofia_cvar_manifest.c` parity:** Add a manifest consistency test in OpenMoHAA verifying every CVar in `cvar_sofia_manifest.h` is registered and documented.
- [ ] `[P2]` `[Hard]` **`SDL_HINT_MOUSE_RELATIVE_SYSTEM_SCALE`:** Verify raw mouse input on XWayland vs native Wayland.
- [ ] `[P2]` `[Medium]` **Crash/signal handler cleanup:** Restore mouse grab and terminal state cleanly on `SIGSEGV`/`SIGTERM`.
- [ ] `[P2]` `[Hard]` **`fs_homepath` override:** Ensure `pk3cache.dat` and `vkpipelines.bin` respect `+set fs_homepath <dir>` consistently.
- [ ] `[P2]` `[Easy]` **Console history persistence:** Save/restore console command history across sessions (`~/.openmohaa/main/console_history.txt`).
- [ ] `[P2]` `[Easy]` **`MAX_CVARS 4096` warning:** Log a clear warning if CVar count ever approaches 90% of `MAX_CVARS`.
- [ ] `[P2]` `[Easy]` **Distrobox container check:** Give a clear error message in `build.sh` if `fedora` distrobox container isn't initialized.

### Improvements & New Features (10)
- [ ] `[P1]` `[Hard]` **In-game Sofia Settings Menu:** Add a clean UI tab/submenu for toggling Sofia Blood, Ballistics, Crosshair, Overlay, and Audio CVars without using the console.
- [ ] `[P1]` `[Easy]` **`sofia_reset_cvars` console command:** One-command reset of all Sofia CVars back to `cvar_sofia_manifest.h` defaults.
- [ ] `[P2]` `[Medium]` **Live `sofia_prof` on-screen mini-graph:** Compact frametime + GPU pass sparkline in the corner.
- [ ] `[P2]` `[Medium]` **Quicksave / quickload backup rotation:** Keep last 3 quicksaves (`quicksave_1..3`) to prevent accidental overwrite softlocks.
- [ ] `[P2]` `[Medium]` **Auto-exec per-expansion (`autoexec_aa.cfg`, `autoexec_sh.cfg`, `autoexec_bt.cfg`):** Optional per-campaign autoexecs.
- [ ] `[P2]` `[Medium]` **Mod-safe `pk3` conflict detector:** Warn in console when two `.pk3` files override the same `.tik` or `.shader`.
- [ ] `[P2]` `[Easy]` **Controller/gamepad gyro & deadzone presets:** Expose SDL3 gamepad deadzone/curve CVars.
- [ ] `[P2]` `[Hard]` **Headless benchmark mode (`+set sofia_bench 1`):** Automated timedemo/flythrough outputting min/avg/1%-low FPS and GPU time.
- [ ] `[P2]` `[Hard]` **GitHub Actions CI workflow:** Run `--no-pgo --test` and `--sanitizers` on every push.
- [ ] `[P2]` `[Easy]` **Unified `SOFIA_VERSION` string:** Print git commit hash + build date in console banner and `version` command.

---

## Future Roadmap & Cross-Project Parity

### Additional Cross-Project Fixes (10)
- [ ] `[P1]` `[Medium]` **Steam Deck / 1280×800 HUD & gamepad scaling:** Verify all Sofia overlays, crosshairs, and blood lens flecks scale cleanly at 16:10 `1280×800`. `[Shared w/ RealRTCW]`
- [ ] `[P1]` `[Medium]` **Multi-monitor cursor confinement:** Ensure SDL3 relative mouse mode stays confined to the active game window on multi-monitor Wayland/X11. `[Shared w/ RealRTCW]`
- [ ] `[P1]` `[Medium]` **Alt-Tab audio/video sync:** Pause/resume looping ambient audio cleanly on window focus loss when `s_muteWhenUnfocused` is set. `[Shared w/ RealRTCW]`
- [ ] `[P2]` `[Easy]` **Savegame forward-compatibility check:** Log a clean warning if a savegame was created with a different `USE_SOFIA_*` compile configuration. `[Shared w/ RealRTCW]`
- [ ] `[P2]` `[Medium]` **Mod-load crash guards:** Validate `.tik`/`.weap` missing-asset fallbacks so third-party custom maps don't abort on missing Sofia shaders. `[Shared w/ RealRTCW]`
- [ ] `[P2]` `[Medium]` **Wayland HDR / color-management readiness:** Prepare swapchain surface format selection for `VK_EXT_swapchain_colorspace` when available. `[Shared w/ RealRTCW]`
- [ ] `[P2]` `[Easy]` **Config backup before migration:** Auto-backup `sofia_cvars.cfg` to `sofia_cvars.cfg.bak` before writing updated defaults. `[Shared w/ RealRTCW]`
- [ ] `[P2]` `[Medium]` **High-DPI console font scaling:** Scale `UIConsole` / `Con_DrawConsole` font size cleanly on 4K displays. `[Shared w/ RealRTCW]`
- [ ] `[P2]` `[Easy]` **Locale-independent float parsing:** Ensure `atof`/`sscanf` in Sofia config/marker parsers never break under comma-decimal `LC_NUMERIC` locales. `[Shared w/ RealRTCW]`
- [ ] `[P2]` `[Medium]` **Graceful OOM / pool-exhaustion logging:** Emit a one-time rate-limited warning if any ring buffer (`s_corpsePools`, `s_footprints`, `s_sofiaBullets`) wraps rapidly. `[Shared w/ RealRTCW]`

### Future Feature Ideas (15)
- [ ] `[P1]` `[Hard]` **Shared `sofia-common` header library:** Unify `cg_sofia_blood_math.h`, `sofia_acoustic_shared_math.h`, and `com_sofia_profiler_math.h` into a shared submodule/package between OpenMoHAA and RealRTCW. `[Shared w/ RealRTCW]`
- [ ] `[P1]` `[Medium]` **Physical shell-casing ejection & ground bounce audio:** Spawn client-side brass casings with surface-aware clink sounds (metal/stone/wood/snow). `[Shared w/ RealRTCW]`
- [ ] `[P1]` `[Medium]` **Weather-reactive breath vapor & wet surfaces:** Subtle cold-breath puffs on snow maps (`m5l1`, Ardennes) and damp specular sheen during rain. `[Shared w/ RealRTCW]`
- [ ] `[P2]` `[Medium]` **Destructible glass & wood micro-debris:** Lightweight client-side splinters/shards on bullet penetration impacts. `[Shared w/ RealRTCW]`
- [ ] `[P2]` `[Medium]` **Weapon inspection / idle fidgets:** Optional keybind to inspect weapon markings and check ammo/zeroing. `[Shared w/ RealRTCW]`
- [ ] `[P2]` `[Hard]` **Photo Mode / Freecam (`sofia_photomode`):** Freeze world time, hide HUD, and allow free camera + FOV/DOF/tilt controls for screenshots. `[Shared w/ RealRTCW]`
- [ ] `[P2]` `[Medium]` **Per-map graphics & audio profiles:** Auto-load `maps/<mapname>_sofia.cfg` for per-level view-distance or reverb tuning. `[Shared w/ RealRTCW]`
- [ ] `[P2]` `[Medium]` **Dynamic music intensity:** Smoothly crossfade combat/ambient music stems based on alert/combat state. `[Shared w/ RealRTCW]`
- [ ] `[P2]` `[Easy]` **Minimalist compass / bearing strip:** Optional subtle top-edge N/E/S/W strip with objective ticks. `[Shared w/ RealRTCW]`
- [ ] `[P2]` `[Medium]` **Kill-feed / combat log (optional):** Subtle console/HUD log of weapon, distance, and hit location. `[Shared w/ RealRTCW]`
- [ ] `[P2]` `[Hard]` **Instant replay / last-kill cam buffer:** Record last 5 seconds of client snapshots for optional death-cam replay. `[Shared w/ RealRTCW]`
- [ ] `[P2]` `[Easy]` **Customizable HUD color themes:** Accent color presets (Olive Drab, Wehrmacht Grey, Brass, Minimal White) for Sofia overlays. `[Shared w/ RealRTCW]`
- [ ] `[P2]` `[Medium]` **Controller gyro aim tuning:** Native SDL3 gyro-to-mouse with ADS-only activation CVar. `[Shared w/ RealRTCW]`
- [ ] `[P2]` `[Easy]` **Automated regression screenshot suite:** Scripted map-flythroughs comparing Vulkan vs OpenGL1 golden frames. `[Shared w/ RealRTCW]`
- [ ] `[P2]` `[Medium]` **In-game CVar search & live preview:** Filterable console/UI CVar browser showing live descriptions from `cvar_sofia_manifest.h`. `[Shared w/ RealRTCW]`

---

## Decoupling & Modularization Plan

### 1. Extract into a Shared `sofia-common` Library (Eliminate Cross-Repo Duplication)
- [ ] `[P1]` `[Easy]` **Share `com_sofia_profiler.{c,h}` + `com_sofia_profiler_math.h`** (548 + 455 lines, identical across both repos). `[Shared w/ RealRTCW]`
- [ ] `[P1]` `[Easy]` **Share `snd_sofia_reverb.{c,h}` + `snd_sofia_reverb_math.h`** (468 + 293 lines, ~99% identical). `[Shared w/ RealRTCW]`
- [ ] `[P1]` `[Easy]` **Share `snd_sofia_acoustics.{c,h}` + `snd_sofia_acoustics_math.h`** (320 + 260 lines, ~99% identical). `[Shared w/ RealRTCW]`
- [ ] `[P1]` `[Medium]` **Share `snd_sofia_worker.{c,h}` + `snd_sofia_occlusion.{c,h}`** (432 + 573 lines, parameterize `CM_RayTraceReadOnly`). `[Shared w/ RealRTCW]`
- [ ] `[P1]` `[Easy]` **Share `sofia_acoustic_shared_math.h` + `fs_sofia_pk3cache_math.h`.** `[Shared w/ RealRTCW]`
- [ ] `[P1]` `[Medium]` **Extract `cl_sofia_discord_ipc.c`:** Separate POSIX socket/JSON/worker thread from per-game state/tables. `[Shared w/ RealRTCW]`
- [ ] `[P1]` `[Medium]` **Split `cg_sofia_blood_math.h` (1,314 lines):** Separate shared physics/pools/footprints/lens math from the per-game weapon-tier classifier. `[Shared w/ RealRTCW]`
- [ ] `[P1]` `[Medium]` **Split `g_sofia_ballistics_math.h` (525 lines):** Separate shared step/drag/zero/bloom/penetration/ricochet math from the per-game weapon table. `[Shared w/ RealRTCW]`
- [ ] `[P2]` `[Easy]` **Extract `cg_sofia_overlay_math.h`:** Share projection, offscreen ray-clamp, distance fade, and pill de-overlap math. `[Shared w/ RealRTCW]`
- [ ] `[P2]` `[Easy]` **Share `tools/gen_sofia_blood_pk3.py`:** Move to shared tooling so `zzzz_sofia_blood.pk3` builds from one place for both games. `[Shared w/ RealRTCW]`

### 2. Split Oversized Monolithic Sofia Files
- [x] `[P1]` `[Medium]` **Split `cg_sofia_blood.cpp` (1,313 lines)** into focused submodules: `cg_sofia_blood.cpp` (CVars/media/reset), `cg_sofia_blood_particles`, `cg_sofia_blood_decals`, `cg_sofia_blood_pools`, `cg_sofia_blood_footprints`, and `cg_sofia_blood_lens`. `[Shared w/ RealRTCW]`

### 3. Decouple Upstream Engine Hooks & Build Tooling
- [ ] `[P1]` `[Easy]` **Clean `cg_marks.c` lifetime hook:** Replace inline `static cvar_t *s_bloodTimeCvar` lookup with a 1-line `CG_SofiaBlood_GetMarkLifetimeMs()` helper in `cg_sofia_blood.h`.
- [ ] `[P1]` `[Medium]` **Add `code/sofia/game/g_sofia_overlay.cpp`:** Scan `trigger_changelevel` / spawns on the server so `cg_sofia_overlay.cpp` stays purely visual.
- [ ] `[P2]` `[Medium]` **Extract shared `tools/sofia_build_lib.sh`:** Deduplicate Distrobox bootstrap, `mimalloc`/`zlib-ng` caching, `patchelf` `$ORIGIN/lib` bundling, and host `ldd` checks. `[Shared w/ RealRTCW]`

