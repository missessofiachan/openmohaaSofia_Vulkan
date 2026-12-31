# Sofia audio changes: OpenMoHAA to RealRTCW

This records completed OpenMoHAA changes for a later RealRTCW port. It does
not mark the audio audit checklist as completed.

## Optional voice clarity

- `s_sofiaVoiceClarity` is archived and defaults to `0`; register it in the
  RealRTCW CVar manifest and its OpenAL initialization with the same default.
- In `code/client/snd_openal_new.cpp`, a recognized gunfire or explosion sound
  starts a four-second combat window while the client is active. Within that
  window, newly started dialogue receives a 1.2x source gain. Dialogue is
  identified by OpenMoHAA's `CHAN_DIALOG` / `CHAN_DIALOG_SECONDARY` channels
  or the existing Sofia voice-path classifier. Gunfire/explosion recognition
  also uses that classifier. The window resets when sounds stop or sound
  restarts; unsigned milliseconds handle timer wrap.
- OpenMoHAA applies the multiplier in its 2D and 3D source-start paths. Its
  `set_3d()` resets the source gain, so the 3D boost must be applied after
  that call. RealRTCW's OpenAL backend and channel identifiers differ: find
  the equivalent source-start and channel-reuse paths rather than copying the
  call sites blindly. Preserve the existing gain when the setting is off.
- This is a gain adjustment, not a frequency-selective presence EQ. OpenAL's
  maximum source gain and limiter may reduce its audible effect. The toggle
  affects newly started sounds, not those already playing. Filename-based
  classification is heuristic, so custom sound packs may not be recognized.
- The pure window/gain decision is in
  `code/sofia/client/snd_sofia_acoustics_math.h`; boundary, disabled,
  non-voice and timer-wrap tests are in `tests/test_sofia_audio_math.c`.
  `tests/test_sofia_cvar_manifest.c` checks the generated default.

For the OpenMoHAA build and focused tests, enter the Fedora Distrobox from
the repository directory and run:

```sh
distrobox enter fedora
cmake --build build/sofia-linux-x86_64 --target openmohaa -j8
gcc -O2 -Wall -Icode tests/test_sofia_audio_math.c -lm -o /tmp/test_sofia_audio_math && /tmp/test_sofia_audio_math
gcc -O2 -Wall -Icode tests/test_sofia_cvar_manifest.c -lm -o /tmp/test_sofia_cvar_manifest && /tmp/test_sofia_cvar_manifest
clang -O1 -g -pthread -fsanitize=thread -Icode tests/test_sofia_audio_worker.c -lm -o /tmp/test_sofia_audio_worker && /tmp/test_sofia_audio_worker
gcc -O2 -DUSE_OPENAL -ffunction-sections -fdata-sections -Icode -Icode/client tests/test_sofia_openal_context.c code/sofia/client/snd_sofia_occlusion.c code/sofia/client/snd_sofia_acoustics.c -Wl,--gc-sections -lopenal -lm -o /tmp/test_sofia_openal_context && ALSOFT_DRIVERS=null /tmp/test_sofia_openal_context
```

In-game audio and the RealRTCW port have not been tested.

## Other OpenMoHAA changes

- Bmodel cache invalidation hashes model ID and every origin and angle float,
  including fractional motion, and invalidates when door tracing is disabled.
  The active traces are still synchronous; moving-door behavior needs in-game
  verification.
- Occlusion moves from fully clear to fully blocked, or back, in 100 ms.
- Underwater low-pass filtering remains active for non-exempt 3D sources
  even when geometry occlusion is disabled, if EFX filters are available.
- Reverb now receives source weight and occlusion in the correct argument
  positions. Outdoor reverb decay is capped at 0.55 s at high sky ratios;
  sky suppression is continuous at the 0.45 boundary.
- Optional map overrides load from `sofia/reverb/<mapname>.cfg` in the
  game's virtual filesystem when the active map changes. For example,
  `main/sofia/reverb/mohdm1.cfg` may contain:

  ```text
  // Both entries are optional.
  wetScale 0.8
  decaySeconds 1.2
  ```

  `wetScale` is limited to 0–1.5 and multiplies the calculated wet gain;
  `decaySeconds` is limited to 0.1–20 seconds and replaces the calculated
  decay. They do not change underwater reverb or enable disabled reverb.
  These files are data, not executable configs: unknown keys, invalid values,
  embedded NULs, and files over 4096 bytes reject the entire override and
  produce a console message. Restart sound or load a different map and return
  after editing.
  The files are read through the virtual filesystem without consuming `.cfg`
  journal entries; overrides are cosmetic and use the local files during replay.
  No map presets are bundled. Parsing is unit-tested; in-game behavior is
  not yet verified.
