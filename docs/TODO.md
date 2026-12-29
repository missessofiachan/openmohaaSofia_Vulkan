# OpenMoHAA — Sofia Edition TODO

Planned Sofia Edition features to port from `RealRTCWSofiaEdition`:

- [ ] **Internal Render Scale (`r_scale`)**: Offscreen FBO supersampling/downsampling (`0.2`–`4.0`) for `renderer_opengl1` and `renderer_vulkan`.
- [ ] **Sofia Profiler (`sofia_profiler 1`)**: Frame/zone CPU+GPU+storage stall ring buffer and Perfetto JSON export (`sofia_prof_dump`).
- [ ] **Sofia Audio EFX Acoustics**: 5-ray occlusion (`SOLID_BMODEL` + terrain), 14-ray EAXREVERB, HRTF, air absorption, diffraction, micro-variation, blast ducking, and `CM_RayTraceReadOnly` (with `cTerrain_t` and OpenMoHAA `surfaceflags.h`).
- [ ] **Vulkan Renderer (`renderer_vulkan`)**: Dynamic SDL3 Vulkan loader, `vkpipelines.bin`, `SF_TIKI_SKEL` GPU skinning, `SF_TERRAIN_PATCH`, `r_hdr 1`, `r_dlightMode 2`, and `r_softParticles 1`.
