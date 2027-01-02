# OpenMoHAA — Sofia Edition TODO

Sofia Edition feature & Vulkan renderer tracking:

- [x] **Internal Render Scale (`r_sofiaRenderScale`)**: Offscreen FBO supersampling/downsampling (`0.5`–`2.0`) for `renderer_vulkan`.
- [x] **Sofia Profiler (`sofia_profiler 1`)**: Frame/zone CPU+GPU+storage stall ring buffer and Perfetto JSON export (`sofia_prof_dump`).
- [x] **Sofia Audio EFX Acoustics**: 5-ray occlusion (`SOLID_BMODEL` + terrain), 14-ray EAXREVERB, HRTF, air absorption, diffraction, micro-variation, blast ducking, and `CM_RayTraceReadOnly` (with `cTerrain_t` and OpenMoHAA `surfaceflags.h`).
- [x] **Vulkan Renderer (`renderer_vulkan`)**: Dynamic SDL3 Vulkan loader, `vkpipelines.bin`, Reversed-Z `D32_SFLOAT_S8_UINT`, `r_hdr 1`, `r_sofiaSoftParticles 1`, `r_sofiaViewDistScale`, and `r_sofiaPopInFix`.
- [ ] **Fix MSAA + Alpha-to-Coverage (`r_ext_multisample`, `r_alphaToCoverage`)**: Disabled by default (`0`) until MSAA resolve / foliage alpha-to-coverage artifacts are fully resolved and verified across Vulkan and OpenGL1.
- [ ] **Fix Simple Zoom (`g_sofiaSimpleZoom`)**: Finish debugging and verifying shoulder/focus aim zoom (`+sofia_zoom`, `sofia_zoom_toggle`, mode `2` right-click, and `sofia_melee`) in-game.