- Looping 3D sounds whose paths contain `/rain` or `/wind` get a smooth
  indoor low-pass adjustment based on the reverb sky probes. It requires EFX
  and enabled reverb; streamed 2D weather and other path names are unaffected.
- A disconnect must persist for 250 ms before reopening; subsequent failed
  attempts are at least 500 ms apart. Poll throttling preserves the debounce
  state between frames. If `ALC_SOFT_system_events` reports default-playback
  changes, a minimal atomic callback queues them for the main thread; a
  250 ms quiet period coalesces changes before reopening. Explicitly selected
  devices are not switched on default-device events. Notifications are
  disabled on sound shutdown; platforms without the extension retain
  disconnect polling when `ALC_EXT_disconnect` is available. Event timing
  logic is unit-tested; actual PipeWire/PulseAudio switching remains untested.
- Loop phase uses game time rather than wall time. Pause/load and expansion
  parity still require gameplay tests.
- Started non-exempt 3D sounds now trigger the existing concussion state;
  overlapping explosions retain the strongest hit and it decays
  exponentially. The playback path applies gain and high-frequency attenuation,
  including additional ambient-loop ducking. Channel base gain is kept
  separate so loop and volume updates do not compound attenuation. Two-dimensional,
  voice, and listener-exempt sounds are not gain-ducked. Focused state tests
  pass; actual mixing and assets still need in-game verification.
- Micro-variation now reaches new non-exempt 3D sound playback. Recognized
  dialogue varies pitch by at most 2% at strength 1, or 3% at the maximum
  strength of 1.5; its gain is unchanged. Loops and 2D sounds remain
  pitch-locked. Tests exercise bounds and the source-start output.
- Recognized 3D `step` sounds trace the static floor once at source start.
  Their reverb sends reduce high frequencies for snow, carpet, soil and other
  soft surfaces while leaving stone and metal brighter. Unknown materials,
  dynamic brush floors and footsteps with different asset names may not be
  classified; this changes send coloration, not the shared reverb effect's
  early-reflection timing. Material mapping is unit-tested; gameplay is not.
- `s_sofiaTinnitus 1` independently enables a subtle, decaying high-frequency
  attenuation after recognized nearby explosions. It defaults off and
  requires OpenAL EFX. It clears when the player is dead and does not play a
  ringing sample. The null-driver test checks that it works with blast ducking
  disabled.
- Resampler enum calls are skipped when the extension is unavailable, and
  the preset map is reset on sound restart. The reopen command is removed
  on shutdown and refuses to call an uninitialized device.
- HRTF changes request `alcResetDeviceSOFT` when supported, report failures,
  query actual HRTF status, and update the attributes used for device reopen.
- The context attribute list includes only supported extensions and applies
  the requested limiter value explicitly. `tests/test_sofia_openal_context.c`
  checks both limiter settings against OpenAL Soft's headless null driver.
- Worker shutdown processes its pending job and joins before freeing scratch
  state; submission reports failure when paused or stopping. Trace check
  counters reset before signed overflow. The worker remains disconnected from
  the active OpenMoHAA trace path. `tests/test_sofia_audio_worker.c` exercises
  in-flight and pending jobs during shutdown; that test passed under Clang
  ThreadSanitizer, but it is not a full race audit.
- `sofia_prof` reports worker submissions lost to lock contention, paused or
  stopped workers, and replacement of a pending job. Counters are atomic;
  they will normally remain zero until the worker is connected to playback.

## Outstanding

Other fixes and features in the audio audit remain unimplemented or unverified.
In particular, off-thread door synchronization, worker races, acoustics
presets, and the requested latency measurements still need separate work.

Initial OpenMoHAA inspection: the active occlusion path traces snapshot bmodels
on the main thread. The worker has door-AABB support but nothing submits or
consumes its jobs, so it is not currently providing asynchronous occlusion.
Audio shutdown calls the worker shutdown before destroying the OpenAL context;
the worker joins its thread. These observations do not verify moving-door
accuracy, map transitions, or race-free shutdown.

