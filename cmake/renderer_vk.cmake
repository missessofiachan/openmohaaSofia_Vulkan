if(NOT BUILD_CLIENT OR NOT BUILD_RENDERER_VK)
    return()
endif()

include(utils/set_output_dirs)
include(renderer_common)

find_program(GLSLC_EXECUTABLE glslc)
if(NOT GLSLC_EXECUTABLE)
    message(FATAL_ERROR "glslc not found; required for BUILD_RENDERER_VK")
endif()

find_package(Python3 REQUIRED COMPONENTS Interpreter)

set(VK_SHADER_DIR ${SOURCE_DIR}/renderervk/shaders)
set(VK_SHADER_OUT_DIR ${CMAKE_BINARY_DIR}/vk_shaders)
set(VK_SHADER_HEADER ${VK_SHADER_OUT_DIR}/vk_shaders_spv.h)

set(VK_SHADER_SOURCES
    ${VK_SHADER_DIR}/ui2d.vert
    ${VK_SHADER_DIR}/ui2d.frag
    ${VK_SHADER_DIR}/world3d.vert
    ${VK_SHADER_DIR}/world3d.frag
    ${VK_SHADER_DIR}/composite.vert
    ${VK_SHADER_DIR}/composite.frag
    ${VK_SHADER_DIR}/bloom_prefilter.frag
    ${VK_SHADER_DIR}/bloom_downsample.frag
    ${VK_SHADER_DIR}/bloom_upsample.frag
    ${VK_SHADER_DIR}/cas.frag
    ${VK_SHADER_DIR}/fsr1_easu.frag
    ${VK_SHADER_DIR}/fxaa.frag
    ${VK_SHADER_DIR}/smaa_edges.frag
    ${VK_SHADER_DIR}/smaa_weights.frag
    ${VK_SHADER_DIR}/smaa_blend.frag
    ${VK_SHADER_DIR}/ao_gtao.frag
    ${VK_SHADER_DIR}/ao_ssao.frag
    ${VK_SHADER_DIR}/ao_blur.frag
    ${VK_SHADER_DIR}/ao_composite.frag
    ${VK_SHADER_DIR}/ao_gtao_ssgi.frag
    ${VK_SHADER_DIR}/scene_mip0.frag
    ${VK_SHADER_DIR}/scene_mip_down.frag
    ${VK_SHADER_DIR}/ssgi_blur.frag
    ${VK_SHADER_DIR}/godray_occlusion.frag
    ${VK_SHADER_DIR}/godray_blur.frag
    ${VK_SHADER_DIR}/shadow_caster.vert
    ${VK_SHADER_DIR}/shadows.frag
    ${VK_SHADER_DIR}/shadow_blur.frag
    ${VK_SHADER_DIR}/auto_exposure_hist.comp
    ${VK_SHADER_DIR}/auto_exposure_adapt.comp
    ${VK_SHADER_DIR}/depth_resolve.frag
    ${VK_SHADER_DIR}/depth_resolve_ms.frag
)

add_custom_command(
    OUTPUT ${VK_SHADER_HEADER}
    COMMAND ${Python3_EXECUTABLE} ${CMAKE_SOURCE_DIR}/cmake/utils/embed_shaders.py
        ${GLSLC_EXECUTABLE} ${VK_SHADER_HEADER} ${VK_SHADER_SOURCES}
    DEPENDS ${VK_SHADER_SOURCES} ${CMAKE_SOURCE_DIR}/cmake/utils/embed_shaders.py
    COMMENT "Compiling and embedding Vulkan SPIR-V shaders"
)

