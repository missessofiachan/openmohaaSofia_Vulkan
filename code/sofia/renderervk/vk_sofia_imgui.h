#ifndef VK_SOFIA_IMGUI_H
#define VK_SOFIA_IMGUI_H

#include "../sofia_config.h"
#include "../../qcommon/q_shared.h"
#include <stdint.h>
#include <vulkan/vulkan.h>

#ifdef __cplusplus
extern "C" {
#endif

#if USE_SOFIA_IMGUI
void     VK_SofiaImgui_Init(
    void                     *sdlWindow,
    PFN_vkGetInstanceProcAddr getProcAddr,
    VkInstance                instance,
    VkPhysicalDevice          physDevice,
    VkDevice                  device,
    uint32_t                  queueFamily,
    VkQueue                   queue,
    VkRenderPass              renderPass,
    uint32_t                  imageCount,
    VkPipelineCache           pipelineCache);
void     VK_SofiaImgui_OnSwapchainRecreate(VkRenderPass renderPass, uint32_t imageCount);
void     VK_SofiaImgui_Render(VkCommandBuffer cmd);
void     VK_SofiaImgui_Shutdown(void);
qboolean VK_SofiaImgui_ProcessSDLEvent(const void *sdlEvent);
qboolean VK_SofiaImgui_IsOpen(void);
#else
static inline void     VK_SofiaImgui_Init(void *w, PFN_vkGetInstanceProcAddr g, VkInstance i, VkPhysicalDevice p, VkDevice d, uint32_t qf, VkQueue q, VkRenderPass rp, uint32_t ic, VkPipelineCache pc) { (void)w; (void)g; (void)i; (void)p; (void)d; (void)qf; (void)q; (void)rp; (void)ic; (void)pc; }
static inline void     VK_SofiaImgui_OnSwapchainRecreate(VkRenderPass rp, uint32_t ic) { (void)rp; (void)ic; }
static inline void     VK_SofiaImgui_Render(VkCommandBuffer cmd) { (void)cmd; }
static inline void     VK_SofiaImgui_Shutdown(void) {}
static inline qboolean VK_SofiaImgui_ProcessSDLEvent(const void *sdlEvent) { (void)sdlEvent; return qfalse; }
static inline qboolean VK_SofiaImgui_IsOpen(void) { return qfalse; }
#endif

#ifdef __cplusplus
}
#endif

#endif /* VK_SOFIA_IMGUI_H */