The worker cannot safely be connected without further collision work:
`CM_RayTraceReadOnly` calls trace routines that increment shared
`c_brush_traces` / `c_patch_traces` counters and reads `cm_noCurves` and the
shared `sphere` trace state while the main thread can also access them.
Terrain traces also read `cm_ter_usesphere`; point-patch traces read
`cm_playerCurveClip` and may call `Cvar_Get` and mutate patch debug pointers.
Its door approximation uses AABBs rather than the active path's transformed
brush collision. Thread-safe trace-local state and counters, immutable per-job
settings, world-lifetime synchronization, and accurate transformed-door,
patch, and terrain tests are needed before switching production tracing to the
worker.

## Checklist status

“Implemented” below means code and focused tests exist, not that gameplay has
been verified.

| Item | OpenMoHAA status |
| --- | --- |
| Door/bmodel worker synchronization | Partial: snapshot cache invalidation fixed; worker is not connected. |
| Corner-peeking smoothing | Implemented; in-game sound not verified. |
| Worker shutdown | Drain and join tested, including a focused ThreadSanitizer run. |
| Hotplug debounce | Disconnect polling and supported default-device events debounced; real device-switch testing outstanding. |
| Loop phase on pause/load | Game-time phase implemented; gameplay verification outstanding. |
| Outdoor reverb clamp | Implemented and math-tested. |
| Overlapping blast duck | Max-hold, gain and high-frequency attenuation, and exponential release wired; gameplay unverified. |
| Resampler fallback | Extension guard and restart reset implemented; non-Soft hardware untested. |
| Worker overflow telemetry | Implemented; active playback currently submits no worker jobs. |
| Live HRTF toggle | Implemented; hardware/device-reset behavior untested. |
| 2D UI/music/announcer bypass | Existing 3D processing only visits 3D channels; gameplay unverified. |
| Own weapon/footstep bypass | Existing listener-entity exemption; all asset/entity cases unverified. |
| Underwater low-pass | Implemented for non-exempt 3D sources with EFX; gameplay unverified. |
| Voice pitch bounds | New recognized 3D voice playback varies by at most ±3%; 2D and loops remain locked. Gameplay unverified. |
| Diffraction budget | Reuses existing occlusion probes without additional diffraction rays; no latency measurement. |
| Limiter status | Actual state queried; null-driver on/off context tests pass. |
| Reopen command safety | Initialization guard and shutdown removal implemented. |
| Worker ThreadSanitizer | Focused lifecycle test passes; full race audit remains. |
| Survival horn/music ducking | RealRTCW-specific; not implemented or tested here. |
| 44.1/22 kHz mod sounds | Not tested. |
| Distant gunfire echo and rolloff | Not implemented. |
| Indoor rain/wind | Partial: 3D looping `/rain` and `/wind` paths only, requires enabled reverb. |
| Tinnitus | Optional high-frequency attenuation implemented; gameplay unverified. |
| Material-aware footsteps | Static-floor send coloration for recognized 3D step assets; dynamic floors and early-reflection timing remain. |
| Headphone/speaker profile | Not implemented. |
| Voice clarity | Optional gain boost implemented; frequency-selective presence EQ is not. |
| Acoustic debug visualizer | Not implemented. |
| Per-map reverb overrides | Optional validated data files implemented; parser tested, gameplay unverified. |
| Projectile Doppler | Not implemented. |
| Async audio preload | Not implemented. |

Done in OpenMoHAA
Occlusion and reverb

Door cache detects fractional movement and rotation; active traces remain synchronous.
Occlusion transitions are smoothed over 100 ms.
Underwater muffling works for non-exempt 3D sounds with EFX, even when geometry occlusion is off.
Fixed reverb parameter order and capped outdoor decay.
Added optional, validated per-map reverb override files.
Added indoor muffling for recognized 3D rain/wind loops and material-based reverb coloration for recognized footsteps. Both have coverage limitations.
Sound and devices

Blast ducking now uses strongest-hit hold and smooth release, including ambient-loop gain ducking.
Added optional s_sofiaTinnitus 1; it defaults off.
Connected micro-variation for new 3D sounds; recognized dialogue varies by at most ±3%.
Added s_sofiaVoiceClarity 1, default off: a dialogue gain boost after combat, not presence EQ.
Added live HRTF switching where supported, debounced disconnect/default-device handling, resampler fallback guards, limiter-status logging, and a safer s_sofia_reopen.
Loop phase now uses game time.
Worker and diagnostics

Worker shutdown drains and joins; queue drops are counted and shown by sofia_prof.
Diffraction reuses existing occlusion probes without additional diffraction rays.
Existing 2D and listener-entity bypasses were retained. The worker is not connected to live tracing because collision access is not yet thread-safe.