set(RENDERER_VK_SOURCES
    ${SOURCE_DIR}/renderervk/vk.c
    ${SOURCE_DIR}/renderervk/tr_backend.c
    ${SOURCE_DIR}/renderervk/tr_bsp.c
    ${SOURCE_DIR}/renderervk/tr_cmds.c
    ${SOURCE_DIR}/renderervk/tr_curve.c
    ${SOURCE_DIR}/renderervk/tr_draw.c
    ${SOURCE_DIR}/renderervk/tr_flares.c
    ${SOURCE_DIR}/renderervk/tr_font.cpp
    ${SOURCE_DIR}/renderervk/tr_ghost.cpp
    ${SOURCE_DIR}/renderervk/tr_image.c
    ${SOURCE_DIR}/renderervk/tr_init.c
    ${SOURCE_DIR}/renderervk/tr_light.c
    ${SOURCE_DIR}/renderervk/tr_main.c
    ${SOURCE_DIR}/renderervk/tr_marks_permanent.c
    ${SOURCE_DIR}/renderervk/tr_marks.c
    ${SOURCE_DIR}/renderervk/tr_model.cpp
    ${SOURCE_DIR}/renderervk/tr_scene.c
    ${SOURCE_DIR}/renderervk/tr_shade_calc.c
    ${SOURCE_DIR}/renderervk/tr_shade.c
    ${SOURCE_DIR}/renderervk/tr_shader.c
    ${SOURCE_DIR}/renderervk/tr_shadows.c
    ${SOURCE_DIR}/renderervk/tr_sky_portal.cpp
    ${SOURCE_DIR}/renderervk/tr_sky.c
    ${SOURCE_DIR}/renderervk/tr_sphere_shade.cpp
    ${SOURCE_DIR}/renderervk/tr_sprite.c
    ${SOURCE_DIR}/renderervk/tr_staticmodels.cpp
    ${SOURCE_DIR}/renderervk/tr_sun_flare.cpp
    ${SOURCE_DIR}/renderervk/tr_surface.c
    ${SOURCE_DIR}/renderervk/tr_swipe.cpp
    ${SOURCE_DIR}/renderervk/tr_terrain.c
    ${SOURCE_DIR}/renderervk/tr_util.cpp
    ${SOURCE_DIR}/renderervk/tr_vis.cpp
    ${SOURCE_DIR}/renderervk/tr_world.c
    ${SOURCE_DIR}/sofia/renderervk/vk_sofia_imgui.cpp
    ${SOURCE_DIR}/sofia/renderervk/vk_sofia_tonemap.cpp
    ${SOURCE_DIR}/thirdparty/imgui/imgui.cpp
    ${SOURCE_DIR}/thirdparty/imgui/imgui_draw.cpp
    ${SOURCE_DIR}/thirdparty/imgui/imgui_tables.cpp
    ${SOURCE_DIR}/thirdparty/imgui/imgui_widgets.cpp
    ${SOURCE_DIR}/thirdparty/imgui/backends/imgui_impl_sdl3.cpp
    ${SOURCE_DIR}/thirdparty/imgui/backends/imgui_impl_vulkan.cpp
    ${VK_SHADER_HEADER}
)

set(RENDERER_VK_BASENAME renderer_vulkan)
set(RENDERER_VK_BINARY ${RENDERER_VK_BASENAME})

list(APPEND RENDERER_VK_BINARY_SOURCES
    ${RENDERER_COMMON_SOURCES}
    ${RENDERER_VK_SOURCES}
    ${SDL_WINDOW_SOURCES}
    ${SOURCE_DIR}/sdl/sdl_vkimp.c
    ${RENDERER_LIBRARY_SOURCES})

if(USE_RENDERER_DLOPEN)
    list(APPEND RENDERER_VK_BINARY_SOURCES ${DYNAMIC_RENDERER_SOURCES})

    add_library(${RENDERER_VK_BINARY} SHARED ${RENDERER_VK_BINARY_SOURCES})

    target_link_libraries(      ${RENDERER_VK_BINARY} PRIVATE ${RENDERER_LIBRARIES})
    target_include_directories( ${RENDERER_VK_BINARY} PRIVATE ${RENDERER_INCLUDE_DIRS} ${VK_SHADER_OUT_DIR} ${SOURCE_DIR}/thirdparty/imgui ${SOURCE_DIR}/thirdparty/imgui/backends ${SOURCE_DIR}/thirdparty/smaa)
    target_compile_definitions( ${RENDERER_VK_BINARY} PRIVATE ${RENDERER_DEFINITIONS} IMGUI_IMPL_VULKAN_NO_PROTOTYPES)
    target_compile_options(     ${RENDERER_VK_BINARY} PRIVATE ${RENDERER_COMPILE_OPTIONS})
    target_link_options(        ${RENDERER_VK_BINARY} PRIVATE ${RENDERER_LINK_OPTIONS})

    set_output_dirs(${RENDERER_VK_BINARY})

    INSTALL(TARGETS ${RENDERER_VK_BINARY} DESTINATION ${INSTALL_LIBDIR_FULL})
endif()
