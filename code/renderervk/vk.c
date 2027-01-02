#include "vk.h"
#include "vk_glcompat.h"
#include "../sofia/renderervk/vk_sofia_imgui.h"
#include "../sofia/renderervk/vk_sofia_tonemap.h"
#include "../sdl/sdl_window.h"
#include "AreaTex.h"
#include "SearchTex.h"
#include "vk_pipeline_cache.h"
#include "vk_shaders_spv.h"
#include "tr_local.h"

#include <string.h>
#include <stdlib.h>

#define VK_MAX_FRAMES_IN_FLIGHT 2
#define VK_BLOOM_MIPS 5
#define VK_MAX_TEXTURES         4096
#define VK_MAX_PIPELINES        128
#define VK_MAX_PIPELINES_3D     256
#define VK_RING_VB_SIZE         (32 * 1024 * 1024)
#define VK_RING_IB_SIZE         (8 * 1024 * 1024)
#define VK_STAGING_SIZE         (8 * 1024 * 1024)

/* Dynamic Vulkan function pointers */
static PFN_vkGetInstanceProcAddr                qvkGetInstanceProcAddr;
static PFN_vkEnumerateInstanceVersion           qvkEnumerateInstanceVersion;
static PFN_vkCreateInstance                     qvkCreateInstance;
static PFN_vkDestroyInstance                    qvkDestroyInstance;
static PFN_vkGetDeviceProcAddr                  qvkGetDeviceProcAddr;
static PFN_vkEnumeratePhysicalDevices           qvkEnumeratePhysicalDevices;
static PFN_vkGetPhysicalDeviceProperties        qvkGetPhysicalDeviceProperties;
static PFN_vkGetPhysicalDeviceFeatures          qvkGetPhysicalDeviceFeatures;
static PFN_vkGetPhysicalDeviceFormatProperties  qvkGetPhysicalDeviceFormatProperties;
static PFN_vkGetPhysicalDeviceMemoryProperties  qvkGetPhysicalDeviceMemoryProperties;
static PFN_vkGetPhysicalDeviceQueueFamilyProperties qvkGetPhysicalDeviceQueueFamilyProperties;
static PFN_vkCreateDevice                       qvkCreateDevice;
static PFN_vkDestroyDevice                      qvkDestroyDevice;
static PFN_vkGetDeviceQueue                     qvkGetDeviceQueue;
static PFN_vkDeviceWaitIdle                     qvkDeviceWaitIdle;
static PFN_vkDestroySurfaceKHR                  qvkDestroySurfaceKHR;
static PFN_vkGetPhysicalDeviceSurfaceSupportKHR qvkGetPhysicalDeviceSurfaceSupportKHR;
static PFN_vkGetPhysicalDeviceSurfaceCapabilitiesKHR qvkGetPhysicalDeviceSurfaceCapabilitiesKHR;
static PFN_vkGetPhysicalDeviceSurfaceFormatsKHR qvkGetPhysicalDeviceSurfaceFormatsKHR;
static PFN_vkGetPhysicalDeviceSurfacePresentModesKHR qvkGetPhysicalDeviceSurfacePresentModesKHR;

static PFN_vkCreateSwapchainKHR                 qvkCreateSwapchainKHR;
static PFN_vkDestroySwapchainKHR                qvkDestroySwapchainKHR;
static PFN_vkGetSwapchainImagesKHR              qvkGetSwapchainImagesKHR;
static PFN_vkAcquireNextImageKHR                qvkAcquireNextImageKHR;
static PFN_vkQueuePresentKHR                    qvkQueuePresentKHR;

static PFN_vkCreateImageView                    qvkCreateImageView;
static PFN_vkDestroyImageView                   qvkDestroyImageView;
static PFN_vkCreateImage                        qvkCreateImage;
static PFN_vkDestroyImage                       qvkDestroyImage;
static PFN_vkGetImageMemoryRequirements         qvkGetImageMemoryRequirements;
static PFN_vkBindImageMemory                    qvkBindImageMemory;
static PFN_vkCreateSampler                      qvkCreateSampler;
static PFN_vkDestroySampler                     qvkDestroySampler;

static PFN_vkCreateBuffer                       qvkCreateBuffer;
static PFN_vkDestroyBuffer                      qvkDestroyBuffer;
static PFN_vkGetBufferMemoryRequirements        qvkGetBufferMemoryRequirements;
static PFN_vkBindBufferMemory                   qvkBindBufferMemory;
static PFN_vkAllocateMemory                     qvkAllocateMemory;
static PFN_vkFreeMemory                         qvkFreeMemory;
static PFN_vkMapMemory                          qvkMapMemory;
static PFN_vkUnmapMemory                        qvkUnmapMemory;

static PFN_vkCreateRenderPass                   qvkCreateRenderPass;
static PFN_vkDestroyRenderPass                  qvkDestroyRenderPass;
static PFN_vkCreateFramebuffer                  qvkCreateFramebuffer;
static PFN_vkDestroyFramebuffer                 qvkDestroyFramebuffer;
static PFN_vkCreateShaderModule                 qvkCreateShaderModule;
static PFN_vkDestroyShaderModule                qvkDestroyShaderModule;
static PFN_vkCreateDescriptorSetLayout          qvkCreateDescriptorSetLayout;
static PFN_vkDestroyDescriptorSetLayout         qvkDestroyDescriptorSetLayout;
static PFN_vkCreateDescriptorPool               qvkCreateDescriptorPool;
static PFN_vkDestroyDescriptorPool              qvkDestroyDescriptorPool;
static PFN_vkAllocateDescriptorSets             qvkAllocateDescriptorSets;
static PFN_vkFreeDescriptorSets                 qvkFreeDescriptorSets;
static PFN_vkUpdateDescriptorSets               qvkUpdateDescriptorSets;
static PFN_vkCreatePipelineLayout               qvkCreatePipelineLayout;
static PFN_vkDestroyPipelineLayout              qvkDestroyPipelineLayout;
static PFN_vkCreateGraphicsPipelines            qvkCreateGraphicsPipelines;
static PFN_vkCreateComputePipelines             qvkCreateComputePipelines;
static PFN_vkDestroyPipeline                    qvkDestroyPipeline;
static PFN_vkCreatePipelineCache                qvkCreatePipelineCache;
static PFN_vkDestroyPipelineCache               qvkDestroyPipelineCache;
static PFN_vkGetPipelineCacheData               qvkGetPipelineCacheData;
static PFN_vkCreateQueryPool                    qvkCreateQueryPool;
static PFN_vkDestroyQueryPool                   qvkDestroyQueryPool;
static PFN_vkGetQueryPoolResults                qvkGetQueryPoolResults;

static PFN_vkCreateCommandPool                  qvkCreateCommandPool;
static PFN_vkDestroyCommandPool                 qvkDestroyCommandPool;
static PFN_vkAllocateCommandBuffers             qvkAllocateCommandBuffers;
static PFN_vkResetCommandBuffer                 qvkResetCommandBuffer;
static PFN_vkBeginCommandBuffer                 qvkBeginCommandBuffer;
static PFN_vkEndCommandBuffer                   qvkEndCommandBuffer;
static PFN_vkQueueSubmit                        qvkQueueSubmit;
static PFN_vkQueueWaitIdle                      qvkQueueWaitIdle;

static PFN_vkCreateSemaphore                    qvkCreateSemaphore;
static PFN_vkDestroySemaphore                   qvkDestroySemaphore;
static PFN_vkCreateFence                        qvkCreateFence;
static PFN_vkDestroyFence                       qvkDestroyFence;
static PFN_vkWaitForFences                      qvkWaitForFences;
static PFN_vkResetFences                        qvkResetFences;

static PFN_vkCmdBeginRenderPass                 qvkCmdBeginRenderPass;
static PFN_vkCmdEndRenderPass                   qvkCmdEndRenderPass;
static PFN_vkCmdBindPipeline                    qvkCmdBindPipeline;
static PFN_vkCmdBindDescriptorSets              qvkCmdBindDescriptorSets;
static PFN_vkCmdBindVertexBuffers               qvkCmdBindVertexBuffers;
static PFN_vkCmdBindIndexBuffer                 qvkCmdBindIndexBuffer;
static PFN_vkCmdSetViewport                     qvkCmdSetViewport;
static PFN_vkCmdSetScissor                      qvkCmdSetScissor;
static PFN_vkCmdSetDepthBias                    qvkCmdSetDepthBias;
static PFN_vkCmdClearAttachments                qvkCmdClearAttachments;
static PFN_vkCmdPushConstants                   qvkCmdPushConstants;
static PFN_vkCmdDraw                            qvkCmdDraw;
static PFN_vkCmdDrawIndexed                     qvkCmdDrawIndexed;
static PFN_vkCmdDispatch                        qvkCmdDispatch;
static PFN_vkCmdPipelineBarrier                 qvkCmdPipelineBarrier;
static PFN_vkCmdCopyBufferToImage               qvkCmdCopyBufferToImage;
static PFN_vkCmdBlitImage                       qvkCmdBlitImage;
static PFN_vkCmdResetQueryPool                  qvkCmdResetQueryPool;
static PFN_vkCmdWriteTimestamp                  qvkCmdWriteTimestamp;

typedef struct vkPush2D_s {
    float    ortho[4];
    uint32_t alphaTestMode;
    float    invGamma;
} vkPush2D_t;

typedef struct vkPush3D_s {
    float    mvp[16];
    float    fogColor[4];   /* rgb + fogStart */
    float    fogParams[4];  /* x = fogEnd, y = fogEnabled, w = clipEnabled */
    float    clipPlane[4];  /* object-space clip plane */
    uint32_t alphaTestMode;
    uint32_t mtMode;
    float    softRange;
    uint32_t softMode;
} vkPush3D_t;

typedef struct vkDepthResolvePush_s {
    float    zNear;
    float    zFar;
    uint32_t sampleCount;
    uint32_t isReversedZ;
} vkDepthResolvePush_t;

typedef struct vkCompositePush_s {
    float invGamma;
    float dither;
} vkCompositePush_t;

typedef struct vkTexture_s {
    qboolean        used;
    int             width;
    int             height;
    uint32_t        mipLevels;
    VkImage         image;
    VkDeviceMemory  memory;
    VkImageView     view;
    VkSampler       sampler;
    VkDescriptorSet descSet;
} vkTexture_t;

typedef struct vkPipelineEntry_s {
    unsigned int blendBits;
    VkPipeline   pipeline;
} vkPipelineEntry_t;

typedef struct vkPipeline3DEntry_s {
    unsigned int stateKey;
    int          cullMode;
    int          stencilMode;
    VkPipeline   pipeline;
} vkPipeline3DEntry_t;

typedef struct vkFrameSync_s {
    VkCommandBuffer cmd;
    VkSemaphore     imageAvailable;
    VkSemaphore     renderFinished;
    VkFence         inFlight;

    VkBuffer        vb;
    VkDeviceMemory  vbMem;
    void           *vbMapped;
    uint32_t        vbOffset;

    VkBuffer        ib;
    VkDeviceMemory  ibMem;
    void           *ibMapped;
    uint32_t        ibOffset;

    VkQueryPool     queryPool;
    qboolean        queriesWritten;
    uint32_t        passWrittenMask;
} vkFrameSync_t;

#define VK_MAX_SHADOW_DRAWS    4096
#define VK_MAX_SHADOW_ENTITIES 128

typedef struct vkShadowCasterDraw_s {
    VkDeviceSize vbOffset;
    VkDeviceSize ibOffset;
    uint32_t     numIndices;
    int          entitySlot; /* -1 = world */
    float        modelMat[16];
} vkShadowCasterDraw_t;

typedef struct vkShadowEntityEntry_s {
    int      entityIndex;
    float    origin[3];
    float    radius;
    float    lightDir[3];
    float    distSq;
} vkShadowEntityEntry_t;

static struct {
    qboolean         initialized;
    PFN_vkGetInstanceProcAddr getInstanceProcAddr;
    VkInstance       instance;
    VkSurfaceKHR     surface;
    VkPhysicalDevice physDevice;
    VkDevice         device;
    uint32_t         graphicsFamily;
    uint32_t         presentFamily;
    VkQueue          graphicsQueue;
    VkQueue          presentQueue;

    VkPhysicalDeviceProperties       physProps;
    VkPhysicalDeviceFeatures         physFeatures;
    VkPhysicalDeviceMemoryProperties memProps;
    uint32_t                         timestampValidBits;
    float                            timestampPeriod;

    VkSwapchainKHR   swapchain;
    VkFormat         swapFormat;
    VkExtent2D       swapExtent;
    uint32_t         swapImageCount;
    VkImage         *swapImages;
    VkImageView     *swapViews;
    VkFramebuffer   *framebuffers;

    VkFormat         depthFormat;
    VkImage          depthImage;
    VkDeviceMemory   depthMemory;
    VkImageView      depthView;
    VkImageView      depthSampleView;

    VkRenderPass          renderPass;
    VkDescriptorSetLayout descSetLayout;
    VkDescriptorPool      descPool;
    VkPipelineLayout      pipelineLayout;
    VkShaderModule        vert2D;
    VkShaderModule        frag2D;

    VkPipelineLayout      pipelineLayout3D;
    VkShaderModule        vert3D;
    VkShaderModule        frag3D;

    /* M4: Offscreen HDR + MSAA + Render Scale + Composite */
    VkExtent2D            sceneExtent;
    VkFormat              sceneFormat;
    VkSampleCountFlagBits msaaSamples;
    float                 lastRenderScale;
    int                   lastHdr;
    int                   lastMsaa;
    int                   lastSwapInterval;

    VkImage               sceneColorImage;
    VkDeviceMemory        sceneColorMemory;
    VkImageView           sceneColorView;
    VkImage               msaaColorImage;
    VkDeviceMemory        msaaColorMemory;
    VkImageView           msaaColorView;
    VkSampler             sceneSampler;
    VkDescriptorSet       sceneDescSet;
    VkRenderPass          sceneRenderPass;
    VkRenderPass          sceneResumeRenderPass;
    VkFramebuffer         sceneFramebuffer;

    VkImage               sceneOpaqueImage;
    VkDeviceMemory        sceneOpaqueMemory;
    VkImageView           sceneOpaqueView;
    VkDescriptorSet       sceneOpaqueDescSet;
    VkRenderPass          aoCompositeRenderPass;
    VkFramebuffer         aoCompositeFramebuffer;
    VkPipelineLayout      aoCompositeLayout;
    VkShaderModule        aoCompositeFrag;
    VkPipeline            aoCompositePipeline;
    qboolean              aoAppliedPreTranslucent;

    VkImage               depthResolvedImage;
    VkDeviceMemory        depthResolvedMemory;
    VkImageView           depthResolvedView;
    VkSampler             depthNearestSampler;
    VkDescriptorSet       depthSampleDescSet;
    VkDescriptorSet       depthResolvedDescSet;
    VkRenderPass          depthResolveRenderPass;
    VkFramebuffer         depthResolveFramebuffer;
    VkPipelineLayout      depthResolveLayout;
    VkShaderModule        depthResolveFrag;
    VkShaderModule        depthResolveMsFrag;
    VkPipeline            depthResolvePipeline;
    VkPipeline            depthResolveMsPipeline;

    qboolean              depthResolvedThisView;
    float                 viewZNear;
    float                 viewZFar;
    float                 viewTanHalfFovX;
    float                 viewTanHalfFovY;
    uint32_t              aoFrameCounter;
    uint32_t              nextSoftMode;
    float                 nextSoftRange;

    /* Ambient Occlusion (GTAO / SSAO + Bilateral Denoiser) */
    VkImage               aoImages[2][2];
    VkDeviceMemory        aoMem[2][2];
    VkImageView           aoViews[2][2];
    VkFramebuffer         aoFBs[2][2];
    VkDescriptorSet       aoDescSets[2][2];
    VkExtent2D            aoExtents[2];
    VkRenderPass          aoRenderPass;
    VkPipelineLayout      aoLayout;
    VkPipelineLayout      aoBlurLayout;
    VkShaderModule        aoGtaoFrag;
    VkShaderModule        aoSsaoFrag;
    VkShaderModule        aoBlurFrag;
    VkPipeline            aoGtaoPipeline;
    VkPipeline            aoSsaoPipeline;
    VkPipeline            aoBlurPipeline;

    /* Horizon-Based SSGI (4-Mip Scene Radiance Pyramid + MRT + GI Denoiser) */
#define VK_SSGI_MIPS 4
    VkImage               ssgiMipImage;
    VkDeviceMemory        ssgiMipMem;
    VkImageView           ssgiMipViews[VK_SSGI_MIPS];
    VkFramebuffer         ssgiMipFBs[VK_SSGI_MIPS];
    VkDescriptorSet       ssgiMipDescSets[VK_SSGI_MIPS];
    VkExtent2D            ssgiMipExtents[VK_SSGI_MIPS];
    VkImageView           ssgiPyramidView;
    VkSampler             ssgiPyramidSampler;
    VkDescriptorSet       ssgiPyramidDescSet;
    VkImage               giImages[2][2];
    VkDeviceMemory        giMem[2][2];
    VkImageView           giViews[2][2];
    VkFramebuffer         giFBs[2][2];
    VkDescriptorSet       giDescSets[2][2];
    VkRenderPass          aoSsgiRenderPass;
    VkFramebuffer         aoSsgiFBs[2];
    VkPipelineLayout      sceneMipLayout;
    VkPipelineLayout      aoSsgiLayout;
    VkPipelineLayout      ssgiBlurLayout;
    VkShaderModule        sceneMip0Frag;
    VkShaderModule        sceneMipDownFrag;
    VkShaderModule        aoGtaoSsgiFrag;
    VkShaderModule        ssgiBlurFrag;
    VkPipeline            sceneMip0Pipeline;
    VkPipeline            sceneMipDownPipeline;
    VkPipeline            aoGtaoSsgiPipeline;
    VkPipeline            ssgiBlurPipeline;

    VkPipelineLayout      compositeLayout;
    VkDescriptorSetLayout ssboDescSetLayout;
    VkBuffer              autoExpBuf;
    VkDeviceMemory        autoExpMem;
    VkDescriptorSet       autoExpDescSet;
    VkPipelineLayout      autoExpHistLayout;
    VkPipelineLayout      autoExpAdaptLayout;
    VkShaderModule        autoExpHistComp;
    VkShaderModule        autoExpAdaptComp;
    VkPipeline            autoExpHistPipeline;
    VkPipeline            autoExpAdaptPipeline;
    uint32_t              lastFrameTimeMs;
    uint32_t              postFrameCounter;
    VkShaderModule        compositeVert;
    VkShaderModule        compositeFrag;
    VkPipeline            compositePipeline;

    /* Dual-Filter HDR Bloom (5-mip chain) */
    VkImage               bloomImage;
    VkDeviceMemory        bloomMemory;
    VkImageView           bloomViews[VK_BLOOM_MIPS];
    VkFramebuffer         bloomFBs[VK_BLOOM_MIPS];
    VkDescriptorSet       bloomDescSets[VK_BLOOM_MIPS];
    VkExtent2D            bloomExtents[VK_BLOOM_MIPS];
    VkRenderPass          bloomDownRenderPass;
    VkRenderPass          bloomUpRenderPass;
    VkPipelineLayout      bloomLayout;
    VkShaderModule        bloomPrefilterFrag;
    VkShaderModule        bloomDownsampleFrag;
    VkShaderModule        bloomUpsampleFrag;
    VkPipeline            bloomPrefilterPipeline;
    VkPipeline            bloomDownsamplePipeline;
    VkPipeline            bloomUpsamplePipeline;

    /* Post-Process LDR/AA Targets, SMAA LUTs & CAS */
    VkImage               smaaAreaImage;
    VkDeviceMemory        smaaAreaMemory;
    VkImageView           smaaAreaView;
    VkDescriptorSet       smaaAreaDescSet;
    VkImage               smaaSearchImage;
    VkDeviceMemory        smaaSearchMemory;
    VkImageView           smaaSearchView;
    VkDescriptorSet       smaaSearchDescSet;
    VkSampler             smaaLutSampler;

    VkImage               postLdrImage;
    VkDeviceMemory        postLdrMemory;
    VkImageView           postLdrView;
    VkFramebuffer         postLdrFB;
    VkDescriptorSet       postLdrDescSet;

    VkImage               postAaImage;
    VkDeviceMemory        postAaMemory;
    VkImageView           postAaView;
    VkFramebuffer         postAaFB;
    VkDescriptorSet       postAaDescSet;

    VkImage               postUpscaledImage;
    VkDeviceMemory        postUpscaledMemory;
    VkImageView           postUpscaledView;
    VkFramebuffer         postUpscaledFB;
    VkDescriptorSet       postUpscaledDescSet;
    VkPipelineLayout      fsrEasuLayout;
    VkShaderModule        fsrEasuFrag;
    VkPipeline            fsrEasuPipeline;

    /* Atmosphere (Height Fog UBO + Quarter-Res God Rays) */
    float                 camOrigin[3];
    float                 camForward[3];
    float                 camRight[3];
    float                 camUp[3];
    float                 engineSunDir[3];
    float                 frameTimeSec;
    VkDescriptorSetLayout atmoDescSetLayout;
    VkBuffer              atmoUboBuf[VK_MAX_FRAMES_IN_FLIGHT];
    VkDeviceMemory        atmoUboMem[VK_MAX_FRAMES_IN_FLIGHT];
    void                 *atmoUboMapped[VK_MAX_FRAMES_IN_FLIGHT];
    VkDescriptorSet       atmoDescSets[VK_MAX_FRAMES_IN_FLIGHT];
    VkImage               godrayImages[2];
    VkDeviceMemory        godrayMem[2];
    VkImageView           godrayViews[2];
    VkFramebuffer         godrayFBs[2];
    VkDescriptorSet       godrayDescSets[2];
    VkExtent2D            godrayExtent;
    VkPipelineLayout      godrayOccLayout;
    VkPipelineLayout      godrayBlurLayout;
    VkShaderModule        godrayOccFrag;
    VkShaderModule        godrayBlurFrag;
    VkPipeline            godrayOccPipeline;
    VkPipeline            godrayBlurPipeline;

    /* Unified Slang Shadows (CSM + Entity Atlas + SSCS) */
    qboolean              curEntityDynamic;
    qboolean              curEntitySkipShadow;
    int                   curEntitySlot;
    float                 curEntityModelMat[16];
    vkShadowCasterDraw_t  shadowDraws[VK_MAX_SHADOW_DRAWS];
    uint32_t              numShadowDraws;
    vkShadowEntityEntry_t shadowEntities[VK_MAX_SHADOW_ENTITIES];
    uint32_t              numShadowEntities;
    float                 smoothedLightDirs[1024][3];
    qboolean              smoothedLightValid[1024];

    VkImage               csmImage;
    VkDeviceMemory        csmMem;
    VkImageView           csmLayerViews[3];
    VkImageView           csmArrayView;
    VkFramebuffer         csmFBs[3];
    uint32_t              csmRes;

    VkImage               atlasImage;
    VkDeviceMemory        atlasMem;
    VkImageView           atlasView;
    VkFramebuffer         atlasFB;

    VkSampler             shadowClampSampler;
    VkImage               shadowMaskImages[2];
    VkDeviceMemory        shadowMaskMem[2];
    VkImageView           shadowMaskViews[2];
    VkFramebuffer         shadowMaskFBs[2];
    VkDescriptorSet       shadowMaskDescSets[2];

    VkRenderPass          shadowDepthRenderPass;
    VkPipelineLayout      shadowCasterLayout;
    VkShaderModule        shadowCasterVert;
    VkPipeline            shadowCasterPipeline;

    VkDescriptorSetLayout shadowRecvDescSetLayout;
    VkPipelineLayout      shadowRecvLayout;
    VkShaderModule        shadowsFrag;
    VkShaderModule        shadowBlurFrag;
    VkPipeline            shadowRecvPipeline;
    VkPipeline            shadowBlurPipeline;
    VkBuffer              shadowUboBuf[VK_MAX_FRAMES_IN_FLIGHT];
    VkDeviceMemory        shadowUboMem[VK_MAX_FRAMES_IN_FLIGHT];
    void                 *shadowUboMapped[VK_MAX_FRAMES_IN_FLIGHT];
    VkDescriptorSet       shadowRecvDescSets[VK_MAX_FRAMES_IN_FLIGHT];

    VkImage               smaaEdgesImage;
    VkDeviceMemory        smaaEdgesMemory;
    VkImageView           smaaEdgesView;
    VkFramebuffer         smaaEdgesFB;
    VkDescriptorSet       smaaEdgesDescSet;

    VkImage               smaaBlendImage;
    VkDeviceMemory        smaaBlendMemory;
    VkImageView           smaaBlendView;
    VkFramebuffer         smaaBlendFB;
    VkDescriptorSet       smaaBlendDescSet;

    VkRenderPass          postLdrRenderPass;
    VkRenderPass          smaaEdgesRenderPass;
    VkRenderPass          smaaBlendRenderPass;
    VkPipeline            compositeOffscreenPipeline;

    VkPipelineLayout      casLayout;
    VkShaderModule        casFrag;
    VkPipeline            casPipeline;

    VkPipelineLayout      fxaaLayout;
    VkShaderModule        fxaaFrag;
    VkPipeline            fxaaPipeline;

    VkPipelineLayout      smaaLayout;
    VkShaderModule        smaaEdgesFrag;
    VkShaderModule        smaaWeightsFrag;
    VkShaderModule        smaaBlendFrag;
    VkPipeline            smaaEdgesPipeline;
    VkPipeline            smaaWeightsPipeline;
    VkPipeline            smaaBlendPipeline;

    VkPipelineCache       pipelineCache;
    qboolean              pipelineCacheDirty;
    char                  pipelineCachePath[MAX_OSPATH];

    qboolean              inScenePass;
    qboolean              inSwapPass;
    qboolean              sceneDrawnThisFrame;

    float                 gpuTotalMs;
    float                 gpu3DMs;
    float                 gpu2DMs;

    float                 gpuPassLastMs[VK_GPU_PASS_COUNT];
    float                 gpuPassAvgMs[VK_GPU_PASS_COUNT];
    float                 gpuPassMaxMs[VK_GPU_PASS_COUNT];
    qboolean              gpuPassActive[VK_GPU_PASS_COUNT];
    float                 gpuHistMs[128];
    int                   gpuHistHead;
    int                   gpuHistCount;

    VkCommandPool    cmdPool;
    VkCommandBuffer  uploadCmd;
    VkBuffer         stagingBuf;
    VkDeviceMemory   stagingMem;
    void            *stagingMapped;

    vkFrameSync_t    frames[VK_MAX_FRAMES_IN_FLIGHT];
    uint32_t         frameIndex;
    uint32_t         currentImageIndex;
    qboolean         frameActive;
    qboolean         swapchainOutOfDate;

    vkPush2D_t       push2D;
    VkViewport       viewport;
    VkRect2D         scissor;

    float            projMatrix[16];
    float            mvMatrix[16];
    qboolean         fogEnabled;
    float            fogColor[3];
    float            fogStart;
    float            fogEnd;
    int              stencilMode;
    qboolean         clipEnabled;
    float            clipEyePlane[4];

    vkTexture_t         textures[VK_MAX_TEXTURES];
    vkPipelineEntry_t   pipelines[VK_MAX_PIPELINES];
    int                 numPipelines;
    vkPipeline3DEntry_t pipelines3D[VK_MAX_PIPELINES_3D];
    int                 numPipelines3D;
} s_vk;

static uint32_t VK_FindMemoryType(uint32_t typeFilter, VkMemoryPropertyFlags props) {
    uint32_t i;
    for (i = 0; i < s_vk.memProps.memoryTypeCount; i++) {
        if ((typeFilter & (1u << i)) &&
            (s_vk.memProps.memoryTypes[i].propertyFlags & props) == props) {
            return i;
        }
    }
    return UINT32_MAX;
}

static qboolean VK_CreateBuffer(
    VkDeviceSize size,
    VkBufferUsageFlags usage,
    VkMemoryPropertyFlags props,
    VkBuffer *outBuf,
    VkDeviceMemory *outMem)
{
    VkBufferCreateInfo bci;
    VkMemoryRequirements memReq;
    VkMemoryAllocateInfo mai;
    uint32_t memType;

    memset(&bci, 0, sizeof(bci));
    bci.sType = VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO;
    bci.size  = size;
    bci.usage = usage;
    bci.sharingMode = VK_SHARING_MODE_EXCLUSIVE;

    if (qvkCreateBuffer(s_vk.device, &bci, NULL, outBuf) != VK_SUCCESS) {
        return qfalse;
    }

    qvkGetBufferMemoryRequirements(s_vk.device, *outBuf, &memReq);
    memType = VK_FindMemoryType(memReq.memoryTypeBits, props);
    if (memType == UINT32_MAX) {
        qvkDestroyBuffer(s_vk.device, *outBuf, NULL);
        *outBuf = VK_NULL_HANDLE;
        return qfalse;
    }

    memset(&mai, 0, sizeof(mai));
    mai.sType           = VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO;
    mai.allocationSize  = memReq.size;
    mai.memoryTypeIndex = memType;

    if (qvkAllocateMemory(s_vk.device, &mai, NULL, outMem) != VK_SUCCESS) {
        qvkDestroyBuffer(s_vk.device, *outBuf, NULL);
        *outBuf = VK_NULL_HANDLE;
        return qfalse;
    }

    qvkBindBufferMemory(s_vk.device, *outBuf, *outMem, 0);
    return qtrue;
}

static void VK_DestroySceneTargets(void) {
    if (!s_vk.device) return;

    if (s_vk.aoCompositeFramebuffer) {
        qvkDestroyFramebuffer(s_vk.device, s_vk.aoCompositeFramebuffer, NULL);
        s_vk.aoCompositeFramebuffer = VK_NULL_HANDLE;
    }
    if (s_vk.aoCompositeRenderPass) {
        qvkDestroyRenderPass(s_vk.device, s_vk.aoCompositeRenderPass, NULL);
        s_vk.aoCompositeRenderPass = VK_NULL_HANDLE;
    }
    if (s_vk.sceneOpaqueDescSet && s_vk.descPool) {
        qvkFreeDescriptorSets(s_vk.device, s_vk.descPool, 1, &s_vk.sceneOpaqueDescSet);
        s_vk.sceneOpaqueDescSet = VK_NULL_HANDLE;
    }
    if (s_vk.sceneOpaqueView) {
        qvkDestroyImageView(s_vk.device, s_vk.sceneOpaqueView, NULL);
        s_vk.sceneOpaqueView = VK_NULL_HANDLE;
    }
    if (s_vk.sceneOpaqueImage) {
        qvkDestroyImage(s_vk.device, s_vk.sceneOpaqueImage, NULL);
        s_vk.sceneOpaqueImage = VK_NULL_HANDLE;
    }
    if (s_vk.sceneOpaqueMemory) {
        qvkFreeMemory(s_vk.device, s_vk.sceneOpaqueMemory, NULL);
        s_vk.sceneOpaqueMemory = VK_NULL_HANDLE;
    }

    if (s_vk.sceneFramebuffer) {
        qvkDestroyFramebuffer(s_vk.device, s_vk.sceneFramebuffer, NULL);
        s_vk.sceneFramebuffer = VK_NULL_HANDLE;
    }
    if (s_vk.sceneDescSet && s_vk.descPool) {
        qvkFreeDescriptorSets(s_vk.device, s_vk.descPool, 1, &s_vk.sceneDescSet);
        s_vk.sceneDescSet = VK_NULL_HANDLE;
    }
    for (int i = 0; i < VK_BLOOM_MIPS; i++) {
        if (s_vk.bloomDescSets[i] && s_vk.descPool) {
            qvkFreeDescriptorSets(s_vk.device, s_vk.descPool, 1, &s_vk.bloomDescSets[i]);
            s_vk.bloomDescSets[i] = VK_NULL_HANDLE;
        }
        if (s_vk.bloomFBs[i]) {
            qvkDestroyFramebuffer(s_vk.device, s_vk.bloomFBs[i], NULL);
            s_vk.bloomFBs[i] = VK_NULL_HANDLE;
        }
        if (s_vk.bloomViews[i]) {
            qvkDestroyImageView(s_vk.device, s_vk.bloomViews[i], NULL);
            s_vk.bloomViews[i] = VK_NULL_HANDLE;
        }
    }
    if (s_vk.bloomImage) { qvkDestroyImage(s_vk.device, s_vk.bloomImage, NULL); s_vk.bloomImage = VK_NULL_HANDLE; }
    if (s_vk.bloomMemory) { qvkFreeMemory(s_vk.device, s_vk.bloomMemory, NULL); s_vk.bloomMemory = VK_NULL_HANDLE; }

    {
        VkDescriptorSet *dsets[5] = { &s_vk.postLdrDescSet, &s_vk.postAaDescSet, &s_vk.smaaEdgesDescSet, &s_vk.smaaBlendDescSet, &s_vk.postUpscaledDescSet };
        VkFramebuffer   *fbs[5]   = { &s_vk.postLdrFB,      &s_vk.postAaFB,      &s_vk.smaaEdgesFB,      &s_vk.smaaBlendFB,      &s_vk.postUpscaledFB };
        VkImageView     *views[5] = { &s_vk.postLdrView,    &s_vk.postAaView,    &s_vk.smaaEdgesView,    &s_vk.smaaBlendView,    &s_vk.postUpscaledView };
        VkImage         *imgs[5]  = { &s_vk.postLdrImage,   &s_vk.postAaImage,   &s_vk.smaaEdgesImage,   &s_vk.smaaBlendImage,   &s_vk.postUpscaledImage };
        VkDeviceMemory  *mems[5]  = { &s_vk.postLdrMemory,  &s_vk.postAaMemory,  &s_vk.smaaEdgesMemory,  &s_vk.smaaBlendMemory,  &s_vk.postUpscaledMemory };
        for (int k = 0; k < 5; k++) {
            if (*dsets[k] && s_vk.descPool) { qvkFreeDescriptorSets(s_vk.device, s_vk.descPool, 1, dsets[k]); *dsets[k] = VK_NULL_HANDLE; }
            if (*fbs[k])   { qvkDestroyFramebuffer(s_vk.device, *fbs[k], NULL); *fbs[k] = VK_NULL_HANDLE; }
            if (*views[k]) { qvkDestroyImageView(s_vk.device, *views[k], NULL); *views[k] = VK_NULL_HANDLE; }
            if (*imgs[k])  { qvkDestroyImage(s_vk.device, *imgs[k], NULL); *imgs[k] = VK_NULL_HANDLE; }
            if (*mems[k])  { qvkFreeMemory(s_vk.device, *mems[k], NULL); *mems[k] = VK_NULL_HANDLE; }
        }
    }
    for (int r = 0; r < 2; r++) {
        for (int p = 0; p < 2; p++) {
            if (s_vk.aoDescSets[r][p] && s_vk.descPool) { qvkFreeDescriptorSets(s_vk.device, s_vk.descPool, 1, &s_vk.aoDescSets[r][p]); s_vk.aoDescSets[r][p] = VK_NULL_HANDLE; }
            if (s_vk.aoFBs[r][p])   { qvkDestroyFramebuffer(s_vk.device, s_vk.aoFBs[r][p], NULL); s_vk.aoFBs[r][p] = VK_NULL_HANDLE; }
            if (s_vk.aoViews[r][p]) { qvkDestroyImageView(s_vk.device, s_vk.aoViews[r][p], NULL); s_vk.aoViews[r][p] = VK_NULL_HANDLE; }
            if (s_vk.aoImages[r][p]){ qvkDestroyImage(s_vk.device, s_vk.aoImages[r][p], NULL); s_vk.aoImages[r][p] = VK_NULL_HANDLE; }
            if (s_vk.aoMem[r][p])   { qvkFreeMemory(s_vk.device, s_vk.aoMem[r][p], NULL); s_vk.aoMem[r][p] = VK_NULL_HANDLE; }
        }
    }
    for (int r = 0; r < 2; r++) {
        if (s_vk.aoSsgiFBs[r]) { qvkDestroyFramebuffer(s_vk.device, s_vk.aoSsgiFBs[r], NULL); s_vk.aoSsgiFBs[r] = VK_NULL_HANDLE; }
        for (int p = 0; p < 2; p++) {
            if (s_vk.giDescSets[r][p] && s_vk.descPool) { qvkFreeDescriptorSets(s_vk.device, s_vk.descPool, 1, &s_vk.giDescSets[r][p]); s_vk.giDescSets[r][p] = VK_NULL_HANDLE; }
            if (s_vk.giFBs[r][p])   { qvkDestroyFramebuffer(s_vk.device, s_vk.giFBs[r][p], NULL); s_vk.giFBs[r][p] = VK_NULL_HANDLE; }
            if (s_vk.giViews[r][p]) { qvkDestroyImageView(s_vk.device, s_vk.giViews[r][p], NULL); s_vk.giViews[r][p] = VK_NULL_HANDLE; }
            if (s_vk.giImages[r][p]){ qvkDestroyImage(s_vk.device, s_vk.giImages[r][p], NULL); s_vk.giImages[r][p] = VK_NULL_HANDLE; }
            if (s_vk.giMem[r][p])   { qvkFreeMemory(s_vk.device, s_vk.giMem[r][p], NULL); s_vk.giMem[r][p] = VK_NULL_HANDLE; }
        }
    }
    if (s_vk.ssgiPyramidDescSet && s_vk.descPool) { qvkFreeDescriptorSets(s_vk.device, s_vk.descPool, 1, &s_vk.ssgiPyramidDescSet); s_vk.ssgiPyramidDescSet = VK_NULL_HANDLE; }
    if (s_vk.ssgiPyramidView) { qvkDestroyImageView(s_vk.device, s_vk.ssgiPyramidView, NULL); s_vk.ssgiPyramidView = VK_NULL_HANDLE; }
    for (int m = 0; m < VK_SSGI_MIPS; m++) {
        if (s_vk.ssgiMipDescSets[m] && s_vk.descPool) { qvkFreeDescriptorSets(s_vk.device, s_vk.descPool, 1, &s_vk.ssgiMipDescSets[m]); s_vk.ssgiMipDescSets[m] = VK_NULL_HANDLE; }
        if (s_vk.ssgiMipFBs[m])   { qvkDestroyFramebuffer(s_vk.device, s_vk.ssgiMipFBs[m], NULL); s_vk.ssgiMipFBs[m] = VK_NULL_HANDLE; }
        if (s_vk.ssgiMipViews[m]) { qvkDestroyImageView(s_vk.device, s_vk.ssgiMipViews[m], NULL); s_vk.ssgiMipViews[m] = VK_NULL_HANDLE; }
    }
    for (int g = 0; g < 2; g++) {
        if (s_vk.godrayDescSets[g] && s_vk.descPool) { qvkFreeDescriptorSets(s_vk.device, s_vk.descPool, 1, &s_vk.godrayDescSets[g]); s_vk.godrayDescSets[g] = VK_NULL_HANDLE; }
        if (s_vk.godrayFBs[g])   { qvkDestroyFramebuffer(s_vk.device, s_vk.godrayFBs[g], NULL); s_vk.godrayFBs[g] = VK_NULL_HANDLE; }
        if (s_vk.godrayViews[g]) { qvkDestroyImageView(s_vk.device, s_vk.godrayViews[g], NULL); s_vk.godrayViews[g] = VK_NULL_HANDLE; }
        if (s_vk.godrayImages[g]){ qvkDestroyImage(s_vk.device, s_vk.godrayImages[g], NULL); s_vk.godrayImages[g] = VK_NULL_HANDLE; }
        if (s_vk.godrayMem[g])   { qvkFreeMemory(s_vk.device, s_vk.godrayMem[g], NULL); s_vk.godrayMem[g] = VK_NULL_HANDLE; }
    }
    for (int s = 0; s < 2; s++) {
        if (s_vk.shadowMaskDescSets[s] && s_vk.descPool) { qvkFreeDescriptorSets(s_vk.device, s_vk.descPool, 1, &s_vk.shadowMaskDescSets[s]); s_vk.shadowMaskDescSets[s] = VK_NULL_HANDLE; }
        if (s_vk.shadowMaskFBs[s])   { qvkDestroyFramebuffer(s_vk.device, s_vk.shadowMaskFBs[s], NULL); s_vk.shadowMaskFBs[s] = VK_NULL_HANDLE; }
        if (s_vk.shadowMaskViews[s]) { qvkDestroyImageView(s_vk.device, s_vk.shadowMaskViews[s], NULL); s_vk.shadowMaskViews[s] = VK_NULL_HANDLE; }
        if (s_vk.shadowMaskImages[s]){ qvkDestroyImage(s_vk.device, s_vk.shadowMaskImages[s], NULL); s_vk.shadowMaskImages[s] = VK_NULL_HANDLE; }
        if (s_vk.shadowMaskMem[s])   { qvkFreeMemory(s_vk.device, s_vk.shadowMaskMem[s], NULL); s_vk.shadowMaskMem[s] = VK_NULL_HANDLE; }
    }
    if (s_vk.ssgiMipImage) { qvkDestroyImage(s_vk.device, s_vk.ssgiMipImage, NULL); s_vk.ssgiMipImage = VK_NULL_HANDLE; }
    if (s_vk.ssgiMipMem)   { qvkFreeMemory(s_vk.device, s_vk.ssgiMipMem, NULL); s_vk.ssgiMipMem = VK_NULL_HANDLE; }
    if (s_vk.sceneSampler) {
        qvkDestroySampler(s_vk.device, s_vk.sceneSampler, NULL);
        s_vk.sceneSampler = VK_NULL_HANDLE;
    }
    if (s_vk.sceneColorView) {
        qvkDestroyImageView(s_vk.device, s_vk.sceneColorView, NULL);
        s_vk.sceneColorView = VK_NULL_HANDLE;
    }
    if (s_vk.sceneColorImage) {
        qvkDestroyImage(s_vk.device, s_vk.sceneColorImage, NULL);
        s_vk.sceneColorImage = VK_NULL_HANDLE;
    }
    if (s_vk.sceneColorMemory) {
        qvkFreeMemory(s_vk.device, s_vk.sceneColorMemory, NULL);
        s_vk.sceneColorMemory = VK_NULL_HANDLE;
    }
    if (s_vk.msaaColorView) {
        qvkDestroyImageView(s_vk.device, s_vk.msaaColorView, NULL);
        s_vk.msaaColorView = VK_NULL_HANDLE;
    }
    if (s_vk.msaaColorImage) {
        qvkDestroyImage(s_vk.device, s_vk.msaaColorImage, NULL);
        s_vk.msaaColorImage = VK_NULL_HANDLE;
    }
    if (s_vk.msaaColorMemory) {
        qvkFreeMemory(s_vk.device, s_vk.msaaColorMemory, NULL);
        s_vk.msaaColorMemory = VK_NULL_HANDLE;
    }
    if (s_vk.depthView) {
        qvkDestroyImageView(s_vk.device, s_vk.depthView, NULL);
        s_vk.depthView = VK_NULL_HANDLE;
    }
    if (s_vk.depthSampleView) {
        qvkDestroyImageView(s_vk.device, s_vk.depthSampleView, NULL);
        s_vk.depthSampleView = VK_NULL_HANDLE;
    }
    if (s_vk.depthResolvePipeline) {
        qvkDestroyPipeline(s_vk.device, s_vk.depthResolvePipeline, NULL);
        s_vk.depthResolvePipeline = VK_NULL_HANDLE;
    }
    if (s_vk.depthResolveMsPipeline) {
        qvkDestroyPipeline(s_vk.device, s_vk.depthResolveMsPipeline, NULL);
        s_vk.depthResolveMsPipeline = VK_NULL_HANDLE;
    }
    if (s_vk.depthResolveFramebuffer) {
        qvkDestroyFramebuffer(s_vk.device, s_vk.depthResolveFramebuffer, NULL);
        s_vk.depthResolveFramebuffer = VK_NULL_HANDLE;
    }
    if (s_vk.depthResolveRenderPass) {
        qvkDestroyRenderPass(s_vk.device, s_vk.depthResolveRenderPass, NULL);
        s_vk.depthResolveRenderPass = VK_NULL_HANDLE;
    }
    if (s_vk.sceneResumeRenderPass) {
        qvkDestroyRenderPass(s_vk.device, s_vk.sceneResumeRenderPass, NULL);
        s_vk.sceneResumeRenderPass = VK_NULL_HANDLE;
    }
    if (s_vk.depthSampleDescSet && s_vk.descPool) {
        qvkFreeDescriptorSets(s_vk.device, s_vk.descPool, 1, &s_vk.depthSampleDescSet);
        s_vk.depthSampleDescSet = VK_NULL_HANDLE;
    }
    if (s_vk.depthResolvedDescSet && s_vk.descPool) {
        qvkFreeDescriptorSets(s_vk.device, s_vk.descPool, 1, &s_vk.depthResolvedDescSet);
        s_vk.depthResolvedDescSet = VK_NULL_HANDLE;
    }
    if (s_vk.depthNearestSampler) {
        qvkDestroySampler(s_vk.device, s_vk.depthNearestSampler, NULL);
        s_vk.depthNearestSampler = VK_NULL_HANDLE;
    }
    if (s_vk.depthResolvedView) {
        qvkDestroyImageView(s_vk.device, s_vk.depthResolvedView, NULL);
        s_vk.depthResolvedView = VK_NULL_HANDLE;
    }
    if (s_vk.depthResolvedImage) {
        qvkDestroyImage(s_vk.device, s_vk.depthResolvedImage, NULL);
        s_vk.depthResolvedImage = VK_NULL_HANDLE;
    }
    if (s_vk.depthResolvedMemory) {
        qvkFreeMemory(s_vk.device, s_vk.depthResolvedMemory, NULL);
        s_vk.depthResolvedMemory = VK_NULL_HANDLE;
    }
    if (s_vk.depthImage) {
        qvkDestroyImage(s_vk.device, s_vk.depthImage, NULL);
        s_vk.depthImage = VK_NULL_HANDLE;
    }
    if (s_vk.depthMemory) {
        qvkFreeMemory(s_vk.device, s_vk.depthMemory, NULL);
        s_vk.depthMemory = VK_NULL_HANDLE;
    }
    if (s_vk.sceneRenderPass) {
        int i;
        for (i = 0; i < s_vk.numPipelines3D; i++) {
            if (s_vk.pipelines3D[i].pipeline) {
                qvkDestroyPipeline(s_vk.device, s_vk.pipelines3D[i].pipeline, NULL);
            }
        }
        s_vk.numPipelines3D = 0;
        qvkDestroyRenderPass(s_vk.device, s_vk.sceneRenderPass, NULL);
        s_vk.sceneRenderPass = VK_NULL_HANDLE;
    }
}

static void VK_DestroySwapchainObjects(void) {
    uint32_t i;

    VK_DestroySceneTargets();

    if (s_vk.framebuffers) {
        for (i = 0; i < s_vk.swapImageCount; i++) {
            if (s_vk.framebuffers[i]) {
                qvkDestroyFramebuffer(s_vk.device, s_vk.framebuffers[i], NULL);
            }
        }
        free(s_vk.framebuffers);
        s_vk.framebuffers = NULL;
    }

    if (s_vk.swapViews) {
        for (i = 0; i < s_vk.swapImageCount; i++) {
            if (s_vk.swapViews[i]) {
                qvkDestroyImageView(s_vk.device, s_vk.swapViews[i], NULL);
            }
        }
        free(s_vk.swapViews);
        s_vk.swapViews = NULL;
    }

    if (s_vk.swapImages) {
        free(s_vk.swapImages);
        s_vk.swapImages = NULL;
    }

    if (s_vk.swapchain) {
        qvkDestroySwapchainKHR(s_vk.device, s_vk.swapchain, NULL);
        s_vk.swapchain = VK_NULL_HANDLE;
    }
    s_vk.swapImageCount = 0;
}

static VkFormat VK_ChooseDepthFormat(void) {
    static const VkFormat candidates[3] = {
        VK_FORMAT_D32_SFLOAT_S8_UINT,
        VK_FORMAT_D32_SFLOAT,
        VK_FORMAT_D24_UNORM_S8_UINT
    };
    int i;
    for (i = 0; i < 3; i++) {
        VkFormatProperties props;
        qvkGetPhysicalDeviceFormatProperties(s_vk.physDevice, candidates[i], &props);
        if ((props.optimalTilingFeatures &
             (VK_FORMAT_FEATURE_DEPTH_STENCIL_ATTACHMENT_BIT | VK_FORMAT_FEATURE_SAMPLED_IMAGE_BIT)) ==
            (VK_FORMAT_FEATURE_DEPTH_STENCIL_ATTACHMENT_BIT | VK_FORMAT_FEATURE_SAMPLED_IMAGE_BIT)) {
            if (candidates[i] == VK_FORMAT_D24_UNORM_S8_UINT) {
                ri.Printf(PRINT_ALL, "Vulkan: float depth unavailable, falling back to D24_UNORM_S8_UINT (reduced Reversed-Z precision)\n");
            }
            return candidates[i];
        }
    }
    return VK_FORMAT_D32_SFLOAT;
}

static VkSampleCountFlagBits VK_ChooseSampleCount(void) {
    int req = r_ext_multisample ? r_ext_multisample->integer : 1;
    VkSampleCountFlags supported =
        s_vk.physProps.limits.framebufferColorSampleCounts &
        s_vk.physProps.limits.framebufferDepthSampleCounts;

    if (req >= 8 && (supported & VK_SAMPLE_COUNT_8_BIT)) return VK_SAMPLE_COUNT_8_BIT;
    if (req >= 4 && (supported & VK_SAMPLE_COUNT_4_BIT)) return VK_SAMPLE_COUNT_4_BIT;
    if (req >= 2 && (supported & VK_SAMPLE_COUNT_2_BIT)) return VK_SAMPLE_COUNT_2_BIT;
    return VK_SAMPLE_COUNT_1_BIT;
}

static VkFormat VK_ChooseSceneFormat(void) {
    if (r_hdr && r_hdr->integer) {
        VkFormatProperties props;
        qvkGetPhysicalDeviceFormatProperties(s_vk.physDevice, VK_FORMAT_R16G16B16A16_SFLOAT, &props);
        if ((props.optimalTilingFeatures &
             (VK_FORMAT_FEATURE_COLOR_ATTACHMENT_BIT | VK_FORMAT_FEATURE_SAMPLED_IMAGE_FILTER_LINEAR_BIT)) ==
            (VK_FORMAT_FEATURE_COLOR_ATTACHMENT_BIT | VK_FORMAT_FEATURE_SAMPLED_IMAGE_FILTER_LINEAR_BIT)) {
            return VK_FORMAT_R16G16B16A16_SFLOAT;
        }
    }
    return VK_FORMAT_R8G8B8A8_UNORM;
}

static qboolean VK_CreateImage2D(
    uint32_t w, uint32_t h, VkFormat fmt, VkSampleCountFlagBits samples,
    VkImageUsageFlags usage, VkImageAspectFlags aspect,
    VkImage *outImg, VkDeviceMemory *outMem, VkImageView *outView)
{
    VkImageCreateInfo ici;
    VkMemoryRequirements memReq;
    VkMemoryAllocateInfo mai;
    uint32_t memType;
    VkImageViewCreateInfo ivci;

    memset(&ici, 0, sizeof(ici));
    ici.sType         = VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO;
    ici.imageType     = VK_IMAGE_TYPE_2D;
    ici.format        = fmt;
    ici.extent.width  = w;
    ici.extent.height = h;
    ici.extent.depth  = 1;
    ici.mipLevels     = 1;
    ici.arrayLayers   = 1;
    ici.samples       = samples;
    ici.tiling        = VK_IMAGE_TILING_OPTIMAL;
    ici.usage         = usage;
    ici.sharingMode   = VK_SHARING_MODE_EXCLUSIVE;
    ici.initialLayout = VK_IMAGE_LAYOUT_UNDEFINED;

    if (qvkCreateImage(s_vk.device, &ici, NULL, outImg) != VK_SUCCESS) return qfalse;
    qvkGetImageMemoryRequirements(s_vk.device, *outImg, &memReq);
    memType = VK_FindMemoryType(memReq.memoryTypeBits, VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT);
    if (memType == UINT32_MAX) return qfalse;

    memset(&mai, 0, sizeof(mai));
    mai.sType           = VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO;
    mai.allocationSize  = memReq.size;
    mai.memoryTypeIndex = memType;
    if (qvkAllocateMemory(s_vk.device, &mai, NULL, outMem) != VK_SUCCESS) return qfalse;
    qvkBindImageMemory(s_vk.device, *outImg, *outMem, 0);

    if (outView) {
        memset(&ivci, 0, sizeof(ivci));
        ivci.sType    = VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO;
        ivci.image    = *outImg;
        ivci.viewType = VK_IMAGE_VIEW_TYPE_2D;
        ivci.format   = fmt;
        ivci.subresourceRange.aspectMask = aspect;
        ivci.subresourceRange.levelCount = 1;
        ivci.subresourceRange.layerCount = 1;
        return qvkCreateImageView(s_vk.device, &ivci, NULL, outView) == VK_SUCCESS ? qtrue : qfalse;
    }
    return qtrue;
}

static void VK_CreatePostTarget(
    uint32_t w, uint32_t h, VkFormat fmt, VkRenderPass rp, VkSampler samp,
    VkImage *outImg, VkDeviceMemory *outMem, VkImageView *outView, VkFramebuffer *outFB, VkDescriptorSet *outSet)
{
    VkImageCreateInfo ici;
    VkMemoryRequirements memReq;
    VkMemoryAllocateInfo mai;
    VkImageViewCreateInfo ivci;
    VkFramebufferCreateInfo fbci;
    VkDescriptorSetAllocateInfo dsai;

    memset(&ici, 0, sizeof(ici));
    ici.sType         = VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO;
    ici.imageType     = VK_IMAGE_TYPE_2D;
    ici.format        = fmt;
    ici.extent.width  = w;
    ici.extent.height = h;
    ici.extent.depth  = 1;
    ici.mipLevels     = 1;
    ici.arrayLayers   = 1;
    ici.samples       = VK_SAMPLE_COUNT_1_BIT;
    ici.tiling        = VK_IMAGE_TILING_OPTIMAL;
    ici.usage         = VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT | VK_IMAGE_USAGE_SAMPLED_BIT;
    ici.initialLayout = VK_IMAGE_LAYOUT_UNDEFINED;
    if (qvkCreateImage(s_vk.device, &ici, NULL, outImg) != VK_SUCCESS) return;

    qvkGetImageMemoryRequirements(s_vk.device, *outImg, &memReq);
    memset(&mai, 0, sizeof(mai));
    mai.sType           = VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO;
    mai.allocationSize  = memReq.size;
    mai.memoryTypeIndex = VK_FindMemoryType(memReq.memoryTypeBits, VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT);
    if (qvkAllocateMemory(s_vk.device, &mai, NULL, outMem) != VK_SUCCESS) return;
    qvkBindImageMemory(s_vk.device, *outImg, *outMem, 0);

    memset(&ivci, 0, sizeof(ivci));
    ivci.sType                       = VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO;
    ivci.image                       = *outImg;
    ivci.viewType                    = VK_IMAGE_VIEW_TYPE_2D;
    ivci.format                      = fmt;
    ivci.subresourceRange.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
    ivci.subresourceRange.levelCount = 1;
    ivci.subresourceRange.layerCount = 1;
    qvkCreateImageView(s_vk.device, &ivci, NULL, outView);

    memset(&fbci, 0, sizeof(fbci));
    fbci.sType           = VK_STRUCTURE_TYPE_FRAMEBUFFER_CREATE_INFO;
    fbci.renderPass      = rp;
    fbci.attachmentCount = 1;
    fbci.pAttachments    = outView;
    fbci.width           = w;
    fbci.height          = h;
    fbci.layers          = 1;
    qvkCreateFramebuffer(s_vk.device, &fbci, NULL, outFB);

    memset(&dsai, 0, sizeof(dsai));
    dsai.sType              = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO;
    dsai.descriptorPool     = s_vk.descPool;
    dsai.descriptorSetCount = 1;
    dsai.pSetLayouts        = &s_vk.descSetLayout;
    if (qvkAllocateDescriptorSets(s_vk.device, &dsai, outSet) == VK_SUCCESS) {
        VkDescriptorImageInfo dii;
        VkWriteDescriptorSet wds;
        dii.sampler     = samp;
        dii.imageView   = *outView;
        dii.imageLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;
        memset(&wds, 0, sizeof(wds));
        wds.sType           = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET;
        wds.dstSet          = *outSet;
        wds.dstBinding      = 0;
        wds.descriptorCount = 1;
        wds.descriptorType  = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER;
        wds.pImageInfo      = &dii;
        qvkUpdateDescriptorSets(s_vk.device, 1, &wds, 0, NULL);
    }
}

static qboolean VK_CreateSceneTargets(void) {
    float scale = r_sofiaRenderScale ? r_sofiaRenderScale->value : 1.0f;
    VkAttachmentDescription atts[3];
    VkAttachmentReference colorRef, depthRef, resolveRef;
    VkSubpassDescription subpass;
    VkSubpassDependency deps[2];
    VkRenderPassCreateInfo rpci;
    VkImageView fbAtts[3];
    uint32_t attCount = 2;
    VkFramebufferCreateInfo fbci;
    VkSamplerCreateInfo sci;
    VkDescriptorSetAllocateInfo dsai;
    VkDescriptorImageInfo dii;
    VkWriteDescriptorSet wds;

    VK_DestroySceneTargets();

    s_vk.msaaSamples = VK_ChooseSampleCount();
    s_vk.sceneFormat = VK_ChooseSceneFormat();
    s_vk.depthFormat = VK_ChooseDepthFormat();
    s_vk.lastRenderScale = scale;
    s_vk.lastHdr = r_hdr ? r_hdr->integer : 1;
    s_vk.lastMsaa = r_ext_multisample ? r_ext_multisample->integer : 1;

    VK_CalcScaledExtent(
        s_vk.swapExtent.width, s_vk.swapExtent.height, scale,
        s_vk.physProps.limits.maxImageDimension2D,
        &s_vk.sceneExtent.width, &s_vk.sceneExtent.height);

    if (!VK_CreateImage2D(
            s_vk.sceneExtent.width, s_vk.sceneExtent.height, s_vk.sceneFormat,
            VK_SAMPLE_COUNT_1_BIT,
            VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT | VK_IMAGE_USAGE_SAMPLED_BIT | VK_IMAGE_USAGE_TRANSFER_SRC_BIT,
            VK_IMAGE_ASPECT_COLOR_BIT,
            &s_vk.sceneColorImage, &s_vk.sceneColorMemory, &s_vk.sceneColorView)) {
        return qfalse;
    }

    if (!VK_CreateImage2D(
            s_vk.sceneExtent.width, s_vk.sceneExtent.height, s_vk.sceneFormat,
            VK_SAMPLE_COUNT_1_BIT,
            VK_IMAGE_USAGE_TRANSFER_DST_BIT | VK_IMAGE_USAGE_SAMPLED_BIT,
            VK_IMAGE_ASPECT_COLOR_BIT,
            &s_vk.sceneOpaqueImage, &s_vk.sceneOpaqueMemory, &s_vk.sceneOpaqueView)) {
        return qfalse;
    }

    if (s_vk.msaaSamples > VK_SAMPLE_COUNT_1_BIT) {
        if (!VK_CreateImage2D(
                s_vk.sceneExtent.width, s_vk.sceneExtent.height, s_vk.sceneFormat,
                s_vk.msaaSamples,
                VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT,
                VK_IMAGE_ASPECT_COLOR_BIT,
                &s_vk.msaaColorImage, &s_vk.msaaColorMemory, &s_vk.msaaColorView)) {
            return qfalse;
        }
    }

    if (!VK_CreateImage2D(
            s_vk.sceneExtent.width, s_vk.sceneExtent.height, s_vk.depthFormat,
            s_vk.msaaSamples,
            VK_IMAGE_USAGE_DEPTH_STENCIL_ATTACHMENT_BIT | VK_IMAGE_USAGE_SAMPLED_BIT,
            VK_IMAGE_ASPECT_DEPTH_BIT,
            &s_vk.depthImage, &s_vk.depthMemory, NULL)) {
        ri.Printf(PRINT_WARNING, "Vulkan: depthImage creation failed\n");
        return qfalse;
    }

    {
        VkImageViewUsageCreateInfo depthAttUsage;
        VkImageViewUsageCreateInfo depthSampUsage;
        VkImageViewCreateInfo dsiv;

        memset(&depthAttUsage, 0, sizeof(depthAttUsage));
        depthAttUsage.sType = VK_STRUCTURE_TYPE_IMAGE_VIEW_USAGE_CREATE_INFO;
        depthAttUsage.usage = VK_IMAGE_USAGE_DEPTH_STENCIL_ATTACHMENT_BIT;

        memset(&dsiv, 0, sizeof(dsiv));
        dsiv.sType                           = VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO;
        dsiv.pNext                           = &depthAttUsage;
        dsiv.image                           = s_vk.depthImage;
        dsiv.viewType                        = VK_IMAGE_VIEW_TYPE_2D;
        dsiv.format                          = s_vk.depthFormat;
        dsiv.subresourceRange.aspectMask     =
            (s_vk.depthFormat == VK_FORMAT_D24_UNORM_S8_UINT || s_vk.depthFormat == VK_FORMAT_D32_SFLOAT_S8_UINT)
                ? (VK_IMAGE_ASPECT_DEPTH_BIT | VK_IMAGE_ASPECT_STENCIL_BIT)
                : VK_IMAGE_ASPECT_DEPTH_BIT;
        dsiv.subresourceRange.levelCount     = 1;
        dsiv.subresourceRange.layerCount     = 1;
        if (qvkCreateImageView(s_vk.device, &dsiv, NULL, &s_vk.depthView) != VK_SUCCESS) {
            ri.Printf(PRINT_WARNING, "Vulkan: depthView creation failed\n");
            return qfalse;
        }

        memset(&depthSampUsage, 0, sizeof(depthSampUsage));
        depthSampUsage.sType = VK_STRUCTURE_TYPE_IMAGE_VIEW_USAGE_CREATE_INFO;
        depthSampUsage.usage = VK_IMAGE_USAGE_SAMPLED_BIT;

        dsiv.pNext                       = &depthSampUsage;
        dsiv.subresourceRange.aspectMask = VK_IMAGE_ASPECT_DEPTH_BIT;
        if (qvkCreateImageView(s_vk.device, &dsiv, NULL, &s_vk.depthSampleView) != VK_SUCCESS) {
            ri.Printf(PRINT_WARNING, "Vulkan: depthSampleView creation failed\n");
            return qfalse;
        }
    }

    if (!VK_CreateImage2D(
            s_vk.sceneExtent.width, s_vk.sceneExtent.height, VK_FORMAT_R32_SFLOAT,
            VK_SAMPLE_COUNT_1_BIT,
            VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT | VK_IMAGE_USAGE_SAMPLED_BIT,
            VK_IMAGE_ASPECT_COLOR_BIT,
            &s_vk.depthResolvedImage, &s_vk.depthResolvedMemory, &s_vk.depthResolvedView)) {
        return qfalse;
    }

    memset(atts, 0, sizeof(atts));
    atts[0].format         = s_vk.sceneFormat;
    atts[0].samples        = s_vk.msaaSamples;
    atts[0].loadOp         = VK_ATTACHMENT_LOAD_OP_CLEAR;
    atts[0].storeOp        = VK_ATTACHMENT_STORE_OP_STORE;
    atts[0].stencilLoadOp  = VK_ATTACHMENT_LOAD_OP_DONT_CARE;
    atts[0].stencilStoreOp = VK_ATTACHMENT_STORE_OP_DONT_CARE;
    atts[0].initialLayout  = VK_IMAGE_LAYOUT_UNDEFINED;
    atts[0].finalLayout    = (s_vk.msaaSamples > VK_SAMPLE_COUNT_1_BIT) ? VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL : VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;

    atts[1].format         = s_vk.depthFormat;
    atts[1].samples        = s_vk.msaaSamples;
    atts[1].loadOp         = VK_ATTACHMENT_LOAD_OP_CLEAR;
    atts[1].storeOp        = VK_ATTACHMENT_STORE_OP_STORE;
    atts[1].stencilLoadOp  = (s_vk.depthFormat == VK_FORMAT_D24_UNORM_S8_UINT || s_vk.depthFormat == VK_FORMAT_D32_SFLOAT_S8_UINT)
                                 ? VK_ATTACHMENT_LOAD_OP_CLEAR
                                 : VK_ATTACHMENT_LOAD_OP_DONT_CARE;
    atts[1].stencilStoreOp = (s_vk.depthFormat == VK_FORMAT_D24_UNORM_S8_UINT || s_vk.depthFormat == VK_FORMAT_D32_SFLOAT_S8_UINT)
                                 ? VK_ATTACHMENT_STORE_OP_STORE
                                 : VK_ATTACHMENT_STORE_OP_DONT_CARE;
    atts[1].initialLayout  = VK_IMAGE_LAYOUT_UNDEFINED;
    atts[1].finalLayout    = VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL;

    colorRef.attachment = 0;
    colorRef.layout     = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;
    depthRef.attachment = 1;
    depthRef.layout     = VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL;

    memset(&subpass, 0, sizeof(subpass));
    subpass.pipelineBindPoint       = VK_PIPELINE_BIND_POINT_GRAPHICS;
    subpass.colorAttachmentCount    = 1;
    subpass.pColorAttachments       = &colorRef;
    subpass.pDepthStencilAttachment = &depthRef;

    if (s_vk.msaaSamples > VK_SAMPLE_COUNT_1_BIT) {
        atts[2].format         = s_vk.sceneFormat;
        atts[2].samples        = VK_SAMPLE_COUNT_1_BIT;
        atts[2].loadOp         = VK_ATTACHMENT_LOAD_OP_DONT_CARE;
        atts[2].storeOp        = VK_ATTACHMENT_STORE_OP_STORE;
        atts[2].stencilLoadOp  = VK_ATTACHMENT_LOAD_OP_DONT_CARE;
        atts[2].stencilStoreOp = VK_ATTACHMENT_STORE_OP_DONT_CARE;
        atts[2].initialLayout  = VK_IMAGE_LAYOUT_UNDEFINED;
        atts[2].finalLayout    = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;
        resolveRef.attachment  = 2;
        resolveRef.layout      = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;
        subpass.pResolveAttachments = &resolveRef;
        attCount = 3;
    }

    memset(deps, 0, sizeof(deps));
    deps[0].srcSubpass    = VK_SUBPASS_EXTERNAL;
    deps[0].dstSubpass    = 0;
    deps[0].srcStageMask  = VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT;
    deps[0].srcAccessMask = VK_ACCESS_SHADER_READ_BIT;
    deps[0].dstStageMask  = VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT | VK_PIPELINE_STAGE_EARLY_FRAGMENT_TESTS_BIT;
    deps[0].dstAccessMask = VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT | VK_ACCESS_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT;
    deps[0].dependencyFlags = VK_DEPENDENCY_BY_REGION_BIT;

    deps[1].srcSubpass    = 0;
    deps[1].dstSubpass    = VK_SUBPASS_EXTERNAL;
    deps[1].srcStageMask  = VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT;
    deps[1].srcAccessMask = VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT;
    deps[1].dstStageMask  = VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT;
    deps[1].dstAccessMask = VK_ACCESS_SHADER_READ_BIT;
    deps[1].dependencyFlags = VK_DEPENDENCY_BY_REGION_BIT;

    memset(&rpci, 0, sizeof(rpci));
    rpci.sType           = VK_STRUCTURE_TYPE_RENDER_PASS_CREATE_INFO;
    rpci.attachmentCount = attCount;
    rpci.pAttachments    = atts;
    rpci.subpassCount    = 1;
    rpci.pSubpasses      = &subpass;
    rpci.dependencyCount = 2;
    rpci.pDependencies   = deps;
    if (qvkCreateRenderPass(s_vk.device, &rpci, NULL, &s_vk.sceneRenderPass) != VK_SUCCESS) {
        return qfalse;
    }

    /* Resume pass for Pass 2 (soft particles / translucent 3D after depth snapshot) */
    atts[0].loadOp        = VK_ATTACHMENT_LOAD_OP_LOAD;
    atts[0].initialLayout = (s_vk.msaaSamples > VK_SAMPLE_COUNT_1_BIT)
                                ? VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL
                                : VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;
    atts[1].loadOp        = VK_ATTACHMENT_LOAD_OP_LOAD;
    atts[1].stencilLoadOp = (s_vk.depthFormat == VK_FORMAT_D24_UNORM_S8_UINT || s_vk.depthFormat == VK_FORMAT_D32_SFLOAT_S8_UINT)
                                ? VK_ATTACHMENT_LOAD_OP_LOAD
                                : VK_ATTACHMENT_LOAD_OP_DONT_CARE;
    atts[1].initialLayout = VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL;
    if (qvkCreateRenderPass(s_vk.device, &rpci, NULL, &s_vk.sceneResumeRenderPass) != VK_SUCCESS) {
        return qfalse;
    }

    fbAtts[0] = (s_vk.msaaSamples > VK_SAMPLE_COUNT_1_BIT) ? s_vk.msaaColorView : s_vk.sceneColorView;
    fbAtts[1] = s_vk.depthView;
    fbAtts[2] = s_vk.sceneColorView;
    memset(&fbci, 0, sizeof(fbci));
    fbci.sType           = VK_STRUCTURE_TYPE_FRAMEBUFFER_CREATE_INFO;
    fbci.renderPass      = s_vk.sceneRenderPass;
    fbci.attachmentCount = attCount;
    fbci.pAttachments    = fbAtts;
    fbci.width           = s_vk.sceneExtent.width;
    fbci.height          = s_vk.sceneExtent.height;
    fbci.layers          = 1;
    if (qvkCreateFramebuffer(s_vk.device, &fbci, NULL, &s_vk.sceneFramebuffer) != VK_SUCCESS) {
        return qfalse;
    }

    memset(&sci, 0, sizeof(sci));
    sci.sType        = VK_STRUCTURE_TYPE_SAMPLER_CREATE_INFO;
    sci.magFilter    = VK_FILTER_LINEAR;
    sci.minFilter    = VK_FILTER_LINEAR;
    sci.mipmapMode   = VK_SAMPLER_MIPMAP_MODE_NEAREST;
    sci.addressModeU = VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE;
    sci.addressModeV = VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE;
    sci.addressModeW = VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE;
    qvkCreateSampler(s_vk.device, &sci, NULL, &s_vk.sceneSampler);

    memset(&dsai, 0, sizeof(dsai));
    dsai.sType              = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO;
    dsai.descriptorPool     = s_vk.descPool;
    dsai.descriptorSetCount = 1;
    dsai.pSetLayouts        = &s_vk.descSetLayout;
    qvkAllocateDescriptorSets(s_vk.device, &dsai, &s_vk.sceneOpaqueDescSet);

    dii.sampler     = s_vk.sceneSampler;
    dii.imageView   = s_vk.sceneOpaqueView;
    dii.imageLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;
    memset(&wds, 0, sizeof(wds));
    wds.sType           = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET;
    wds.dstSet          = s_vk.sceneOpaqueDescSet;
    wds.dstBinding      = 0;
    wds.descriptorCount = 1;
    wds.descriptorType  = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER;
    wds.pImageInfo      = &dii;
    qvkUpdateDescriptorSets(s_vk.device, 1, &wds, 0, NULL);

    /* Pre-translucent AO composite render pass & framebuffer */
    {
        VkAttachmentDescription acAtt;
        VkAttachmentReference   acRef;
        VkSubpassDescription    acSub;
        VkRenderPassCreateInfo  acRpci;
        VkImageView             acView;

        memset(&acAtt, 0, sizeof(acAtt));
        acAtt.format         = s_vk.sceneFormat;
        acAtt.samples        = s_vk.msaaSamples;
        acAtt.loadOp         = VK_ATTACHMENT_LOAD_OP_DONT_CARE;
        acAtt.storeOp        = VK_ATTACHMENT_STORE_OP_STORE;
        acAtt.stencilLoadOp  = VK_ATTACHMENT_LOAD_OP_DONT_CARE;
        acAtt.stencilStoreOp = VK_ATTACHMENT_STORE_OP_DONT_CARE;
        acAtt.initialLayout  = VK_IMAGE_LAYOUT_UNDEFINED;
        acAtt.finalLayout    = (s_vk.msaaSamples > VK_SAMPLE_COUNT_1_BIT)
                                   ? VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL
                                   : VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;

        acRef.attachment = 0;
        acRef.layout     = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;

        memset(&acSub, 0, sizeof(acSub));
        acSub.pipelineBindPoint    = VK_PIPELINE_BIND_POINT_GRAPHICS;
        acSub.colorAttachmentCount = 1;
        acSub.pColorAttachments    = &acRef;

        memset(&acRpci, 0, sizeof(acRpci));
        acRpci.sType           = VK_STRUCTURE_TYPE_RENDER_PASS_CREATE_INFO;
        acRpci.attachmentCount = 1;
        acRpci.pAttachments    = &acAtt;
        acRpci.subpassCount    = 1;
        acRpci.pSubpasses      = &acSub;
        if (qvkCreateRenderPass(s_vk.device, &acRpci, NULL, &s_vk.aoCompositeRenderPass) != VK_SUCCESS) {
            return qfalse;
        }

        acView = (s_vk.msaaSamples > VK_SAMPLE_COUNT_1_BIT) ? s_vk.msaaColorView : s_vk.sceneColorView;
        memset(&fbci, 0, sizeof(fbci));
        fbci.sType           = VK_STRUCTURE_TYPE_FRAMEBUFFER_CREATE_INFO;
        fbci.renderPass      = s_vk.aoCompositeRenderPass;
        fbci.attachmentCount = 1;
        fbci.pAttachments    = &acView;
        fbci.width           = s_vk.sceneExtent.width;
        fbci.height          = s_vk.sceneExtent.height;
        fbci.layers          = 1;
        if (qvkCreateFramebuffer(s_vk.device, &fbci, NULL, &s_vk.aoCompositeFramebuffer) != VK_SUCCESS) {
            return qfalse;
        }
    }

    memset(&dsai, 0, sizeof(dsai));
    dsai.sType              = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO;
    dsai.descriptorPool     = s_vk.descPool;
    dsai.descriptorSetCount = 1;
    dsai.pSetLayouts        = &s_vk.descSetLayout;
    qvkAllocateDescriptorSets(s_vk.device, &dsai, &s_vk.sceneDescSet);

    dii.sampler     = s_vk.sceneSampler;
    dii.imageView   = s_vk.sceneColorView;
    dii.imageLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;

    memset(&wds, 0, sizeof(wds));
    wds.sType           = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET;
    wds.dstSet          = s_vk.sceneDescSet;
    wds.dstBinding      = 0;
    wds.descriptorCount = 1;
    wds.descriptorType  = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER;
    wds.pImageInfo      = &dii;
    qvkUpdateDescriptorSets(s_vk.device, 1, &wds, 0, NULL);

    /* Depth resolve render pass, framebuffer, sampler, descriptors & pipelines */
    {
        VkAttachmentDescription drAtt;
        VkAttachmentReference drRef;
        VkSubpassDescription drSub;
        VkSubpassDependency drDeps[2];
        VkRenderPassCreateInfo drRpci;
        VkFramebufferCreateInfo drFbci;
        VkSamplerCreateInfo drSci;
        VkDescriptorSetAllocateInfo drDsai;
        VkDescriptorImageInfo drDii;
        VkWriteDescriptorSet drWds;

        memset(&drAtt, 0, sizeof(drAtt));
        drAtt.format         = VK_FORMAT_R32_SFLOAT;
        drAtt.samples        = VK_SAMPLE_COUNT_1_BIT;
        drAtt.loadOp         = VK_ATTACHMENT_LOAD_OP_DONT_CARE;
        drAtt.storeOp        = VK_ATTACHMENT_STORE_OP_STORE;
        drAtt.stencilLoadOp  = VK_ATTACHMENT_LOAD_OP_DONT_CARE;
        drAtt.stencilStoreOp = VK_ATTACHMENT_STORE_OP_DONT_CARE;
        drAtt.initialLayout  = VK_IMAGE_LAYOUT_UNDEFINED;
        drAtt.finalLayout    = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;

        drRef.attachment = 0;
        drRef.layout     = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;

        memset(&drSub, 0, sizeof(drSub));
        drSub.pipelineBindPoint    = VK_PIPELINE_BIND_POINT_GRAPHICS;
        drSub.colorAttachmentCount = 1;
        drSub.pColorAttachments    = &drRef;

        memset(drDeps, 0, sizeof(drDeps));
        drDeps[0].srcSubpass    = VK_SUBPASS_EXTERNAL;
        drDeps[0].dstSubpass    = 0;
        drDeps[0].srcStageMask  = VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT;
        drDeps[0].srcAccessMask = VK_ACCESS_SHADER_READ_BIT;
        drDeps[0].dstStageMask  = VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT;
        drDeps[0].dstAccessMask = VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT;

        drDeps[1].srcSubpass    = 0;
        drDeps[1].dstSubpass    = VK_SUBPASS_EXTERNAL;
        drDeps[1].srcStageMask  = VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT;
        drDeps[1].srcAccessMask = VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT;
        drDeps[1].dstStageMask  = VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT;
        drDeps[1].dstAccessMask = VK_ACCESS_SHADER_READ_BIT;

        memset(&drRpci, 0, sizeof(drRpci));
        drRpci.sType           = VK_STRUCTURE_TYPE_RENDER_PASS_CREATE_INFO;
        drRpci.attachmentCount = 1;
        drRpci.pAttachments    = &drAtt;
        drRpci.subpassCount    = 1;
        drRpci.pSubpasses      = &drSub;
        drRpci.dependencyCount = 2;
        drRpci.pDependencies   = drDeps;
        if (qvkCreateRenderPass(s_vk.device, &drRpci, NULL, &s_vk.depthResolveRenderPass) != VK_SUCCESS) {
            return qfalse;
        }

        memset(&drFbci, 0, sizeof(drFbci));
        drFbci.sType           = VK_STRUCTURE_TYPE_FRAMEBUFFER_CREATE_INFO;
        drFbci.renderPass      = s_vk.depthResolveRenderPass;
        drFbci.attachmentCount = 1;
        drFbci.pAttachments    = &s_vk.depthResolvedView;
        drFbci.width           = s_vk.sceneExtent.width;
        drFbci.height          = s_vk.sceneExtent.height;
        drFbci.layers          = 1;
        if (qvkCreateFramebuffer(s_vk.device, &drFbci, NULL, &s_vk.depthResolveFramebuffer) != VK_SUCCESS) {
            return qfalse;
        }

        memset(&drSci, 0, sizeof(drSci));
        drSci.sType        = VK_STRUCTURE_TYPE_SAMPLER_CREATE_INFO;
        drSci.magFilter    = VK_FILTER_NEAREST;
        drSci.minFilter    = VK_FILTER_NEAREST;
        drSci.mipmapMode   = VK_SAMPLER_MIPMAP_MODE_NEAREST;
        drSci.addressModeU = VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE;
        drSci.addressModeV = VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE;
        drSci.addressModeW = VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE;
        qvkCreateSampler(s_vk.device, &drSci, NULL, &s_vk.depthNearestSampler);

        memset(&drDsai, 0, sizeof(drDsai));
        drDsai.sType              = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO;
        drDsai.descriptorPool     = s_vk.descPool;
        drDsai.descriptorSetCount = 1;
        drDsai.pSetLayouts        = &s_vk.descSetLayout;
        qvkAllocateDescriptorSets(s_vk.device, &drDsai, &s_vk.depthSampleDescSet);
        qvkAllocateDescriptorSets(s_vk.device, &drDsai, &s_vk.depthResolvedDescSet);

        drDii.sampler     = s_vk.depthNearestSampler;
        drDii.imageView   = s_vk.depthSampleView;
        drDii.imageLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;
        memset(&drWds, 0, sizeof(drWds));
        drWds.sType           = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET;
        drWds.dstSet          = s_vk.depthSampleDescSet;
        drWds.dstBinding      = 0;
        drWds.descriptorCount = 1;
        drWds.descriptorType  = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER;
        drWds.pImageInfo      = &drDii;
        qvkUpdateDescriptorSets(s_vk.device, 1, &drWds, 0, NULL);

        drDii.imageView = s_vk.depthResolvedView;
        drWds.dstSet    = s_vk.depthResolvedDescSet;
        qvkUpdateDescriptorSets(s_vk.device, 1, &drWds, 0, NULL);

        if (s_vk.compositeVert && s_vk.depthResolveFrag && s_vk.depthResolveMsFrag && s_vk.depthResolveLayout) {
            VkPipelineShaderStageCreateInfo drStages[2];
            VkPipelineVertexInputStateCreateInfo drVi;
            VkPipelineInputAssemblyStateCreateInfo drIa;
            VkPipelineViewportStateCreateInfo drVp;
            VkPipelineRasterizationStateCreateInfo drRs;
            VkPipelineMultisampleStateCreateInfo drMs;
            VkPipelineDepthStencilStateCreateInfo drDs;
            VkPipelineColorBlendAttachmentState drCba;
            VkPipelineColorBlendStateCreateInfo drCb;
            VkDynamicState drDynStates[2] = { VK_DYNAMIC_STATE_VIEWPORT, VK_DYNAMIC_STATE_SCISSOR };
            VkPipelineDynamicStateCreateInfo drDyn;
            VkGraphicsPipelineCreateInfo drGpci;

            memset(drStages, 0, sizeof(drStages));
            drStages[0].sType  = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO;
            drStages[0].stage  = VK_SHADER_STAGE_VERTEX_BIT;
            drStages[0].module = s_vk.compositeVert;
            drStages[0].pName  = "main";
            drStages[1].sType  = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO;
            drStages[1].stage  = VK_SHADER_STAGE_FRAGMENT_BIT;
            drStages[1].module = s_vk.depthResolveFrag;
            drStages[1].pName  = "main";

            memset(&drVi, 0, sizeof(drVi));
            drVi.sType = VK_STRUCTURE_TYPE_PIPELINE_VERTEX_INPUT_STATE_CREATE_INFO;
            memset(&drIa, 0, sizeof(drIa));
            drIa.sType    = VK_STRUCTURE_TYPE_PIPELINE_INPUT_ASSEMBLY_STATE_CREATE_INFO;
            drIa.topology = VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST;
            memset(&drVp, 0, sizeof(drVp));
            drVp.sType         = VK_STRUCTURE_TYPE_PIPELINE_VIEWPORT_STATE_CREATE_INFO;
            drVp.viewportCount = 1;
            drVp.scissorCount  = 1;
            memset(&drRs, 0, sizeof(drRs));
            drRs.sType       = VK_STRUCTURE_TYPE_PIPELINE_RASTERIZATION_STATE_CREATE_INFO;
            drRs.polygonMode = VK_POLYGON_MODE_FILL;
            drRs.cullMode    = VK_CULL_MODE_NONE;
            drRs.lineWidth   = 1.0f;
            memset(&drMs, 0, sizeof(drMs));
            drMs.sType                = VK_STRUCTURE_TYPE_PIPELINE_MULTISAMPLE_STATE_CREATE_INFO;
            drMs.rasterizationSamples = VK_SAMPLE_COUNT_1_BIT;
            memset(&drDs, 0, sizeof(drDs));
            drDs.sType = VK_STRUCTURE_TYPE_PIPELINE_DEPTH_STENCIL_STATE_CREATE_INFO;
            memset(&drCba, 0, sizeof(drCba));
            drCba.colorWriteMask = VK_COLOR_COMPONENT_R_BIT;
            memset(&drCb, 0, sizeof(drCb));
            drCb.sType           = VK_STRUCTURE_TYPE_PIPELINE_COLOR_BLEND_STATE_CREATE_INFO;
            drCb.attachmentCount = 1;
            drCb.pAttachments    = &drCba;
            memset(&drDyn, 0, sizeof(drDyn));
            drDyn.sType             = VK_STRUCTURE_TYPE_PIPELINE_DYNAMIC_STATE_CREATE_INFO;
            drDyn.dynamicStateCount = 2;
            drDyn.pDynamicStates    = drDynStates;

            memset(&drGpci, 0, sizeof(drGpci));
            drGpci.sType               = VK_STRUCTURE_TYPE_GRAPHICS_PIPELINE_CREATE_INFO;
            drGpci.stageCount          = 2;
            drGpci.pStages             = drStages;
            drGpci.pVertexInputState   = &drVi;
            drGpci.pInputAssemblyState = &drIa;
            drGpci.pViewportState      = &drVp;
            drGpci.pRasterizationState = &drRs;
            drGpci.pMultisampleState   = &drMs;
            drGpci.pDepthStencilState  = &drDs;
            drGpci.pColorBlendState    = &drCb;
            drGpci.pDynamicState       = &drDyn;
            drGpci.layout              = s_vk.depthResolveLayout;
            drGpci.renderPass          = s_vk.depthResolveRenderPass;

            qvkCreateGraphicsPipelines(s_vk.device, s_vk.pipelineCache, 1, &drGpci, NULL, &s_vk.depthResolvePipeline);
            drStages[1].module = s_vk.depthResolveMsFrag;
            qvkCreateGraphicsPipelines(s_vk.device, s_vk.pipelineCache, 1, &drGpci, NULL, &s_vk.depthResolveMsPipeline);
        }
    }

    /* 5-mip Dual-Filter Bloom image + per-mip views, framebuffers & descriptor sets */
    if (s_vk.bloomDownRenderPass) {
        VkImageCreateInfo ici;
        VkMemoryRequirements memReq;
        VkMemoryAllocateInfo mai;
        VkImageViewCreateInfo ivci;
        VkFramebufferCreateInfo fbci;
        VkDescriptorSetAllocateInfo dsai;
        int i;
        uint32_t bw = s_vk.sceneExtent.width / 2u;
        uint32_t bh = s_vk.sceneExtent.height / 2u;
        if (bw < 1u) bw = 1u;
        if (bh < 1u) bh = 1u;

        memset(&ici, 0, sizeof(ici));
        ici.sType         = VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO;
        ici.imageType     = VK_IMAGE_TYPE_2D;
        ici.format        = VK_FORMAT_R16G16B16A16_SFLOAT;
        ici.extent.width  = bw;
        ici.extent.height = bh;
        ici.extent.depth  = 1;
        ici.mipLevels     = VK_BLOOM_MIPS;
        ici.arrayLayers   = 1;
        ici.samples       = VK_SAMPLE_COUNT_1_BIT;
        ici.tiling        = VK_IMAGE_TILING_OPTIMAL;
        ici.usage         = VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT | VK_IMAGE_USAGE_SAMPLED_BIT;
        ici.initialLayout = VK_IMAGE_LAYOUT_UNDEFINED;
        if (qvkCreateImage(s_vk.device, &ici, NULL, &s_vk.bloomImage) == VK_SUCCESS) {
            qvkGetImageMemoryRequirements(s_vk.device, s_vk.bloomImage, &memReq);
            memset(&mai, 0, sizeof(mai));
            mai.sType           = VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO;
            mai.allocationSize  = memReq.size;
            mai.memoryTypeIndex = VK_FindMemoryType(memReq.memoryTypeBits, VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT);
            if (qvkAllocateMemory(s_vk.device, &mai, NULL, &s_vk.bloomMemory) == VK_SUCCESS) {
                qvkBindImageMemory(s_vk.device, s_vk.bloomImage, s_vk.bloomMemory, 0);
                for (int i = 0; i < VK_BLOOM_MIPS; i++) {
                    uint32_t mw = bw >> i;
                    uint32_t mh = bh >> i;
                    if (mw < 1u) mw = 1u;
                    if (mh < 1u) mh = 1u;
                    s_vk.bloomExtents[i].width  = mw;
                    s_vk.bloomExtents[i].height = mh;

                    memset(&ivci, 0, sizeof(ivci));
                    ivci.sType                         = VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO;
                    ivci.image                         = s_vk.bloomImage;
                    ivci.viewType                      = VK_IMAGE_VIEW_TYPE_2D;
                    ivci.format                        = VK_FORMAT_R16G16B16A16_SFLOAT;
                    ivci.subresourceRange.aspectMask   = VK_IMAGE_ASPECT_COLOR_BIT;
                    ivci.subresourceRange.baseMipLevel = i;
                    ivci.subresourceRange.levelCount   = 1;
                    ivci.subresourceRange.layerCount   = 1;
                    qvkCreateImageView(s_vk.device, &ivci, NULL, &s_vk.bloomViews[i]);

                    memset(&fbci, 0, sizeof(fbci));
                    fbci.sType           = VK_STRUCTURE_TYPE_FRAMEBUFFER_CREATE_INFO;
                    fbci.renderPass      = s_vk.bloomDownRenderPass;
                    fbci.attachmentCount = 1;
                    fbci.pAttachments    = &s_vk.bloomViews[i];
                    fbci.width           = mw;
                    fbci.height          = mh;
                    fbci.layers          = 1;
                    qvkCreateFramebuffer(s_vk.device, &fbci, NULL, &s_vk.bloomFBs[i]);

                    memset(&dsai, 0, sizeof(dsai));
                    dsai.sType              = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO;
                    dsai.descriptorPool     = s_vk.descPool;
                    dsai.descriptorSetCount = 1;
                    dsai.pSetLayouts        = &s_vk.descSetLayout;
                    if (qvkAllocateDescriptorSets(s_vk.device, &dsai, &s_vk.bloomDescSets[i]) == VK_SUCCESS) {
                        VkDescriptorImageInfo dii2;
                        VkWriteDescriptorSet wds2;
                        dii2.sampler     = s_vk.sceneSampler;
                        dii2.imageView   = s_vk.bloomViews[i];
                        dii2.imageLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;
                        memset(&wds2, 0, sizeof(wds2));
                        wds2.sType           = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET;
                        wds2.dstSet          = s_vk.bloomDescSets[i];
                        wds2.dstBinding      = 0;
                        wds2.descriptorCount = 1;
                        wds2.descriptorType  = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER;
                        wds2.pImageInfo      = &dii2;
                        qvkUpdateDescriptorSets(s_vk.device, 1, &wds2, 0, NULL);
                    }
                }
            }
        }
    }

    if (s_vk.postLdrRenderPass && s_vk.smaaEdgesRenderPass && s_vk.smaaBlendRenderPass && s_vk.sceneSampler) {
        uint32_t pw = s_vk.sceneExtent.width;
        uint32_t ph = s_vk.sceneExtent.height;
        VK_CreatePostTarget(pw, ph, VK_FORMAT_R8G8B8A8_UNORM, s_vk.postLdrRenderPass, s_vk.sceneSampler,
                            &s_vk.postLdrImage, &s_vk.postLdrMemory, &s_vk.postLdrView, &s_vk.postLdrFB, &s_vk.postLdrDescSet);
        VK_CreatePostTarget(pw, ph, VK_FORMAT_R8G8B8A8_UNORM, s_vk.postLdrRenderPass, s_vk.sceneSampler,
                            &s_vk.postAaImage, &s_vk.postAaMemory, &s_vk.postAaView, &s_vk.postAaFB, &s_vk.postAaDescSet);
        VK_CreatePostTarget(pw, ph, VK_FORMAT_R8G8_UNORM, s_vk.smaaEdgesRenderPass, s_vk.sceneSampler,
                            &s_vk.smaaEdgesImage, &s_vk.smaaEdgesMemory, &s_vk.smaaEdgesView, &s_vk.smaaEdgesFB, &s_vk.smaaEdgesDescSet);
        VK_CreatePostTarget(pw, ph, VK_FORMAT_R8G8B8A8_UNORM, s_vk.smaaBlendRenderPass, s_vk.sceneSampler,
                            &s_vk.smaaBlendImage, &s_vk.smaaBlendMemory, &s_vk.smaaBlendView, &s_vk.smaaBlendFB, &s_vk.smaaBlendDescSet);
        if (s_vk.swapExtent.width > 0 && s_vk.swapExtent.height > 0) {
            VK_CreatePostTarget(s_vk.swapExtent.width, s_vk.swapExtent.height, VK_FORMAT_R8G8B8A8_UNORM,
                                s_vk.postLdrRenderPass, s_vk.sceneSampler,
                                &s_vk.postUpscaledImage, &s_vk.postUpscaledMemory, &s_vk.postUpscaledView,
                                &s_vk.postUpscaledFB, &s_vk.postUpscaledDescSet);
        }
        if (s_vk.bloomDownRenderPass) {
            uint32_t gw = (pw >= 4u) ? (pw / 4u) : 1u;
            uint32_t gh = (ph >= 4u) ? (ph / 4u) : 1u;
            int g;
            s_vk.godrayExtent.width  = gw;
            s_vk.godrayExtent.height = gh;
            for (g = 0; g < 2; g++) {
                VK_CreatePostTarget(gw, gh, VK_FORMAT_R16G16B16A16_SFLOAT, s_vk.bloomDownRenderPass, s_vk.sceneSampler,
                                    &s_vk.godrayImages[g], &s_vk.godrayMem[g], &s_vk.godrayViews[g],
                                    &s_vk.godrayFBs[g], &s_vk.godrayDescSets[g]);
            }
        }
        if (s_vk.aoRenderPass) {
            int s;
            for (s = 0; s < 2; s++) {
                VK_CreatePostTarget(pw, ph, VK_FORMAT_R16G16_SFLOAT, s_vk.aoRenderPass, s_vk.sceneSampler,
                                    &s_vk.shadowMaskImages[s], &s_vk.shadowMaskMem[s], &s_vk.shadowMaskViews[s],
                                    &s_vk.shadowMaskFBs[s], &s_vk.shadowMaskDescSets[s]);
            }
        }
    }

    if (s_vk.aoRenderPass && s_vk.sceneSampler) {
        uint32_t pw = s_vk.sceneExtent.width;
        uint32_t ph = s_vk.sceneExtent.height;
        uint32_t hw = (pw > 1) ? (pw / 2) : 1;
        uint32_t hh = (ph > 1) ? (ph / 2) : 1;
        int r, p;
        s_vk.aoExtents[0].width  = pw;
        s_vk.aoExtents[0].height = ph;
        s_vk.aoExtents[1].width  = hw;
        s_vk.aoExtents[1].height = hh;
        for (r = 0; r < 2; r++) {
            for (p = 0; p < 2; p++) {
                VK_CreatePostTarget(s_vk.aoExtents[r].width, s_vk.aoExtents[r].height,
                                    VK_FORMAT_R16G16_SFLOAT, s_vk.aoRenderPass, s_vk.sceneSampler,
                                    &s_vk.aoImages[r][p], &s_vk.aoMem[r][p], &s_vk.aoViews[r][p],
                                    &s_vk.aoFBs[r][p], &s_vk.aoDescSets[r][p]);
                if (s_vk.bloomDownRenderPass) {
                    VK_CreatePostTarget(s_vk.aoExtents[r].width, s_vk.aoExtents[r].height,
                                        VK_FORMAT_R16G16B16A16_SFLOAT, s_vk.bloomDownRenderPass, s_vk.sceneSampler,
                                        &s_vk.giImages[r][p], &s_vk.giMem[r][p], &s_vk.giViews[r][p],
                                        &s_vk.giFBs[r][p], &s_vk.giDescSets[r][p]);
                }
            }
            if (s_vk.aoSsgiRenderPass && s_vk.aoViews[r][0] && s_vk.giViews[r][0]) {
                VkImageView mrtViews[2] = { s_vk.aoViews[r][0], s_vk.giViews[r][0] };
                VkFramebufferCreateInfo mrtFbci;
                memset(&mrtFbci, 0, sizeof(mrtFbci));
                mrtFbci.sType           = VK_STRUCTURE_TYPE_FRAMEBUFFER_CREATE_INFO;
                mrtFbci.renderPass      = s_vk.aoSsgiRenderPass;
                mrtFbci.attachmentCount = 2;
                mrtFbci.pAttachments    = mrtViews;
                mrtFbci.width           = s_vk.aoExtents[r].width;
                mrtFbci.height          = s_vk.aoExtents[r].height;
                mrtFbci.layers          = 1;
                qvkCreateFramebuffer(s_vk.device, &mrtFbci, NULL, &s_vk.aoSsgiFBs[r]);
            }
        }
    }

    /* 4-mip SceneColorPyramid for SSGI */
    if (s_vk.bloomDownRenderPass && s_vk.ssgiPyramidSampler) {
        VkImageCreateInfo ici;
        VkMemoryRequirements memReq;
        VkMemoryAllocateInfo mai;
        VkImageViewCreateInfo ivci;
        VkFramebufferCreateInfo fbci;
        VkDescriptorSetAllocateInfo dsai;
        int m;
        uint32_t mw0 = (s_vk.sceneExtent.width  > 1u) ? (s_vk.sceneExtent.width  / 2u) : 1u;
        uint32_t mh0 = (s_vk.sceneExtent.height > 1u) ? (s_vk.sceneExtent.height / 2u) : 1u;

        memset(&ici, 0, sizeof(ici));
        ici.sType         = VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO;
        ici.imageType     = VK_IMAGE_TYPE_2D;
        ici.format        = VK_FORMAT_R16G16B16A16_SFLOAT;
        ici.extent.width  = mw0;
        ici.extent.height = mh0;
        ici.extent.depth  = 1;
        ici.mipLevels     = VK_SSGI_MIPS;
        ici.arrayLayers   = 1;
        ici.samples       = VK_SAMPLE_COUNT_1_BIT;
        ici.tiling        = VK_IMAGE_TILING_OPTIMAL;
        ici.usage         = VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT | VK_IMAGE_USAGE_SAMPLED_BIT;
        ici.initialLayout = VK_IMAGE_LAYOUT_UNDEFINED;
        if (qvkCreateImage(s_vk.device, &ici, NULL, &s_vk.ssgiMipImage) == VK_SUCCESS) {
            qvkGetImageMemoryRequirements(s_vk.device, s_vk.ssgiMipImage, &memReq);
            memset(&mai, 0, sizeof(mai));
            mai.sType           = VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO;
            mai.allocationSize  = memReq.size;
            mai.memoryTypeIndex = VK_FindMemoryType(memReq.memoryTypeBits, VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT);
            if (qvkAllocateMemory(s_vk.device, &mai, NULL, &s_vk.ssgiMipMem) == VK_SUCCESS) {
                qvkBindImageMemory(s_vk.device, s_vk.ssgiMipImage, s_vk.ssgiMipMem, 0);
                for (m = 0; m < VK_SSGI_MIPS; m++) {
                    uint32_t mw = mw0 >> m;
                    uint32_t mh = mh0 >> m;
                    if (mw < 1u) mw = 1u;
                    if (mh < 1u) mh = 1u;
                    s_vk.ssgiMipExtents[m].width  = mw;
                    s_vk.ssgiMipExtents[m].height = mh;

                    memset(&ivci, 0, sizeof(ivci));
                    ivci.sType                         = VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO;
                    ivci.image                         = s_vk.ssgiMipImage;
                    ivci.viewType                      = VK_IMAGE_VIEW_TYPE_2D;
                    ivci.format                        = VK_FORMAT_R16G16B16A16_SFLOAT;
                    ivci.subresourceRange.aspectMask   = VK_IMAGE_ASPECT_COLOR_BIT;
                    ivci.subresourceRange.baseMipLevel = m;
                    ivci.subresourceRange.levelCount   = 1;
                    ivci.subresourceRange.layerCount   = 1;
                    qvkCreateImageView(s_vk.device, &ivci, NULL, &s_vk.ssgiMipViews[m]);

                    memset(&fbci, 0, sizeof(fbci));
                    fbci.sType           = VK_STRUCTURE_TYPE_FRAMEBUFFER_CREATE_INFO;
                    fbci.renderPass      = s_vk.bloomDownRenderPass;
                    fbci.attachmentCount = 1;
                    fbci.pAttachments    = &s_vk.ssgiMipViews[m];
                    fbci.width           = mw;
                    fbci.height          = mh;
                    fbci.layers          = 1;
                    qvkCreateFramebuffer(s_vk.device, &fbci, NULL, &s_vk.ssgiMipFBs[m]);

                    memset(&dsai, 0, sizeof(dsai));
                    dsai.sType              = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO;
                    dsai.descriptorPool     = s_vk.descPool;
                    dsai.descriptorSetCount = 1;
                    dsai.pSetLayouts        = &s_vk.descSetLayout;
                    if (qvkAllocateDescriptorSets(s_vk.device, &dsai, &s_vk.ssgiMipDescSets[m]) == VK_SUCCESS) {
                        VkDescriptorImageInfo dii2;
                        VkWriteDescriptorSet wds2;
                        dii2.sampler     = s_vk.sceneSampler;
                        dii2.imageView   = s_vk.ssgiMipViews[m];
                        dii2.imageLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;
                        memset(&wds2, 0, sizeof(wds2));
                        wds2.sType           = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET;
                        wds2.dstSet          = s_vk.ssgiMipDescSets[m];
                        wds2.dstBinding      = 0;
                        wds2.descriptorCount = 1;
                        wds2.descriptorType  = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER;
                        wds2.pImageInfo      = &dii2;
                        qvkUpdateDescriptorSets(s_vk.device, 1, &wds2, 0, NULL);
                    }
                }
                memset(&ivci, 0, sizeof(ivci));
                ivci.sType                         = VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO;
                ivci.image                         = s_vk.ssgiMipImage;
                ivci.viewType                      = VK_IMAGE_VIEW_TYPE_2D;
                ivci.format                        = VK_FORMAT_R16G16B16A16_SFLOAT;
                ivci.subresourceRange.aspectMask   = VK_IMAGE_ASPECT_COLOR_BIT;
                ivci.subresourceRange.baseMipLevel = 0;
                ivci.subresourceRange.levelCount   = VK_SSGI_MIPS;
                ivci.subresourceRange.layerCount   = 1;
                qvkCreateImageView(s_vk.device, &ivci, NULL, &s_vk.ssgiPyramidView);

                memset(&dsai, 0, sizeof(dsai));
                dsai.sType              = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO;
                dsai.descriptorPool     = s_vk.descPool;
                dsai.descriptorSetCount = 1;
                dsai.pSetLayouts        = &s_vk.descSetLayout;
                if (qvkAllocateDescriptorSets(s_vk.device, &dsai, &s_vk.ssgiPyramidDescSet) == VK_SUCCESS) {
                    VkDescriptorImageInfo dii2;
                    VkWriteDescriptorSet wds2;
                    dii2.sampler     = s_vk.ssgiPyramidSampler;
                    dii2.imageView   = s_vk.ssgiPyramidView;
                    dii2.imageLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;
                    memset(&wds2, 0, sizeof(wds2));
                    wds2.sType           = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET;
                    wds2.dstSet          = s_vk.ssgiPyramidDescSet;
                    wds2.dstBinding      = 0;
                    wds2.descriptorCount = 1;
                    wds2.descriptorType  = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER;
                    wds2.pImageInfo      = &dii2;
                    qvkUpdateDescriptorSets(s_vk.device, 1, &wds2, 0, NULL);
                }
            }
        }
    }

    return qtrue;
}

static qboolean VK_CreateRenderPass(VkFormat format) {
    VkAttachmentDescription att;
    VkAttachmentReference colorRef;
    VkSubpassDescription subpass;
    VkSubpassDependency dep;
    VkRenderPassCreateInfo rpci;

    memset(&att, 0, sizeof(att));
    att.format         = format;
    att.samples        = VK_SAMPLE_COUNT_1_BIT;
    att.loadOp         = VK_ATTACHMENT_LOAD_OP_CLEAR;
    att.storeOp        = VK_ATTACHMENT_STORE_OP_STORE;
    att.stencilLoadOp  = VK_ATTACHMENT_LOAD_OP_DONT_CARE;
    att.stencilStoreOp = VK_ATTACHMENT_STORE_OP_DONT_CARE;
    att.initialLayout  = VK_IMAGE_LAYOUT_UNDEFINED;
    att.finalLayout    = VK_IMAGE_LAYOUT_PRESENT_SRC_KHR;

    colorRef.attachment = 0;
    colorRef.layout     = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;

    memset(&subpass, 0, sizeof(subpass));
    subpass.pipelineBindPoint    = VK_PIPELINE_BIND_POINT_GRAPHICS;
    subpass.colorAttachmentCount = 1;
    subpass.pColorAttachments    = &colorRef;

    memset(&dep, 0, sizeof(dep));
    dep.srcSubpass    = VK_SUBPASS_EXTERNAL;
    dep.dstSubpass    = 0;
    dep.srcStageMask  = VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT;
    dep.srcAccessMask = 0;
    dep.dstStageMask  = VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT;
    dep.dstAccessMask = VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT;

    memset(&rpci, 0, sizeof(rpci));
    rpci.sType           = VK_STRUCTURE_TYPE_RENDER_PASS_CREATE_INFO;
    rpci.attachmentCount = 1;
    rpci.pAttachments    = &att;
    rpci.subpassCount    = 1;
    rpci.pSubpasses      = &subpass;
    rpci.dependencyCount = 1;
    rpci.pDependencies   = &dep;

    return qvkCreateRenderPass(s_vk.device, &rpci, NULL, &s_vk.renderPass) == VK_SUCCESS ? qtrue : qfalse;
}

static qboolean VK_CreateSwapchain(void) {
    VkSurfaceCapabilitiesKHR caps;
    uint32_t fmtCount = 0, pmCount = 0, i;
    VkSurfaceFormatKHR *fmts = NULL;
    VkPresentModeKHR *pms = NULL;
    VkSurfaceFormatKHR chosenFmt;
    VkPresentModeKHR chosenPM = VK_PRESENT_MODE_FIFO_KHR;
    VkExtent2D extent;
    uint32_t imageCount;
    VkSwapchainCreateInfoKHR sci;
    uint32_t qfIndices[2];

    if (qvkGetPhysicalDeviceSurfaceCapabilitiesKHR(s_vk.physDevice, s_vk.surface, &caps) != VK_SUCCESS) {
        return qfalse;
    }

    if (caps.currentExtent.width != UINT32_MAX) {
        extent = caps.currentExtent;
    } else {
        extent.width  = (uint32_t)(glConfig.vidWidth > 0 ? glConfig.vidWidth : 640);
        extent.height = (uint32_t)(glConfig.vidHeight > 0 ? glConfig.vidHeight : 480);
        if (extent.width < caps.minImageExtent.width) extent.width = caps.minImageExtent.width;
        if (extent.width > caps.maxImageExtent.width) extent.width = caps.maxImageExtent.width;
        if (extent.height < caps.minImageExtent.height) extent.height = caps.minImageExtent.height;
        if (extent.height > caps.maxImageExtent.height) extent.height = caps.maxImageExtent.height;
    }

    if (extent.width == 0 || extent.height == 0) {
        return qfalse;
    }

    qvkGetPhysicalDeviceSurfaceFormatsKHR(s_vk.physDevice, s_vk.surface, &fmtCount, NULL);
    if (fmtCount == 0) {
        return qfalse;
    }
    fmts = (VkSurfaceFormatKHR *)malloc(fmtCount * sizeof(VkSurfaceFormatKHR));
    qvkGetPhysicalDeviceSurfaceFormatsKHR(s_vk.physDevice, s_vk.surface, &fmtCount, fmts);

    chosenFmt = fmts[0];
    for (i = 0; i < fmtCount; i++) {
        if ((fmts[i].format == VK_FORMAT_B8G8R8A8_UNORM || fmts[i].format == VK_FORMAT_R8G8B8A8_UNORM) &&
            fmts[i].colorSpace == VK_COLOR_SPACE_SRGB_NONLINEAR_KHR) {
            chosenFmt = fmts[i];
            break;
        }
    }
    free(fmts);

    qvkGetPhysicalDeviceSurfacePresentModesKHR(s_vk.physDevice, s_vk.surface, &pmCount, NULL);
    {
        int swapInt = r_swapInterval ? r_swapInterval->integer : 0;
        s_vk.lastSwapInterval = swapInt;
        if (pmCount > 0) {
            pms = (VkPresentModeKHR *)malloc(pmCount * sizeof(VkPresentModeKHR));
            qvkGetPhysicalDeviceSurfacePresentModesKHR(s_vk.physDevice, s_vk.surface, &pmCount, pms);
            if (swapInt == 0) {
                for (i = 0; i < pmCount; i++) {
                    if (pms[i] == VK_PRESENT_MODE_IMMEDIATE_KHR) {
                        chosenPM = pms[i];
                        break;
                    }
                    if (pms[i] == VK_PRESENT_MODE_MAILBOX_KHR) {
                        chosenPM = pms[i];
                    }
                }
            } else if (swapInt == 2) {
                for (i = 0; i < pmCount; i++) {
                    if (pms[i] == VK_PRESENT_MODE_MAILBOX_KHR) {
                        chosenPM = pms[i];
                        break;
                    }
                    if (pms[i] == VK_PRESENT_MODE_IMMEDIATE_KHR) {
                        chosenPM = pms[i];
                    }
                }
            }
            free(pms);
        }
        ri.Printf(PRINT_ALL, "Vulkan: swapchain presentMode = %s\n",
                  chosenPM == VK_PRESENT_MODE_IMMEDIATE_KHR ? "IMMEDIATE" :
                  chosenPM == VK_PRESENT_MODE_MAILBOX_KHR   ? "MAILBOX" : "FIFO");
    }

    imageCount = caps.minImageCount + 1;
    if (caps.maxImageCount > 0 && imageCount > caps.maxImageCount) {
        imageCount = caps.maxImageCount;
    }

    memset(&sci, 0, sizeof(sci));
    sci.sType            = VK_STRUCTURE_TYPE_SWAPCHAIN_CREATE_INFO_KHR;
    sci.surface          = s_vk.surface;
    sci.minImageCount    = imageCount;
    sci.imageFormat      = chosenFmt.format;
    sci.imageColorSpace  = chosenFmt.colorSpace;
    sci.imageExtent      = extent;
    sci.imageArrayLayers = 1;
    sci.imageUsage       = VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT;
    sci.preTransform     = caps.currentTransform;
    sci.compositeAlpha   = VK_COMPOSITE_ALPHA_OPAQUE_BIT_KHR;
    sci.presentMode      = chosenPM;
    sci.clipped          = VK_TRUE;

    if (s_vk.graphicsFamily != s_vk.presentFamily) {
        qfIndices[0] = s_vk.graphicsFamily;
        qfIndices[1] = s_vk.presentFamily;
        sci.imageSharingMode      = VK_SHARING_MODE_CONCURRENT;
        sci.queueFamilyIndexCount = 2;
        sci.pQueueFamilyIndices   = qfIndices;
    } else {
        sci.imageSharingMode = VK_SHARING_MODE_EXCLUSIVE;
    }

    if (qvkCreateSwapchainKHR(s_vk.device, &sci, NULL, &s_vk.swapchain) != VK_SUCCESS) {
        return qfalse;
    }

    s_vk.swapFormat = chosenFmt.format;
    s_vk.swapExtent = extent;

    if (!s_vk.renderPass) {
        if (!VK_CreateRenderPass(s_vk.swapFormat)) {
            VK_DestroySwapchainObjects();
            return qfalse;
        }
    }

    if (!VK_CreateSceneTargets()) {
        VK_DestroySwapchainObjects();
        return qfalse;
    }

    qvkGetSwapchainImagesKHR(s_vk.device, s_vk.swapchain, &s_vk.swapImageCount, NULL);
    s_vk.swapImages   = (VkImage *)calloc(s_vk.swapImageCount, sizeof(VkImage));
    s_vk.swapViews    = (VkImageView *)calloc(s_vk.swapImageCount, sizeof(VkImageView));
    s_vk.framebuffers = (VkFramebuffer *)calloc(s_vk.swapImageCount, sizeof(VkFramebuffer));
    qvkGetSwapchainImagesKHR(s_vk.device, s_vk.swapchain, &s_vk.swapImageCount, s_vk.swapImages);

    for (i = 0; i < s_vk.swapImageCount; i++) {
        VkImageViewCreateInfo ivci;
        VkFramebufferCreateInfo fbci;

        memset(&ivci, 0, sizeof(ivci));
        ivci.sType    = VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO;
        ivci.image    = s_vk.swapImages[i];
        ivci.viewType = VK_IMAGE_VIEW_TYPE_2D;
        ivci.format   = s_vk.swapFormat;
        ivci.subresourceRange.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
        ivci.subresourceRange.levelCount = 1;
        ivci.subresourceRange.layerCount = 1;
        if (qvkCreateImageView(s_vk.device, &ivci, NULL, &s_vk.swapViews[i]) != VK_SUCCESS) {
            VK_DestroySwapchainObjects();
            return qfalse;
        }

        memset(&fbci, 0, sizeof(fbci));
        fbci.sType           = VK_STRUCTURE_TYPE_FRAMEBUFFER_CREATE_INFO;
        fbci.renderPass      = s_vk.renderPass;
        fbci.attachmentCount = 1;
        fbci.pAttachments    = &s_vk.swapViews[i];
        fbci.width           = s_vk.swapExtent.width;
        fbci.height          = s_vk.swapExtent.height;
        fbci.layers          = 1;
        if (qvkCreateFramebuffer(s_vk.device, &fbci, NULL, &s_vk.framebuffers[i]) != VK_SUCCESS) {
            VK_DestroySwapchainObjects();
            return qfalse;
        }
    }

    glConfig.vidWidth  = (int)s_vk.swapExtent.width;
    glConfig.vidHeight = (int)s_vk.swapExtent.height;
    glConfig.windowAspect = (float)glConfig.vidWidth / (float)(glConfig.vidHeight > 0 ? glConfig.vidHeight : 1);
    VK_Set2DWindow(0, 0, glConfig.vidWidth, glConfig.vidHeight, 0.0f, (float)glConfig.vidWidth, (float)glConfig.vidHeight, 0.0f);

    return qtrue;
}

static void VK_RecreateSwapchain(void) {
    if (!s_vk.initialized) return;
    qvkDeviceWaitIdle(s_vk.device);
    VK_DestroySwapchainObjects();
    if (VK_CreateSwapchain()) {
        s_vk.swapchainOutOfDate = qfalse;
    }
}

static VkBlendFactor VK_MapSrcBlend(unsigned int bits) {
    switch (bits & GLS_SRCBLEND_BITS) {
        case GLS_SRCBLEND_ZERO:                return VK_BLEND_FACTOR_ZERO;
        case GLS_SRCBLEND_ONE:                 return VK_BLEND_FACTOR_ONE;
        case GLS_SRCBLEND_DST_COLOR:           return VK_BLEND_FACTOR_DST_COLOR;
        case GLS_SRCBLEND_ONE_MINUS_DST_COLOR: return VK_BLEND_FACTOR_ONE_MINUS_DST_COLOR;
        case GLS_SRCBLEND_SRC_ALPHA:           return VK_BLEND_FACTOR_SRC_ALPHA;
        case GLS_SRCBLEND_ONE_MINUS_SRC_ALPHA: return VK_BLEND_FACTOR_ONE_MINUS_SRC_ALPHA;
        case GLS_SRCBLEND_DST_ALPHA:           return VK_BLEND_FACTOR_DST_ALPHA;
        case GLS_SRCBLEND_ONE_MINUS_DST_ALPHA: return VK_BLEND_FACTOR_ONE_MINUS_DST_ALPHA;
        case GLS_SRCBLEND_ALPHA_SATURATE:      return VK_BLEND_FACTOR_SRC_ALPHA_SATURATE;
        default:                               return VK_BLEND_FACTOR_ONE;
    }
}

static VkBlendFactor VK_MapDstBlend(unsigned int bits) {
    switch (bits & GLS_DSTBLEND_BITS) {
        case GLS_DSTBLEND_ZERO:                return VK_BLEND_FACTOR_ZERO;
        case GLS_DSTBLEND_ONE:                 return VK_BLEND_FACTOR_ONE;
        case GLS_DSTBLEND_SRC_COLOR:           return VK_BLEND_FACTOR_SRC_COLOR;
        case GLS_DSTBLEND_ONE_MINUS_SRC_COLOR: return VK_BLEND_FACTOR_ONE_MINUS_SRC_COLOR;
        case GLS_DSTBLEND_SRC_ALPHA:           return VK_BLEND_FACTOR_SRC_ALPHA;
        case GLS_DSTBLEND_ONE_MINUS_SRC_ALPHA: return VK_BLEND_FACTOR_ONE_MINUS_SRC_ALPHA;
        case GLS_DSTBLEND_DST_ALPHA:           return VK_BLEND_FACTOR_DST_ALPHA;
        case GLS_DSTBLEND_ONE_MINUS_DST_ALPHA: return VK_BLEND_FACTOR_ONE_MINUS_DST_ALPHA;
        default:                               return VK_BLEND_FACTOR_ZERO;
    }
}

static VkPipeline VK_GetOrCreatePipeline(unsigned int stateBits) {
    unsigned int blendKey = stateBits & (GLS_SRCBLEND_BITS | GLS_DSTBLEND_BITS);
    int i;
    VkPipelineShaderStageCreateInfo stages[2];
    VkVertexInputBindingDescription binding;
    VkVertexInputAttributeDescription attrs[3];
    VkPipelineVertexInputStateCreateInfo vi;
    VkPipelineInputAssemblyStateCreateInfo ia;
    VkPipelineViewportStateCreateInfo vp;
    VkPipelineRasterizationStateCreateInfo rs;
    VkPipelineMultisampleStateCreateInfo ms;
    VkPipelineDepthStencilStateCreateInfo ds;
    VkPipelineColorBlendAttachmentState cba;
    VkPipelineColorBlendStateCreateInfo cb;
    VkDynamicState dynStates[2] = { VK_DYNAMIC_STATE_VIEWPORT, VK_DYNAMIC_STATE_SCISSOR };
    VkPipelineDynamicStateCreateInfo dyn;
    VkGraphicsPipelineCreateInfo gpci;
    VkPipeline pipeline = VK_NULL_HANDLE;

    for (i = 0; i < s_vk.numPipelines; i++) {
        if (s_vk.pipelines[i].blendBits == blendKey) {
            return s_vk.pipelines[i].pipeline;
        }
    }

    memset(stages, 0, sizeof(stages));
    stages[0].sType  = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO;
    stages[0].stage  = VK_SHADER_STAGE_VERTEX_BIT;
    stages[0].module = s_vk.vert2D;
    stages[0].pName  = "main";

    stages[1].sType  = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO;
    stages[1].stage  = VK_SHADER_STAGE_FRAGMENT_BIT;
    stages[1].module = s_vk.frag2D;
    stages[1].pName  = "main";

    binding.binding   = 0;
    binding.stride    = sizeof(vkVertex2D_t);
    binding.inputRate = VK_VERTEX_INPUT_RATE_VERTEX;

    attrs[0].location = 0;
    attrs[0].binding  = 0;
    attrs[0].format   = VK_FORMAT_R32G32_SFLOAT;
    attrs[0].offset   = offsetof(vkVertex2D_t, x);

    attrs[1].location = 1;
    attrs[1].binding  = 0;
    attrs[1].format   = VK_FORMAT_R32G32_SFLOAT;
    attrs[1].offset   = offsetof(vkVertex2D_t, u);

    attrs[2].location = 2;
    attrs[2].binding  = 0;
    attrs[2].format   = VK_FORMAT_R8G8B8A8_UNORM;
    attrs[2].offset   = offsetof(vkVertex2D_t, r);

    memset(&vi, 0, sizeof(vi));
    vi.sType                           = VK_STRUCTURE_TYPE_PIPELINE_VERTEX_INPUT_STATE_CREATE_INFO;
    vi.vertexBindingDescriptionCount   = 1;
    vi.pVertexBindingDescriptions      = &binding;
    vi.vertexAttributeDescriptionCount = 3;
    vi.pVertexAttributeDescriptions    = attrs;

    memset(&ia, 0, sizeof(ia));
    ia.sType    = VK_STRUCTURE_TYPE_PIPELINE_INPUT_ASSEMBLY_STATE_CREATE_INFO;
    ia.topology = VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST;

    memset(&vp, 0, sizeof(vp));
    vp.sType         = VK_STRUCTURE_TYPE_PIPELINE_VIEWPORT_STATE_CREATE_INFO;
    vp.viewportCount = 1;
    vp.scissorCount  = 1;

    memset(&rs, 0, sizeof(rs));
    rs.sType       = VK_STRUCTURE_TYPE_PIPELINE_RASTERIZATION_STATE_CREATE_INFO;
    rs.polygonMode = VK_POLYGON_MODE_FILL;
    rs.cullMode    = VK_CULL_MODE_NONE;
    rs.frontFace   = VK_FRONT_FACE_CLOCKWISE;
    rs.lineWidth   = 1.0f;

    memset(&ms, 0, sizeof(ms));
    ms.sType                = VK_STRUCTURE_TYPE_PIPELINE_MULTISAMPLE_STATE_CREATE_INFO;
    ms.rasterizationSamples = VK_SAMPLE_COUNT_1_BIT;

    memset(&ds, 0, sizeof(ds));
    ds.sType = VK_STRUCTURE_TYPE_PIPELINE_DEPTH_STENCIL_STATE_CREATE_INFO;

    memset(&cba, 0, sizeof(cba));
    cba.colorWriteMask = VK_COLOR_COMPONENT_R_BIT | VK_COLOR_COMPONENT_G_BIT |
                         VK_COLOR_COMPONENT_B_BIT | VK_COLOR_COMPONENT_A_BIT;
    if (blendKey != 0) {
        cba.blendEnable         = VK_TRUE;
        cba.srcColorBlendFactor = VK_MapSrcBlend(blendKey);
        cba.dstColorBlendFactor = VK_MapDstBlend(blendKey);
        cba.colorBlendOp        = VK_BLEND_OP_ADD;
        cba.srcAlphaBlendFactor = cba.srcColorBlendFactor;
        cba.dstAlphaBlendFactor = cba.dstColorBlendFactor;
        cba.alphaBlendOp        = VK_BLEND_OP_ADD;
    }

    memset(&cb, 0, sizeof(cb));
    cb.sType           = VK_STRUCTURE_TYPE_PIPELINE_COLOR_BLEND_STATE_CREATE_INFO;
    cb.attachmentCount = 1;
    cb.pAttachments    = &cba;

    memset(&dyn, 0, sizeof(dyn));
    dyn.sType             = VK_STRUCTURE_TYPE_PIPELINE_DYNAMIC_STATE_CREATE_INFO;
    dyn.dynamicStateCount = 2;
    dyn.pDynamicStates    = dynStates;

    memset(&gpci, 0, sizeof(gpci));
    gpci.sType               = VK_STRUCTURE_TYPE_GRAPHICS_PIPELINE_CREATE_INFO;
    gpci.stageCount          = 2;
    gpci.pStages             = stages;
    gpci.pVertexInputState   = &vi;
    gpci.pInputAssemblyState = &ia;
    gpci.pViewportState      = &vp;
    gpci.pRasterizationState = &rs;
    gpci.pMultisampleState   = &ms;
    gpci.pDepthStencilState  = &ds;
    gpci.pColorBlendState    = &cb;
    gpci.pDynamicState       = &dyn;
    gpci.layout              = s_vk.pipelineLayout;
    gpci.renderPass          = s_vk.renderPass;

    if (qvkCreateGraphicsPipelines(s_vk.device, s_vk.pipelineCache, 1, &gpci, NULL, &pipeline) != VK_SUCCESS) {
        return VK_NULL_HANDLE;
    }
    s_vk.pipelineCacheDirty = qtrue;

    if (s_vk.numPipelines < VK_MAX_PIPELINES) {
        s_vk.pipelines[s_vk.numPipelines].blendBits = blendKey;
        s_vk.pipelines[s_vk.numPipelines].pipeline  = pipeline;
        s_vk.numPipelines++;
    }
    return pipeline;
}

static qboolean VK_LoadGlobalProcs(PFN_vkGetInstanceProcAddr getInstanceProcAddr) {
    qvkGetInstanceProcAddr = getInstanceProcAddr;
    s_vk.getInstanceProcAddr = getInstanceProcAddr;
    if (!qvkGetInstanceProcAddr) return qfalse;

    qvkEnumerateInstanceVersion = (PFN_vkEnumerateInstanceVersion)qvkGetInstanceProcAddr(NULL, "vkEnumerateInstanceVersion");
    qvkCreateInstance           = (PFN_vkCreateInstance)qvkGetInstanceProcAddr(NULL, "vkCreateInstance");
    return qvkCreateInstance ? qtrue : qfalse;
}

static qboolean VK_LoadInstanceProcs(VkInstance inst) {
#define LOAD_INST(fn) q##fn = (PFN_##fn)qvkGetInstanceProcAddr(inst, #fn); if (!q##fn) return qfalse
    LOAD_INST(vkDestroyInstance);
    LOAD_INST(vkGetDeviceProcAddr);
    LOAD_INST(vkEnumeratePhysicalDevices);
    LOAD_INST(vkGetPhysicalDeviceProperties);
    LOAD_INST(vkGetPhysicalDeviceFeatures);
    LOAD_INST(vkGetPhysicalDeviceFormatProperties);
    LOAD_INST(vkGetPhysicalDeviceMemoryProperties);
    LOAD_INST(vkGetPhysicalDeviceQueueFamilyProperties);
    LOAD_INST(vkCreateDevice);
    LOAD_INST(vkDestroySurfaceKHR);
    LOAD_INST(vkGetPhysicalDeviceSurfaceSupportKHR);
    LOAD_INST(vkGetPhysicalDeviceSurfaceCapabilitiesKHR);
    LOAD_INST(vkGetPhysicalDeviceSurfaceFormatsKHR);
    LOAD_INST(vkGetPhysicalDeviceSurfacePresentModesKHR);
#undef LOAD_INST
    return qtrue;
}

static qboolean VK_LoadDeviceProcs(VkDevice dev) {
#define LOAD_DEV(fn) q##fn = (PFN_##fn)qvkGetDeviceProcAddr(dev, #fn); if (!q##fn) return qfalse
    LOAD_DEV(vkDestroyDevice);
    LOAD_DEV(vkGetDeviceQueue);
    LOAD_DEV(vkDeviceWaitIdle);
    LOAD_DEV(vkCreateSwapchainKHR);
    LOAD_DEV(vkDestroySwapchainKHR);
    LOAD_DEV(vkGetSwapchainImagesKHR);
    LOAD_DEV(vkAcquireNextImageKHR);
    LOAD_DEV(vkQueuePresentKHR);
    LOAD_DEV(vkCreateImageView);
    LOAD_DEV(vkDestroyImageView);
    LOAD_DEV(vkCreateImage);
    LOAD_DEV(vkDestroyImage);
    LOAD_DEV(vkGetImageMemoryRequirements);
    LOAD_DEV(vkBindImageMemory);
    LOAD_DEV(vkCreateSampler);
    LOAD_DEV(vkDestroySampler);
    LOAD_DEV(vkCreateBuffer);
    LOAD_DEV(vkDestroyBuffer);
    LOAD_DEV(vkGetBufferMemoryRequirements);
    LOAD_DEV(vkBindBufferMemory);
    LOAD_DEV(vkAllocateMemory);
    LOAD_DEV(vkFreeMemory);
    LOAD_DEV(vkMapMemory);
    LOAD_DEV(vkUnmapMemory);
    LOAD_DEV(vkCreateRenderPass);
    LOAD_DEV(vkDestroyRenderPass);
    LOAD_DEV(vkCreateFramebuffer);
    LOAD_DEV(vkDestroyFramebuffer);
    LOAD_DEV(vkCreateShaderModule);
    LOAD_DEV(vkDestroyShaderModule);
    LOAD_DEV(vkCreateDescriptorSetLayout);
    LOAD_DEV(vkDestroyDescriptorSetLayout);
    LOAD_DEV(vkCreateDescriptorPool);
    LOAD_DEV(vkDestroyDescriptorPool);
    LOAD_DEV(vkAllocateDescriptorSets);
    LOAD_DEV(vkFreeDescriptorSets);
    LOAD_DEV(vkUpdateDescriptorSets);
    LOAD_DEV(vkCreatePipelineLayout);
    LOAD_DEV(vkDestroyPipelineLayout);
    LOAD_DEV(vkCreateGraphicsPipelines);
    LOAD_DEV(vkCreateComputePipelines);
    LOAD_DEV(vkDestroyPipeline);
    LOAD_DEV(vkCreatePipelineCache);
    LOAD_DEV(vkDestroyPipelineCache);
    LOAD_DEV(vkGetPipelineCacheData);
    LOAD_DEV(vkCreateQueryPool);
    LOAD_DEV(vkDestroyQueryPool);
    LOAD_DEV(vkGetQueryPoolResults);
    LOAD_DEV(vkCreateCommandPool);
    LOAD_DEV(vkDestroyCommandPool);
    LOAD_DEV(vkAllocateCommandBuffers);
    LOAD_DEV(vkResetCommandBuffer);
    LOAD_DEV(vkBeginCommandBuffer);
    LOAD_DEV(vkEndCommandBuffer);
    LOAD_DEV(vkQueueSubmit);
    LOAD_DEV(vkQueueWaitIdle);
    LOAD_DEV(vkCreateSemaphore);
    LOAD_DEV(vkDestroySemaphore);
    LOAD_DEV(vkCreateFence);
    LOAD_DEV(vkDestroyFence);
    LOAD_DEV(vkWaitForFences);
    LOAD_DEV(vkResetFences);
    LOAD_DEV(vkCmdBeginRenderPass);
    LOAD_DEV(vkCmdEndRenderPass);
    LOAD_DEV(vkCmdBindPipeline);
    LOAD_DEV(vkCmdBindDescriptorSets);
    LOAD_DEV(vkCmdBindVertexBuffers);
    LOAD_DEV(vkCmdBindIndexBuffer);
    LOAD_DEV(vkCmdSetViewport);
    LOAD_DEV(vkCmdSetScissor);
    LOAD_DEV(vkCmdSetDepthBias);
    LOAD_DEV(vkCmdClearAttachments);
    LOAD_DEV(vkCmdPushConstants);
    LOAD_DEV(vkCmdDraw);
    LOAD_DEV(vkCmdDrawIndexed);
    LOAD_DEV(vkCmdDispatch);
    LOAD_DEV(vkCmdPipelineBarrier);
    LOAD_DEV(vkCmdCopyBufferToImage);
    LOAD_DEV(vkCmdBlitImage);
    LOAD_DEV(vkCmdResetQueryPool);
    LOAD_DEV(vkCmdWriteTimestamp);
#undef LOAD_DEV
    return qtrue;
}

qboolean VK_Init(
    PFN_vkGetInstanceProcAddr getInstanceProcAddr,
    const char * const *instanceExts,
    uint32_t instanceExtCount,
    vkCreateSurfaceFn createSurfaceFn,
    void *userData)
{
    VkApplicationInfo appInfo;
    VkInstanceCreateInfo ici;
    uint32_t devCount = 0, i;
    VkPhysicalDevice *devs = NULL;
    VkDeviceQueueCreateInfo qcis[2];
    uint32_t qciCount = 1;
    float qPrio = 1.0f;
    const char *devExts[1] = { VK_KHR_SWAPCHAIN_EXTENSION_NAME };
    VkDeviceCreateInfo dci;
    VkCommandPoolCreateInfo cpci;
    VkCommandBufferAllocateInfo cbai;
    VkDescriptorSetLayoutBinding dslb;
    VkDescriptorSetLayoutCreateInfo dslci;
    VkDescriptorPoolSize dps;
    VkDescriptorPoolCreateInfo dpci;
    VkPushConstantRange pcr;
    VkPipelineLayoutCreateInfo plci;
    VkShaderModuleCreateInfo smci;
    VkSemaphoreCreateInfo sci;
    VkFenceCreateInfo fci;

    memset(&s_vk, 0, sizeof(s_vk));

    if (!VK_LoadGlobalProcs(getInstanceProcAddr)) {
        ri.Printf(PRINT_WARNING, "VK_Init: VK_LoadGlobalProcs failed\n");
        return qfalse;
    }

    memset(&appInfo, 0, sizeof(appInfo));
    appInfo.sType              = VK_STRUCTURE_TYPE_APPLICATION_INFO;
    appInfo.pApplicationName   = "OpenMoHAA";
    appInfo.applicationVersion = VK_MAKE_VERSION(1, 0, 0);
    appInfo.pEngineName        = "OpenMoHAA Vulkan";
    appInfo.engineVersion      = VK_MAKE_VERSION(1, 0, 0);
    appInfo.apiVersion         = VK_API_VERSION_1_1;

    memset(&ici, 0, sizeof(ici));
    ici.sType                   = VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO;
    ici.pApplicationInfo        = &appInfo;
    ici.enabledExtensionCount   = instanceExtCount;
    ici.ppEnabledExtensionNames = instanceExts;

    if (qvkCreateInstance(&ici, NULL, &s_vk.instance) != VK_SUCCESS) {
        ri.Printf(PRINT_WARNING, "VK_Init: vkCreateInstance failed\n");
        return qfalse;
    }

    if (!VK_LoadInstanceProcs(s_vk.instance)) {
        ri.Printf(PRINT_WARNING, "VK_Init: VK_LoadInstanceProcs failed\n");
        VK_Shutdown();
        return qfalse;
    }

    if (!createSurfaceFn || !createSurfaceFn(s_vk.instance, &s_vk.surface, userData)) {
        ri.Printf(PRINT_WARNING, "VK_Init: createSurfaceFn failed\n");
        VK_Shutdown();
        return qfalse;
    }

    qvkEnumeratePhysicalDevices(s_vk.instance, &devCount, NULL);
    if (devCount == 0) {
        ri.Printf(PRINT_WARNING, "VK_Init: no physical devices\n");
        VK_Shutdown();
        return qfalse;
    }
    devs = (VkPhysicalDevice *)malloc(devCount * sizeof(VkPhysicalDevice));
    qvkEnumeratePhysicalDevices(s_vk.instance, &devCount, devs);

    for (i = 0; i < devCount; i++) {
        uint32_t qfCount = 0, q;
        VkQueueFamilyProperties *qfs;
        uint32_t gFam = UINT32_MAX, pFam = UINT32_MAX;
        VkPhysicalDeviceProperties props;

        qvkGetPhysicalDeviceProperties(devs[i], &props);
        qvkGetPhysicalDeviceQueueFamilyProperties(devs[i], &qfCount, NULL);
        qfs = (VkQueueFamilyProperties *)malloc(qfCount * sizeof(VkQueueFamilyProperties));
        qvkGetPhysicalDeviceQueueFamilyProperties(devs[i], &qfCount, qfs);

        for (q = 0; q < qfCount; q++) {
            VkBool32 present = VK_FALSE;
            if (qfs[q].queueFlags & VK_QUEUE_GRAPHICS_BIT) {
                gFam = q;
            }
            qvkGetPhysicalDeviceSurfaceSupportKHR(devs[i], q, s_vk.surface, &present);
            if (present) {
                pFam = q;
            }
            if (gFam != UINT32_MAX && pFam != UINT32_MAX) {
                break;
            }
        }
        free(qfs);

        if (gFam != UINT32_MAX && pFam != UINT32_MAX) {
            if (!s_vk.physDevice || props.deviceType == VK_PHYSICAL_DEVICE_TYPE_DISCRETE_GPU) {
                s_vk.physDevice     = devs[i];
                s_vk.graphicsFamily = gFam;
                s_vk.presentFamily  = pFam;
                s_vk.physProps      = props;
                if (props.deviceType == VK_PHYSICAL_DEVICE_TYPE_DISCRETE_GPU) {
                    break;
                }
            }
        }
    }
    free(devs);

    if (!s_vk.physDevice) {
        ri.Printf(PRINT_WARNING, "VK_Init: no suitable physDevice\n");
        VK_Shutdown();
        return qfalse;
    }

    qvkGetPhysicalDeviceFeatures(s_vk.physDevice, &s_vk.physFeatures);
    qvkGetPhysicalDeviceMemoryProperties(s_vk.physDevice, &s_vk.memProps);
    s_vk.timestampPeriod = s_vk.physProps.limits.timestampPeriod;
    {
        uint32_t qfCount = 0;
        VkQueueFamilyProperties *qfs;
        qvkGetPhysicalDeviceQueueFamilyProperties(s_vk.physDevice, &qfCount, NULL);
        qfs = (VkQueueFamilyProperties *)malloc(qfCount * sizeof(VkQueueFamilyProperties));
        qvkGetPhysicalDeviceQueueFamilyProperties(s_vk.physDevice, &qfCount, qfs);
        if (s_vk.graphicsFamily < qfCount) {
            s_vk.timestampValidBits = qfs[s_vk.graphicsFamily].timestampValidBits;
        }
        free(qfs);
    }

    memset(qcis, 0, sizeof(qcis));
    qcis[0].sType            = VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO;
    qcis[0].queueFamilyIndex = s_vk.graphicsFamily;
    qcis[0].queueCount       = 1;
    qcis[0].pQueuePriorities = &qPrio;
    if (s_vk.presentFamily != s_vk.graphicsFamily) {
        qcis[1].sType            = VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO;
        qcis[1].queueFamilyIndex = s_vk.presentFamily;
        qcis[1].queueCount       = 1;
        qcis[1].pQueuePriorities = &qPrio;
        qciCount = 2;
    }

    {
        VkPhysicalDeviceFeatures enabledFeatures;
        memset(&enabledFeatures, 0, sizeof(enabledFeatures));
        enabledFeatures.samplerAnisotropy = s_vk.physFeatures.samplerAnisotropy;

        memset(&dci, 0, sizeof(dci));
        dci.sType                   = VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO;
        dci.queueCreateInfoCount    = qciCount;
        dci.pQueueCreateInfos       = qcis;
        dci.enabledExtensionCount   = 1;
        dci.ppEnabledExtensionNames = devExts;
        dci.pEnabledFeatures        = &enabledFeatures;

        if (qvkCreateDevice(s_vk.physDevice, &dci, NULL, &s_vk.device) != VK_SUCCESS) {
            ri.Printf(PRINT_WARNING, "VK_Init: vkCreateDevice failed\n");
            VK_Shutdown();
            return qfalse;
        }
    }

    if (!VK_LoadDeviceProcs(s_vk.device)) {
        ri.Printf(PRINT_WARNING, "VK_Init: VK_LoadDeviceProcs failed\n");
        VK_Shutdown();
        return qfalse;
    }

    qvkGetDeviceQueue(s_vk.device, s_vk.graphicsFamily, 0, &s_vk.graphicsQueue);
    qvkGetDeviceQueue(s_vk.device, s_vk.presentFamily, 0, &s_vk.presentQueue);

    memset(&cpci, 0, sizeof(cpci));
    cpci.sType            = VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO;
    cpci.flags            = VK_COMMAND_POOL_CREATE_RESET_COMMAND_BUFFER_BIT;
    cpci.queueFamilyIndex = s_vk.graphicsFamily;
    if (qvkCreateCommandPool(s_vk.device, &cpci, NULL, &s_vk.cmdPool) != VK_SUCCESS) {
        VK_Shutdown();
        return qfalse;
    }

    memset(&cbai, 0, sizeof(cbai));
    cbai.sType              = VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO;
    cbai.commandPool        = s_vk.cmdPool;
    cbai.level              = VK_COMMAND_BUFFER_LEVEL_PRIMARY;
    cbai.commandBufferCount = 1;
    if (qvkAllocateCommandBuffers(s_vk.device, &cbai, &s_vk.uploadCmd) != VK_SUCCESS) {
        VK_Shutdown();
        return qfalse;
    }

    memset(&dslb, 0, sizeof(dslb));
    dslb.binding         = 0;
    dslb.descriptorType  = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER;
    dslb.descriptorCount = 1;
    dslb.stageFlags      = VK_SHADER_STAGE_FRAGMENT_BIT | VK_SHADER_STAGE_COMPUTE_BIT;

    memset(&dslci, 0, sizeof(dslci));
    dslci.sType        = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO;
    dslci.bindingCount = 1;
    dslci.pBindings    = &dslb;
    if (qvkCreateDescriptorSetLayout(s_vk.device, &dslci, NULL, &s_vk.descSetLayout) != VK_SUCCESS) {
        VK_Shutdown();
        return qfalse;
    }

    {
        VkDescriptorSetLayoutBinding ssboB;
        VkDescriptorSetLayoutCreateInfo ssboCi;
        memset(&ssboB, 0, sizeof(ssboB));
        ssboB.binding         = 0;
        ssboB.descriptorType  = VK_DESCRIPTOR_TYPE_STORAGE_BUFFER;
        ssboB.descriptorCount = 1;
        ssboB.stageFlags      = VK_SHADER_STAGE_COMPUTE_BIT | VK_SHADER_STAGE_FRAGMENT_BIT;
        memset(&ssboCi, 0, sizeof(ssboCi));
        ssboCi.sType        = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO;
        ssboCi.bindingCount = 1;
        ssboCi.pBindings    = &ssboB;
        if (qvkCreateDescriptorSetLayout(s_vk.device, &ssboCi, NULL, &s_vk.ssboDescSetLayout) != VK_SUCCESS) {
            VK_Shutdown();
            return qfalse;
        }
    }

    {
        VkDescriptorSetLayoutBinding atmoB[4];
        VkDescriptorSetLayoutCreateInfo atmoCi;
        memset(atmoB, 0, sizeof(atmoB));
        atmoB[0].binding         = 0;
        atmoB[0].descriptorType  = VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER;
        atmoB[0].descriptorCount = 1;
        atmoB[0].stageFlags      = VK_SHADER_STAGE_FRAGMENT_BIT;
        atmoB[1].binding         = 1;
        atmoB[1].descriptorType  = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER;
        atmoB[1].descriptorCount = 1;
        atmoB[1].stageFlags      = VK_SHADER_STAGE_FRAGMENT_BIT;
        atmoB[2].binding         = 2;
        atmoB[2].descriptorType  = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER;
        atmoB[2].descriptorCount = 1;
        atmoB[2].stageFlags      = VK_SHADER_STAGE_FRAGMENT_BIT;
        atmoB[3].binding         = 3;
        atmoB[3].descriptorType  = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER;
        atmoB[3].descriptorCount = 1;
        atmoB[3].stageFlags      = VK_SHADER_STAGE_FRAGMENT_BIT;
        memset(&atmoCi, 0, sizeof(atmoCi));
        atmoCi.sType        = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO;
        atmoCi.bindingCount = 4;
        atmoCi.pBindings    = atmoB;
        if (qvkCreateDescriptorSetLayout(s_vk.device, &atmoCi, NULL, &s_vk.atmoDescSetLayout) != VK_SUCCESS) {
            VK_Shutdown();
            return qfalse;
        }
    }

    {
        VkDescriptorPoolSize poolSizes[3];
        poolSizes[0].type            = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER;
        poolSizes[0].descriptorCount = VK_MAX_TEXTURES;
        poolSizes[1].type            = VK_DESCRIPTOR_TYPE_STORAGE_BUFFER;
        poolSizes[1].descriptorCount = 16;
        poolSizes[2].type            = VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER;
        poolSizes[2].descriptorCount = 16;

        memset(&dpci, 0, sizeof(dpci));
        dpci.sType         = VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO;
        dpci.flags         = VK_DESCRIPTOR_POOL_CREATE_FREE_DESCRIPTOR_SET_BIT;
        dpci.maxSets       = VK_MAX_TEXTURES + 32;
        dpci.poolSizeCount = 3;
        dpci.pPoolSizes    = poolSizes;
        if (qvkCreateDescriptorPool(s_vk.device, &dpci, NULL, &s_vk.descPool) != VK_SUCCESS) {
            VK_Shutdown();
            return qfalse;
        }
    }

    pcr.stageFlags = VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT;
    pcr.offset     = 0;
    pcr.size       = sizeof(vkPush2D_t);

    memset(&plci, 0, sizeof(plci));
    plci.sType                  = VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO;
    plci.setLayoutCount         = 1;
    plci.pSetLayouts            = &s_vk.descSetLayout;
    plci.pushConstantRangeCount = 1;
    plci.pPushConstantRanges    = &pcr;
    if (qvkCreatePipelineLayout(s_vk.device, &plci, NULL, &s_vk.pipelineLayout) != VK_SUCCESS) {
        VK_Shutdown();
        return qfalse;
    }

    memset(&smci, 0, sizeof(smci));
    smci.sType    = VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO;
    smci.codeSize = sizeof(ui2d_vert_spv);
    smci.pCode    = ui2d_vert_spv;
    if (qvkCreateShaderModule(s_vk.device, &smci, NULL, &s_vk.vert2D) != VK_SUCCESS) {
        VK_Shutdown();
        return qfalse;
    }

    smci.codeSize = sizeof(ui2d_frag_spv);
    smci.pCode    = ui2d_frag_spv;
    if (qvkCreateShaderModule(s_vk.device, &smci, NULL, &s_vk.frag2D) != VK_SUCCESS) {
        VK_Shutdown();
        return qfalse;
    }

    {
        VkDescriptorSetLayout setLayouts[3] = { s_vk.descSetLayout, s_vk.descSetLayout, s_vk.descSetLayout };
        VkPushConstantRange pcr3d;
        VkPipelineLayoutCreateInfo plci3d;

        pcr3d.stageFlags = VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT;
        pcr3d.offset     = 0;
        pcr3d.size       = sizeof(vkPush3D_t);

        memset(&plci3d, 0, sizeof(plci3d));
        plci3d.sType                  = VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO;
        plci3d.setLayoutCount         = 3;
        plci3d.pSetLayouts            = setLayouts;
        plci3d.pushConstantRangeCount = 1;
        plci3d.pPushConstantRanges    = &pcr3d;
        if (qvkCreatePipelineLayout(s_vk.device, &plci3d, NULL, &s_vk.pipelineLayout3D) != VK_SUCCESS) {
            VK_Shutdown();
            return qfalse;
        }

        smci.codeSize = sizeof(world3d_vert_spv);
        smci.pCode    = world3d_vert_spv;
        if (qvkCreateShaderModule(s_vk.device, &smci, NULL, &s_vk.vert3D) != VK_SUCCESS) {
            VK_Shutdown();
            return qfalse;
        }

        smci.codeSize = sizeof(world3d_frag_spv);
        smci.pCode    = world3d_frag_spv;
        if (qvkCreateShaderModule(s_vk.device, &smci, NULL, &s_vk.frag3D) != VK_SUCCESS) {
            VK_Shutdown();
            return qfalse;
        }
    }

    if (!VK_CreateBuffer(VK_STAGING_SIZE, VK_BUFFER_USAGE_TRANSFER_SRC_BIT,
                         VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT,
                         &s_vk.stagingBuf, &s_vk.stagingMem)) {
        VK_Shutdown();
        return qfalse;
    }
    qvkMapMemory(s_vk.device, s_vk.stagingMem, 0, VK_STAGING_SIZE, 0, &s_vk.stagingMapped);

    memset(&sci, 0, sizeof(sci));
    sci.sType = VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO;
    memset(&fci, 0, sizeof(fci));
    fci.sType = VK_STRUCTURE_TYPE_FENCE_CREATE_INFO;
    fci.flags = VK_FENCE_CREATE_SIGNALED_BIT;

    {
        VkPipelineCacheCreateInfo pcci;
        const char *homeData = ri.Cvar_Get("fs_homedatapath", "", 0)->string;
        byte *cacheBuf = NULL;
        size_t cacheLen = 0;
        const uint8_t *blob = NULL;
        size_t blobSize = 0;

        if (homeData && homeData[0]) {
            FILE *fp;
            Com_sprintf(s_vk.pipelineCachePath, sizeof(s_vk.pipelineCachePath), "%s/vkpipelines.bin", homeData);
            fp = fopen(s_vk.pipelineCachePath, "rb");
            if (fp) {
                fseek(fp, 0, SEEK_END);
                cacheLen = (size_t)ftell(fp);
                fseek(fp, 0, SEEK_SET);
                if (cacheLen > 0 && cacheLen < 64 * 1024 * 1024) {
                    cacheBuf = (byte *)malloc(cacheLen);
                    if (cacheBuf && fread(cacheBuf, 1, cacheLen, fp) != cacheLen) {
                        free(cacheBuf);
                        cacheBuf = NULL;
                    }
                }
                fclose(fp);
            }
        }

        memset(&pcci, 0, sizeof(pcci));
        pcci.sType = VK_STRUCTURE_TYPE_PIPELINE_CACHE_CREATE_INFO;
        if (cacheBuf && VK_ValidatePipelineCacheBlob(
                cacheBuf, cacheLen, s_vk.physProps.vendorID, s_vk.physProps.deviceID,
                s_vk.physProps.pipelineCacheUUID, &blob, &blobSize)) {
            pcci.initialDataSize = blobSize;
            pcci.pInitialData    = blob;
        } else if (cacheBuf) {
            ri.Printf(PRINT_ALL, "Vulkan: vkpipelines.bin invalid or stale, rebuilding cache\n");
        }
        qvkCreatePipelineCache(s_vk.device, &pcci, NULL, &s_vk.pipelineCache);
        if (cacheBuf) free(cacheBuf);
    }

    for (i = 0; i < VK_MAX_FRAMES_IN_FLIGHT; i++) {
        vkFrameSync_t *f = &s_vk.frames[i];
        if (qvkAllocateCommandBuffers(s_vk.device, &cbai, &f->cmd) != VK_SUCCESS ||
            qvkCreateSemaphore(s_vk.device, &sci, NULL, &f->imageAvailable) != VK_SUCCESS ||
            qvkCreateSemaphore(s_vk.device, &sci, NULL, &f->renderFinished) != VK_SUCCESS ||
            qvkCreateFence(s_vk.device, &fci, NULL, &f->inFlight) != VK_SUCCESS ||
            !VK_CreateBuffer(VK_RING_VB_SIZE, VK_BUFFER_USAGE_VERTEX_BUFFER_BIT,
                             VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT,
                             &f->vb, &f->vbMem) ||
            !VK_CreateBuffer(VK_RING_IB_SIZE, VK_BUFFER_USAGE_INDEX_BUFFER_BIT,
                             VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT,
                             &f->ib, &f->ibMem)) {
            VK_Shutdown();
            return qfalse;
        }
        qvkMapMemory(s_vk.device, f->vbMem, 0, VK_RING_VB_SIZE, 0, &f->vbMapped);
        qvkMapMemory(s_vk.device, f->ibMem, 0, VK_RING_IB_SIZE, 0, &f->ibMapped);
        if (s_vk.timestampValidBits > 0 && s_vk.timestampPeriod > 0.0f) {
            VkQueryPoolCreateInfo qpci;
            memset(&qpci, 0, sizeof(qpci));
            qpci.sType      = VK_STRUCTURE_TYPE_QUERY_POOL_CREATE_INFO;
            qpci.queryType  = VK_QUERY_TYPE_TIMESTAMP;
            qpci.queryCount = VK_GPU_PASS_COUNT * 2;
            qvkCreateQueryPool(s_vk.device, &qpci, NULL, &f->queryPool);
        }
    }

    {
        VkPushConstantRange drpcr;
        VkPipelineLayoutCreateInfo drplci;
        drpcr.stageFlags = VK_SHADER_STAGE_FRAGMENT_BIT;
        drpcr.offset     = 0;
        drpcr.size       = sizeof(vkDepthResolvePush_t);
        memset(&drplci, 0, sizeof(drplci));
        drplci.sType                  = VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO;
        drplci.setLayoutCount         = 1;
        drplci.pSetLayouts            = &s_vk.descSetLayout;
        drplci.pushConstantRangeCount = 1;
        drplci.pPushConstantRanges    = &drpcr;
        if (qvkCreatePipelineLayout(s_vk.device, &drplci, NULL, &s_vk.depthResolveLayout) != VK_SUCCESS) {
            VK_Shutdown();
            return qfalse;
        }
        smci.codeSize = sizeof(depth_resolve_frag_spv);
        smci.pCode    = depth_resolve_frag_spv;
        if (qvkCreateShaderModule(s_vk.device, &smci, NULL, &s_vk.depthResolveFrag) != VK_SUCCESS) {
            VK_Shutdown();
            return qfalse;
        }
        smci.codeSize = sizeof(depth_resolve_ms_frag_spv);
        smci.pCode    = depth_resolve_ms_frag_spv;
        if (qvkCreateShaderModule(s_vk.device, &smci, NULL, &s_vk.depthResolveMsFrag) != VK_SUCCESS) {
            VK_Shutdown();
            return qfalse;
        }
    }

    {
        VkPushConstantRange cpcr;
        VkPipelineLayoutCreateInfo cplci;
        VkDescriptorSetLayout csetLayouts[6] = {
            s_vk.descSetLayout, s_vk.descSetLayout, s_vk.descSetLayout,
            s_vk.ssboDescSetLayout, s_vk.descSetLayout, s_vk.atmoDescSetLayout
        };
        cpcr.stageFlags = VK_SHADER_STAGE_FRAGMENT_BIT;
        cpcr.offset     = 0;
        cpcr.size       = sizeof(sofiaTonemapPC_t);

        memset(&cplci, 0, sizeof(cplci));
        cplci.sType                  = VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO;
        cplci.setLayoutCount         = 6;
        cplci.pSetLayouts            = csetLayouts;
        cplci.pushConstantRangeCount = 1;
        cplci.pPushConstantRanges    = &cpcr;
        if (qvkCreatePipelineLayout(s_vk.device, &cplci, NULL, &s_vk.compositeLayout) != VK_SUCCESS) {
            VK_Shutdown();
            return qfalse;
        }

        smci.codeSize = sizeof(composite_vert_spv);
        smci.pCode    = composite_vert_spv;
        if (qvkCreateShaderModule(s_vk.device, &smci, NULL, &s_vk.compositeVert) != VK_SUCCESS) {
            VK_Shutdown();
            return qfalse;
        }

        smci.codeSize = sizeof(composite_frag_spv);
        smci.pCode    = composite_frag_spv;
        if (qvkCreateShaderModule(s_vk.device, &smci, NULL, &s_vk.compositeFrag) != VK_SUCCESS) {
            VK_Shutdown();
            return qfalse;
        }
    }

    if (!VK_CreateSwapchain()) {
        ri.Printf(PRINT_WARNING, "Vulkan: VK_CreateSwapchain failed\n");
        VK_Shutdown();
        return qfalse;
    }

    {
        VkPipelineShaderStageCreateInfo cstages[2];
        VkPipelineVertexInputStateCreateInfo cvi;
        VkPipelineInputAssemblyStateCreateInfo cia;
        VkPipelineViewportStateCreateInfo cvp;
        VkPipelineRasterizationStateCreateInfo crs;
        VkPipelineMultisampleStateCreateInfo cms;
        VkPipelineDepthStencilStateCreateInfo cds;
        VkPipelineColorBlendAttachmentState ccba;
        VkPipelineColorBlendStateCreateInfo ccb;
        VkDynamicState cdynStates[2] = { VK_DYNAMIC_STATE_VIEWPORT, VK_DYNAMIC_STATE_SCISSOR };
        VkPipelineDynamicStateCreateInfo cdyn;
        VkGraphicsPipelineCreateInfo cgpci;

        memset(cstages, 0, sizeof(cstages));
        cstages[0].sType  = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO;
        cstages[0].stage  = VK_SHADER_STAGE_VERTEX_BIT;
        cstages[0].module = s_vk.compositeVert;
        cstages[0].pName  = "main";
        cstages[1].sType  = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO;
        cstages[1].stage  = VK_SHADER_STAGE_FRAGMENT_BIT;
        cstages[1].module = s_vk.compositeFrag;
        cstages[1].pName  = "main";

        memset(&cvi, 0, sizeof(cvi));
        cvi.sType = VK_STRUCTURE_TYPE_PIPELINE_VERTEX_INPUT_STATE_CREATE_INFO;
        memset(&cia, 0, sizeof(cia));
        cia.sType    = VK_STRUCTURE_TYPE_PIPELINE_INPUT_ASSEMBLY_STATE_CREATE_INFO;
        cia.topology = VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST;
        memset(&cvp, 0, sizeof(cvp));
        cvp.sType         = VK_STRUCTURE_TYPE_PIPELINE_VIEWPORT_STATE_CREATE_INFO;
        cvp.viewportCount = 1;
        cvp.scissorCount  = 1;
        memset(&crs, 0, sizeof(crs));
        crs.sType       = VK_STRUCTURE_TYPE_PIPELINE_RASTERIZATION_STATE_CREATE_INFO;
        crs.polygonMode = VK_POLYGON_MODE_FILL;
        crs.cullMode    = VK_CULL_MODE_NONE;
        crs.lineWidth   = 1.0f;
        memset(&cms, 0, sizeof(cms));
        cms.sType                = VK_STRUCTURE_TYPE_PIPELINE_MULTISAMPLE_STATE_CREATE_INFO;
        cms.rasterizationSamples = VK_SAMPLE_COUNT_1_BIT;
        memset(&cds, 0, sizeof(cds));
        cds.sType = VK_STRUCTURE_TYPE_PIPELINE_DEPTH_STENCIL_STATE_CREATE_INFO;
        memset(&ccba, 0, sizeof(ccba));
        ccba.colorWriteMask = VK_COLOR_COMPONENT_R_BIT | VK_COLOR_COMPONENT_G_BIT |
                              VK_COLOR_COMPONENT_B_BIT | VK_COLOR_COMPONENT_A_BIT;
        memset(&ccb, 0, sizeof(ccb));
        ccb.sType           = VK_STRUCTURE_TYPE_PIPELINE_COLOR_BLEND_STATE_CREATE_INFO;
        ccb.attachmentCount = 1;
        ccb.pAttachments    = &ccba;
        memset(&cdyn, 0, sizeof(cdyn));
        cdyn.sType             = VK_STRUCTURE_TYPE_PIPELINE_DYNAMIC_STATE_CREATE_INFO;
        cdyn.dynamicStateCount = 2;
        cdyn.pDynamicStates    = cdynStates;

        memset(&cgpci, 0, sizeof(cgpci));
        cgpci.sType               = VK_STRUCTURE_TYPE_GRAPHICS_PIPELINE_CREATE_INFO;
        cgpci.stageCount          = 2;
        cgpci.pStages             = cstages;
        cgpci.pVertexInputState   = &cvi;
        cgpci.pInputAssemblyState = &cia;
        cgpci.pViewportState      = &cvp;
        cgpci.pRasterizationState = &crs;
        cgpci.pMultisampleState   = &cms;
        cgpci.pDepthStencilState  = &cds;
        cgpci.pColorBlendState    = &ccb;
        cgpci.pDynamicState       = &cdyn;
        cgpci.layout              = s_vk.compositeLayout;
        cgpci.renderPass          = s_vk.renderPass;

        if (qvkCreateGraphicsPipelines(s_vk.device, s_vk.pipelineCache, 1, &cgpci, NULL, &s_vk.compositePipeline) != VK_SUCCESS) {
            VK_Shutdown();
            return qfalse;
        }
        s_vk.pipelineCacheDirty = qtrue;

        /* Dual-Filter Bloom render passes, layout & pipelines */
        {
            VkAttachmentDescription bad;
            VkAttachmentReference bar;
            VkSubpassDescription bsd;
            VkSubpassDependency bdeps[2];
            VkRenderPassCreateInfo brpci;
            VkPushConstantRange bpcr;
            VkPipelineLayoutCreateInfo bplci;

            memset(&bad, 0, sizeof(bad));
            bad.format         = VK_FORMAT_R16G16B16A16_SFLOAT;
            bad.samples        = VK_SAMPLE_COUNT_1_BIT;
            bad.loadOp         = VK_ATTACHMENT_LOAD_OP_DONT_CARE;
            bad.storeOp        = VK_ATTACHMENT_STORE_OP_STORE;
            bad.stencilLoadOp  = VK_ATTACHMENT_LOAD_OP_DONT_CARE;
            bad.stencilStoreOp = VK_ATTACHMENT_STORE_OP_DONT_CARE;
            bad.initialLayout  = VK_IMAGE_LAYOUT_UNDEFINED;
            bad.finalLayout    = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;

            bar.attachment = 0;
            bar.layout     = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;

            memset(&bsd, 0, sizeof(bsd));
            bsd.pipelineBindPoint    = VK_PIPELINE_BIND_POINT_GRAPHICS;
            bsd.colorAttachmentCount = 1;
            bsd.pColorAttachments    = &bar;

            memset(bdeps, 0, sizeof(bdeps));
            bdeps[0].srcSubpass      = VK_SUBPASS_EXTERNAL;
            bdeps[0].dstSubpass      = 0;
            bdeps[0].srcStageMask    = VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT;
            bdeps[0].dstStageMask    = VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT;
            bdeps[0].srcAccessMask   = VK_ACCESS_SHADER_READ_BIT;
            bdeps[0].dstAccessMask   = VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT | VK_ACCESS_COLOR_ATTACHMENT_READ_BIT;
            bdeps[0].dependencyFlags = VK_DEPENDENCY_BY_REGION_BIT;

            bdeps[1].srcSubpass      = 0;
            bdeps[1].dstSubpass      = VK_SUBPASS_EXTERNAL;
            bdeps[1].srcStageMask    = VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT;
            bdeps[1].dstStageMask    = VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT;
            bdeps[1].srcAccessMask   = VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT;
            bdeps[1].dstAccessMask   = VK_ACCESS_SHADER_READ_BIT;
            bdeps[1].dependencyFlags = VK_DEPENDENCY_BY_REGION_BIT;

            memset(&brpci, 0, sizeof(brpci));
            brpci.sType           = VK_STRUCTURE_TYPE_RENDER_PASS_CREATE_INFO;
            brpci.attachmentCount = 1;
            brpci.pAttachments    = &bad;
            brpci.subpassCount    = 1;
            brpci.pSubpasses      = &bsd;
            brpci.dependencyCount = 2;
            brpci.pDependencies   = bdeps;
            qvkCreateRenderPass(s_vk.device, &brpci, NULL, &s_vk.bloomDownRenderPass);

            bad.loadOp        = VK_ATTACHMENT_LOAD_OP_LOAD;
            bad.initialLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;
            qvkCreateRenderPass(s_vk.device, &brpci, NULL, &s_vk.bloomUpRenderPass);

            bpcr.stageFlags = VK_SHADER_STAGE_FRAGMENT_BIT;
            bpcr.offset     = 0;
            bpcr.size       = sizeof(sofiaBloomPC_t);
            memset(&bplci, 0, sizeof(bplci));
            bplci.sType                  = VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO;
            bplci.setLayoutCount         = 1;
            bplci.pSetLayouts            = &s_vk.descSetLayout;
            bplci.pushConstantRangeCount = 1;
            bplci.pPushConstantRanges    = &bpcr;
            qvkCreatePipelineLayout(s_vk.device, &bplci, NULL, &s_vk.bloomLayout);

            smci.codeSize = sizeof(bloom_prefilter_frag_spv);
            smci.pCode    = bloom_prefilter_frag_spv;
            qvkCreateShaderModule(s_vk.device, &smci, NULL, &s_vk.bloomPrefilterFrag);

            smci.codeSize = sizeof(bloom_downsample_frag_spv);
            smci.pCode    = bloom_downsample_frag_spv;
            qvkCreateShaderModule(s_vk.device, &smci, NULL, &s_vk.bloomDownsampleFrag);

            smci.codeSize = sizeof(bloom_upsample_frag_spv);
            smci.pCode    = bloom_upsample_frag_spv;
            qvkCreateShaderModule(s_vk.device, &smci, NULL, &s_vk.bloomUpsampleFrag);

            cgpci.layout     = s_vk.bloomLayout;
            cgpci.renderPass = s_vk.bloomDownRenderPass;
            cstages[1].module = s_vk.bloomPrefilterFrag;
            qvkCreateGraphicsPipelines(s_vk.device, s_vk.pipelineCache, 1, &cgpci, NULL, &s_vk.bloomPrefilterPipeline);

            cstages[1].module = s_vk.bloomDownsampleFrag;
            qvkCreateGraphicsPipelines(s_vk.device, s_vk.pipelineCache, 1, &cgpci, NULL, &s_vk.bloomDownsamplePipeline);

            ccba.blendEnable         = VK_TRUE;
            ccba.srcColorBlendFactor = VK_BLEND_FACTOR_ONE;
            ccba.dstColorBlendFactor = VK_BLEND_FACTOR_ONE;
            ccba.colorBlendOp        = VK_BLEND_OP_ADD;
            ccba.srcAlphaBlendFactor = VK_BLEND_FACTOR_ONE;
            ccba.dstAlphaBlendFactor = VK_BLEND_FACTOR_ZERO;
            ccba.alphaBlendOp        = VK_BLEND_OP_ADD;
            cgpci.renderPass  = s_vk.bloomUpRenderPass;
            cstages[1].module = s_vk.bloomUpsampleFrag;
            qvkCreateGraphicsPipelines(s_vk.device, s_vk.pipelineCache, 1, &cgpci, NULL, &s_vk.bloomUpsamplePipeline);

            /* Post-process LDR / AA / SMAA / CAS render passes, LUTs & pipelines */
            ccba.blendEnable = VK_FALSE;
            bad.format       = VK_FORMAT_R8G8B8A8_UNORM;
            bad.loadOp       = VK_ATTACHMENT_LOAD_OP_DONT_CARE;
            bad.initialLayout = VK_IMAGE_LAYOUT_UNDEFINED;
            qvkCreateRenderPass(s_vk.device, &brpci, NULL, &s_vk.postLdrRenderPass);

            bad.format = VK_FORMAT_R8G8_UNORM;
            bad.loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR;
            qvkCreateRenderPass(s_vk.device, &brpci, NULL, &s_vk.smaaEdgesRenderPass);

            bad.format = VK_FORMAT_R8G8B8A8_UNORM;
            qvkCreateRenderPass(s_vk.device, &brpci, NULL, &s_vk.smaaBlendRenderPass);

            /* Ambient Occlusion (R16G16_SFLOAT: .r = ao, .g = normZ) */
            bad.format        = VK_FORMAT_R16G16_SFLOAT;
            bad.loadOp        = VK_ATTACHMENT_LOAD_OP_DONT_CARE;
            bad.initialLayout = VK_IMAGE_LAYOUT_UNDEFINED;
            qvkCreateRenderPass(s_vk.device, &brpci, NULL, &s_vk.aoRenderPass);

            bpcr.size            = sizeof(sofiaAoPC_t);
            bplci.setLayoutCount = 1;
            bplci.pSetLayouts    = &s_vk.descSetLayout;
            qvkCreatePipelineLayout(s_vk.device, &bplci, NULL, &s_vk.aoLayout);
            bpcr.size = sizeof(sofiaAoBlurPC_t);
            qvkCreatePipelineLayout(s_vk.device, &bplci, NULL, &s_vk.aoBlurLayout);

            smci.codeSize = sizeof(ao_gtao_frag_spv);
            smci.pCode    = ao_gtao_frag_spv;
            qvkCreateShaderModule(s_vk.device, &smci, NULL, &s_vk.aoGtaoFrag);
            smci.codeSize = sizeof(ao_ssao_frag_spv);
            smci.pCode    = ao_ssao_frag_spv;
            qvkCreateShaderModule(s_vk.device, &smci, NULL, &s_vk.aoSsaoFrag);
            smci.codeSize = sizeof(ao_blur_frag_spv);
            smci.pCode    = ao_blur_frag_spv;
            qvkCreateShaderModule(s_vk.device, &smci, NULL, &s_vk.aoBlurFrag);

            cgpci.renderPass  = s_vk.aoRenderPass;
            cgpci.layout      = s_vk.aoLayout;
            cstages[1].module = s_vk.aoGtaoFrag;
            qvkCreateGraphicsPipelines(s_vk.device, s_vk.pipelineCache, 1, &cgpci, NULL, &s_vk.aoGtaoPipeline);
            cstages[1].module = s_vk.aoSsaoFrag;
            qvkCreateGraphicsPipelines(s_vk.device, s_vk.pipelineCache, 1, &cgpci, NULL, &s_vk.aoSsaoPipeline);
            cgpci.layout      = s_vk.aoBlurLayout;
            cstages[1].module = s_vk.aoBlurFrag;
            qvkCreateGraphicsPipelines(s_vk.device, s_vk.pipelineCache, 1, &cgpci, NULL, &s_vk.aoBlurPipeline);

            /* Pre-translucent AO/SSGI composite pipeline */
            {
                VkDescriptorSetLayout acSets[4] = {
                    s_vk.descSetLayout, s_vk.descSetLayout, s_vk.descSetLayout, s_vk.descSetLayout
                };
                VkPushConstantRange acPcr;
                VkPipelineLayoutCreateInfo acPlci;
                VkPipelineMultisampleStateCreateInfo acMsaa;
                VkGraphicsPipelineCreateInfo acPso;

                memset(&acPcr, 0, sizeof(acPcr));
                acPcr.stageFlags = VK_SHADER_STAGE_FRAGMENT_BIT;
                acPcr.size       = sizeof(sofiaAoCompositePC_t);

                memset(&acPlci, 0, sizeof(acPlci));
                acPlci.sType                  = VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO;
                acPlci.setLayoutCount         = 4;
                acPlci.pSetLayouts            = acSets;
                acPlci.pushConstantRangeCount = 1;
                acPlci.pPushConstantRanges    = &acPcr;
                qvkCreatePipelineLayout(s_vk.device, &acPlci, NULL, &s_vk.aoCompositeLayout);

                smci.codeSize = sizeof(ao_composite_frag_spv);
                smci.pCode    = ao_composite_frag_spv;
                qvkCreateShaderModule(s_vk.device, &smci, NULL, &s_vk.aoCompositeFrag);

                acPso            = cgpci;
                acPso.renderPass = s_vk.aoCompositeRenderPass;
                acPso.layout     = s_vk.aoCompositeLayout;
                if (cgpci.pMultisampleState) {
                    acMsaa = *cgpci.pMultisampleState;
                } else {
                    memset(&acMsaa, 0, sizeof(acMsaa));
                    acMsaa.sType = VK_STRUCTURE_TYPE_PIPELINE_MULTISAMPLE_STATE_CREATE_INFO;
                }
                acMsaa.rasterizationSamples = s_vk.msaaSamples;
                acPso.pMultisampleState     = &acMsaa;
                cstages[1].module           = s_vk.aoCompositeFrag;
                qvkCreateGraphicsPipelines(s_vk.device, s_vk.pipelineCache, 1, &acPso, NULL, &s_vk.aoCompositePipeline);
            }

            /* SSGI Pyramid Sampler, MRT RenderPass (R16G16 + RGBA16F), Layouts & Pipelines */
            {
                VkSamplerCreateInfo psci;
                memset(&psci, 0, sizeof(psci));
                psci.sType        = VK_STRUCTURE_TYPE_SAMPLER_CREATE_INFO;
                psci.magFilter    = VK_FILTER_LINEAR;
                psci.minFilter    = VK_FILTER_LINEAR;
                psci.mipmapMode   = VK_SAMPLER_MIPMAP_MODE_LINEAR;
                psci.addressModeU = VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE;
                psci.addressModeV = VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE;
                psci.addressModeW = VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE;
                psci.maxLod       = (float)(VK_SSGI_MIPS - 1);
                qvkCreateSampler(s_vk.device, &psci, NULL, &s_vk.ssgiPyramidSampler);
            }
            {
                VkAttachmentDescription mrtAtts[2];
                VkAttachmentReference mrtRefs[2];
                VkSubpassDescription mrtSub;
                VkSubpassDependency mrtDeps[2];
                VkRenderPassCreateInfo mrtRpci;
                memset(mrtAtts, 0, sizeof(mrtAtts));
                mrtAtts[0].format         = VK_FORMAT_R16G16_SFLOAT;
                mrtAtts[0].samples        = VK_SAMPLE_COUNT_1_BIT;
                mrtAtts[0].loadOp         = VK_ATTACHMENT_LOAD_OP_DONT_CARE;
                mrtAtts[0].storeOp        = VK_ATTACHMENT_STORE_OP_STORE;
                mrtAtts[0].stencilLoadOp  = VK_ATTACHMENT_LOAD_OP_DONT_CARE;
                mrtAtts[0].stencilStoreOp = VK_ATTACHMENT_STORE_OP_DONT_CARE;
                mrtAtts[0].initialLayout  = VK_IMAGE_LAYOUT_UNDEFINED;
                mrtAtts[0].finalLayout    = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;
                mrtAtts[1]                = mrtAtts[0];
                mrtAtts[1].format         = VK_FORMAT_R16G16B16A16_SFLOAT;
                mrtRefs[0].attachment = 0; mrtRefs[0].layout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;
                mrtRefs[1].attachment = 1; mrtRefs[1].layout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;
                memset(&mrtSub, 0, sizeof(mrtSub));
                mrtSub.pipelineBindPoint    = VK_PIPELINE_BIND_POINT_GRAPHICS;
                mrtSub.colorAttachmentCount = 2;
                mrtSub.pColorAttachments    = mrtRefs;
                memset(mrtDeps, 0, sizeof(mrtDeps));
                mrtDeps[0].srcSubpass = VK_SUBPASS_EXTERNAL; mrtDeps[0].dstSubpass = 0;
                mrtDeps[0].srcStageMask = VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT; mrtDeps[0].srcAccessMask = VK_ACCESS_SHADER_READ_BIT;
                mrtDeps[0].dstStageMask = VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT; mrtDeps[0].dstAccessMask = VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT;
                mrtDeps[1].srcSubpass = 0; mrtDeps[1].dstSubpass = VK_SUBPASS_EXTERNAL;
                mrtDeps[1].srcStageMask = VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT; mrtDeps[1].srcAccessMask = VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT;
                mrtDeps[1].dstStageMask = VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT; mrtDeps[1].dstAccessMask = VK_ACCESS_SHADER_READ_BIT;
                memset(&mrtRpci, 0, sizeof(mrtRpci));
                mrtRpci.sType           = VK_STRUCTURE_TYPE_RENDER_PASS_CREATE_INFO;
                mrtRpci.attachmentCount = 2;
                mrtRpci.pAttachments    = mrtAtts;
                mrtRpci.subpassCount    = 1;
                mrtRpci.pSubpasses      = &mrtSub;
                mrtRpci.dependencyCount = 2;
                mrtRpci.pDependencies   = mrtDeps;
                qvkCreateRenderPass(s_vk.device, &mrtRpci, NULL, &s_vk.aoSsgiRenderPass);
            }
            {
                VkDescriptorSetLayout ssgiSets[2] = { s_vk.descSetLayout, s_vk.descSetLayout };
                bpcr.size            = sizeof(sofiaSceneMipPC_t);
                bplci.setLayoutCount = 1;
                bplci.pSetLayouts    = &s_vk.descSetLayout;
                qvkCreatePipelineLayout(s_vk.device, &bplci, NULL, &s_vk.sceneMipLayout);

                bpcr.size            = sizeof(sofiaSsgiBlurPC_t);
                qvkCreatePipelineLayout(s_vk.device, &bplci, NULL, &s_vk.ssgiBlurLayout);

                bpcr.size            = sizeof(sofiaAoPC_t);
                bplci.setLayoutCount = 2;
                bplci.pSetLayouts    = ssgiSets;
                qvkCreatePipelineLayout(s_vk.device, &bplci, NULL, &s_vk.aoSsgiLayout);
                bplci.setLayoutCount = 1;
                bplci.pSetLayouts    = &s_vk.descSetLayout;
            }
            smci.codeSize = sizeof(scene_mip0_frag_spv);
            smci.pCode    = scene_mip0_frag_spv;
            qvkCreateShaderModule(s_vk.device, &smci, NULL, &s_vk.sceneMip0Frag);
            smci.codeSize = sizeof(scene_mip_down_frag_spv);
            smci.pCode    = scene_mip_down_frag_spv;
            qvkCreateShaderModule(s_vk.device, &smci, NULL, &s_vk.sceneMipDownFrag);
            smci.codeSize = sizeof(ao_gtao_ssgi_frag_spv);
            smci.pCode    = ao_gtao_ssgi_frag_spv;
            qvkCreateShaderModule(s_vk.device, &smci, NULL, &s_vk.aoGtaoSsgiFrag);
            smci.codeSize = sizeof(ssgi_blur_frag_spv);
            smci.pCode    = ssgi_blur_frag_spv;
            qvkCreateShaderModule(s_vk.device, &smci, NULL, &s_vk.ssgiBlurFrag);

            cgpci.renderPass  = s_vk.bloomDownRenderPass;
            cgpci.layout      = s_vk.sceneMipLayout;
            cstages[1].module = s_vk.sceneMip0Frag;
            qvkCreateGraphicsPipelines(s_vk.device, s_vk.pipelineCache, 1, &cgpci, NULL, &s_vk.sceneMip0Pipeline);
            cstages[1].module = s_vk.sceneMipDownFrag;
            qvkCreateGraphicsPipelines(s_vk.device, s_vk.pipelineCache, 1, &cgpci, NULL, &s_vk.sceneMipDownPipeline);
            cgpci.layout      = s_vk.ssgiBlurLayout;
            cstages[1].module = s_vk.ssgiBlurFrag;
            qvkCreateGraphicsPipelines(s_vk.device, s_vk.pipelineCache, 1, &cgpci, NULL, &s_vk.ssgiBlurPipeline);

            {
                VkPipelineColorBlendAttachmentState mrtCbas[2];
                VkPipelineColorBlendStateCreateInfo mrtCb = ccb;
                mrtCbas[0] = ccba;
                mrtCbas[1] = ccba;
                mrtCb.attachmentCount = 2;
                mrtCb.pAttachments    = mrtCbas;
                cgpci.pColorBlendState = &mrtCb;
                cgpci.renderPass       = s_vk.aoSsgiRenderPass;
                cgpci.layout           = s_vk.aoSsgiLayout;
                cstages[1].module      = s_vk.aoGtaoSsgiFrag;
                qvkCreateGraphicsPipelines(s_vk.device, s_vk.pipelineCache, 1, &cgpci, NULL, &s_vk.aoGtaoSsgiPipeline);
                cgpci.pColorBlendState = &ccb;
            }
            s_vk.viewTanHalfFovX = 1.0f;
            s_vk.viewTanHalfFovY = 1.0f;

            /* Auto-Exposure SSBO (1040 bytes) & 2-pass compute pipelines */
            {
                VkDeviceSize aeSize = (VkDeviceSize)(256u * 4u + 16u);
                if (VK_CreateBuffer(aeSize,
                                    VK_BUFFER_USAGE_STORAGE_BUFFER_BIT | VK_BUFFER_USAGE_TRANSFER_DST_BIT,
                                    VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT,
                                    &s_vk.autoExpBuf, &s_vk.autoExpMem)) {
                    void *mapped = NULL;
                    if (qvkMapMemory(s_vk.device, s_vk.autoExpMem, 0, aeSize, 0, &mapped) == VK_SUCCESS && mapped) {
                        float *fData = (float *)((uint8_t *)mapped + 256u * 4u);
                        memset(mapped, 0, (size_t)aeSize);
                        fData[0] = 0.18f; /* adaptedLuminance */
                        fData[1] = 1.0f;  /* exposureMultiplier */
                        fData[2] = 0.18f; /* avgLuminance */
                        qvkUnmapMemory(s_vk.device, s_vk.autoExpMem);
                    }
                    {
                        VkDescriptorSetAllocateInfo dsai;
                        VkDescriptorBufferInfo dbi;
                        VkWriteDescriptorSet wds;
                        memset(&dsai, 0, sizeof(dsai));
                        dsai.sType              = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO;
                        dsai.descriptorPool     = s_vk.descPool;
                        dsai.descriptorSetCount = 1;
                        dsai.pSetLayouts        = &s_vk.ssboDescSetLayout;
                        if (qvkAllocateDescriptorSets(s_vk.device, &dsai, &s_vk.autoExpDescSet) == VK_SUCCESS) {
                            memset(&dbi, 0, sizeof(dbi));
                            dbi.buffer = s_vk.autoExpBuf;
                            dbi.offset = 0;
                            dbi.range  = aeSize;
                            memset(&wds, 0, sizeof(wds));
                            wds.sType           = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET;
                            wds.dstSet          = s_vk.autoExpDescSet;
                            wds.dstBinding      = 0;
                            wds.descriptorCount = 1;
                            wds.descriptorType  = VK_DESCRIPTOR_TYPE_STORAGE_BUFFER;
                            wds.pBufferInfo     = &dbi;
                            qvkUpdateDescriptorSets(s_vk.device, 1, &wds, 0, NULL);
                        }
                    }
                }
                {
                    VkPushConstantRange aepcr;
                    VkPipelineLayoutCreateInfo aeplci;
                    VkDescriptorSetLayout histSets[2] = { s_vk.descSetLayout, s_vk.ssboDescSetLayout };
                    VkComputePipelineCreateInfo cpci;
                    aepcr.stageFlags = VK_SHADER_STAGE_COMPUTE_BIT;
                    aepcr.offset     = 0;
                    aepcr.size       = sizeof(sofiaAutoExpPC_t);
                    memset(&aeplci, 0, sizeof(aeplci));
                    aeplci.sType                  = VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO;
                    aeplci.pushConstantRangeCount = 1;
                    aeplci.pPushConstantRanges    = &aepcr;
                    aeplci.setLayoutCount         = 2;
                    aeplci.pSetLayouts            = histSets;
                    qvkCreatePipelineLayout(s_vk.device, &aeplci, NULL, &s_vk.autoExpHistLayout);
                    aeplci.setLayoutCount         = 1;
                    aeplci.pSetLayouts            = &s_vk.ssboDescSetLayout;
                    qvkCreatePipelineLayout(s_vk.device, &aeplci, NULL, &s_vk.autoExpAdaptLayout);

                    smci.codeSize = sizeof(auto_exposure_hist_comp_spv);
                    smci.pCode    = auto_exposure_hist_comp_spv;
                    qvkCreateShaderModule(s_vk.device, &smci, NULL, &s_vk.autoExpHistComp);
                    smci.codeSize = sizeof(auto_exposure_adapt_comp_spv);
                    smci.pCode    = auto_exposure_adapt_comp_spv;
                    qvkCreateShaderModule(s_vk.device, &smci, NULL, &s_vk.autoExpAdaptComp);

                    memset(&cpci, 0, sizeof(cpci));
                    cpci.sType        = VK_STRUCTURE_TYPE_COMPUTE_PIPELINE_CREATE_INFO;
                    cpci.stage.sType  = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO;
                    cpci.stage.stage  = VK_SHADER_STAGE_COMPUTE_BIT;
                    cpci.stage.pName  = "main";
                    cpci.stage.module = s_vk.autoExpHistComp;
                    cpci.layout       = s_vk.autoExpHistLayout;
                    qvkCreateComputePipelines(s_vk.device, s_vk.pipelineCache, 1, &cpci, NULL, &s_vk.autoExpHistPipeline);
                    cpci.stage.module = s_vk.autoExpAdaptComp;
                    cpci.layout       = s_vk.autoExpAdaptLayout;
                    qvkCreateComputePipelines(s_vk.device, s_vk.pipelineCache, 1, &cpci, NULL, &s_vk.autoExpAdaptPipeline);
                }
            }
            VK_SofiaTonemap_ResetAutoExposure();

            /* Composite offscreen (into postLdrRenderPass) */
            cgpci.layout      = s_vk.compositeLayout;
            cgpci.renderPass  = s_vk.postLdrRenderPass;
            cstages[1].module = s_vk.compositeFrag;
            qvkCreateGraphicsPipelines(s_vk.device, s_vk.pipelineCache, 1, &cgpci, NULL, &s_vk.compositeOffscreenPipeline);

            /* CAS + final IGN dither (into swapchain s_vk.renderPass) */
            bplci.setLayoutCount = 1;
            bplci.pSetLayouts    = &s_vk.descSetLayout;
            bpcr.size = sizeof(sofiaCasPC_t);
            qvkCreatePipelineLayout(s_vk.device, &bplci, NULL, &s_vk.casLayout);
            smci.codeSize = sizeof(cas_frag_spv);
            smci.pCode    = cas_frag_spv;
            qvkCreateShaderModule(s_vk.device, &smci, NULL, &s_vk.casFrag);
            cgpci.layout      = s_vk.casLayout;
            cgpci.renderPass  = s_vk.renderPass;
            cstages[1].module = s_vk.casFrag;
            qvkCreateGraphicsPipelines(s_vk.device, s_vk.pipelineCache, 1, &cgpci, NULL, &s_vk.casPipeline);

            /* FSR 1.0 EASU (into postLdrRenderPass at swapExtent) */
            bpcr.size = sizeof(sofiaFsrEasuPC_t);
            qvkCreatePipelineLayout(s_vk.device, &bplci, NULL, &s_vk.fsrEasuLayout);
            smci.codeSize = sizeof(fsr1_easu_frag_spv);
            smci.pCode    = fsr1_easu_frag_spv;
            qvkCreateShaderModule(s_vk.device, &smci, NULL, &s_vk.fsrEasuFrag);
            cgpci.layout      = s_vk.fsrEasuLayout;
            cgpci.renderPass  = s_vk.postLdrRenderPass;
            cstages[1].module = s_vk.fsrEasuFrag;
            qvkCreateGraphicsPipelines(s_vk.device, s_vk.pipelineCache, 1, &cgpci, NULL, &s_vk.fsrEasuPipeline);

            /* Atmosphere UBOs + Quarter-Res God Ray Pipelines */
            {
                int fi;
                for (fi = 0; fi < VK_MAX_FRAMES_IN_FLIGHT; fi++) {
                    if (VK_CreateBuffer(sizeof(sofiaAtmosphereUBO_t), VK_BUFFER_USAGE_UNIFORM_BUFFER_BIT,
                                        VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT,
                                        &s_vk.atmoUboBuf[fi], &s_vk.atmoUboMem[fi])) {
                        qvkMapMemory(s_vk.device, s_vk.atmoUboMem[fi], 0, sizeof(sofiaAtmosphereUBO_t), 0, &s_vk.atmoUboMapped[fi]);
                        if (s_vk.atmoUboMapped[fi]) {
                            memset(s_vk.atmoUboMapped[fi], 0, sizeof(sofiaAtmosphereUBO_t));
                        }
                        {
                            VkDescriptorSetAllocateInfo dsai;
                            memset(&dsai, 0, sizeof(dsai));
                            dsai.sType              = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO;
                            dsai.descriptorPool     = s_vk.descPool;
                            dsai.descriptorSetCount = 1;
                            dsai.pSetLayouts        = &s_vk.atmoDescSetLayout;
                            qvkAllocateDescriptorSets(s_vk.device, &dsai, &s_vk.atmoDescSets[fi]);
                        }
                    }
                }
                {
                    VkDescriptorSetLayout grOccSets[2] = { s_vk.descSetLayout, s_vk.descSetLayout };
                    bpcr.size            = sizeof(sofiaGodrayPC_t);
                    bplci.setLayoutCount = 2;
                    bplci.pSetLayouts    = grOccSets;
                    qvkCreatePipelineLayout(s_vk.device, &bplci, NULL, &s_vk.godrayOccLayout);
                    bplci.setLayoutCount = 1;
                    bplci.pSetLayouts    = &s_vk.descSetLayout;
                    qvkCreatePipelineLayout(s_vk.device, &bplci, NULL, &s_vk.godrayBlurLayout);
                }
                smci.codeSize = sizeof(godray_occlusion_frag_spv);
                smci.pCode    = godray_occlusion_frag_spv;
                qvkCreateShaderModule(s_vk.device, &smci, NULL, &s_vk.godrayOccFrag);
                smci.codeSize = sizeof(godray_blur_frag_spv);
                smci.pCode    = godray_blur_frag_spv;
                qvkCreateShaderModule(s_vk.device, &smci, NULL, &s_vk.godrayBlurFrag);

                cgpci.renderPass  = s_vk.bloomDownRenderPass;
                cgpci.layout      = s_vk.godrayOccLayout;
                cstages[1].module = s_vk.godrayOccFrag;
                qvkCreateGraphicsPipelines(s_vk.device, s_vk.pipelineCache, 1, &cgpci, NULL, &s_vk.godrayOccPipeline);
                cgpci.layout      = s_vk.godrayBlurLayout;
                cstages[1].module = s_vk.godrayBlurFrag;
                qvkCreateGraphicsPipelines(s_vk.device, s_vk.pipelineCache, 1, &cgpci, NULL, &s_vk.godrayBlurPipeline);
            }

            /* Unified Slang Shadows: CSM (2048x2048x3), Entity Atlas (2048x2048), Caster & Receiver Pipelines */
            {
                VkSamplerCreateInfo scSci;
                VkAttachmentDescription sdAtt;
                VkAttachmentReference sdRef;
                VkSubpassDescription sdSub;
                VkSubpassDependency sdDeps[2];
                VkRenderPassCreateInfo sdRpci;
                uint32_t csmRes = 2048u;
                int c;

                s_vk.csmRes = csmRes;
                memset(&scSci, 0, sizeof(scSci));
                scSci.sType        = VK_STRUCTURE_TYPE_SAMPLER_CREATE_INFO;
                scSci.magFilter    = VK_FILTER_NEAREST;
                scSci.minFilter    = VK_FILTER_NEAREST;
                scSci.mipmapMode   = VK_SAMPLER_MIPMAP_MODE_NEAREST;
                scSci.addressModeU = VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_BORDER;
                scSci.addressModeV = VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_BORDER;
                scSci.addressModeW = VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_BORDER;
                scSci.borderColor  = VK_BORDER_COLOR_FLOAT_OPAQUE_WHITE;
                qvkCreateSampler(s_vk.device, &scSci, NULL, &s_vk.shadowClampSampler);

                memset(&sdAtt, 0, sizeof(sdAtt));
                sdAtt.format         = VK_FORMAT_D32_SFLOAT;
                sdAtt.samples        = VK_SAMPLE_COUNT_1_BIT;
                sdAtt.loadOp         = VK_ATTACHMENT_LOAD_OP_CLEAR;
                sdAtt.storeOp        = VK_ATTACHMENT_STORE_OP_STORE;
                sdAtt.stencilLoadOp  = VK_ATTACHMENT_LOAD_OP_DONT_CARE;
                sdAtt.stencilStoreOp = VK_ATTACHMENT_STORE_OP_DONT_CARE;
                sdAtt.initialLayout  = VK_IMAGE_LAYOUT_UNDEFINED;
                sdAtt.finalLayout    = VK_IMAGE_LAYOUT_DEPTH_STENCIL_READ_ONLY_OPTIMAL;
                sdRef.attachment = 0;
                sdRef.layout     = VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL;
                memset(&sdSub, 0, sizeof(sdSub));
                sdSub.pipelineBindPoint       = VK_PIPELINE_BIND_POINT_GRAPHICS;
                sdSub.pDepthStencilAttachment = &sdRef;
                memset(sdDeps, 0, sizeof(sdDeps));
                sdDeps[0].srcSubpass = VK_SUBPASS_EXTERNAL; sdDeps[0].dstSubpass = 0;
                sdDeps[0].srcStageMask = VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT; sdDeps[0].srcAccessMask = VK_ACCESS_SHADER_READ_BIT;
                sdDeps[0].dstStageMask = VK_PIPELINE_STAGE_EARLY_FRAGMENT_TESTS_BIT; sdDeps[0].dstAccessMask = VK_ACCESS_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT;
                sdDeps[1].srcSubpass = 0; sdDeps[1].dstSubpass = VK_SUBPASS_EXTERNAL;
                sdDeps[1].srcStageMask = VK_PIPELINE_STAGE_LATE_FRAGMENT_TESTS_BIT; sdDeps[1].srcAccessMask = VK_ACCESS_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT;
                sdDeps[1].dstStageMask = VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT; sdDeps[1].dstAccessMask = VK_ACCESS_SHADER_READ_BIT;
                memset(&sdRpci, 0, sizeof(sdRpci));
                sdRpci.sType           = VK_STRUCTURE_TYPE_RENDER_PASS_CREATE_INFO;
                sdRpci.attachmentCount = 1;
                sdRpci.pAttachments    = &sdAtt;
                sdRpci.subpassCount    = 1;
                sdRpci.pSubpasses      = &sdSub;
                sdRpci.dependencyCount = 2;
                sdRpci.pDependencies   = sdDeps;
                qvkCreateRenderPass(s_vk.device, &sdRpci, NULL, &s_vk.shadowDepthRenderPass);

                /* CSM 3-layer D32_SFLOAT array */
                {
                    VkImageCreateInfo ici;
                    VkMemoryRequirements req;
                    VkMemoryAllocateInfo mai;
                    VkImageViewCreateInfo ivci;
                    VkFramebufferCreateInfo fbci;
                    memset(&ici, 0, sizeof(ici));
                    ici.sType         = VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO;
                    ici.imageType     = VK_IMAGE_TYPE_2D;
                    ici.format        = VK_FORMAT_D32_SFLOAT;
                    ici.extent.width  = csmRes;
                    ici.extent.height = csmRes;
                    ici.extent.depth  = 1;
                    ici.mipLevels     = 1;
                    ici.arrayLayers   = 3;
                    ici.samples       = VK_SAMPLE_COUNT_1_BIT;
                    ici.tiling        = VK_IMAGE_TILING_OPTIMAL;
                    ici.usage         = VK_IMAGE_USAGE_DEPTH_STENCIL_ATTACHMENT_BIT | VK_IMAGE_USAGE_SAMPLED_BIT;
                    ici.initialLayout = VK_IMAGE_LAYOUT_UNDEFINED;
                    if (qvkCreateImage(s_vk.device, &ici, NULL, &s_vk.csmImage) == VK_SUCCESS) {
                        qvkGetImageMemoryRequirements(s_vk.device, s_vk.csmImage, &req);
                        memset(&mai, 0, sizeof(mai));
                        mai.sType           = VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO;
                        mai.allocationSize  = req.size;
                        mai.memoryTypeIndex = VK_FindMemoryType(req.memoryTypeBits, VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT);
                        if (qvkAllocateMemory(s_vk.device, &mai, NULL, &s_vk.csmMem) == VK_SUCCESS) {
                            qvkBindImageMemory(s_vk.device, s_vk.csmImage, s_vk.csmMem, 0);
                            for (c = 0; c < 3; c++) {
                                memset(&ivci, 0, sizeof(ivci));
                                ivci.sType = VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO;
                                ivci.image = s_vk.csmImage;
                                ivci.viewType = VK_IMAGE_VIEW_TYPE_2D;
                                ivci.format = VK_FORMAT_D32_SFLOAT;
                                ivci.subresourceRange.aspectMask = VK_IMAGE_ASPECT_DEPTH_BIT;
                                ivci.subresourceRange.levelCount = 1;
                                ivci.subresourceRange.baseArrayLayer = (uint32_t)c;
                                ivci.subresourceRange.layerCount = 1;
                                qvkCreateImageView(s_vk.device, &ivci, NULL, &s_vk.csmLayerViews[c]);
                                memset(&fbci, 0, sizeof(fbci));
                                fbci.sType = VK_STRUCTURE_TYPE_FRAMEBUFFER_CREATE_INFO;
                                fbci.renderPass = s_vk.shadowDepthRenderPass;
                                fbci.attachmentCount = 1;
                                fbci.pAttachments = &s_vk.csmLayerViews[c];
                                fbci.width = csmRes;
                                fbci.height = csmRes;
                                fbci.layers = 1;
                                qvkCreateFramebuffer(s_vk.device, &fbci, NULL, &s_vk.csmFBs[c]);
                            }
                            memset(&ivci, 0, sizeof(ivci));
                            ivci.sType = VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO;
                            ivci.image = s_vk.csmImage;
                            ivci.viewType = VK_IMAGE_VIEW_TYPE_2D_ARRAY;
                            ivci.format = VK_FORMAT_D32_SFLOAT;
                            ivci.subresourceRange.aspectMask = VK_IMAGE_ASPECT_DEPTH_BIT;
                            ivci.subresourceRange.levelCount = 1;
                            ivci.subresourceRange.layerCount = 3;
                            qvkCreateImageView(s_vk.device, &ivci, NULL, &s_vk.csmArrayView);
                        }
                    }
                }

                /* Entity Shadow Atlas 2048x2048 D32_SFLOAT */
                {
                    VkImageCreateInfo ici;
                    VkMemoryRequirements req;
                    VkMemoryAllocateInfo mai;
                    VkImageViewCreateInfo ivci;
                    VkFramebufferCreateInfo fbci;
                    memset(&ici, 0, sizeof(ici));
                    ici.sType         = VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO;
                    ici.imageType     = VK_IMAGE_TYPE_2D;
                    ici.format        = VK_FORMAT_D32_SFLOAT;
                    ici.extent.width  = 2048u;
                    ici.extent.height = 2048u;
                    ici.extent.depth  = 1;
                    ici.mipLevels     = 1;
                    ici.arrayLayers   = 1;
                    ici.samples       = VK_SAMPLE_COUNT_1_BIT;
                    ici.tiling        = VK_IMAGE_TILING_OPTIMAL;
                    ici.usage         = VK_IMAGE_USAGE_DEPTH_STENCIL_ATTACHMENT_BIT | VK_IMAGE_USAGE_SAMPLED_BIT;
                    ici.initialLayout = VK_IMAGE_LAYOUT_UNDEFINED;
                    if (qvkCreateImage(s_vk.device, &ici, NULL, &s_vk.atlasImage) == VK_SUCCESS) {
                        qvkGetImageMemoryRequirements(s_vk.device, s_vk.atlasImage, &req);
                        memset(&mai, 0, sizeof(mai));
                        mai.sType           = VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO;
                        mai.allocationSize  = req.size;
                        mai.memoryTypeIndex = VK_FindMemoryType(req.memoryTypeBits, VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT);
                        if (qvkAllocateMemory(s_vk.device, &mai, NULL, &s_vk.atlasMem) == VK_SUCCESS) {
                            qvkBindImageMemory(s_vk.device, s_vk.atlasImage, s_vk.atlasMem, 0);
                            memset(&ivci, 0, sizeof(ivci));
                            ivci.sType = VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO;
                            ivci.image = s_vk.atlasImage;
                            ivci.viewType = VK_IMAGE_VIEW_TYPE_2D;
                            ivci.format = VK_FORMAT_D32_SFLOAT;
                            ivci.subresourceRange.aspectMask = VK_IMAGE_ASPECT_DEPTH_BIT;
                            ivci.subresourceRange.levelCount = 1;
                            ivci.subresourceRange.layerCount = 1;
                            qvkCreateImageView(s_vk.device, &ivci, NULL, &s_vk.atlasView);
                            memset(&fbci, 0, sizeof(fbci));
                            fbci.sType = VK_STRUCTURE_TYPE_FRAMEBUFFER_CREATE_INFO;
                            fbci.renderPass = s_vk.shadowDepthRenderPass;
                            fbci.attachmentCount = 1;
                            fbci.pAttachments = &s_vk.atlasView;
                            fbci.width = 2048u;
                            fbci.height = 2048u;
                            fbci.layers = 1;
                            qvkCreateFramebuffer(s_vk.device, &fbci, NULL, &s_vk.atlasFB);
                        }
                    }
                }

                /* Depth-only Shadow Caster Pipeline (null fragment shader, dynamic depth bias) */
                {
                    VkPushConstantRange scpcr;
                    VkPipelineLayoutCreateInfo scplci;
                    VkPipelineShaderStageCreateInfo scStage;
                    VkVertexInputBindingDescription scBind;
                    VkVertexInputAttributeDescription scAttr;
                    VkPipelineVertexInputStateCreateInfo scVi;
                    VkPipelineRasterizationStateCreateInfo scRs;
                    VkPipelineDepthStencilStateCreateInfo scDs;
                    VkPipelineColorBlendStateCreateInfo scCb;
                    VkDynamicState scDynStates[3] = { VK_DYNAMIC_STATE_VIEWPORT, VK_DYNAMIC_STATE_SCISSOR, VK_DYNAMIC_STATE_DEPTH_BIAS };
                    VkPipelineDynamicStateCreateInfo scDyn;
                    VkGraphicsPipelineCreateInfo scGpci;

                    scpcr.stageFlags = VK_SHADER_STAGE_VERTEX_BIT;
                    scpcr.offset     = 0;
                    scpcr.size       = 64; /* mat4 mvp */
                    memset(&scplci, 0, sizeof(scplci));
                    scplci.sType                  = VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO;
                    scplci.pushConstantRangeCount = 1;
                    scplci.pPushConstantRanges    = &scpcr;
                    qvkCreatePipelineLayout(s_vk.device, &scplci, NULL, &s_vk.shadowCasterLayout);

                    smci.codeSize = sizeof(shadow_caster_vert_spv);
                    smci.pCode    = shadow_caster_vert_spv;
                    qvkCreateShaderModule(s_vk.device, &smci, NULL, &s_vk.shadowCasterVert);

                    memset(&scStage, 0, sizeof(scStage));
                    scStage.sType  = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO;
                    scStage.stage  = VK_SHADER_STAGE_VERTEX_BIT;
                    scStage.module = s_vk.shadowCasterVert;
                    scStage.pName  = "main";

                    scBind.binding   = 0;
                    scBind.stride    = sizeof(vkVertex3D_t);
                    scBind.inputRate = VK_VERTEX_INPUT_RATE_VERTEX;
                    scAttr.location  = 0;
                    scAttr.binding   = 0;
                    scAttr.format    = VK_FORMAT_R32G32B32_SFLOAT;
                    scAttr.offset    = 0;
                    memset(&scVi, 0, sizeof(scVi));
                    scVi.sType                           = VK_STRUCTURE_TYPE_PIPELINE_VERTEX_INPUT_STATE_CREATE_INFO;
                    scVi.vertexBindingDescriptionCount   = 1;
                    scVi.pVertexBindingDescriptions      = &scBind;
                    scVi.vertexAttributeDescriptionCount = 1;
                    scVi.pVertexAttributeDescriptions    = &scAttr;

                    scRs = crs;
                    scRs.cullMode        = VK_CULL_MODE_NONE;
                    scRs.depthBiasEnable = VK_TRUE;

                    memset(&scDs, 0, sizeof(scDs));
                    scDs.sType            = VK_STRUCTURE_TYPE_PIPELINE_DEPTH_STENCIL_STATE_CREATE_INFO;
                    scDs.depthTestEnable  = VK_TRUE;
                    scDs.depthWriteEnable = VK_TRUE;
                    scDs.depthCompareOp   = VK_COMPARE_OP_LESS_OR_EQUAL;

                    memset(&scCb, 0, sizeof(scCb));
                    scCb.sType = VK_STRUCTURE_TYPE_PIPELINE_COLOR_BLEND_STATE_CREATE_INFO;

                    memset(&scDyn, 0, sizeof(scDyn));
                    scDyn.sType             = VK_STRUCTURE_TYPE_PIPELINE_DYNAMIC_STATE_CREATE_INFO;
                    scDyn.dynamicStateCount = 3;
                    scDyn.pDynamicStates    = scDynStates;

                    scGpci = cgpci;
                    scGpci.stageCount          = 1;
                    scGpci.pStages             = &scStage;
                    scGpci.pVertexInputState   = &scVi;
                    scGpci.pRasterizationState = &scRs;
                    scGpci.pDepthStencilState  = &scDs;
                    scGpci.pColorBlendState    = &scCb;
                    scGpci.pDynamicState       = &scDyn;
                    scGpci.layout              = s_vk.shadowCasterLayout;
                    scGpci.renderPass          = s_vk.shadowDepthRenderPass;
                    qvkCreateGraphicsPipelines(s_vk.device, s_vk.pipelineCache, 1, &scGpci, NULL, &s_vk.shadowCasterPipeline);
                }

                /* Deferred Shadow Receiver + Blur Pipelines */
                {
                    VkDescriptorSetLayoutBinding srB[5];
                    VkDescriptorSetLayoutCreateInfo srCi;
                    VkPipelineLayoutCreateInfo srPlci;
                    int fi;
                    memset(srB, 0, sizeof(srB));
                    srB[0].binding = 0; srB[0].descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER; srB[0].descriptorCount = 1; srB[0].stageFlags = VK_SHADER_STAGE_FRAGMENT_BIT;
                    srB[1].binding = 1; srB[1].descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER; srB[1].descriptorCount = 1; srB[1].stageFlags = VK_SHADER_STAGE_FRAGMENT_BIT;
                    srB[2].binding = 2; srB[2].descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER; srB[2].descriptorCount = 1; srB[2].stageFlags = VK_SHADER_STAGE_FRAGMENT_BIT;
                    srB[3].binding = 3; srB[3].descriptorType = VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER;         srB[3].descriptorCount = 1; srB[3].stageFlags = VK_SHADER_STAGE_FRAGMENT_BIT;
                    srB[4].binding = 4; srB[4].descriptorType = VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER;         srB[4].descriptorCount = 1; srB[4].stageFlags = VK_SHADER_STAGE_FRAGMENT_BIT;
                    memset(&srCi, 0, sizeof(srCi));
                    srCi.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO;
                    srCi.bindingCount = 5;
                    srCi.pBindings = srB;
                    qvkCreateDescriptorSetLayout(s_vk.device, &srCi, NULL, &s_vk.shadowRecvDescSetLayout);

                    memset(&srPlci, 0, sizeof(srPlci));
                    srPlci.sType = VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO;
                    srPlci.setLayoutCount = 1;
                    srPlci.pSetLayouts = &s_vk.shadowRecvDescSetLayout;
                    qvkCreatePipelineLayout(s_vk.device, &srPlci, NULL, &s_vk.shadowRecvLayout);

                    smci.codeSize = sizeof(shadows_frag_spv);
                    smci.pCode    = shadows_frag_spv;
                    qvkCreateShaderModule(s_vk.device, &smci, NULL, &s_vk.shadowsFrag);
                    smci.codeSize = sizeof(shadow_blur_frag_spv);
                    smci.pCode    = shadow_blur_frag_spv;
                    qvkCreateShaderModule(s_vk.device, &smci, NULL, &s_vk.shadowBlurFrag);

                    cgpci.renderPass  = s_vk.aoRenderPass;
                    cgpci.layout      = s_vk.shadowRecvLayout;
                    cstages[1].module = s_vk.shadowsFrag;
                    qvkCreateGraphicsPipelines(s_vk.device, s_vk.pipelineCache, 1, &cgpci, NULL, &s_vk.shadowRecvPipeline);
                    cgpci.layout      = s_vk.aoBlurLayout;
                    cstages[1].module = s_vk.shadowBlurFrag;
                    qvkCreateGraphicsPipelines(s_vk.device, s_vk.pipelineCache, 1, &cgpci, NULL, &s_vk.shadowBlurPipeline);

                    for (fi = 0; fi < VK_MAX_FRAMES_IN_FLIGHT; fi++) {
                        if (VK_CreateBuffer(sizeof(sofiaShadowUBO_t), VK_BUFFER_USAGE_UNIFORM_BUFFER_BIT,
                                            VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT,
                                            &s_vk.shadowUboBuf[fi], &s_vk.shadowUboMem[fi])) {
                            qvkMapMemory(s_vk.device, s_vk.shadowUboMem[fi], 0, sizeof(sofiaShadowUBO_t), 0, &s_vk.shadowUboMapped[fi]);
                            if (s_vk.shadowUboMapped[fi]) memset(s_vk.shadowUboMapped[fi], 0, sizeof(sofiaShadowUBO_t));
                            {
                                VkDescriptorSetAllocateInfo dsai;
                                memset(&dsai, 0, sizeof(dsai));
                                dsai.sType              = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO;
                                dsai.descriptorPool     = s_vk.descPool;
                                dsai.descriptorSetCount = 1;
                                dsai.pSetLayouts        = &s_vk.shadowRecvDescSetLayout;
                                qvkAllocateDescriptorSets(s_vk.device, &dsai, &s_vk.shadowRecvDescSets[fi]);
                            }
                        }
                    }
                }
            }

            /* FXAA 3.11 (into postLdrRenderPass) */
            bplci.setLayoutCount = 1;
            bplci.pSetLayouts    = &s_vk.descSetLayout;
            bpcr.size = sizeof(sofiaFxaaPC_t);
            qvkCreatePipelineLayout(s_vk.device, &bplci, NULL, &s_vk.fxaaLayout);
            smci.codeSize = sizeof(fxaa_frag_spv);
            smci.pCode    = fxaa_frag_spv;
            qvkCreateShaderModule(s_vk.device, &smci, NULL, &s_vk.fxaaFrag);
            cgpci.layout      = s_vk.fxaaLayout;
            cgpci.renderPass  = s_vk.postLdrRenderPass;
            cstages[1].module = s_vk.fxaaFrag;
            qvkCreateGraphicsPipelines(s_vk.device, s_vk.pipelineCache, 1, &cgpci, NULL, &s_vk.fxaaPipeline);

            /* SMAA 1x (3 sets: uTex0, uTex1, uTex2) */
            {
                VkDescriptorSetLayout smaaSets[3] = { s_vk.descSetLayout, s_vk.descSetLayout, s_vk.descSetLayout };
                bpcr.size              = sizeof(sofiaSmaaPC_t);
                bplci.setLayoutCount   = 3;
                bplci.pSetLayouts      = smaaSets;
                qvkCreatePipelineLayout(s_vk.device, &bplci, NULL, &s_vk.smaaLayout);
            }
            smci.codeSize = sizeof(smaa_edges_frag_spv);
            smci.pCode    = smaa_edges_frag_spv;
            qvkCreateShaderModule(s_vk.device, &smci, NULL, &s_vk.smaaEdgesFrag);
            smci.codeSize = sizeof(smaa_weights_frag_spv);
            smci.pCode    = smaa_weights_frag_spv;
            qvkCreateShaderModule(s_vk.device, &smci, NULL, &s_vk.smaaWeightsFrag);
            smci.codeSize = sizeof(smaa_blend_frag_spv);
            smci.pCode    = smaa_blend_frag_spv;
            qvkCreateShaderModule(s_vk.device, &smci, NULL, &s_vk.smaaBlendFrag);

            cgpci.layout      = s_vk.smaaLayout;
            cgpci.renderPass  = s_vk.smaaEdgesRenderPass;
            cstages[1].module = s_vk.smaaEdgesFrag;
            qvkCreateGraphicsPipelines(s_vk.device, s_vk.pipelineCache, 1, &cgpci, NULL, &s_vk.smaaEdgesPipeline);

            cgpci.renderPass  = s_vk.smaaBlendRenderPass;
            cstages[1].module = s_vk.smaaWeightsFrag;
            qvkCreateGraphicsPipelines(s_vk.device, s_vk.pipelineCache, 1, &cgpci, NULL, &s_vk.smaaWeightsPipeline);

            cgpci.renderPass  = s_vk.postLdrRenderPass;
            cstages[1].module = s_vk.smaaBlendFrag;
            qvkCreateGraphicsPipelines(s_vk.device, s_vk.pipelineCache, 1, &cgpci, NULL, &s_vk.smaaBlendPipeline);

            /* Upload SMAA AreaTex (160x560 RG8) & SearchTex (64x16 R8) */
            {
                VkSamplerCreateInfo sciLut;
                memset(&sciLut, 0, sizeof(sciLut));
                sciLut.sType        = VK_STRUCTURE_TYPE_SAMPLER_CREATE_INFO;
                sciLut.magFilter    = VK_FILTER_LINEAR;
                sciLut.minFilter    = VK_FILTER_LINEAR;
                sciLut.mipmapMode   = VK_SAMPLER_MIPMAP_MODE_NEAREST;
                sciLut.addressModeU = VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE;
                sciLut.addressModeV = VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE;
                sciLut.addressModeW = VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE;
                qvkCreateSampler(s_vk.device, &sciLut, NULL, &s_vk.smaaLutSampler);

                struct {
                    const unsigned char *bytes;
                    uint32_t w, h, bpp;
                    VkFormat fmt;
                    VkImage *img;
                    VkDeviceMemory *mem;
                    VkImageView *view;
                    VkDescriptorSet *set;
                } luts[2] = {
                    { areaTexBytes,   AREATEX_WIDTH,   AREATEX_HEIGHT,   2, VK_FORMAT_R8G8_UNORM, &s_vk.smaaAreaImage,   &s_vk.smaaAreaMemory,   &s_vk.smaaAreaView,   &s_vk.smaaAreaDescSet },
                    { searchTexBytes, SEARCHTEX_WIDTH, SEARCHTEX_HEIGHT, 1, VK_FORMAT_R8_UNORM,   &s_vk.smaaSearchImage, &s_vk.smaaSearchMemory, &s_vk.smaaSearchView, &s_vk.smaaSearchDescSet }
                };
                for (int l = 0; l < 2; l++) {
                    VkImageCreateInfo lici;
                    VkMemoryRequirements lreq;
                    VkMemoryAllocateInfo lmai;
                    VkImageViewCreateInfo livci;
                    VkDescriptorSetAllocateInfo ldsai;
                    VkCommandBufferBeginInfo lcbbi;
                    VkImageMemoryBarrier lbar;
                    VkBufferImageCopy lcopy;
                    VkSubmitInfo lsi;
                    size_t sz = (size_t)luts[l].w * luts[l].h * luts[l].bpp;

                    memset(&lici, 0, sizeof(lici));
                    lici.sType = VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO;
                    lici.imageType = VK_IMAGE_TYPE_2D;
                    lici.format = luts[l].fmt;
                    lici.extent.width = luts[l].w;
                    lici.extent.height = luts[l].h;
                    lici.extent.depth = 1;
                    lici.mipLevels = 1;
                    lici.arrayLayers = 1;
                    lici.samples = VK_SAMPLE_COUNT_1_BIT;
                    lici.tiling = VK_IMAGE_TILING_OPTIMAL;
                    lici.usage = VK_IMAGE_USAGE_TRANSFER_DST_BIT | VK_IMAGE_USAGE_SAMPLED_BIT;
                    lici.initialLayout = VK_IMAGE_LAYOUT_UNDEFINED;
                    qvkCreateImage(s_vk.device, &lici, NULL, luts[l].img);
                    qvkGetImageMemoryRequirements(s_vk.device, *luts[l].img, &lreq);
                    memset(&lmai, 0, sizeof(lmai));
                    lmai.sType = VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO;
                    lmai.allocationSize = lreq.size;
                    lmai.memoryTypeIndex = VK_FindMemoryType(lreq.memoryTypeBits, VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT);
                    qvkAllocateMemory(s_vk.device, &lmai, NULL, luts[l].mem);
                    qvkBindImageMemory(s_vk.device, *luts[l].img, *luts[l].mem, 0);

                    memcpy(s_vk.stagingMapped, luts[l].bytes, sz);
                    qvkResetCommandBuffer(s_vk.uploadCmd, 0);
                    memset(&lcbbi, 0, sizeof(lcbbi));
                    lcbbi.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO;
                    lcbbi.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT;
                    qvkBeginCommandBuffer(s_vk.uploadCmd, &lcbbi);

                    memset(&lbar, 0, sizeof(lbar));
                    lbar.sType = VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER;
                    lbar.oldLayout = VK_IMAGE_LAYOUT_UNDEFINED;
                    lbar.newLayout = VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL;
                    lbar.srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
                    lbar.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
                    lbar.image = *luts[l].img;
                    lbar.subresourceRange.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
                    lbar.subresourceRange.levelCount = 1;
                    lbar.subresourceRange.layerCount = 1;
                    lbar.dstAccessMask = VK_ACCESS_TRANSFER_WRITE_BIT;
                    qvkCmdPipelineBarrier(s_vk.uploadCmd, VK_PIPELINE_STAGE_TOP_OF_PIPE_BIT, VK_PIPELINE_STAGE_TRANSFER_BIT, 0, 0, NULL, 0, NULL, 1, &lbar);

                    memset(&lcopy, 0, sizeof(lcopy));
                    lcopy.imageSubresource.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
                    lcopy.imageSubresource.layerCount = 1;
                    lcopy.imageExtent.width = luts[l].w;
                    lcopy.imageExtent.height = luts[l].h;
                    lcopy.imageExtent.depth = 1;
                    qvkCmdCopyBufferToImage(s_vk.uploadCmd, s_vk.stagingBuf, *luts[l].img, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, 1, &lcopy);

                    lbar.oldLayout = VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL;
                    lbar.newLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;
                    lbar.srcAccessMask = VK_ACCESS_TRANSFER_WRITE_BIT;
                    lbar.dstAccessMask = VK_ACCESS_SHADER_READ_BIT;
                    qvkCmdPipelineBarrier(s_vk.uploadCmd, VK_PIPELINE_STAGE_TRANSFER_BIT, VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT, 0, 0, NULL, 0, NULL, 1, &lbar);
                    qvkEndCommandBuffer(s_vk.uploadCmd);

                    memset(&lsi, 0, sizeof(lsi));
                    lsi.sType = VK_STRUCTURE_TYPE_SUBMIT_INFO;
                    lsi.commandBufferCount = 1;
                    lsi.pCommandBuffers = &s_vk.uploadCmd;
                    qvkQueueSubmit(s_vk.graphicsQueue, 1, &lsi, VK_NULL_HANDLE);
                    qvkQueueWaitIdle(s_vk.graphicsQueue);

                    memset(&livci, 0, sizeof(livci));
                    livci.sType = VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO;
                    livci.image = *luts[l].img;
                    livci.viewType = VK_IMAGE_VIEW_TYPE_2D;
                    livci.format = luts[l].fmt;
                    livci.subresourceRange.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
                    livci.subresourceRange.levelCount = 1;
                    livci.subresourceRange.layerCount = 1;
                    qvkCreateImageView(s_vk.device, &livci, NULL, luts[l].view);

                    memset(&ldsai, 0, sizeof(ldsai));
                    ldsai.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO;
                    ldsai.descriptorPool = s_vk.descPool;
                    ldsai.descriptorSetCount = 1;
                    ldsai.pSetLayouts = &s_vk.descSetLayout;
                    if (qvkAllocateDescriptorSets(s_vk.device, &ldsai, luts[l].set) == VK_SUCCESS) {
                        VkDescriptorImageInfo ldii;
                        VkWriteDescriptorSet lwds;
                        ldii.sampler = s_vk.smaaLutSampler;
                        ldii.imageView = *luts[l].view;
                        ldii.imageLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;
                        memset(&lwds, 0, sizeof(lwds));
                        lwds.sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET;
                        lwds.dstSet = *luts[l].set;
                        lwds.dstBinding = 0;
                        lwds.descriptorCount = 1;
                        lwds.descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER;
                        lwds.pImageInfo = &ldii;
                        qvkUpdateDescriptorSets(s_vk.device, 1, &lwds, 0, NULL);
                    }
                }
            }
        }
    }

    VK_CreateSceneTargets();

    /* Populate glConfig while keeping ABI untouched */
    Com_sprintf(glConfig.vendor_string, sizeof(glConfig.vendor_string), "Vulkan (0x%04X)", s_vk.physProps.vendorID);
    Q_strncpyz(glConfig.renderer_string, s_vk.physProps.deviceName, sizeof(glConfig.renderer_string));
    Com_sprintf(glConfig.version_string, sizeof(glConfig.version_string), "Vulkan %u.%u.%u",
                VK_VERSION_MAJOR(s_vk.physProps.apiVersion),
                VK_VERSION_MINOR(s_vk.physProps.apiVersion),
                VK_VERSION_PATCH(s_vk.physProps.apiVersion));
    Q_strncpyz(glConfig.extensions_string, "VK_KHR_swapchain", sizeof(glConfig.extensions_string));
    glConfig.maxTextureSize      = (int)s_vk.physProps.limits.maxImageDimension2D;
    glConfig.numTextureUnits     = 2;
    glConfig.colorBits           = 24;
    glConfig.depthBits           = (s_vk.depthFormat == VK_FORMAT_D24_UNORM_S8_UINT) ? 24 : 32;
    glConfig.stencilBits         = (s_vk.depthFormat == VK_FORMAT_D32_SFLOAT) ? 0 : 8;
    ri.Printf(PRINT_ALL, "Vulkan: depth format %s (Reversed-Z)\n",
        (s_vk.depthFormat == VK_FORMAT_D32_SFLOAT_S8_UINT) ? "D32_SFLOAT_S8_UINT" :
        (s_vk.depthFormat == VK_FORMAT_D32_SFLOAT) ? "D32_SFLOAT" : "D24_UNORM_S8_UINT");
    glConfig.textureCompression  = TC_NONE;
    glConfig.driverType          = GLDRV_ICD;
    glConfig.hardwareType        = GLHW_GENERIC;
    glConfig.deviceSupportsGamma = qfalse;

    s_vk.initialized = qtrue;
    VK_SofiaTonemap_Init();
    VK_SofiaImgui_Init(
        SDL_window,
        s_vk.getInstanceProcAddr,
        s_vk.instance,
        s_vk.physDevice,
        s_vk.device,
        s_vk.graphicsFamily,
        s_vk.graphicsQueue,
        s_vk.renderPass,
        s_vk.swapImageCount,
        s_vk.pipelineCache
    );
    return qtrue;
}

void VK_Shutdown(void) {
    int i;

    if (s_vk.device) {
        qvkDeviceWaitIdle(s_vk.device);
    }
    VK_SofiaImgui_Shutdown();

    VK_DestroyAllTextures();

    for (i = 0; i < s_vk.numPipelines; i++) {
        if (s_vk.pipelines[i].pipeline) {
            qvkDestroyPipeline(s_vk.device, s_vk.pipelines[i].pipeline, NULL);
        }
    }
    s_vk.numPipelines = 0;

    for (i = 0; i < s_vk.numPipelines3D; i++) {
        if (s_vk.pipelines3D[i].pipeline) {
            qvkDestroyPipeline(s_vk.device, s_vk.pipelines3D[i].pipeline, NULL);
        }
    }
    s_vk.numPipelines3D = 0;

    for (i = 0; i < VK_MAX_FRAMES_IN_FLIGHT; i++) {
        vkFrameSync_t *f = &s_vk.frames[i];
        if (f->vbMapped && f->vbMem) qvkUnmapMemory(s_vk.device, f->vbMem);
        if (f->ibMapped && f->ibMem) qvkUnmapMemory(s_vk.device, f->ibMem);
        if (f->vb) qvkDestroyBuffer(s_vk.device, f->vb, NULL);
        if (f->vbMem) qvkFreeMemory(s_vk.device, f->vbMem, NULL);
        if (f->ib) qvkDestroyBuffer(s_vk.device, f->ib, NULL);
        if (f->ibMem) qvkFreeMemory(s_vk.device, f->ibMem, NULL);
        if (f->imageAvailable) qvkDestroySemaphore(s_vk.device, f->imageAvailable, NULL);
        if (f->renderFinished) qvkDestroySemaphore(s_vk.device, f->renderFinished, NULL);
        if (f->inFlight) qvkDestroyFence(s_vk.device, f->inFlight, NULL);
        if (f->queryPool) qvkDestroyQueryPool(s_vk.device, f->queryPool, NULL);
    }

    if (s_vk.stagingMapped && s_vk.stagingMem) qvkUnmapMemory(s_vk.device, s_vk.stagingMem);
    if (s_vk.stagingBuf) qvkDestroyBuffer(s_vk.device, s_vk.stagingBuf, NULL);
    if (s_vk.stagingMem) qvkFreeMemory(s_vk.device, s_vk.stagingMem, NULL);

    VK_DestroySwapchainObjects();

    if (s_vk.renderPass) qvkDestroyRenderPass(s_vk.device, s_vk.renderPass, NULL);
    if (s_vk.smaaBlendPipeline) qvkDestroyPipeline(s_vk.device, s_vk.smaaBlendPipeline, NULL);
    if (s_vk.smaaWeightsPipeline) qvkDestroyPipeline(s_vk.device, s_vk.smaaWeightsPipeline, NULL);
    if (s_vk.smaaEdgesPipeline) qvkDestroyPipeline(s_vk.device, s_vk.smaaEdgesPipeline, NULL);
    if (s_vk.smaaBlendFrag) qvkDestroyShaderModule(s_vk.device, s_vk.smaaBlendFrag, NULL);
    if (s_vk.smaaWeightsFrag) qvkDestroyShaderModule(s_vk.device, s_vk.smaaWeightsFrag, NULL);
    if (s_vk.smaaEdgesFrag) qvkDestroyShaderModule(s_vk.device, s_vk.smaaEdgesFrag, NULL);
    if (s_vk.smaaLayout) qvkDestroyPipelineLayout(s_vk.device, s_vk.smaaLayout, NULL);
    if (s_vk.fxaaPipeline) qvkDestroyPipeline(s_vk.device, s_vk.fxaaPipeline, NULL);
    if (s_vk.fxaaFrag) qvkDestroyShaderModule(s_vk.device, s_vk.fxaaFrag, NULL);
    if (s_vk.fxaaLayout) qvkDestroyPipelineLayout(s_vk.device, s_vk.fxaaLayout, NULL);
    if (s_vk.casPipeline) qvkDestroyPipeline(s_vk.device, s_vk.casPipeline, NULL);
    if (s_vk.casFrag) qvkDestroyShaderModule(s_vk.device, s_vk.casFrag, NULL);
    if (s_vk.casLayout) qvkDestroyPipelineLayout(s_vk.device, s_vk.casLayout, NULL);
    if (s_vk.compositeOffscreenPipeline) qvkDestroyPipeline(s_vk.device, s_vk.compositeOffscreenPipeline, NULL);
    if (s_vk.smaaBlendRenderPass) qvkDestroyRenderPass(s_vk.device, s_vk.smaaBlendRenderPass, NULL);
    if (s_vk.smaaEdgesRenderPass) qvkDestroyRenderPass(s_vk.device, s_vk.smaaEdgesRenderPass, NULL);
    if (s_vk.postLdrRenderPass) qvkDestroyRenderPass(s_vk.device, s_vk.postLdrRenderPass, NULL);
    if (s_vk.smaaAreaView) qvkDestroyImageView(s_vk.device, s_vk.smaaAreaView, NULL);
    if (s_vk.smaaAreaImage) qvkDestroyImage(s_vk.device, s_vk.smaaAreaImage, NULL);
    if (s_vk.smaaAreaMemory) qvkFreeMemory(s_vk.device, s_vk.smaaAreaMemory, NULL);
    if (s_vk.smaaSearchView) qvkDestroyImageView(s_vk.device, s_vk.smaaSearchView, NULL);
    if (s_vk.shadowBlurPipeline) qvkDestroyPipeline(s_vk.device, s_vk.shadowBlurPipeline, NULL);
    if (s_vk.shadowRecvPipeline) qvkDestroyPipeline(s_vk.device, s_vk.shadowRecvPipeline, NULL);
    if (s_vk.shadowCasterPipeline) qvkDestroyPipeline(s_vk.device, s_vk.shadowCasterPipeline, NULL);
    if (s_vk.shadowBlurFrag) qvkDestroyShaderModule(s_vk.device, s_vk.shadowBlurFrag, NULL);
    if (s_vk.shadowsFrag) qvkDestroyShaderModule(s_vk.device, s_vk.shadowsFrag, NULL);
    if (s_vk.shadowCasterVert) qvkDestroyShaderModule(s_vk.device, s_vk.shadowCasterVert, NULL);
    if (s_vk.shadowRecvLayout) qvkDestroyPipelineLayout(s_vk.device, s_vk.shadowRecvLayout, NULL);
    if (s_vk.shadowCasterLayout) qvkDestroyPipelineLayout(s_vk.device, s_vk.shadowCasterLayout, NULL);
    for (int fi = 0; fi < VK_MAX_FRAMES_IN_FLIGHT; fi++) {
        if (s_vk.shadowRecvDescSets[fi] && s_vk.descPool) qvkFreeDescriptorSets(s_vk.device, s_vk.descPool, 1, &s_vk.shadowRecvDescSets[fi]);
        if (s_vk.shadowUboMapped[fi] && s_vk.shadowUboMem[fi]) qvkUnmapMemory(s_vk.device, s_vk.shadowUboMem[fi]);
        if (s_vk.shadowUboBuf[fi]) qvkDestroyBuffer(s_vk.device, s_vk.shadowUboBuf[fi], NULL);
        if (s_vk.shadowUboMem[fi]) qvkFreeMemory(s_vk.device, s_vk.shadowUboMem[fi], NULL);
    }
    if (s_vk.shadowRecvDescSetLayout) qvkDestroyDescriptorSetLayout(s_vk.device, s_vk.shadowRecvDescSetLayout, NULL);
    if (s_vk.shadowDepthRenderPass) qvkDestroyRenderPass(s_vk.device, s_vk.shadowDepthRenderPass, NULL);
    if (s_vk.shadowClampSampler) qvkDestroySampler(s_vk.device, s_vk.shadowClampSampler, NULL);
    if (s_vk.atlasFB) qvkDestroyFramebuffer(s_vk.device, s_vk.atlasFB, NULL);
    if (s_vk.atlasView) qvkDestroyImageView(s_vk.device, s_vk.atlasView, NULL);
    if (s_vk.atlasImage) qvkDestroyImage(s_vk.device, s_vk.atlasImage, NULL);
    if (s_vk.atlasMem) qvkFreeMemory(s_vk.device, s_vk.atlasMem, NULL);
    for (int c = 0; c < 3; c++) {
        if (s_vk.csmFBs[c]) qvkDestroyFramebuffer(s_vk.device, s_vk.csmFBs[c], NULL);
        if (s_vk.csmLayerViews[c]) qvkDestroyImageView(s_vk.device, s_vk.csmLayerViews[c], NULL);
    }
    if (s_vk.csmArrayView) qvkDestroyImageView(s_vk.device, s_vk.csmArrayView, NULL);
    if (s_vk.csmImage) qvkDestroyImage(s_vk.device, s_vk.csmImage, NULL);
    if (s_vk.csmMem) qvkFreeMemory(s_vk.device, s_vk.csmMem, NULL);
    if (s_vk.godrayBlurPipeline) qvkDestroyPipeline(s_vk.device, s_vk.godrayBlurPipeline, NULL);
    if (s_vk.godrayOccPipeline) qvkDestroyPipeline(s_vk.device, s_vk.godrayOccPipeline, NULL);
    if (s_vk.godrayBlurFrag) qvkDestroyShaderModule(s_vk.device, s_vk.godrayBlurFrag, NULL);
    if (s_vk.godrayOccFrag) qvkDestroyShaderModule(s_vk.device, s_vk.godrayOccFrag, NULL);
    if (s_vk.godrayBlurLayout) qvkDestroyPipelineLayout(s_vk.device, s_vk.godrayBlurLayout, NULL);
    if (s_vk.godrayOccLayout) qvkDestroyPipelineLayout(s_vk.device, s_vk.godrayOccLayout, NULL);
    for (int fi = 0; fi < VK_MAX_FRAMES_IN_FLIGHT; fi++) {
        if (s_vk.atmoDescSets[fi] && s_vk.descPool) qvkFreeDescriptorSets(s_vk.device, s_vk.descPool, 1, &s_vk.atmoDescSets[fi]);
        if (s_vk.atmoUboMapped[fi] && s_vk.atmoUboMem[fi]) qvkUnmapMemory(s_vk.device, s_vk.atmoUboMem[fi]);
        if (s_vk.atmoUboBuf[fi]) qvkDestroyBuffer(s_vk.device, s_vk.atmoUboBuf[fi], NULL);
        if (s_vk.atmoUboMem[fi]) qvkFreeMemory(s_vk.device, s_vk.atmoUboMem[fi], NULL);
    }
    if (s_vk.atmoDescSetLayout) qvkDestroyDescriptorSetLayout(s_vk.device, s_vk.atmoDescSetLayout, NULL);
    if (s_vk.fsrEasuPipeline) qvkDestroyPipeline(s_vk.device, s_vk.fsrEasuPipeline, NULL);
    if (s_vk.fsrEasuFrag) qvkDestroyShaderModule(s_vk.device, s_vk.fsrEasuFrag, NULL);
    if (s_vk.fsrEasuLayout) qvkDestroyPipelineLayout(s_vk.device, s_vk.fsrEasuLayout, NULL);
    if (s_vk.ssgiBlurPipeline) qvkDestroyPipeline(s_vk.device, s_vk.ssgiBlurPipeline, NULL);
    if (s_vk.aoGtaoSsgiPipeline) qvkDestroyPipeline(s_vk.device, s_vk.aoGtaoSsgiPipeline, NULL);
    if (s_vk.sceneMipDownPipeline) qvkDestroyPipeline(s_vk.device, s_vk.sceneMipDownPipeline, NULL);
    if (s_vk.sceneMip0Pipeline) qvkDestroyPipeline(s_vk.device, s_vk.sceneMip0Pipeline, NULL);
    if (s_vk.ssgiBlurFrag) qvkDestroyShaderModule(s_vk.device, s_vk.ssgiBlurFrag, NULL);
    if (s_vk.aoGtaoSsgiFrag) qvkDestroyShaderModule(s_vk.device, s_vk.aoGtaoSsgiFrag, NULL);
    if (s_vk.sceneMipDownFrag) qvkDestroyShaderModule(s_vk.device, s_vk.sceneMipDownFrag, NULL);
    if (s_vk.sceneMip0Frag) qvkDestroyShaderModule(s_vk.device, s_vk.sceneMip0Frag, NULL);
    if (s_vk.ssgiBlurLayout) qvkDestroyPipelineLayout(s_vk.device, s_vk.ssgiBlurLayout, NULL);
    if (s_vk.aoSsgiLayout) qvkDestroyPipelineLayout(s_vk.device, s_vk.aoSsgiLayout, NULL);
    if (s_vk.sceneMipLayout) qvkDestroyPipelineLayout(s_vk.device, s_vk.sceneMipLayout, NULL);
    if (s_vk.aoSsgiRenderPass) qvkDestroyRenderPass(s_vk.device, s_vk.aoSsgiRenderPass, NULL);
    if (s_vk.ssgiPyramidSampler) qvkDestroySampler(s_vk.device, s_vk.ssgiPyramidSampler, NULL);
    if (s_vk.autoExpAdaptPipeline) qvkDestroyPipeline(s_vk.device, s_vk.autoExpAdaptPipeline, NULL);
    if (s_vk.autoExpHistPipeline) qvkDestroyPipeline(s_vk.device, s_vk.autoExpHistPipeline, NULL);
    if (s_vk.autoExpAdaptComp) qvkDestroyShaderModule(s_vk.device, s_vk.autoExpAdaptComp, NULL);
    if (s_vk.autoExpHistComp) qvkDestroyShaderModule(s_vk.device, s_vk.autoExpHistComp, NULL);
    if (s_vk.autoExpAdaptLayout) qvkDestroyPipelineLayout(s_vk.device, s_vk.autoExpAdaptLayout, NULL);
    if (s_vk.autoExpHistLayout) qvkDestroyPipelineLayout(s_vk.device, s_vk.autoExpHistLayout, NULL);
    if (s_vk.autoExpDescSet && s_vk.descPool) qvkFreeDescriptorSets(s_vk.device, s_vk.descPool, 1, &s_vk.autoExpDescSet);
    if (s_vk.autoExpBuf) qvkDestroyBuffer(s_vk.device, s_vk.autoExpBuf, NULL);
    if (s_vk.autoExpMem) qvkFreeMemory(s_vk.device, s_vk.autoExpMem, NULL);
    if (s_vk.ssboDescSetLayout) qvkDestroyDescriptorSetLayout(s_vk.device, s_vk.ssboDescSetLayout, NULL);
    if (s_vk.aoBlurPipeline) qvkDestroyPipeline(s_vk.device, s_vk.aoBlurPipeline, NULL);
    if (s_vk.aoCompositePipeline) { qvkDestroyPipeline(s_vk.device, s_vk.aoCompositePipeline, NULL); s_vk.aoCompositePipeline = VK_NULL_HANDLE; }
    if (s_vk.aoCompositeLayout) { qvkDestroyPipelineLayout(s_vk.device, s_vk.aoCompositeLayout, NULL); s_vk.aoCompositeLayout = VK_NULL_HANDLE; }
    if (s_vk.aoCompositeFrag) { qvkDestroyShaderModule(s_vk.device, s_vk.aoCompositeFrag, NULL); s_vk.aoCompositeFrag = VK_NULL_HANDLE; }
    if (s_vk.aoSsaoPipeline) qvkDestroyPipeline(s_vk.device, s_vk.aoSsaoPipeline, NULL);
    if (s_vk.aoGtaoPipeline) qvkDestroyPipeline(s_vk.device, s_vk.aoGtaoPipeline, NULL);
    if (s_vk.aoBlurFrag) qvkDestroyShaderModule(s_vk.device, s_vk.aoBlurFrag, NULL);
    if (s_vk.aoSsaoFrag) qvkDestroyShaderModule(s_vk.device, s_vk.aoSsaoFrag, NULL);
    if (s_vk.aoGtaoFrag) qvkDestroyShaderModule(s_vk.device, s_vk.aoGtaoFrag, NULL);
    if (s_vk.aoBlurLayout) qvkDestroyPipelineLayout(s_vk.device, s_vk.aoBlurLayout, NULL);
    if (s_vk.aoLayout) qvkDestroyPipelineLayout(s_vk.device, s_vk.aoLayout, NULL);
    if (s_vk.aoRenderPass) qvkDestroyRenderPass(s_vk.device, s_vk.aoRenderPass, NULL);
    if (s_vk.smaaSearchImage) qvkDestroyImage(s_vk.device, s_vk.smaaSearchImage, NULL);
    if (s_vk.smaaSearchMemory) qvkFreeMemory(s_vk.device, s_vk.smaaSearchMemory, NULL);
    if (s_vk.smaaLutSampler) qvkDestroySampler(s_vk.device, s_vk.smaaLutSampler, NULL);
    if (s_vk.bloomUpsamplePipeline) qvkDestroyPipeline(s_vk.device, s_vk.bloomUpsamplePipeline, NULL);
    if (s_vk.bloomDownsamplePipeline) qvkDestroyPipeline(s_vk.device, s_vk.bloomDownsamplePipeline, NULL);
    if (s_vk.bloomPrefilterPipeline) qvkDestroyPipeline(s_vk.device, s_vk.bloomPrefilterPipeline, NULL);
    if (s_vk.bloomUpsampleFrag) qvkDestroyShaderModule(s_vk.device, s_vk.bloomUpsampleFrag, NULL);
    if (s_vk.bloomDownsampleFrag) qvkDestroyShaderModule(s_vk.device, s_vk.bloomDownsampleFrag, NULL);
    if (s_vk.bloomPrefilterFrag) qvkDestroyShaderModule(s_vk.device, s_vk.bloomPrefilterFrag, NULL);
    if (s_vk.bloomLayout) qvkDestroyPipelineLayout(s_vk.device, s_vk.bloomLayout, NULL);
    if (s_vk.bloomUpRenderPass) qvkDestroyRenderPass(s_vk.device, s_vk.bloomUpRenderPass, NULL);
    if (s_vk.bloomDownRenderPass) qvkDestroyRenderPass(s_vk.device, s_vk.bloomDownRenderPass, NULL);
    if (s_vk.compositePipeline) qvkDestroyPipeline(s_vk.device, s_vk.compositePipeline, NULL);
    if (s_vk.compositeVert) qvkDestroyShaderModule(s_vk.device, s_vk.compositeVert, NULL);
    if (s_vk.compositeFrag) qvkDestroyShaderModule(s_vk.device, s_vk.compositeFrag, NULL);
    if (s_vk.compositeLayout) qvkDestroyPipelineLayout(s_vk.device, s_vk.compositeLayout, NULL);
    if (s_vk.pipelineCache) {
        if (s_vk.pipelineCacheDirty && s_vk.pipelineCachePath[0]) {
            size_t dataSize = 0;
            if (qvkGetPipelineCacheData(s_vk.device, s_vk.pipelineCache, &dataSize, NULL) == VK_SUCCESS && dataSize > 0) {
                uint8_t *blob = (uint8_t *)malloc(dataSize);
                if (blob && qvkGetPipelineCacheData(s_vk.device, s_vk.pipelineCache, &dataSize, blob) == VK_SUCCESS) {
                    vkPipelineCacheHeader_t hdr;
                    char tmpPath[MAX_OSPATH];
                    FILE *fp;
                    VK_BuildPipelineCacheHeader(&hdr, s_vk.physProps.vendorID, s_vk.physProps.deviceID,
                                                s_vk.physProps.pipelineCacheUUID, blob, dataSize);
                    Com_sprintf(tmpPath, sizeof(tmpPath), "%s.tmp", s_vk.pipelineCachePath);
                    fp = fopen(tmpPath, "wb");
                    if (fp) {
                        fwrite(&hdr, 1, sizeof(hdr), fp);
                        fwrite(blob, 1, dataSize, fp);
                        fclose(fp);
                        rename(tmpPath, s_vk.pipelineCachePath);
                    }
                }
                if (blob) free(blob);
            }
        }
        qvkDestroyPipelineCache(s_vk.device, s_vk.pipelineCache, NULL);
    }
    if (s_vk.frag2D) qvkDestroyShaderModule(s_vk.device, s_vk.frag2D, NULL);
    if (s_vk.pipelineLayout) qvkDestroyPipelineLayout(s_vk.device, s_vk.pipelineLayout, NULL);
    if (s_vk.vert3D) qvkDestroyShaderModule(s_vk.device, s_vk.vert3D, NULL);
    if (s_vk.frag3D) qvkDestroyShaderModule(s_vk.device, s_vk.frag3D, NULL);
    if (s_vk.pipelineLayout3D) qvkDestroyPipelineLayout(s_vk.device, s_vk.pipelineLayout3D, NULL);
    if (s_vk.depthResolveFrag) qvkDestroyShaderModule(s_vk.device, s_vk.depthResolveFrag, NULL);
    if (s_vk.depthResolveMsFrag) qvkDestroyShaderModule(s_vk.device, s_vk.depthResolveMsFrag, NULL);
    if (s_vk.depthResolveLayout) qvkDestroyPipelineLayout(s_vk.device, s_vk.depthResolveLayout, NULL);
    if (s_vk.descPool) qvkDestroyDescriptorPool(s_vk.device, s_vk.descPool, NULL);
    if (s_vk.descSetLayout) qvkDestroyDescriptorSetLayout(s_vk.device, s_vk.descSetLayout, NULL);
    if (s_vk.cmdPool) qvkDestroyCommandPool(s_vk.device, s_vk.cmdPool, NULL);
    if (s_vk.device) qvkDestroyDevice(s_vk.device, NULL);
    if (s_vk.surface && s_vk.instance) qvkDestroySurfaceKHR(s_vk.instance, s_vk.surface, NULL);
    if (s_vk.instance) qvkDestroyInstance(s_vk.instance, NULL);

    memset(&s_vk, 0, sizeof(s_vk));
}

static float VK_GetCompositeInvGamma(void) {
    float g = (r_gamma && r_gamma->value > 0.1f) ? r_gamma->value : 1.0f;
    if (g < 0.5f) g = 0.5f;
    if (g > 3.0f) g = 3.0f;
    return 1.0f / g;
}

static void VK_GpuTimerBegin(vkFrameSync_t *f, vkGpuPass_t pass) {
    if (f && f->queryPool && pass >= 0 && pass < VK_GPU_PASS_COUNT) {
        qvkCmdWriteTimestamp(f->cmd, VK_PIPELINE_STAGE_TOP_OF_PIPE_BIT, f->queryPool, (uint32_t)pass * 2u);
    }
}

static void VK_GpuTimerEnd(vkFrameSync_t *f, vkGpuPass_t pass) {
    if (f && f->queryPool && pass >= 0 && pass < VK_GPU_PASS_COUNT) {
        qvkCmdWriteTimestamp(f->cmd, VK_PIPELINE_STAGE_BOTTOM_OF_PIPE_BIT, f->queryPool, (uint32_t)pass * 2u + 1u);
        f->passWrittenMask |= (1u << (uint32_t)pass);
    }
}

static void VK_EnsureScenePass(void) {
    vkFrameSync_t *f;
    VkRenderPassBeginInfo rpbi;
    VkClearValue clearVals[2];

    if (!s_vk.frameActive || s_vk.inScenePass || s_vk.inSwapPass) {
        return;
    }

    f = &s_vk.frames[s_vk.frameIndex];
    VK_GpuTimerBegin(f, VK_GPU_PASS_SCENE_3D);

    memset(clearVals, 0, sizeof(clearVals));
    clearVals[0].color.float32[3]     = 1.0f;
    clearVals[1].depthStencil.depth   = 0.0f;
    clearVals[1].depthStencil.stencil = 0;

    memset(&rpbi, 0, sizeof(rpbi));
    rpbi.sType             = VK_STRUCTURE_TYPE_RENDER_PASS_BEGIN_INFO;
    rpbi.renderPass        = s_vk.sceneRenderPass;
    rpbi.framebuffer       = s_vk.sceneFramebuffer;
    rpbi.renderArea.extent = s_vk.sceneExtent;
    rpbi.clearValueCount   = 2;
    rpbi.pClearValues      = clearVals;

    qvkCmdBeginRenderPass(f->cmd, &rpbi, VK_SUBPASS_CONTENTS_INLINE);
    s_vk.inScenePass = qtrue;
    s_vk.sceneDrawnThisFrame = qtrue;
}

static qboolean VK_RecordAutoExposurePasses(VkCommandBuffer cmd) {
    uint32_t nowMs;
    float dt;
    sofiaAutoExpPC_t aepc;
    VkDescriptorSet histSets[2];
    VkBufferMemoryBarrier bmb;
    uint32_t gx, gy;

    if (!s_vk.sceneDrawnThisFrame || !s_vk.autoExpHistPipeline || !s_vk.autoExpAdaptPipeline ||
        !s_vk.autoExpDescSet || !s_vk.sceneDescSet || !s_vk.autoExpBuf) {
        return qfalse;
    }

    nowMs = (uint32_t)ri.Milliseconds();
    dt = (s_vk.lastFrameTimeMs > 0u && nowMs >= s_vk.lastFrameTimeMs)
             ? ((float)(nowMs - s_vk.lastFrameTimeMs) * 0.001f)
             : 0.016f;
    s_vk.lastFrameTimeMs = nowMs;

    if (!VK_SofiaTonemap_GetAutoExposureParams(dt, &aepc)) {
        return qfalse;
    }

    aepc.srcWidth  = s_vk.sceneExtent.width;
    aepc.srcHeight = s_vk.sceneExtent.height;

    histSets[0] = s_vk.sceneDescSet;
    histSets[1] = s_vk.autoExpDescSet;

    gx = ((aepc.srcWidth + 1u) / 2u + 15u) / 16u;
    gy = ((aepc.srcHeight + 1u) / 2u + 15u) / 16u;
    if (gx == 0u) gx = 1u;
    if (gy == 0u) gy = 1u;

    /* Pass 1: Log-luminance histogram */
    qvkCmdBindPipeline(cmd, VK_PIPELINE_BIND_POINT_COMPUTE, s_vk.autoExpHistPipeline);
    qvkCmdPushConstants(cmd, s_vk.autoExpHistLayout, VK_SHADER_STAGE_COMPUTE_BIT, 0, sizeof(aepc), &aepc);
    qvkCmdBindDescriptorSets(cmd, VK_PIPELINE_BIND_POINT_COMPUTE, s_vk.autoExpHistLayout, 0, 2, histSets, 0, NULL);
    qvkCmdDispatch(cmd, gx, gy, 1u);

    memset(&bmb, 0, sizeof(bmb));
    bmb.sType               = VK_STRUCTURE_TYPE_BUFFER_MEMORY_BARRIER;
    bmb.srcAccessMask       = VK_ACCESS_SHADER_WRITE_BIT;
    bmb.dstAccessMask       = VK_ACCESS_SHADER_READ_BIT | VK_ACCESS_SHADER_WRITE_BIT;
    bmb.srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
    bmb.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
    bmb.buffer              = s_vk.autoExpBuf;
    bmb.offset              = 0;
    bmb.size                = VK_WHOLE_SIZE;
    qvkCmdPipelineBarrier(cmd, VK_PIPELINE_STAGE_COMPUTE_SHADER_BIT,
                          VK_PIPELINE_STAGE_COMPUTE_SHADER_BIT, 0, 0, NULL, 1, &bmb, 0, NULL);

    /* Pass 2: Percentile-trimmed average & temporal adaptation */
    qvkCmdBindPipeline(cmd, VK_PIPELINE_BIND_POINT_COMPUTE, s_vk.autoExpAdaptPipeline);
    qvkCmdPushConstants(cmd, s_vk.autoExpAdaptLayout, VK_SHADER_STAGE_COMPUTE_BIT, 0, sizeof(aepc), &aepc);
    qvkCmdBindDescriptorSets(cmd, VK_PIPELINE_BIND_POINT_COMPUTE, s_vk.autoExpAdaptLayout, 0, 1, &s_vk.autoExpDescSet, 0, NULL);
    qvkCmdDispatch(cmd, 1u, 1u, 1u);

    bmb.srcAccessMask = VK_ACCESS_SHADER_WRITE_BIT;
    bmb.dstAccessMask = VK_ACCESS_SHADER_READ_BIT;
    qvkCmdPipelineBarrier(cmd, VK_PIPELINE_STAGE_COMPUTE_SHADER_BIT,
                          VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT, 0, 0, NULL, 1, &bmb, 0, NULL);
    return qtrue;
}

static qboolean VK_RecordAoPasses(VkCommandBuffer cmd, VkDescriptorSet sceneSrcSet, VkDescriptorSet *outAoSet, VkDescriptorSet *outGiSet) {
    uint32_t aoMode = SOFIA_AO_OFF;
    qboolean halfRes = qtrue;
    sofiaAoPC_t aoPC;
    sofiaAoBlurPC_t blurPC;
    sofiaSceneMipPC_t mipPC;
    sofiaSsgiBlurPC_t giBlurPC;
    qboolean hqBlur = qtrue;
    qboolean doSsgi = qfalse;
    int resIdx;
    VkPipeline aoPipe;
    VkDescriptorSet depthSet;
    uint32_t aoFlags;
    VkImageAspectFlags aspectMask;
    VkImageMemoryBarrier barrier;
    VkRenderPassBeginInfo rpbi;
    VkViewport vp;
    VkRect2D sc;

    if (outAoSet) *outAoSet = VK_NULL_HANDLE;
    if (outGiSet) *outGiSet = VK_NULL_HANDLE;

    if (!s_vk.sceneDrawnThisFrame || !s_vk.depthImage || !s_vk.depthSampleDescSet ||
        !s_vk.aoGtaoPipeline || !s_vk.aoSsaoPipeline || !s_vk.aoBlurPipeline) {
        return qfalse;
    }
    if (!VK_SofiaTonemap_GetAoParams(&aoMode, &halfRes, &aoPC, &blurPC)) {
        return qfalse;
    }
    resIdx = halfRes ? 1 : 0;
    if (!s_vk.aoFBs[resIdx][0] || !s_vk.aoFBs[resIdx][1] ||
        !s_vk.aoDescSets[resIdx][0] || !s_vk.aoDescSets[resIdx][1]) {
        return qfalse;
    }

    if (aoMode == SOFIA_AO_GTAO_SSGI &&
        s_vk.aoGtaoSsgiPipeline && s_vk.aoSsgiFBs[resIdx] && s_vk.ssgiPyramidDescSet &&
        s_vk.sceneMip0Pipeline && s_vk.sceneMipDownPipeline && s_vk.ssgiBlurPipeline &&
        s_vk.giFBs[resIdx][0] && s_vk.giFBs[resIdx][1] &&
        VK_SofiaTonemap_GetSsgiParams(&mipPC, &giBlurPC, &hqBlur)) {
        int m;
        for (m = 0; m < VK_SSGI_MIPS; m++) {
            VkViewport mvp;
            VkRect2D msc;
            VkDescriptorSet srcSet = (m == 0) ? (sceneSrcSet ? sceneSrcSet : s_vk.sceneDescSet) : s_vk.ssgiMipDescSets[m - 1];
            VkExtent2D srcExt      = (m == 0) ? s_vk.sceneExtent  : s_vk.ssgiMipExtents[m - 1];
            if (!srcSet || !s_vk.ssgiMipFBs[m]) break;
            mipPC.invSrcSize[0] = 1.0f / (float)(srcExt.width > 0 ? srcExt.width : 1);
            mipPC.invSrcSize[1] = 1.0f / (float)(srcExt.height > 0 ? srcExt.height : 1);

            memset(&rpbi, 0, sizeof(rpbi));
            rpbi.sType             = VK_STRUCTURE_TYPE_RENDER_PASS_BEGIN_INFO;
            rpbi.renderPass        = s_vk.bloomDownRenderPass;
            rpbi.framebuffer       = s_vk.ssgiMipFBs[m];
            rpbi.renderArea.extent = s_vk.ssgiMipExtents[m];
            qvkCmdBeginRenderPass(cmd, &rpbi, VK_SUBPASS_CONTENTS_INLINE);
            mvp.x = 0.0f; mvp.y = 0.0f;
            mvp.width = (float)s_vk.ssgiMipExtents[m].width;
            mvp.height = (float)s_vk.ssgiMipExtents[m].height;
            mvp.minDepth = 0.0f; mvp.maxDepth = 1.0f;
            msc.offset.x = 0; msc.offset.y = 0; msc.extent = s_vk.ssgiMipExtents[m];
            qvkCmdBindPipeline(cmd, VK_PIPELINE_BIND_POINT_GRAPHICS,
                               (m == 0) ? s_vk.sceneMip0Pipeline : s_vk.sceneMipDownPipeline);
            qvkCmdSetViewport(cmd, 0, 1, &mvp);
            qvkCmdSetScissor(cmd, 0, 1, &msc);
            qvkCmdPushConstants(cmd, s_vk.sceneMipLayout, VK_SHADER_STAGE_FRAGMENT_BIT, 0, sizeof(mipPC), &mipPC);
            qvkCmdBindDescriptorSets(cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, s_vk.sceneMipLayout, 0, 1, &srcSet, 0, NULL);
            qvkCmdDraw(cmd, 3, 1, 0, 0);
            qvkCmdEndRenderPass(cmd);
        }
        doSsgi = qtrue;
    }

    aspectMask = (s_vk.depthFormat == VK_FORMAT_D24_UNORM_S8_UINT || s_vk.depthFormat == VK_FORMAT_D32_SFLOAT_S8_UINT)
                     ? (VK_IMAGE_ASPECT_DEPTH_BIT | VK_IMAGE_ASPECT_STENCIL_BIT)
                     : VK_IMAGE_ASPECT_DEPTH_BIT;

    /* Transition scene depth to SHADER_READ_ONLY_OPTIMAL */
    memset(&barrier, 0, sizeof(barrier));
    barrier.sType                       = VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER;
    barrier.srcAccessMask               = VK_ACCESS_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT;
    barrier.dstAccessMask               = VK_ACCESS_SHADER_READ_BIT;
    barrier.oldLayout                   = VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL;
    barrier.newLayout                   = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;
    barrier.srcQueueFamilyIndex         = VK_QUEUE_FAMILY_IGNORED;
    barrier.dstQueueFamilyIndex         = VK_QUEUE_FAMILY_IGNORED;
    barrier.image                       = s_vk.depthImage;
    barrier.subresourceRange.aspectMask = aspectMask;
    barrier.subresourceRange.levelCount = 1;
    barrier.subresourceRange.layerCount = 1;
    qvkCmdPipelineBarrier(cmd, VK_PIPELINE_STAGE_LATE_FRAGMENT_TESTS_BIT,
                          VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT, 0, 0, NULL, 0, NULL, 1, &barrier);

    if (s_vk.msaaSamples > VK_SAMPLE_COUNT_1_BIT && s_vk.depthResolveMsPipeline &&
        s_vk.depthResolveFramebuffer && s_vk.depthResolvedDescSet) {
        vkDepthResolvePush_t drPush;
        VkViewport drVp;
        VkRect2D drSc;
        drVp.x = 0.0f; drVp.y = 0.0f;
        drVp.width  = (float)s_vk.sceneExtent.width;
        drVp.height = (float)s_vk.sceneExtent.height;
        drVp.minDepth = 0.0f; drVp.maxDepth = 1.0f;
        drSc.offset.x = 0; drSc.offset.y = 0; drSc.extent = s_vk.sceneExtent;
        drPush.zNear       = (s_vk.viewZNear > 0.001f) ? s_vk.viewZNear : 4.0f;
        drPush.zFar        = (s_vk.viewZFar > drPush.zNear + 1.0f) ? s_vk.viewZFar : 2048.0f;
        drPush.sampleCount = (uint32_t)s_vk.msaaSamples;
        drPush.isReversedZ = 1u;

        memset(&rpbi, 0, sizeof(rpbi));
        rpbi.sType             = VK_STRUCTURE_TYPE_RENDER_PASS_BEGIN_INFO;
        rpbi.renderPass        = s_vk.depthResolveRenderPass;
        rpbi.framebuffer       = s_vk.depthResolveFramebuffer;
        rpbi.renderArea.extent = s_vk.sceneExtent;
        qvkCmdBeginRenderPass(cmd, &rpbi, VK_SUBPASS_CONTENTS_INLINE);
        qvkCmdBindPipeline(cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, s_vk.depthResolveMsPipeline);
        qvkCmdSetViewport(cmd, 0, 1, &drVp);
        qvkCmdSetScissor(cmd, 0, 1, &drSc);
        qvkCmdPushConstants(cmd, s_vk.depthResolveLayout, VK_SHADER_STAGE_FRAGMENT_BIT, 0, sizeof(drPush), &drPush);
        qvkCmdBindDescriptorSets(cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, s_vk.depthResolveLayout, 0, 1, &s_vk.depthSampleDescSet, 0, NULL);
        qvkCmdDraw(cmd, 3, 1, 0, 0);
        qvkCmdEndRenderPass(cmd);

        depthSet = s_vk.depthResolvedDescSet;
        aoFlags  = 3u; /* reversedZ | inputIsLinearZ */
    } else {
        depthSet = s_vk.depthSampleDescSet;
        aoFlags  = 1u; /* reversedZ */
    }

    vp.x = 0.0f; vp.y = 0.0f;
    vp.width  = (float)s_vk.aoExtents[resIdx].width;
    vp.height = (float)s_vk.aoExtents[resIdx].height;
    vp.minDepth = 0.0f; vp.maxDepth = 1.0f;
    sc.offset.x = 0; sc.offset.y = 0; sc.extent = s_vk.aoExtents[resIdx];

    aoPC.invSrcSize[0] = 1.0f / (float)(s_vk.aoExtents[resIdx].width > 0 ? s_vk.aoExtents[resIdx].width : 1);
    aoPC.invSrcSize[1] = 1.0f / (float)(s_vk.aoExtents[resIdx].height > 0 ? s_vk.aoExtents[resIdx].height : 1);
    aoPC.tanHalfFov[0] = (s_vk.viewTanHalfFovX > 0.01f) ? s_vk.viewTanHalfFovX : 1.0f;
    aoPC.tanHalfFov[1] = (s_vk.viewTanHalfFovY > 0.01f) ? s_vk.viewTanHalfFovY : 1.0f;
    aoPC.zNear         = (s_vk.viewZNear > 0.001f) ? s_vk.viewZNear : 4.0f;
    aoPC.zFar          = (s_vk.viewZFar > aoPC.zNear + 1.0f) ? s_vk.viewZFar : 2048.0f;
    aoPC.flags         = aoFlags | ((s_vk.aoFrameCounter++ & 0xFFu) << 8u);

    if (doSsgi) {
        VkDescriptorSet mrtSets[2] = { depthSet, s_vk.ssgiPyramidDescSet };
        memset(&rpbi, 0, sizeof(rpbi));
        rpbi.sType             = VK_STRUCTURE_TYPE_RENDER_PASS_BEGIN_INFO;
        rpbi.renderPass        = s_vk.aoSsgiRenderPass;
        rpbi.framebuffer       = s_vk.aoSsgiFBs[resIdx];
        rpbi.renderArea.extent = s_vk.aoExtents[resIdx];
        qvkCmdBeginRenderPass(cmd, &rpbi, VK_SUBPASS_CONTENTS_INLINE);
        qvkCmdBindPipeline(cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, s_vk.aoGtaoSsgiPipeline);
        qvkCmdSetViewport(cmd, 0, 1, &vp);
        qvkCmdSetScissor(cmd, 0, 1, &sc);
        qvkCmdPushConstants(cmd, s_vk.aoSsgiLayout, VK_SHADER_STAGE_FRAGMENT_BIT, 0, sizeof(aoPC), &aoPC);
        qvkCmdBindDescriptorSets(cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, s_vk.aoSsgiLayout, 0, 2, mrtSets, 0, NULL);
        qvkCmdDraw(cmd, 3, 1, 0, 0);
        qvkCmdEndRenderPass(cmd);
    } else {
        aoPipe = (aoMode == SOFIA_AO_SSAO) ? s_vk.aoSsaoPipeline : s_vk.aoGtaoPipeline;

        /* Pass 1: GTAO / SSAO -> aoFBs[resIdx][0] */
        memset(&rpbi, 0, sizeof(rpbi));
        rpbi.sType             = VK_STRUCTURE_TYPE_RENDER_PASS_BEGIN_INFO;
        rpbi.renderPass        = s_vk.aoRenderPass;
        rpbi.framebuffer       = s_vk.aoFBs[resIdx][0];
        rpbi.renderArea.extent = s_vk.aoExtents[resIdx];
        qvkCmdBeginRenderPass(cmd, &rpbi, VK_SUBPASS_CONTENTS_INLINE);
        qvkCmdBindPipeline(cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, aoPipe);
        qvkCmdSetViewport(cmd, 0, 1, &vp);
        qvkCmdSetScissor(cmd, 0, 1, &sc);
        qvkCmdPushConstants(cmd, s_vk.aoLayout, VK_SHADER_STAGE_FRAGMENT_BIT, 0, sizeof(aoPC), &aoPC);
        qvkCmdBindDescriptorSets(cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, s_vk.aoLayout, 0, 1, &depthSet, 0, NULL);
        qvkCmdDraw(cmd, 3, 1, 0, 0);
        qvkCmdEndRenderPass(cmd);
    }

    /* Restore scene depth layout */
    barrier.srcAccessMask = VK_ACCESS_SHADER_READ_BIT;
    barrier.dstAccessMask = VK_ACCESS_DEPTH_STENCIL_ATTACHMENT_READ_BIT | VK_ACCESS_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT;
    barrier.oldLayout     = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;
    barrier.newLayout     = VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL;
    qvkCmdPipelineBarrier(cmd, VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT,
                          VK_PIPELINE_STAGE_EARLY_FRAGMENT_TESTS_BIT, 0, 0, NULL, 0, NULL, 1, &barrier);

    /* Pass 2: Horizontal Cross-Bilateral Blur -> aoFBs[resIdx][1] */
    blurPC.invSrcSize[0] = aoPC.invSrcSize[0];
    blurPC.invSrcSize[1] = aoPC.invSrcSize[1];
    blurPC.direction[0]  = 1.0f;
    blurPC.direction[1]  = 0.0f;
    rpbi.renderPass      = s_vk.aoRenderPass;
    rpbi.framebuffer     = s_vk.aoFBs[resIdx][1];
    qvkCmdBeginRenderPass(cmd, &rpbi, VK_SUBPASS_CONTENTS_INLINE);
    qvkCmdBindPipeline(cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, s_vk.aoBlurPipeline);
    qvkCmdSetViewport(cmd, 0, 1, &vp);
    qvkCmdSetScissor(cmd, 0, 1, &sc);
    qvkCmdPushConstants(cmd, s_vk.aoBlurLayout, VK_SHADER_STAGE_FRAGMENT_BIT, 0, sizeof(blurPC), &blurPC);
    qvkCmdBindDescriptorSets(cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, s_vk.aoBlurLayout, 0, 1, &s_vk.aoDescSets[resIdx][0], 0, NULL);
    qvkCmdDraw(cmd, 3, 1, 0, 0);
    qvkCmdEndRenderPass(cmd);

    /* Pass 3: Vertical Cross-Bilateral Blur -> aoFBs[resIdx][0] */
    blurPC.direction[0] = 0.0f;
    blurPC.direction[1] = 1.0f;
    rpbi.framebuffer    = s_vk.aoFBs[resIdx][0];
    qvkCmdBeginRenderPass(cmd, &rpbi, VK_SUBPASS_CONTENTS_INLINE);
    qvkCmdBindPipeline(cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, s_vk.aoBlurPipeline);
    qvkCmdSetViewport(cmd, 0, 1, &vp);
    qvkCmdSetScissor(cmd, 0, 1, &sc);
    qvkCmdPushConstants(cmd, s_vk.aoBlurLayout, VK_SHADER_STAGE_FRAGMENT_BIT, 0, sizeof(blurPC), &blurPC);
    qvkCmdBindDescriptorSets(cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, s_vk.aoBlurLayout, 0, 1, &s_vk.aoDescSets[resIdx][1], 0, NULL);
    qvkCmdDraw(cmd, 3, 1, 0, 0);
    qvkCmdEndRenderPass(cmd);

    if (outAoSet) {
        *outAoSet = s_vk.aoDescSets[resIdx][0];
    }

    if (doSsgi) {
        int passCount = hqBlur ? 2 : 1;
        int p;
        giBlurPC.invSrcSize[0] = aoPC.invSrcSize[0];
        giBlurPC.invSrcSize[1] = aoPC.invSrcSize[1];
        rpbi.renderPass = s_vk.bloomDownRenderPass;
        for (p = 0; p < passCount; p++) {
            giBlurPC.stepScale    = (p == 0) ? 1.0f : 2.0f;
            giBlurPC.direction[0] = 1.0f;
            giBlurPC.direction[1] = 0.0f;
            rpbi.framebuffer      = s_vk.giFBs[resIdx][1];
            qvkCmdBeginRenderPass(cmd, &rpbi, VK_SUBPASS_CONTENTS_INLINE);
            qvkCmdBindPipeline(cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, s_vk.ssgiBlurPipeline);
            qvkCmdSetViewport(cmd, 0, 1, &vp);
            qvkCmdSetScissor(cmd, 0, 1, &sc);
            qvkCmdPushConstants(cmd, s_vk.ssgiBlurLayout, VK_SHADER_STAGE_FRAGMENT_BIT, 0, sizeof(giBlurPC), &giBlurPC);
            qvkCmdBindDescriptorSets(cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, s_vk.ssgiBlurLayout, 0, 1, &s_vk.giDescSets[resIdx][0], 0, NULL);
            qvkCmdDraw(cmd, 3, 1, 0, 0);
            qvkCmdEndRenderPass(cmd);

            giBlurPC.direction[0] = 0.0f;
            giBlurPC.direction[1] = 1.0f;
            rpbi.framebuffer      = s_vk.giFBs[resIdx][0];
            qvkCmdBeginRenderPass(cmd, &rpbi, VK_SUBPASS_CONTENTS_INLINE);
            qvkCmdBindPipeline(cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, s_vk.ssgiBlurPipeline);
            qvkCmdSetViewport(cmd, 0, 1, &vp);
            qvkCmdSetScissor(cmd, 0, 1, &sc);
            qvkCmdPushConstants(cmd, s_vk.ssgiBlurLayout, VK_SHADER_STAGE_FRAGMENT_BIT, 0, sizeof(giBlurPC), &giBlurPC);
            qvkCmdBindDescriptorSets(cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, s_vk.ssgiBlurLayout, 0, 1, &s_vk.giDescSets[resIdx][1], 0, NULL);
            qvkCmdDraw(cmd, 3, 1, 0, 0);
            qvkCmdEndRenderPass(cmd);
        }
        if (outGiSet) {
            *outGiSet = s_vk.giDescSets[resIdx][0];
        }
    }
    return qtrue;
}

static qboolean VK_RecordGodrayPasses(
    VkCommandBuffer cmd, VkDescriptorSet depthSet, qboolean isLinearZ, VkImageView *outGodrayView)
{
    sofiaGodrayPC_t grpc;
    VkRenderPassBeginInfo rpbi;
    VkViewport vp;
    VkRect2D sc;
    VkDescriptorSet occSets[2];

    if (outGodrayView) *outGodrayView = VK_NULL_HANDLE;
    if (!s_vk.sceneDrawnThisFrame || !s_vk.godrayOccPipeline || !s_vk.godrayBlurPipeline ||
        !s_vk.godrayFBs[0] || !s_vk.godrayFBs[1] || !s_vk.godrayDescSets[0] || !s_vk.sceneDescSet || !depthSet) {
        return qfalse;
    }
    if (!VK_SofiaTonemap_GetGodrayParams(isLinearZ, &grpc)) {
        return qfalse;
    }

    grpc.invQuarterSize[0] = 1.0f / (float)(s_vk.godrayExtent.width > 0 ? s_vk.godrayExtent.width : 1);
    grpc.invQuarterSize[1] = 1.0f / (float)(s_vk.godrayExtent.height > 0 ? s_vk.godrayExtent.height : 1);

    vp.x = 0.0f; vp.y = 0.0f;
    vp.width  = (float)s_vk.godrayExtent.width;
    vp.height = (float)s_vk.godrayExtent.height;
    vp.minDepth = 0.0f; vp.maxDepth = 1.0f;
    sc.offset.x = 0; sc.offset.y = 0; sc.extent = s_vk.godrayExtent;

    /* Pass 1: Occlusion Mask -> godrayFBs[0] */
    occSets[0] = s_vk.sceneDescSet;
    occSets[1] = depthSet;
    memset(&rpbi, 0, sizeof(rpbi));
    rpbi.sType             = VK_STRUCTURE_TYPE_RENDER_PASS_BEGIN_INFO;
    rpbi.renderPass        = s_vk.bloomDownRenderPass;
    rpbi.framebuffer       = s_vk.godrayFBs[0];
    rpbi.renderArea.extent = s_vk.godrayExtent;
    qvkCmdBeginRenderPass(cmd, &rpbi, VK_SUBPASS_CONTENTS_INLINE);
    qvkCmdBindPipeline(cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, s_vk.godrayOccPipeline);
    qvkCmdSetViewport(cmd, 0, 1, &vp);
    qvkCmdSetScissor(cmd, 0, 1, &sc);
    qvkCmdPushConstants(cmd, s_vk.godrayOccLayout, VK_SHADER_STAGE_FRAGMENT_BIT, 0, sizeof(grpc), &grpc);
    qvkCmdBindDescriptorSets(cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, s_vk.godrayOccLayout, 0, 2, occSets, 0, NULL);
    qvkCmdDraw(cmd, 3, 1, 0, 0);
    qvkCmdEndRenderPass(cmd);

    /* Pass 2: Radial Blur -> godrayFBs[1] */
    rpbi.framebuffer = s_vk.godrayFBs[1];
    qvkCmdBeginRenderPass(cmd, &rpbi, VK_SUBPASS_CONTENTS_INLINE);
    qvkCmdBindPipeline(cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, s_vk.godrayBlurPipeline);
    qvkCmdSetViewport(cmd, 0, 1, &vp);
    qvkCmdSetScissor(cmd, 0, 1, &sc);
    qvkCmdPushConstants(cmd, s_vk.godrayBlurLayout, VK_SHADER_STAGE_FRAGMENT_BIT, 0, sizeof(grpc), &grpc);
    qvkCmdBindDescriptorSets(cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, s_vk.godrayBlurLayout, 0, 1, &s_vk.godrayDescSets[0], 0, NULL);
    qvkCmdDraw(cmd, 3, 1, 0, 0);
    qvkCmdEndRenderPass(cmd);

    if (outGodrayView) *outGodrayView = s_vk.godrayViews[1];
    return qtrue;
}

static void VK_MulMat4(float out[16], const float a[16], const float b[16]) {
    int col, row;
    for (col = 0; col < 4; col++) {
        for (row = 0; row < 4; row++) {
            out[col * 4 + row] =
                a[0 * 4 + row] * b[col * 4 + 0] +
                a[1 * 4 + row] * b[col * 4 + 1] +
                a[2 * 4 + row] * b[col * 4 + 2] +
                a[3 * 4 + row] * b[col * 4 + 3];
        }
    }
}

static qboolean VK_RecordShadowPasses(
    VkCommandBuffer cmd, VkImageView depthView, qboolean isLinearZ, VkImageView *outShadowView)
{
    uint32_t shMode = SOFIA_SHADOW_OFF, csmRes = 2048u, maxEnts = 16u;
    float csmMaxDist = 2400.0f, entMaxDist = 1400.0f, minElev = 35.0f;
    qboolean castWorld = qfalse, playerSelf = qfalse, denoise = qtrue;
    sofiaShadowUBO_t *shUbo;
    sofiaAtmosphereUBO_t *atmoUbo;
    VkBuffer vb = s_vk.frames[s_vk.frameIndex].vb;
    VkBuffer ib = s_vk.frames[s_vk.frameIndex].ib;
    VkDeviceSize vbOff0 = 0;
    float splits[3];
    int c;
    uint32_t dIdx;

    if (outShadowView) *outShadowView = VK_NULL_HANDLE;
    if (!s_vk.sceneDrawnThisFrame || !s_vk.shadowCasterPipeline || !s_vk.shadowRecvPipeline ||
        !s_vk.shadowDepthRenderPass || !s_vk.shadowMaskFBs[0] || !s_vk.shadowUboMapped[s_vk.frameIndex] ||
        !s_vk.shadowRecvDescSets[s_vk.frameIndex] || !s_vk.atmoUboMapped[s_vk.frameIndex]) {
        return qfalse;
    }
    if (!VK_SofiaTonemap_GetShadowConfig(&shMode, &csmRes, &csmMaxDist, &castWorld, &playerSelf,
                                         &denoise, &maxEnts, &entMaxDist, &minElev)) {
        return qfalse;
    }

    shUbo   = (sofiaShadowUBO_t *)s_vk.shadowUboMapped[s_vk.frameIndex];
    atmoUbo = (sofiaAtmosphereUBO_t *)s_vk.atmoUboMapped[s_vk.frameIndex];
    memset(shUbo, 0, sizeof(*shUbo));

    shUbo->shadowFlags = 32u; /* reversedZ */
    if (isLinearZ) shUbo->shadowFlags |= 64u;
    if (shMode == SOFIA_SHADOW_SUN_CSM || shMode == SOFIA_SHADOW_HYBRID) shUbo->shadowFlags |= 1u;
    if (shMode == SOFIA_SHADOW_ENTITY_ATLAS || shMode == SOFIA_SHADOW_HYBRID) shUbo->shadowFlags |= 2u;
    if (shMode == SOFIA_SHADOW_HYBRID) shUbo->shadowFlags |= 16u;
    if (shMode == SOFIA_SHADOW_SSCS || shMode == SOFIA_SHADOW_ENTITY_ATLAS ||
        shMode == SOFIA_SHADOW_SUN_CSM || shMode == SOFIA_SHADOW_HYBRID) {
        shUbo->shadowFlags |= 4u;
    }
    VK_SofiaTonemap_FillShadowUBOParams(shUbo);
    shUbo->sscsExtra[2] = 1.0f / (float)(s_vk.sceneExtent.width  > 0 ? s_vk.sceneExtent.width  : 1);
    shUbo->sscsExtra[3] = 1.0f / (float)(s_vk.sceneExtent.height > 0 ? s_vk.sceneExtent.height : 1);

    /* 1. Sun Cascaded Shadow Maps (3 cascades) */
    if ((shUbo->shadowFlags & 1u) != 0u && s_vk.csmFBs[0] && s_vk.csmFBs[1] && s_vk.csmFBs[2]) {
        float sunDir[3] = { atmoUbo->sunDirAndAlign[0], atmoUbo->sunDirAndAlign[1], atmoUbo->sunDirAndAlign[2] };
        VK_SofiaTonemap_ComputeCsmSplits(s_vk.viewZNear, csmMaxDist, 0.65f, splits);
        shUbo->csmSplitsAndMaxDist[0] = splits[0];
        shUbo->csmSplitsAndMaxDist[1] = splits[1];
        shUbo->csmSplitsAndMaxDist[2] = splits[2];
        shUbo->csmSplitsAndMaxDist[3] = csmMaxDist;

        for (c = 0; c < 3; c++) {
            float prevZ = (c == 0) ? s_vk.viewZNear : splits[c - 1];
            float farZ  = splits[c];
            float midZ  = 0.5f * (prevZ + farZ);
            float center[3] = {
                s_vk.camOrigin[0] + s_vk.camForward[0] * midZ,
                s_vk.camOrigin[1] + s_vk.camForward[1] * midZ,
                s_vk.camOrigin[2] + s_vk.camForward[2] * midZ
            };
            float halfH = farZ * s_vk.viewTanHalfFovY;
            float halfW = farZ * s_vk.viewTanHalfFovX;
            float halfD = 0.5f * (farZ - prevZ);
            float radius = sqrtf(halfH * halfH + halfW * halfW + halfD * halfD) * 1.05f;
            float texelSize = 1.0f;
            VkRenderPassBeginInfo rpbi;
            VkClearValue dClear;
            VkViewport vp;
            VkRect2D sc;

            VK_SofiaTonemap_BuildOrthoLightVP(center, sunDir, radius, 1200.0f, 3200.0f, s_vk.csmRes,
                                              shUbo->csmViewProj[c], &texelSize);
            shUbo->csmTexelSizes[c] = texelSize;

            memset(&dClear, 0, sizeof(dClear));
            dClear.depthStencil.depth = 1.0f;
            memset(&rpbi, 0, sizeof(rpbi));
            rpbi.sType             = VK_STRUCTURE_TYPE_RENDER_PASS_BEGIN_INFO;
            rpbi.renderPass        = s_vk.shadowDepthRenderPass;
            rpbi.framebuffer       = s_vk.csmFBs[c];
            rpbi.renderArea.extent.width  = s_vk.csmRes;
            rpbi.renderArea.extent.height = s_vk.csmRes;
            rpbi.clearValueCount   = 1;
            rpbi.pClearValues      = &dClear;
            qvkCmdBeginRenderPass(cmd, &rpbi, VK_SUBPASS_CONTENTS_INLINE);

            vp.x = 0.0f; vp.y = 0.0f;
            vp.width = (float)s_vk.csmRes; vp.height = (float)s_vk.csmRes;
            vp.minDepth = 0.0f; vp.maxDepth = 1.0f;
            sc.offset.x = 0; sc.offset.y = 0;
            sc.extent.width = s_vk.csmRes; sc.extent.height = s_vk.csmRes;
            qvkCmdBindPipeline(cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, s_vk.shadowCasterPipeline);
            qvkCmdSetViewport(cmd, 0, 1, &vp);
            qvkCmdSetScissor(cmd, 0, 1, &sc);
            qvkCmdSetDepthBias(cmd, 1.25f, 0.0f, 1.75f);

            for (dIdx = 0; dIdx < s_vk.numShadowDraws; dIdx++) {
                const vkShadowCasterDraw_t *dr = &s_vk.shadowDraws[dIdx];
                float mvp[16];
                if (dr->entitySlot < 0 && !castWorld) continue;
                if (dr->entitySlot >= 0) {
                    VK_MulMat4(mvp, shUbo->csmViewProj[c], dr->modelMat);
                } else {
                    memcpy(mvp, shUbo->csmViewProj[c], sizeof(mvp));
                }
                qvkCmdPushConstants(cmd, s_vk.shadowCasterLayout, VK_SHADER_STAGE_VERTEX_BIT, 0, 64, mvp);
                vbOff0 = dr->vbOffset;
                qvkCmdBindVertexBuffers(cmd, 0, 1, &vb, &vbOff0);
                qvkCmdBindIndexBuffer(cmd, ib, dr->ibOffset, VK_INDEX_TYPE_UINT32);
                qvkCmdDrawIndexed(cmd, dr->numIndices, 1, 0, 0, 0);
            }
            qvkCmdEndRenderPass(cmd);
        }
    }

    /* 2. Dynamic Entity Shadow Atlas (2048x2048, 4x4 = 16 tiles of 512x512) */
    if ((shUbo->shadowFlags & 2u) != 0u && s_vk.atlasFB && s_vk.numShadowEntities > 0u) {
        uint32_t tileCount = (s_vk.numShadowEntities < maxEnts) ? s_vk.numShadowEntities : maxEnts;
        uint32_t t;
        VkRenderPassBeginInfo rpbi;
        VkClearValue dClear;
        if (tileCount > 16u) tileCount = 16u;

        memset(&dClear, 0, sizeof(dClear));
        dClear.depthStencil.depth = 1.0f;
        memset(&rpbi, 0, sizeof(rpbi));
        rpbi.sType             = VK_STRUCTURE_TYPE_RENDER_PASS_BEGIN_INFO;
        rpbi.renderPass        = s_vk.shadowDepthRenderPass;
        rpbi.framebuffer       = s_vk.atlasFB;
        rpbi.renderArea.extent.width  = 2048u;
        rpbi.renderArea.extent.height = 2048u;
        rpbi.clearValueCount   = 1;
        rpbi.pClearValues      = &dClear;
        qvkCmdBeginRenderPass(cmd, &rpbi, VK_SUBPASS_CONTENTS_INLINE);
        qvkCmdBindPipeline(cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, s_vk.shadowCasterPipeline);
        qvkCmdSetDepthBias(cmd, 1.0f, 0.0f, 1.5f);

        for (t = 0; t < tileCount; t++) {
            const vkShadowEntityEntry_t *ent = &s_vk.shadowEntities[t];
            uint32_t tx = t % 4u;
            uint32_t ty = t / 4u;
            VkViewport vp;
            VkRect2D sc;
            float lvp[16], texelSz = 1.0f;
            float fitR = (ent->radius > 16.0f ? ent->radius : 42.0f) * 1.4f;
            if (ent->distSq > entMaxDist * entMaxDist) continue;

            VK_SofiaTonemap_BuildOrthoLightVP(ent->origin, ent->lightDir, fitR, 120.0f, 360.0f, 512u, lvp, &texelSz);
            memcpy(shUbo->tiles[shUbo->activeEntityCount].lightViewProj, lvp, sizeof(lvp));
            shUbo->tiles[shUbo->activeEntityCount].worldCenterAndRadius[0] = ent->origin[0];
            shUbo->tiles[shUbo->activeEntityCount].worldCenterAndRadius[1] = ent->origin[1];
            shUbo->tiles[shUbo->activeEntityCount].worldCenterAndRadius[2] = ent->origin[2];
            shUbo->tiles[shUbo->activeEntityCount].worldCenterAndRadius[3] = fitR * 2.2f;
            shUbo->tiles[shUbo->activeEntityCount].atlasUvRect[0] = (float)(tx * 512u) / 2048.0f;
            shUbo->tiles[shUbo->activeEntityCount].atlasUvRect[1] = (float)(ty * 512u) / 2048.0f;
            shUbo->tiles[shUbo->activeEntityCount].atlasUvRect[2] = (float)((tx + 1u) * 512u) / 2048.0f;
            shUbo->tiles[shUbo->activeEntityCount].atlasUvRect[3] = (float)((ty + 1u) * 512u) / 2048.0f;
            shUbo->tiles[shUbo->activeEntityCount].lightDirAndFade[0] = ent->lightDir[0];
            shUbo->tiles[shUbo->activeEntityCount].lightDirAndFade[1] = ent->lightDir[1];
            shUbo->tiles[shUbo->activeEntityCount].lightDirAndFade[2] = ent->lightDir[2];
            shUbo->tiles[shUbo->activeEntityCount].lightDirAndFade[3] = 1.0f;
            shUbo->activeEntityCount++;

            vp.x = (float)(tx * 512u); vp.y = (float)(ty * 512u);
            vp.width = 512.0f; vp.height = 512.0f;
            vp.minDepth = 0.0f; vp.maxDepth = 1.0f;
            sc.offset.x = (int32_t)(tx * 512u); sc.offset.y = (int32_t)(ty * 512u);
            sc.extent.width = 512u; sc.extent.height = 512u;
            qvkCmdSetViewport(cmd, 0, 1, &vp);
            qvkCmdSetScissor(cmd, 0, 1, &sc);

            for (dIdx = 0; dIdx < s_vk.numShadowDraws; dIdx++) {
                const vkShadowCasterDraw_t *dr = &s_vk.shadowDraws[dIdx];
                float mvp[16];
                if (dr->entitySlot != (int)t) continue;
                VK_MulMat4(mvp, lvp, dr->modelMat);
                qvkCmdPushConstants(cmd, s_vk.shadowCasterLayout, VK_SHADER_STAGE_VERTEX_BIT, 0, 64, mvp);
                vbOff0 = dr->vbOffset;
                qvkCmdBindVertexBuffers(cmd, 0, 1, &vb, &vbOff0);
                qvkCmdBindIndexBuffer(cmd, ib, dr->ibOffset, VK_INDEX_TYPE_UINT32);
                qvkCmdDrawIndexed(cmd, dr->numIndices, 1, 0, 0, 0);
            }
        }
        qvkCmdEndRenderPass(cmd);
    }

    /* 3. Deferred Shadow Receiver -> shadowMaskFBs[0] */
    {
        VkDescriptorImageInfo dInfo, csmInfo, atlInfo;
        VkDescriptorBufferInfo aInfo, sInfo;
        VkWriteDescriptorSet writes[5];
        VkRenderPassBeginInfo rpbi;
        VkViewport vp;
        VkRect2D sc;

        dInfo.sampler = s_vk.depthNearestSampler ? s_vk.depthNearestSampler : s_vk.sceneSampler;
        dInfo.imageView = depthView;
        dInfo.imageLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;
        csmInfo.sampler = s_vk.shadowClampSampler;
        csmInfo.imageView = s_vk.csmArrayView ? s_vk.csmArrayView : depthView;
        csmInfo.imageLayout = s_vk.csmArrayView ? VK_IMAGE_LAYOUT_DEPTH_STENCIL_READ_ONLY_OPTIMAL : VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;
        atlInfo.sampler = s_vk.shadowClampSampler;
        atlInfo.imageView = s_vk.atlasView ? s_vk.atlasView : depthView;
        atlInfo.imageLayout = s_vk.atlasView ? VK_IMAGE_LAYOUT_DEPTH_STENCIL_READ_ONLY_OPTIMAL : VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;
        memset(&aInfo, 0, sizeof(aInfo));
        aInfo.buffer = s_vk.atmoUboBuf[s_vk.frameIndex]; aInfo.range = sizeof(sofiaAtmosphereUBO_t);
        memset(&sInfo, 0, sizeof(sInfo));
        sInfo.buffer = s_vk.shadowUboBuf[s_vk.frameIndex]; sInfo.range = sizeof(sofiaShadowUBO_t);

        memset(writes, 0, sizeof(writes));
        writes[0].sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET; writes[0].dstSet = s_vk.shadowRecvDescSets[s_vk.frameIndex]; writes[0].dstBinding = 0; writes[0].descriptorCount = 1; writes[0].descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER; writes[0].pImageInfo = &dInfo;
        writes[1].sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET; writes[1].dstSet = s_vk.shadowRecvDescSets[s_vk.frameIndex]; writes[1].dstBinding = 1; writes[1].descriptorCount = 1; writes[1].descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER; writes[1].pImageInfo = &csmInfo;
        writes[2].sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET; writes[2].dstSet = s_vk.shadowRecvDescSets[s_vk.frameIndex]; writes[2].dstBinding = 2; writes[2].descriptorCount = 1; writes[2].descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER; writes[2].pImageInfo = &atlInfo;
        writes[3].sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET; writes[3].dstSet = s_vk.shadowRecvDescSets[s_vk.frameIndex]; writes[3].dstBinding = 3; writes[3].descriptorCount = 1; writes[3].descriptorType = VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER; writes[3].pBufferInfo = &aInfo;
        writes[4].sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET; writes[4].dstSet = s_vk.shadowRecvDescSets[s_vk.frameIndex]; writes[4].dstBinding = 4; writes[4].descriptorCount = 1; writes[4].descriptorType = VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER; writes[4].pBufferInfo = &sInfo;
        qvkUpdateDescriptorSets(s_vk.device, 5, writes, 0, NULL);

        vp.x = 0.0f; vp.y = 0.0f;
        vp.width = (float)s_vk.sceneExtent.width; vp.height = (float)s_vk.sceneExtent.height;
        vp.minDepth = 0.0f; vp.maxDepth = 1.0f;
        sc.offset.x = 0; sc.offset.y = 0; sc.extent = s_vk.sceneExtent;

        memset(&rpbi, 0, sizeof(rpbi));
        rpbi.sType             = VK_STRUCTURE_TYPE_RENDER_PASS_BEGIN_INFO;
        rpbi.renderPass        = s_vk.aoRenderPass;
        rpbi.framebuffer       = s_vk.shadowMaskFBs[0];
        rpbi.renderArea.extent = s_vk.sceneExtent;
        qvkCmdBeginRenderPass(cmd, &rpbi, VK_SUBPASS_CONTENTS_INLINE);
        qvkCmdBindPipeline(cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, s_vk.shadowRecvPipeline);
        qvkCmdSetViewport(cmd, 0, 1, &vp);
        qvkCmdSetScissor(cmd, 0, 1, &sc);
        qvkCmdBindDescriptorSets(cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, s_vk.shadowRecvLayout, 0, 1, &s_vk.shadowRecvDescSets[s_vk.frameIndex], 0, NULL);
        qvkCmdDraw(cmd, 3, 1, 0, 0);
        qvkCmdEndRenderPass(cmd);

        if (denoise && s_vk.shadowBlurPipeline && s_vk.shadowMaskFBs[1] && s_vk.shadowMaskDescSets[0] && s_vk.shadowMaskDescSets[1]) {
            sofiaAoBlurPC_t bpc;
            bpc.invSrcSize[0] = shUbo->sscsExtra[2];
            bpc.invSrcSize[1] = shUbo->sscsExtra[3];
            bpc.depthSharpness = 35.0f;
            bpc.blurRadius = 2;
            bpc.pad0 = 0.0f; bpc.pad1 = 0.0f;

            bpc.direction[0] = 1.0f; bpc.direction[1] = 0.0f;
            rpbi.framebuffer = s_vk.shadowMaskFBs[1];
            qvkCmdBeginRenderPass(cmd, &rpbi, VK_SUBPASS_CONTENTS_INLINE);
            qvkCmdBindPipeline(cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, s_vk.shadowBlurPipeline);
            qvkCmdSetViewport(cmd, 0, 1, &vp);
            qvkCmdSetScissor(cmd, 0, 1, &sc);
            qvkCmdPushConstants(cmd, s_vk.aoBlurLayout, VK_SHADER_STAGE_FRAGMENT_BIT, 0, sizeof(bpc), &bpc);
            qvkCmdBindDescriptorSets(cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, s_vk.aoBlurLayout, 0, 1, &s_vk.shadowMaskDescSets[0], 0, NULL);
            qvkCmdDraw(cmd, 3, 1, 0, 0);
            qvkCmdEndRenderPass(cmd);

            bpc.direction[0] = 0.0f; bpc.direction[1] = 1.0f;
            rpbi.framebuffer = s_vk.shadowMaskFBs[0];
            qvkCmdBeginRenderPass(cmd, &rpbi, VK_SUBPASS_CONTENTS_INLINE);
            qvkCmdBindPipeline(cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, s_vk.shadowBlurPipeline);
            qvkCmdSetViewport(cmd, 0, 1, &vp);
            qvkCmdSetScissor(cmd, 0, 1, &sc);
            qvkCmdPushConstants(cmd, s_vk.aoBlurLayout, VK_SHADER_STAGE_FRAGMENT_BIT, 0, sizeof(bpc), &bpc);
            qvkCmdBindDescriptorSets(cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, s_vk.aoBlurLayout, 0, 1, &s_vk.shadowMaskDescSets[1], 0, NULL);
            qvkCmdDraw(cmd, 3, 1, 0, 0);
            qvkCmdEndRenderPass(cmd);
        }
    }

    if (outShadowView) *outShadowView = s_vk.shadowMaskViews[0];
    return qtrue;
}

static qboolean VK_RecordBloomPasses(VkCommandBuffer cmd) {
    sofiaBloomPC_t bpc;
    int m;
    if (!s_vk.sceneDrawnThisFrame || !s_vk.bloomImage || !s_vk.bloomPrefilterPipeline ||
        !s_vk.bloomDownsamplePipeline || !s_vk.bloomUpsamplePipeline || !s_vk.sceneDescSet) {
        return qfalse;
    }
    if (!VK_SofiaTonemap_GetBloomParams(&bpc)) {
        return qfalse;
    }

    for (m = 0; m < VK_BLOOM_MIPS; m++) {
        VkRenderPassBeginInfo rpbi;
        VkViewport vp;
        VkRect2D sc;
        VkDescriptorSet srcSet = (m == 0) ? s_vk.sceneDescSet : s_vk.bloomDescSets[m - 1];
        VkExtent2D srcExt      = (m == 0) ? s_vk.sceneExtent : s_vk.bloomExtents[m - 1];
        if (!srcSet || !s_vk.bloomFBs[m]) return qfalse;

        bpc.invSrcSize[0] = 1.0f / (float)(srcExt.width > 0 ? srcExt.width : 1);
        bpc.invSrcSize[1] = 1.0f / (float)(srcExt.height > 0 ? srcExt.height : 1);
        bpc.mipIndex      = (uint32_t)m;

        memset(&rpbi, 0, sizeof(rpbi));
        rpbi.sType             = VK_STRUCTURE_TYPE_RENDER_PASS_BEGIN_INFO;
        rpbi.renderPass        = s_vk.bloomDownRenderPass;
        rpbi.framebuffer       = s_vk.bloomFBs[m];
        rpbi.renderArea.extent = s_vk.bloomExtents[m];
        qvkCmdBeginRenderPass(cmd, &rpbi, VK_SUBPASS_CONTENTS_INLINE);

        vp.x = 0.0f; vp.y = 0.0f;
        vp.width = (float)s_vk.bloomExtents[m].width;
        vp.height = (float)s_vk.bloomExtents[m].height;
        vp.minDepth = 0.0f; vp.maxDepth = 1.0f;
        sc.offset.x = 0; sc.offset.y = 0; sc.extent = s_vk.bloomExtents[m];
        qvkCmdBindPipeline(cmd, VK_PIPELINE_BIND_POINT_GRAPHICS,
                           (m == 0) ? s_vk.bloomPrefilterPipeline : s_vk.bloomDownsamplePipeline);
        qvkCmdSetViewport(cmd, 0, 1, &vp);
        qvkCmdSetScissor(cmd, 0, 1, &sc);
        qvkCmdPushConstants(cmd, s_vk.bloomLayout, VK_SHADER_STAGE_FRAGMENT_BIT, 0, sizeof(bpc), &bpc);
        qvkCmdBindDescriptorSets(cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, s_vk.bloomLayout, 0, 1, &srcSet, 0, NULL);
        qvkCmdDraw(cmd, 3, 1, 0, 0);
        qvkCmdEndRenderPass(cmd);
    }

    for (m = VK_BLOOM_MIPS - 2; m >= 0; m--) {
        VkRenderPassBeginInfo rpbi;
        VkViewport vp;
        VkRect2D sc;
        VkDescriptorSet srcSet = s_vk.bloomDescSets[m + 1];
        VkExtent2D srcExt      = s_vk.bloomExtents[m + 1];

        bpc.invSrcSize[0] = 1.0f / (float)(srcExt.width > 0 ? srcExt.width : 1);
        bpc.invSrcSize[1] = 1.0f / (float)(srcExt.height > 0 ? srcExt.height : 1);
        bpc.mipIndex      = (uint32_t)m;

        memset(&rpbi, 0, sizeof(rpbi));
        rpbi.sType             = VK_STRUCTURE_TYPE_RENDER_PASS_BEGIN_INFO;
        rpbi.renderPass        = s_vk.bloomUpRenderPass;
        rpbi.framebuffer       = s_vk.bloomFBs[m];
        rpbi.renderArea.extent = s_vk.bloomExtents[m];
        qvkCmdBeginRenderPass(cmd, &rpbi, VK_SUBPASS_CONTENTS_INLINE);

        vp.x = 0.0f; vp.y = 0.0f;
        vp.width = (float)s_vk.bloomExtents[m].width;
        vp.height = (float)s_vk.bloomExtents[m].height;
        vp.minDepth = 0.0f; vp.maxDepth = 1.0f;
        sc.offset.x = 0; sc.offset.y = 0; sc.extent = s_vk.bloomExtents[m];
        qvkCmdBindPipeline(cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, s_vk.bloomUpsamplePipeline);
        qvkCmdSetViewport(cmd, 0, 1, &vp);
        qvkCmdSetScissor(cmd, 0, 1, &sc);
        qvkCmdPushConstants(cmd, s_vk.bloomLayout, VK_SHADER_STAGE_FRAGMENT_BIT, 0, sizeof(bpc), &bpc);
        qvkCmdBindDescriptorSets(cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, s_vk.bloomLayout, 0, 1, &srcSet, 0, NULL);
        qvkCmdDraw(cmd, 3, 1, 0, 0);
        qvkCmdEndRenderPass(cmd);
    }
    return qtrue;
}

static void VK_EnsureSwapPass(void) {
    vkFrameSync_t *f;
    VkRenderPassBeginInfo rpbi;
    VkClearValue clearVal;

    if (!s_vk.frameActive) {
        return;
    }

    f = &s_vk.frames[s_vk.frameIndex];
    if (s_vk.inScenePass) {
        qvkCmdEndRenderPass(f->cmd);
        VK_GpuTimerEnd(f, VK_GPU_PASS_SCENE_3D);
        s_vk.inScenePass = qfalse;
    }

    if (!s_vk.inSwapPass) {
        VkDescriptorSet aoFinalSet = VK_NULL_HANDLE;
        VkDescriptorSet giFinalSet = VK_NULL_HANDLE;
        qboolean fogActive = qfalse, grActive = qfalse;
        qboolean atmoNeedDepth = qfalse;
        qboolean atmoIsLinearZ = qfalse;
        VkImageView atmoDepthView = s_vk.sceneColorView;
        VkImageView atmoGodrayView = s_vk.sceneColorView;
        VkImageView atmoShadowView = s_vk.sceneColorView;
        qboolean shActive = (VK_SofiaTonemap_GetShadowMode() != SOFIA_SHADOW_OFF);
        qboolean aeRan;
        qboolean aoRan;
        qboolean bloomRan;

        VK_GpuTimerBegin(f, VK_GPU_PASS_AUTO_EXPOSURE);
        aeRan = VK_RecordAutoExposurePasses(f->cmd);
        if (aeRan) VK_GpuTimerEnd(f, VK_GPU_PASS_AUTO_EXPOSURE);

        if (s_vk.aoAppliedPreTranslucent) {
            aoRan = qfalse;
        } else {
            VK_GpuTimerBegin(f, VK_GPU_PASS_AO_SSGI);
            aoRan = VK_RecordAoPasses(f->cmd, VK_NULL_HANDLE, &aoFinalSet, &giFinalSet);
            if (aoRan) VK_GpuTimerEnd(f, VK_GPU_PASS_AO_SSGI);
        }

        VK_GpuTimerBegin(f, VK_GPU_PASS_BLOOM);
        bloomRan = VK_RecordBloomPasses(f->cmd);
        if (bloomRan) VK_GpuTimerEnd(f, VK_GPU_PASS_BLOOM);

        VK_SofiaTonemap_UpdateCameraState(
            s_vk.camOrigin, s_vk.camForward, s_vk.camRight, s_vk.camUp,
            s_vk.viewZNear, s_vk.viewZFar, s_vk.viewTanHalfFovX, s_vk.viewTanHalfFovY,
            s_vk.engineSunDir, s_vk.frameTimeSec);

        if (s_vk.sceneDrawnThisFrame &&
            (VK_SofiaTonemap_IsAtmosphereActive(&fogActive, &grActive) || shActive) &&
            s_vk.depthImage && s_vk.depthSampleDescSet && s_vk.depthSampleView) {
            VkImageAspectFlags aspectMask =
                (s_vk.depthFormat == VK_FORMAT_D24_UNORM_S8_UINT || s_vk.depthFormat == VK_FORMAT_D32_SFLOAT_S8_UINT)
                    ? (VK_IMAGE_ASPECT_DEPTH_BIT | VK_IMAGE_ASPECT_STENCIL_BIT)
                    : VK_IMAGE_ASPECT_DEPTH_BIT;
            VkImageMemoryBarrier dbar;
            VkDescriptorSet depthSet = s_vk.depthSampleDescSet;
            memset(&dbar, 0, sizeof(dbar));
            dbar.sType = VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER;
            dbar.srcAccessMask = VK_ACCESS_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT;
            dbar.dstAccessMask = VK_ACCESS_SHADER_READ_BIT;
            dbar.oldLayout = VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL;
            dbar.newLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;
            dbar.srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
            dbar.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
            dbar.image = s_vk.depthImage;
            dbar.subresourceRange.aspectMask = aspectMask;
            dbar.subresourceRange.levelCount = 1;
            dbar.subresourceRange.layerCount = 1;
            qvkCmdPipelineBarrier(f->cmd, VK_PIPELINE_STAGE_LATE_FRAGMENT_TESTS_BIT,
                                  VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT, 0, 0, NULL, 0, NULL, 1, &dbar);
            atmoNeedDepth = qtrue;
            atmoDepthView = s_vk.depthSampleView;
            if (s_vk.msaaSamples > VK_SAMPLE_COUNT_1_BIT && s_vk.depthResolvedDescSet && s_vk.depthResolvedView) {
                depthSet = s_vk.depthResolvedDescSet;
                atmoDepthView = s_vk.depthResolvedView;
                atmoIsLinearZ = qtrue;
            }
            if (grActive) {
                VkImageView grv = VK_NULL_HANDLE;
                VK_GpuTimerBegin(f, VK_GPU_PASS_GODRAYS);
                if (VK_RecordGodrayPasses(f->cmd, depthSet, atmoIsLinearZ, &grv) && grv) {
                    atmoGodrayView = grv;
                    VK_GpuTimerEnd(f, VK_GPU_PASS_GODRAYS);
                }
            }
        }

        if (s_vk.atmoUboMapped[s_vk.frameIndex] && s_vk.atmoDescSets[s_vk.frameIndex]) {
            sofiaAtmosphereUBO_t *ubo = (sofiaAtmosphereUBO_t *)s_vk.atmoUboMapped[s_vk.frameIndex];
            VkDescriptorBufferInfo uboInfo;
            VkDescriptorImageInfo depthInfo, grInfo, shInfo;
            VkWriteDescriptorSet writes[4];
            VK_SofiaTonemap_GetAtmosphereUBO(atmoIsLinearZ, ubo);
            if (!atmoNeedDepth) {
                ubo->atmoFlags = 0u;
                ubo->shadowTintAndIntensity[3] = 0.0f;
                ubo->shadowParams[1] = 0.0f;
            }
            if (atmoNeedDepth && shActive) {
                VkImageView sv = VK_NULL_HANDLE;
                VK_GpuTimerBegin(f, VK_GPU_PASS_SHADOWS);
                if (VK_RecordShadowPasses(f->cmd, atmoDepthView, atmoIsLinearZ, &sv) && sv) {
                    atmoShadowView = sv;
                    VK_GpuTimerEnd(f, VK_GPU_PASS_SHADOWS);
                } else {
                    ubo->shadowTintAndIntensity[3] = 0.0f;
                    ubo->shadowParams[1] = 0.0f;
                }
            }
            memset(&uboInfo, 0, sizeof(uboInfo));
            uboInfo.buffer = s_vk.atmoUboBuf[s_vk.frameIndex];
            uboInfo.range  = sizeof(sofiaAtmosphereUBO_t);
            depthInfo.sampler     = s_vk.depthNearestSampler ? s_vk.depthNearestSampler : s_vk.sceneSampler;
            depthInfo.imageView   = atmoDepthView ? atmoDepthView : s_vk.sceneColorView;
            depthInfo.imageLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;
            grInfo.sampler     = s_vk.sceneSampler;
            grInfo.imageView   = atmoGodrayView ? atmoGodrayView : s_vk.sceneColorView;
            grInfo.imageLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;
            shInfo.sampler     = s_vk.sceneSampler;
            shInfo.imageView   = atmoShadowView ? atmoShadowView : s_vk.sceneColorView;
            shInfo.imageLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;
            memset(writes, 0, sizeof(writes));
            writes[0].sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET; writes[0].dstSet = s_vk.atmoDescSets[s_vk.frameIndex];
            writes[0].dstBinding = 0; writes[0].descriptorCount = 1; writes[0].descriptorType = VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER; writes[0].pBufferInfo = &uboInfo;
            writes[1].sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET; writes[1].dstSet = s_vk.atmoDescSets[s_vk.frameIndex];
            writes[1].dstBinding = 1; writes[1].descriptorCount = 1; writes[1].descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER; writes[1].pImageInfo = &depthInfo;
            writes[2].sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET; writes[2].dstSet = s_vk.atmoDescSets[s_vk.frameIndex];
            writes[2].dstBinding = 2; writes[2].descriptorCount = 1; writes[2].descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER; writes[2].pImageInfo = &grInfo;
            writes[3].sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET; writes[3].dstSet = s_vk.atmoDescSets[s_vk.frameIndex];
            writes[3].dstBinding = 3; writes[3].descriptorCount = 1; writes[3].descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER; writes[3].pImageInfo = &shInfo;
            qvkUpdateDescriptorSets(s_vk.device, 4, writes, 0, NULL);
        }
        uint32_t aaMode   = VK_SofiaTonemap_GetAAMode();
        uint32_t upMode   = VK_SofiaTonemap_GetUpscalerMode();
        sofiaCasPC_t casPC;
        qboolean casOn    = VK_SofiaTonemap_GetCasParams(&casPC);
        qboolean wantEasu = (upMode == SOFIA_UPSCALER_FSR1_EASU &&
                             (s_vk.sceneExtent.width < s_vk.swapExtent.width ||
                              s_vk.sceneExtent.height < s_vk.swapExtent.height) &&
                             s_vk.fsrEasuPipeline && s_vk.postUpscaledFB && s_vk.postUpscaledDescSet);
        qboolean multiPass = (s_vk.sceneDrawnThisFrame && (aaMode != SOFIA_AA_OFF || casOn || wantEasu) &&
                              s_vk.compositeOffscreenPipeline && s_vk.casPipeline && s_vk.postLdrFB && s_vk.postLdrDescSet &&
                              s_vk.autoExpDescSet && s_vk.atmoDescSets[s_vk.frameIndex]);
        VkDescriptorSet finalPostSet = s_vk.postLdrDescSet;
        VkExtent2D finalSrcExt = s_vk.sceneExtent;
        VK_SofiaTonemap_SetResolutionInfo(s_vk.sceneExtent.width, s_vk.sceneExtent.height,
                                          s_vk.swapExtent.width, s_vk.swapExtent.height,
                                          (multiPass && wantEasu) ? qtrue : qfalse);

        if (multiPass) {
            VkViewport pvp;
            VkRect2D psc;
            sofiaTonemapPC_t cpush;
            VkDescriptorSet csets[6];
            VkRenderPassBeginInfo prp;

            pvp.x = 0.0f; pvp.y = 0.0f;
            pvp.width = (float)s_vk.sceneExtent.width;
            pvp.height = (float)s_vk.sceneExtent.height;
            pvp.minDepth = 0.0f; pvp.maxDepth = 1.0f;
            psc.offset.x = 0; psc.offset.y = 0; psc.extent = s_vk.sceneExtent;

            /* Pass 3: Tonemap -> PostLDR (dither deferred to final CAS pass) */
            csets[0] = s_vk.sceneDescSet;
            csets[1] = (bloomRan && s_vk.bloomDescSets[0]) ? s_vk.bloomDescSets[0] : s_vk.sceneDescSet;
            csets[2] = (aoRan && aoFinalSet) ? aoFinalSet : s_vk.sceneDescSet;
            csets[3] = s_vk.autoExpDescSet ? s_vk.autoExpDescSet : s_vk.sceneDescSet;
            csets[4] = (aoRan && giFinalSet) ? giFinalSet : s_vk.sceneDescSet;
            csets[5] = s_vk.atmoDescSets[s_vk.frameIndex];
            VK_SofiaTonemap_GetFramePushConstants(r_gamma ? r_gamma->value : 1.0f, &cpush);
            if (s_vk.aoAppliedPreTranslucent) {
                cpush.flags |= 64u;
                cpush.aoStrength = 0.0f;
                cpush.ssgiStrength = 0.0f;
                cpush.flags &= ~(8u | 32u);
            } else {
                if (!aoRan) { cpush.aoStrength = 0.0f; cpush.flags &= ~8u; }
                if (!aoRan || !giFinalSet) { cpush.ssgiStrength = 0.0f; cpush.flags &= ~32u; }
            }
            if (!aeRan || !s_vk.autoExpDescSet) { cpush.flags &= ~16u; }
            cpush.flags &= ~2u;

            memset(&prp, 0, sizeof(prp));
            prp.sType = VK_STRUCTURE_TYPE_RENDER_PASS_BEGIN_INFO;
            prp.renderPass = s_vk.postLdrRenderPass;
            prp.framebuffer = s_vk.postLdrFB;
            prp.renderArea.extent = s_vk.sceneExtent;
            VK_GpuTimerBegin(f, VK_GPU_PASS_TONEMAP);
            qvkCmdBeginRenderPass(f->cmd, &prp, VK_SUBPASS_CONTENTS_INLINE);
            qvkCmdBindPipeline(f->cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, s_vk.compositeOffscreenPipeline);
            qvkCmdSetViewport(f->cmd, 0, 1, &pvp);
            qvkCmdSetScissor(f->cmd, 0, 1, &psc);
            qvkCmdPushConstants(f->cmd, s_vk.compositeLayout, VK_SHADER_STAGE_FRAGMENT_BIT, 0, sizeof(cpush), &cpush);
            qvkCmdBindDescriptorSets(f->cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, s_vk.compositeLayout, 0, 6, csets, 0, NULL);
            qvkCmdDraw(f->cmd, 3, 1, 0, 0);
            qvkCmdEndRenderPass(f->cmd);
            VK_GpuTimerEnd(f, VK_GPU_PASS_TONEMAP);

            /* Pass 4: FXAA or SMAA 1x -> PostAA */
            if (aaMode == SOFIA_AA_FXAA && s_vk.fxaaPipeline && s_vk.postAaFB && s_vk.postAaDescSet) {
                sofiaFxaaPC_t fpc;
                VK_SofiaTonemap_GetFxaaParams(&fpc);
                fpc.invSrcSize[0] = 1.0f / (float)s_vk.sceneExtent.width;
                fpc.invSrcSize[1] = 1.0f / (float)s_vk.sceneExtent.height;
                prp.framebuffer = s_vk.postAaFB;
                VK_GpuTimerBegin(f, VK_GPU_PASS_AA);
                qvkCmdBeginRenderPass(f->cmd, &prp, VK_SUBPASS_CONTENTS_INLINE);
                qvkCmdBindPipeline(f->cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, s_vk.fxaaPipeline);
                qvkCmdSetViewport(f->cmd, 0, 1, &pvp);
                qvkCmdSetScissor(f->cmd, 0, 1, &psc);
                qvkCmdPushConstants(f->cmd, s_vk.fxaaLayout, VK_SHADER_STAGE_FRAGMENT_BIT, 0, sizeof(fpc), &fpc);
                qvkCmdBindDescriptorSets(f->cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, s_vk.fxaaLayout, 0, 1, &s_vk.postLdrDescSet, 0, NULL);
                qvkCmdDraw(f->cmd, 3, 1, 0, 0);
                qvkCmdEndRenderPass(f->cmd);
                VK_GpuTimerEnd(f, VK_GPU_PASS_AA);
                finalPostSet = s_vk.postAaDescSet;
            } else if (aaMode == SOFIA_AA_SMAA && s_vk.smaaEdgesPipeline && s_vk.smaaWeightsPipeline && s_vk.smaaBlendPipeline &&
                       s_vk.smaaEdgesFB && s_vk.smaaBlendFB && s_vk.postAaFB && s_vk.smaaAreaDescSet && s_vk.smaaSearchDescSet) {
                sofiaSmaaPC_t spc;
                VkClearValue zclear;
                VkDescriptorSet wsets[3] = { s_vk.smaaEdgesDescSet, s_vk.smaaAreaDescSet, s_vk.smaaSearchDescSet };
                VkDescriptorSet bsets[2] = { s_vk.postLdrDescSet, s_vk.smaaBlendDescSet };
                VK_SofiaTonemap_GetSmaaParams(&spc);
                spc.rtMetrics[0] = 1.0f / (float)s_vk.sceneExtent.width;
                spc.rtMetrics[1] = 1.0f / (float)s_vk.sceneExtent.height;
                spc.rtMetrics[2] = (float)s_vk.sceneExtent.width;
                spc.rtMetrics[3] = (float)s_vk.sceneExtent.height;
                memset(&zclear, 0, sizeof(zclear));

                VK_GpuTimerBegin(f, VK_GPU_PASS_AA);
                /* 4a: Edge Detect */
                prp.renderPass = s_vk.smaaEdgesRenderPass;
                prp.framebuffer = s_vk.smaaEdgesFB;
                prp.clearValueCount = 1;
                prp.pClearValues = &zclear;
                qvkCmdBeginRenderPass(f->cmd, &prp, VK_SUBPASS_CONTENTS_INLINE);
                qvkCmdBindPipeline(f->cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, s_vk.smaaEdgesPipeline);
                qvkCmdSetViewport(f->cmd, 0, 1, &pvp);
                qvkCmdSetScissor(f->cmd, 0, 1, &psc);
                qvkCmdPushConstants(f->cmd, s_vk.smaaLayout, VK_SHADER_STAGE_FRAGMENT_BIT, 0, sizeof(spc), &spc);
                qvkCmdBindDescriptorSets(f->cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, s_vk.smaaLayout, 0, 1, &s_vk.postLdrDescSet, 0, NULL);
                qvkCmdDraw(f->cmd, 3, 1, 0, 0);
                qvkCmdEndRenderPass(f->cmd);

                /* 4b: Blend Weights */
                prp.renderPass = s_vk.smaaBlendRenderPass;
                prp.framebuffer = s_vk.smaaBlendFB;
                qvkCmdBeginRenderPass(f->cmd, &prp, VK_SUBPASS_CONTENTS_INLINE);
                qvkCmdBindPipeline(f->cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, s_vk.smaaWeightsPipeline);
                qvkCmdSetViewport(f->cmd, 0, 1, &pvp);
                qvkCmdSetScissor(f->cmd, 0, 1, &psc);
                qvkCmdPushConstants(f->cmd, s_vk.smaaLayout, VK_SHADER_STAGE_FRAGMENT_BIT, 0, sizeof(spc), &spc);
                qvkCmdBindDescriptorSets(f->cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, s_vk.smaaLayout, 0, 3, wsets, 0, NULL);
                qvkCmdDraw(f->cmd, 3, 1, 0, 0);
                qvkCmdEndRenderPass(f->cmd);

                /* 4c: Neighborhood Blend */
                prp.renderPass = s_vk.postLdrRenderPass;
                prp.framebuffer = s_vk.postAaFB;
                prp.clearValueCount = 0;
                prp.pClearValues = NULL;
                qvkCmdBeginRenderPass(f->cmd, &prp, VK_SUBPASS_CONTENTS_INLINE);
                qvkCmdBindPipeline(f->cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, s_vk.smaaBlendPipeline);
                qvkCmdSetViewport(f->cmd, 0, 1, &pvp);
                qvkCmdSetScissor(f->cmd, 0, 1, &psc);
                qvkCmdPushConstants(f->cmd, s_vk.smaaLayout, VK_SHADER_STAGE_FRAGMENT_BIT, 0, sizeof(spc), &spc);
                qvkCmdBindDescriptorSets(f->cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, s_vk.smaaLayout, 0, 2, bsets, 0, NULL);
                qvkCmdDraw(f->cmd, 3, 1, 0, 0);
                qvkCmdEndRenderPass(f->cmd);
                VK_GpuTimerEnd(f, VK_GPU_PASS_AA);
                finalPostSet = s_vk.postAaDescSet;
            }

            /* Pass 4.5: FSR 1.0 EASU (internal renderExtent -> swapExtent) */
            if (wantEasu) {
                sofiaFsrEasuPC_t epc;
                VkViewport evp;
                VkRect2D esc;
                VK_SofiaTonemap_FillFsrEasuConstants(s_vk.sceneExtent.width, s_vk.sceneExtent.height,
                                                     s_vk.swapExtent.width, s_vk.swapExtent.height, &epc);
                evp.x = 0.0f; evp.y = 0.0f;
                evp.width = (float)s_vk.swapExtent.width;
                evp.height = (float)s_vk.swapExtent.height;
                evp.minDepth = 0.0f; evp.maxDepth = 1.0f;
                esc.offset.x = 0; esc.offset.y = 0; esc.extent = s_vk.swapExtent;
                prp.renderPass = s_vk.postLdrRenderPass;
                prp.framebuffer = s_vk.postUpscaledFB;
                prp.renderArea.extent = s_vk.swapExtent;
                prp.clearValueCount = 0;
                prp.pClearValues = NULL;
                VK_GpuTimerBegin(f, VK_GPU_PASS_FSR_EASU);
                qvkCmdBeginRenderPass(f->cmd, &prp, VK_SUBPASS_CONTENTS_INLINE);
                qvkCmdBindPipeline(f->cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, s_vk.fsrEasuPipeline);
                qvkCmdSetViewport(f->cmd, 0, 1, &evp);
                qvkCmdSetScissor(f->cmd, 0, 1, &esc);
                qvkCmdPushConstants(f->cmd, s_vk.fsrEasuLayout, VK_SHADER_STAGE_FRAGMENT_BIT, 0, sizeof(epc), &epc);
                qvkCmdBindDescriptorSets(f->cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, s_vk.fsrEasuLayout, 0, 1, &finalPostSet, 0, NULL);
                qvkCmdDraw(f->cmd, 3, 1, 0, 0);
                qvkCmdEndRenderPass(f->cmd);
                VK_GpuTimerEnd(f, VK_GPU_PASS_FSR_EASU);
                finalPostSet = s_vk.postUpscaledDescSet;
                finalSrcExt  = s_vk.swapExtent;
            }
        }

        memset(&clearVal, 0, sizeof(clearVal));
        clearVal.color.float32[3] = 1.0f;

        memset(&rpbi, 0, sizeof(rpbi));
        rpbi.sType             = VK_STRUCTURE_TYPE_RENDER_PASS_BEGIN_INFO;
        rpbi.renderPass        = s_vk.renderPass;
        rpbi.framebuffer       = s_vk.framebuffers[s_vk.currentImageIndex];
        rpbi.renderArea.extent = s_vk.swapExtent;
        rpbi.clearValueCount   = 1;
        rpbi.pClearValues      = &clearVal;

        qvkCmdBeginRenderPass(f->cmd, &rpbi, VK_SUBPASS_CONTENTS_INLINE);
        s_vk.inSwapPass = qtrue;

        if (multiPass) {
            VkViewport vp;
            VkRect2D sc;
            vp.x = 0.0f; vp.y = 0.0f;
            vp.width = (float)s_vk.swapExtent.width;
            vp.height = (float)s_vk.swapExtent.height;
            vp.minDepth = 0.0f; vp.maxDepth = 1.0f;
            sc.offset.x = 0; sc.offset.y = 0; sc.extent = s_vk.swapExtent;
            casPC.invSrcSize[0] = 1.0f / (float)(finalSrcExt.width > 0 ? finalSrcExt.width : 1);
            casPC.invSrcSize[1] = 1.0f / (float)(finalSrcExt.height > 0 ? finalSrcExt.height : 1);
            casPC.frameSeed     = fmodf((float)(++s_vk.postFrameCounter) * 0.61803399f, 1.0f);
            if (!casOn) { casPC.casSharpness = 0.0f; casPC.sharpenMode = SOFIA_SHARPEN_OFF; }

            VK_GpuTimerBegin(f, VK_GPU_PASS_FINAL_CAS);
            qvkCmdBindPipeline(f->cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, s_vk.casPipeline);
            qvkCmdSetViewport(f->cmd, 0, 1, &vp);
            qvkCmdSetScissor(f->cmd, 0, 1, &sc);
            qvkCmdPushConstants(f->cmd, s_vk.casLayout, VK_SHADER_STAGE_FRAGMENT_BIT, 0, sizeof(casPC), &casPC);
            qvkCmdBindDescriptorSets(f->cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, s_vk.casLayout, 0, 1, &finalPostSet, 0, NULL);
            qvkCmdDraw(f->cmd, 3, 1, 0, 0);
            VK_GpuTimerEnd(f, VK_GPU_PASS_FINAL_CAS);
        } else if (s_vk.sceneDrawnThisFrame && s_vk.compositePipeline && s_vk.sceneDescSet &&
                   s_vk.autoExpDescSet && s_vk.atmoDescSets[s_vk.frameIndex]) {
            VkViewport vp;
            VkRect2D sc;
            sofiaTonemapPC_t cpush;
            VkDescriptorSet csets[6];
            csets[0] = s_vk.sceneDescSet;
            csets[1] = (bloomRan && s_vk.bloomDescSets[0]) ? s_vk.bloomDescSets[0] : s_vk.sceneDescSet;
            csets[2] = (aoRan && aoFinalSet) ? aoFinalSet : s_vk.sceneDescSet;
            csets[3] = s_vk.autoExpDescSet ? s_vk.autoExpDescSet : s_vk.sceneDescSet;
            csets[4] = (aoRan && giFinalSet) ? giFinalSet : s_vk.sceneDescSet;
            csets[5] = s_vk.atmoDescSets[s_vk.frameIndex];
            vp.x = 0.0f; vp.y = 0.0f;
            vp.width = (float)s_vk.swapExtent.width;
            vp.height = (float)s_vk.swapExtent.height;
            vp.minDepth = 0.0f; vp.maxDepth = 1.0f;
            sc.offset.x = 0; sc.offset.y = 0; sc.extent = s_vk.swapExtent;
            VK_SofiaTonemap_GetFramePushConstants(r_gamma ? r_gamma->value : 1.0f, &cpush);
            if (s_vk.aoAppliedPreTranslucent) {
                cpush.flags |= 64u;
                cpush.aoStrength = 0.0f;
                cpush.ssgiStrength = 0.0f;
                cpush.flags &= ~(8u | 32u);
            } else {
                if (!aoRan) { cpush.aoStrength = 0.0f; cpush.flags &= ~8u; }
                if (!aoRan || !giFinalSet) { cpush.ssgiStrength = 0.0f; cpush.flags &= ~32u; }
            }
            if (!aeRan || !s_vk.autoExpDescSet) { cpush.flags &= ~16u; }

            VK_GpuTimerBegin(f, VK_GPU_PASS_TONEMAP);
            qvkCmdBindPipeline(f->cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, s_vk.compositePipeline);
            qvkCmdSetViewport(f->cmd, 0, 1, &vp);
            qvkCmdSetScissor(f->cmd, 0, 1, &sc);
            qvkCmdPushConstants(f->cmd, s_vk.compositeLayout, VK_SHADER_STAGE_FRAGMENT_BIT, 0, sizeof(cpush), &cpush);
            qvkCmdBindDescriptorSets(f->cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, s_vk.compositeLayout, 0, 6, csets, 0, NULL);
            qvkCmdDraw(f->cmd, 3, 1, 0, 0);
            VK_GpuTimerEnd(f, VK_GPU_PASS_TONEMAP);
        }
        VK_GpuTimerBegin(f, VK_GPU_PASS_HUD_2D);

        if (atmoNeedDepth) {
            VkImageAspectFlags aspectMask =
                (s_vk.depthFormat == VK_FORMAT_D24_UNORM_S8_UINT || s_vk.depthFormat == VK_FORMAT_D32_SFLOAT_S8_UINT)
                    ? (VK_IMAGE_ASPECT_DEPTH_BIT | VK_IMAGE_ASPECT_STENCIL_BIT)
                    : VK_IMAGE_ASPECT_DEPTH_BIT;
            VkImageMemoryBarrier dbar;
            memset(&dbar, 0, sizeof(dbar));
            dbar.sType = VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER;
            dbar.srcAccessMask = VK_ACCESS_SHADER_READ_BIT;
            dbar.dstAccessMask = VK_ACCESS_DEPTH_STENCIL_ATTACHMENT_READ_BIT | VK_ACCESS_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT;
            dbar.oldLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;
            dbar.newLayout = VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL;
            dbar.srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
            dbar.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
            dbar.image = s_vk.depthImage;
            dbar.subresourceRange.aspectMask = aspectMask;
            dbar.subresourceRange.levelCount = 1;
            dbar.subresourceRange.layerCount = 1;
            qvkCmdPipelineBarrier(f->cmd, VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT,
                                  VK_PIPELINE_STAGE_EARLY_FRAGMENT_TESTS_BIT, 0, 0, NULL, 0, NULL, 1, &dbar);
        }
    }
}

void VK_BeginFrame(void) {
    vkFrameSync_t *f;
    VkResult res;
    VkCommandBufferBeginInfo cbbi;
    float curScale = r_sofiaRenderScale ? r_sofiaRenderScale->value : 1.0f;
    int curHdr = r_hdr ? r_hdr->integer : 1;
    int curMsaa = r_ext_multisample ? r_ext_multisample->integer : 1;

    if (!s_vk.initialized || s_vk.frameActive) {
        return;
    }

    if (s_vk.swapchainOutOfDate ||
        (int)s_vk.swapExtent.width != glConfig.vidWidth ||
        (int)s_vk.swapExtent.height != glConfig.vidHeight ||
        (r_swapInterval ? r_swapInterval->integer : 0) != s_vk.lastSwapInterval) {
        VK_RecreateSwapchain();
    } else if (fabsf(curScale - s_vk.lastRenderScale) > 0.001f ||
               curHdr != s_vk.lastHdr || curMsaa != s_vk.lastMsaa) {
        qvkDeviceWaitIdle(s_vk.device);
        VK_CreateSceneTargets();
    }

    if (!s_vk.swapchain || s_vk.swapExtent.width == 0 || s_vk.swapExtent.height == 0) {
        return;
    }

    f = &s_vk.frames[s_vk.frameIndex];
    qvkWaitForFences(s_vk.device, 1, &f->inFlight, VK_TRUE, UINT64_MAX);

    if (f->queryPool && f->queriesWritten) {
        uint64_t ts[VK_GPU_PASS_COUNT * 4];
        VkResult qres;
        memset(ts, 0, sizeof(ts));
        qres = qvkGetQueryPoolResults(
                s_vk.device, f->queryPool, 0, VK_GPU_PASS_COUNT * 2, sizeof(ts), ts,
                sizeof(uint64_t) * 2, VK_QUERY_RESULT_64_BIT | VK_QUERY_RESULT_WITH_AVAILABILITY_BIT);
        if (qres == VK_SUCCESS || qres == VK_NOT_READY) {
            double nsPerTick = (double)s_vk.timestampPeriod;
            int p;
            for (p = 0; p < VK_GPU_PASS_COUNT; p++) {
                uint32_t q0 = (uint32_t)p * 2u;
                uint32_t q1 = q0 + 1u;
                qboolean written = ((f->passWrittenMask & (1u << (uint32_t)p)) != 0u);
                if (written && ts[q0 * 2u + 1u] && ts[q1 * 2u + 1u] && ts[q1 * 2u] > ts[q0 * 2u]) {
                    float ms = (float)((double)(ts[q1 * 2u] - ts[q0 * 2u]) * nsPerTick * 1e-6);
                    s_vk.gpuPassLastMs[p] = ms;
                    s_vk.gpuPassAvgMs[p]  = (s_vk.gpuPassAvgMs[p] > 0.0f) ? (s_vk.gpuPassAvgMs[p] * 0.90f + ms * 0.10f) : ms;
                    if (ms > s_vk.gpuPassMaxMs[p]) {
                        s_vk.gpuPassMaxMs[p] = ms;
                    }
                    s_vk.gpuPassActive[p] = qtrue;
                } else {
                    s_vk.gpuPassLastMs[p] = 0.0f;
                    s_vk.gpuPassActive[p] = qfalse;
                }
            }
            s_vk.gpuTotalMs = s_vk.gpuPassLastMs[VK_GPU_PASS_TOTAL];
            s_vk.gpu3DMs    = s_vk.gpuPassLastMs[VK_GPU_PASS_SCENE_3D];
            s_vk.gpu2DMs    = s_vk.gpuTotalMs - s_vk.gpu3DMs;
            if (s_vk.gpu2DMs < 0.0f) {
                s_vk.gpu2DMs = 0.0f;
            }
            if (s_vk.gpuTotalMs > 0.0f) {
                s_vk.gpuHistMs[s_vk.gpuHistHead] = s_vk.gpuTotalMs;
                s_vk.gpuHistHead = (s_vk.gpuHistHead + 1) % 128;
                if (s_vk.gpuHistCount < 128) {
                    s_vk.gpuHistCount++;
                }
                if (ri.SofiaProfiler_RecordGpuNs) {
                    ri.SofiaProfiler_RecordGpuNs((int64_t)((double)s_vk.gpuTotalMs * 1000000.0));
                }
            }
        }
        f->queriesWritten = qfalse;
    }
    f->passWrittenMask = 0u;

    res = qvkAcquireNextImageKHR(s_vk.device, s_vk.swapchain, UINT64_MAX, f->imageAvailable, VK_NULL_HANDLE, &s_vk.currentImageIndex);
    if (res == VK_ERROR_OUT_OF_DATE_KHR) {
        VK_RecreateSwapchain();
        return;
    }
    if (res != VK_SUCCESS && res != VK_SUBOPTIMAL_KHR) {
        return;
    }

    qvkResetFences(s_vk.device, 1, &f->inFlight);
    qvkResetCommandBuffer(f->cmd, 0);
    f->vbOffset = 0;
    f->ibOffset = 0;

    memset(&cbbi, 0, sizeof(cbbi));
    cbbi.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO;
    cbbi.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT;
    qvkBeginCommandBuffer(f->cmd, &cbbi);

    if (f->queryPool) {
        qvkCmdResetQueryPool(f->cmd, f->queryPool, 0, VK_GPU_PASS_COUNT * 2);
        VK_GpuTimerBegin(f, VK_GPU_PASS_TOTAL);
    }

    s_vk.viewport.x        = 0.0f;
    s_vk.viewport.y        = 0.0f;
    s_vk.viewport.width    = (float)s_vk.swapExtent.width;
    s_vk.viewport.height   = (float)s_vk.swapExtent.height;
    s_vk.viewport.minDepth = 0.0f;
    s_vk.viewport.maxDepth = 1.0f;

    s_vk.scissor.offset.x      = 0;
    s_vk.scissor.offset.y      = 0;
    s_vk.scissor.extent        = s_vk.swapExtent;

    s_vk.frameActive = qtrue;
    s_vk.inScenePass = qfalse;
    s_vk.inSwapPass  = qfalse;
    s_vk.sceneDrawnThisFrame = qfalse;
    s_vk.aoAppliedPreTranslucent = qfalse;
    s_vk.numShadowDraws = 0u;
    s_vk.numShadowEntities = 0u;
    s_vk.curEntitySlot = -1;
    s_vk.curEntityDynamic = qfalse;
    s_vk.curEntitySkipShadow = qfalse;
    s_vk.depthResolvedThisView = qfalse;
    s_vk.nextSoftMode = 0u;
}

void VK_EndFrame(void) {
    vkFrameSync_t *f;
    VkSubmitInfo si;
    VkPipelineStageFlags waitStage = VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT;
    VkPresentInfoKHR pi;
    VkResult res;

    if (!s_vk.initialized || !s_vk.frameActive) {
        return;
    }

    f = &s_vk.frames[s_vk.frameIndex];
    VK_EnsureSwapPass();
    VK_SofiaImgui_Render(f->cmd);
    qvkCmdEndRenderPass(f->cmd);
    s_vk.inSwapPass = qfalse;

    VK_GpuTimerEnd(f, VK_GPU_PASS_HUD_2D);
    if (f->queryPool) {
        VK_GpuTimerEnd(f, VK_GPU_PASS_TOTAL);
        f->queriesWritten = qtrue;
    }
    qvkEndCommandBuffer(f->cmd);

    memset(&si, 0, sizeof(si));
    si.sType                = VK_STRUCTURE_TYPE_SUBMIT_INFO;
    si.waitSemaphoreCount   = 1;
    si.pWaitSemaphores      = &f->imageAvailable;
    si.pWaitDstStageMask    = &waitStage;
    si.commandBufferCount   = 1;
    si.pCommandBuffers      = &f->cmd;
    si.signalSemaphoreCount = 1;
    si.pSignalSemaphores    = &f->renderFinished;

    qvkQueueSubmit(s_vk.graphicsQueue, 1, &si, f->inFlight);

    memset(&pi, 0, sizeof(pi));
    pi.sType              = VK_STRUCTURE_TYPE_PRESENT_INFO_KHR;
    pi.waitSemaphoreCount = 1;
    pi.pWaitSemaphores    = &f->renderFinished;
    pi.swapchainCount     = 1;
    pi.pSwapchains        = &s_vk.swapchain;
    pi.pImageIndices      = &s_vk.currentImageIndex;

    res = qvkQueuePresentKHR(s_vk.presentQueue, &pi);
    if (res == VK_ERROR_OUT_OF_DATE_KHR || res == VK_SUBOPTIMAL_KHR) {
        s_vk.swapchainOutOfDate = qtrue;
    }

    s_vk.frameActive = qfalse;
    s_vk.frameIndex  = (s_vk.frameIndex + 1) % VK_MAX_FRAMES_IN_FLIGHT;
}

void VK_Set2DWindow(int x, int y, int w, int h, float left, float right, float bottom, float top) {
    int vkY = glConfig.vidHeight - (y + h);
    if (vkY < 0) vkY = 0;

    s_vk.viewport.x        = (float)x;
    s_vk.viewport.y        = (float)vkY;
    s_vk.viewport.width    = (float)(w > 0 ? w : 1);
    s_vk.viewport.height   = (float)(h > 0 ? h : 1);
    s_vk.viewport.minDepth = 0.0f;
    s_vk.viewport.maxDepth = 1.0f;

    VK_SetScissor(x, y, w, h);

    s_vk.push2D.ortho[0] = 2.0f / (right - left);
    s_vk.push2D.ortho[1] = 2.0f / (bottom - top);
    s_vk.push2D.ortho[2] = -(right + left) / (right - left);
    s_vk.push2D.ortho[3] = -(bottom + top) / (bottom - top);
}

void VK_SetScissor(int x, int y, int w, int h) {
    int vkY = glConfig.vidHeight - (y + h);
    if (x < 0) { w += x; x = 0; }
    if (vkY < 0) { h += vkY; vkY = 0; }
    if (w < 0) w = 0;
    if (h < 0) h = 0;
    if (x + w > (int)s_vk.swapExtent.width)  w = (int)s_vk.swapExtent.width - x;
    if (vkY + h > (int)s_vk.swapExtent.height) h = (int)s_vk.swapExtent.height - vkY;
    if (w < 0) w = 0;
    if (h < 0) h = 0;

    s_vk.scissor.offset.x      = x;
    s_vk.scissor.offset.y      = vkY;
    s_vk.scissor.extent.width  = (uint32_t)w;
    s_vk.scissor.extent.height = (uint32_t)h;
}

static float VK_GetInvGamma(unsigned int stateBits) {
    float g;
    if ((stateBits & GLS_SRCBLEND_BITS) == GLS_SRCBLEND_ONE &&
        (stateBits & GLS_DSTBLEND_BITS) == GLS_DSTBLEND_ONE) {
        return 1.0f;
    }
    g = (r_gamma && r_gamma->value > 0.1f) ? r_gamma->value : 1.0f;
    if (g < 0.5f) g = 0.5f;
    if (g > 3.0f) g = 3.0f;
    return 1.0f / g;
}

void VK_Draw2D(
    unsigned int texnum,
    unsigned int stateBits,
    const vkVertex2D_t *verts,
    int numVerts,
    const unsigned int *indices,
    int numIndices)
{
    vkFrameSync_t *f;
    uint32_t vbBytes, ibBytes, vbOff, ibOff;
    VkPipeline pipeline;
    VkDescriptorSet descSet;
    VkDeviceSize devOffset;
    unsigned int atest;

    if (!s_vk.initialized || numVerts <= 0 || numIndices <= 0) {
        return;
    }
    if (!s_vk.frameActive) {
        VK_BeginFrame();
        if (!s_vk.frameActive) {
            return;
        }
    }
    VK_EnsureSwapPass();

    f = &s_vk.frames[s_vk.frameIndex];
    vbBytes = (uint32_t)(numVerts * (int)sizeof(vkVertex2D_t));
    ibBytes = (uint32_t)(numIndices * (int)sizeof(unsigned int));
    vbOff   = (f->vbOffset + 15u) & ~15u;
    ibOff   = (f->ibOffset + 15u) & ~15u;

    if (vbOff + vbBytes > VK_RING_VB_SIZE || ibOff + ibBytes > VK_RING_IB_SIZE) {
        static qboolean warnedRingOverflow = qfalse;
        if (!warnedRingOverflow) {
            ri.Printf(PRINT_WARNING, "Vulkan: 3D ring buffer overflow (vb=%u/%u ib=%u/%u), dropping draw\n",
                vbOff + vbBytes, (unsigned)VK_RING_VB_SIZE, ibOff + ibBytes, (unsigned)VK_RING_IB_SIZE);
            warnedRingOverflow = qtrue;
        }
        return;
    }

    memcpy((byte *)f->vbMapped + vbOff, verts, vbBytes);
    memcpy((byte *)f->ibMapped + ibOff, indices, ibBytes);
    f->vbOffset = vbOff + vbBytes;
    f->ibOffset = ibOff + ibBytes;

    pipeline = VK_GetOrCreatePipeline(stateBits);
    if (!pipeline) {
        return;
    }

    if (texnum == 0 || texnum >= VK_MAX_TEXTURES || !s_vk.textures[texnum].used) {
        texnum = 1;
        if (!s_vk.textures[texnum].used) {
            return;
        }
    }
    descSet = s_vk.textures[texnum].descSet;

    atest = stateBits & GLS_ATEST_BITS;
    if (atest == GLS_ATEST_GT_0)      s_vk.push2D.alphaTestMode = 1u;
    else if (atest == GLS_ATEST_LT_80) s_vk.push2D.alphaTestMode = 2u;
    else if (atest == GLS_ATEST_GE_80) s_vk.push2D.alphaTestMode = 3u;
    else                               s_vk.push2D.alphaTestMode = 0u;
    s_vk.push2D.invGamma = VK_GetInvGamma(stateBits);

    qvkCmdBindPipeline(f->cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, pipeline);
    qvkCmdSetViewport(f->cmd, 0, 1, &s_vk.viewport);
    qvkCmdSetScissor(f->cmd, 0, 1, &s_vk.scissor);
    qvkCmdPushConstants(f->cmd, s_vk.pipelineLayout,
                        VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT,
                        0, sizeof(vkPush2D_t), &s_vk.push2D);
    qvkCmdBindDescriptorSets(f->cmd, VK_PIPELINE_BIND_POINT_GRAPHICS,
                             s_vk.pipelineLayout, 0, 1, &descSet, 0, NULL);

    devOffset = vbOff;
    qvkCmdBindVertexBuffers(f->cmd, 0, 1, &f->vb, &devOffset);
    qvkCmdBindIndexBuffer(f->cmd, f->ib, ibOff, VK_INDEX_TYPE_UINT32);
    qvkCmdDrawIndexed(f->cmd, (uint32_t)numIndices, 1, 0, 0, 0);
    if (!s_vk.curEntitySkipShadow &&
        !(stateBits & (GLS_SRCBLEND_BITS | GLS_DSTBLEND_BITS)) &&
        s_vk.numShadowDraws < VK_MAX_SHADOW_DRAWS &&
        VK_SofiaTonemap_GetShadowMode() != SOFIA_SHADOW_OFF) {
        vkShadowCasterDraw_t *sd = &s_vk.shadowDraws[s_vk.numShadowDraws++];
        sd->vbOffset   = (VkDeviceSize)vbOff;
        sd->ibOffset   = (VkDeviceSize)ibOff;
        sd->numIndices = (uint32_t)numIndices;
        sd->entitySlot = s_vk.curEntitySlot;
        memcpy(sd->modelMat, s_vk.curEntityModelMat, sizeof(sd->modelMat));
    }
}

static void VK_UploadImageBytes(vkTexture_t *t, int width, int height, const byte *rgba) {
    VkDeviceSize size = (VkDeviceSize)width * (VkDeviceSize)height * 4u;
    VkCommandBufferBeginInfo cbbi;
    VkImageMemoryBarrier barrier;
    VkBufferImageCopy region;
    VkSubmitInfo si;

    uint32_t mipCount = t->mipLevels > 0 ? t->mipLevels : 1u;

    if (size == 0 || size > VK_STAGING_SIZE) {
        return;
    }

    memcpy(s_vk.stagingMapped, rgba, (size_t)size);

    qvkResetCommandBuffer(s_vk.uploadCmd, 0);
    memset(&cbbi, 0, sizeof(cbbi));
    cbbi.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO;
    cbbi.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT;
    qvkBeginCommandBuffer(s_vk.uploadCmd, &cbbi);

    memset(&barrier, 0, sizeof(barrier));
    barrier.sType               = VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER;
    barrier.oldLayout           = VK_IMAGE_LAYOUT_UNDEFINED;
    barrier.newLayout           = VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL;
    barrier.srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
    barrier.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
    barrier.image               = t->image;
    barrier.subresourceRange.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
    barrier.subresourceRange.baseMipLevel = 0;
    barrier.subresourceRange.levelCount = mipCount;
    barrier.subresourceRange.layerCount = 1;
    barrier.dstAccessMask       = VK_ACCESS_TRANSFER_WRITE_BIT;

    qvkCmdPipelineBarrier(s_vk.uploadCmd,
                          VK_PIPELINE_STAGE_TOP_OF_PIPE_BIT, VK_PIPELINE_STAGE_TRANSFER_BIT,
                          0, 0, NULL, 0, NULL, 1, &barrier);

    memset(&region, 0, sizeof(region));
    region.imageSubresource.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
    region.imageSubresource.mipLevel   = 0;
    region.imageSubresource.layerCount = 1;
    region.imageExtent.width           = (uint32_t)width;
    region.imageExtent.height          = (uint32_t)height;
    region.imageExtent.depth           = 1;
    qvkCmdCopyBufferToImage(s_vk.uploadCmd, s_vk.stagingBuf, t->image,
                            VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, 1, &region);

    if (mipCount > 1u && qvkCmdBlitImage) {
        int32_t mipW = width;
        int32_t mipH = height;
        uint32_t level;
        for (level = 1u; level < mipCount; level++) {
            int32_t nextW = mipW > 1 ? mipW / 2 : 1;
            int32_t nextH = mipH > 1 ? mipH / 2 : 1;
            VkImageBlit blit;

            barrier.subresourceRange.baseMipLevel = level - 1u;
            barrier.subresourceRange.levelCount   = 1;
            barrier.oldLayout     = VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL;
            barrier.newLayout     = VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL;
            barrier.srcAccessMask = VK_ACCESS_TRANSFER_WRITE_BIT;
            barrier.dstAccessMask = VK_ACCESS_TRANSFER_READ_BIT;
            qvkCmdPipelineBarrier(s_vk.uploadCmd,
                                  VK_PIPELINE_STAGE_TRANSFER_BIT, VK_PIPELINE_STAGE_TRANSFER_BIT,
                                  0, 0, NULL, 0, NULL, 1, &barrier);

            memset(&blit, 0, sizeof(blit));
            blit.srcSubresource.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
            blit.srcSubresource.mipLevel   = level - 1u;
            blit.srcSubresource.layerCount = 1;
            blit.srcOffsets[1].x = mipW;
            blit.srcOffsets[1].y = mipH;
            blit.srcOffsets[1].z = 1;
            blit.dstSubresource.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
            blit.dstSubresource.mipLevel   = level;
            blit.dstSubresource.layerCount = 1;
            blit.dstOffsets[1].x = nextW;
            blit.dstOffsets[1].y = nextH;
            blit.dstOffsets[1].z = 1;
            qvkCmdBlitImage(s_vk.uploadCmd,
                            t->image, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL,
                            t->image, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL,
                            1, &blit, VK_FILTER_LINEAR);

            barrier.oldLayout     = VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL;
            barrier.newLayout     = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;
            barrier.srcAccessMask = VK_ACCESS_TRANSFER_READ_BIT;
            barrier.dstAccessMask = VK_ACCESS_SHADER_READ_BIT;
            qvkCmdPipelineBarrier(s_vk.uploadCmd,
                                  VK_PIPELINE_STAGE_TRANSFER_BIT, VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT,
                                  0, 0, NULL, 0, NULL, 1, &barrier);

            mipW = nextW;
            mipH = nextH;
        }
        barrier.subresourceRange.baseMipLevel = mipCount - 1u;
        barrier.subresourceRange.levelCount   = 1;
        barrier.oldLayout     = VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL;
        barrier.newLayout     = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;
        barrier.srcAccessMask = VK_ACCESS_TRANSFER_WRITE_BIT;
        barrier.dstAccessMask = VK_ACCESS_SHADER_READ_BIT;
        qvkCmdPipelineBarrier(s_vk.uploadCmd,
                              VK_PIPELINE_STAGE_TRANSFER_BIT, VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT,
                              0, 0, NULL, 0, NULL, 1, &barrier);
    } else {
        barrier.subresourceRange.baseMipLevel = 0;
        barrier.subresourceRange.levelCount   = mipCount;
        barrier.oldLayout     = VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL;
        barrier.newLayout     = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;
        barrier.srcAccessMask = VK_ACCESS_TRANSFER_WRITE_BIT;
        barrier.dstAccessMask = VK_ACCESS_SHADER_READ_BIT;

        qvkCmdPipelineBarrier(s_vk.uploadCmd,
                              VK_PIPELINE_STAGE_TRANSFER_BIT, VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT,
                              0, 0, NULL, 0, NULL, 1, &barrier);
    }

    qvkEndCommandBuffer(s_vk.uploadCmd);

    memset(&si, 0, sizeof(si));
    si.sType              = VK_STRUCTURE_TYPE_SUBMIT_INFO;
    si.commandBufferCount = 1;
    si.pCommandBuffers    = &s_vk.uploadCmd;
    qvkQueueSubmit(s_vk.graphicsQueue, 1, &si, VK_NULL_HANDLE);
    qvkQueueWaitIdle(s_vk.graphicsQueue);
}

unsigned int VK_CreateTexture(int width, int height, const byte *rgba, qboolean mipmap, int wrapX, int wrapY) {
    int slot = -1, i;
    vkTexture_t *t;
    VkImageCreateInfo ici;
    VkMemoryRequirements memReq;
    VkMemoryAllocateInfo mai;
    uint32_t memType;
    VkImageViewCreateInfo ivci;
    VkSamplerCreateInfo sci;
    VkDescriptorSetAllocateInfo dsai;
    VkDescriptorImageInfo dii;
    VkWriteDescriptorSet wds;

    uint32_t mipLevels = 1u;

    if (!s_vk.initialized || width <= 0 || height <= 0 || !rgba) {
        return 0;
    }

    if (mipmap && qvkCmdBlitImage) {
        VkFormatProperties fp;
        qvkGetPhysicalDeviceFormatProperties(s_vk.physDevice, VK_FORMAT_R8G8B8A8_UNORM, &fp);
        if ((fp.optimalTilingFeatures &
             (VK_FORMAT_FEATURE_BLIT_SRC_BIT | VK_FORMAT_FEATURE_BLIT_DST_BIT | VK_FORMAT_FEATURE_SAMPLED_IMAGE_FILTER_LINEAR_BIT)) ==
            (VK_FORMAT_FEATURE_BLIT_SRC_BIT | VK_FORMAT_FEATURE_BLIT_DST_BIT | VK_FORMAT_FEATURE_SAMPLED_IMAGE_FILTER_LINEAR_BIT)) {
            int mw = width, mh = height;
            while (mw > 1 || mh > 1) {
                mw = mw > 1 ? mw / 2 : 1;
                mh = mh > 1 ? mh / 2 : 1;
                mipLevels++;
            }
        }
    }

    for (i = 1; i < VK_MAX_TEXTURES; i++) {
        if (!s_vk.textures[i].used) {
            slot = i;
            break;
        }
    }
    if (slot < 0) {
        return 0;
    }

    t = &s_vk.textures[slot];
    memset(t, 0, sizeof(*t));
    t->width     = width;
    t->height    = height;
    t->mipLevels = mipLevels;

    memset(&ici, 0, sizeof(ici));
    ici.sType         = VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO;
    ici.imageType     = VK_IMAGE_TYPE_2D;
    ici.format        = VK_FORMAT_R8G8B8A8_UNORM;
    ici.extent.width  = (uint32_t)width;
    ici.extent.height = (uint32_t)height;
    ici.extent.depth  = 1;
    ici.mipLevels     = mipLevels;
    ici.arrayLayers   = 1;
    ici.samples       = VK_SAMPLE_COUNT_1_BIT;
    ici.tiling        = VK_IMAGE_TILING_OPTIMAL;
    ici.usage         = VK_IMAGE_USAGE_TRANSFER_DST_BIT | VK_IMAGE_USAGE_SAMPLED_BIT |
                        (mipLevels > 1u ? VK_IMAGE_USAGE_TRANSFER_SRC_BIT : 0u);
    ici.sharingMode   = VK_SHARING_MODE_EXCLUSIVE;
    ici.initialLayout = VK_IMAGE_LAYOUT_UNDEFINED;

    if (qvkCreateImage(s_vk.device, &ici, NULL, &t->image) != VK_SUCCESS) {
        return 0;
    }

    qvkGetImageMemoryRequirements(s_vk.device, t->image, &memReq);
    memType = VK_FindMemoryType(memReq.memoryTypeBits, VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT);
    if (memType == UINT32_MAX) {
        qvkDestroyImage(s_vk.device, t->image, NULL);
        return 0;
    }

    memset(&mai, 0, sizeof(mai));
    mai.sType           = VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO;
    mai.allocationSize  = memReq.size;
    mai.memoryTypeIndex = memType;
    if (qvkAllocateMemory(s_vk.device, &mai, NULL, &t->memory) != VK_SUCCESS) {
        qvkDestroyImage(s_vk.device, t->image, NULL);
        return 0;
    }
    qvkBindImageMemory(s_vk.device, t->image, t->memory, 0);

    VK_UploadImageBytes(t, width, height, rgba);

    memset(&ivci, 0, sizeof(ivci));
    ivci.sType    = VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO;
    ivci.image    = t->image;
    ivci.viewType = VK_IMAGE_VIEW_TYPE_2D;
    ivci.format   = VK_FORMAT_R8G8B8A8_UNORM;
    ivci.subresourceRange.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
    ivci.subresourceRange.levelCount = mipLevels;
    ivci.subresourceRange.layerCount = 1;
    qvkCreateImageView(s_vk.device, &ivci, NULL, &t->view);

    memset(&sci, 0, sizeof(sci));
    sci.sType        = VK_STRUCTURE_TYPE_SAMPLER_CREATE_INFO;
    sci.magFilter    = VK_FILTER_LINEAR;
    sci.minFilter    = VK_FILTER_LINEAR;
    sci.mipmapMode   = VK_SAMPLER_MIPMAP_MODE_LINEAR;
    sci.addressModeU = (wrapX == GL_CLAMP || wrapX == GL_CLAMP_TO_EDGE) ? VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE : VK_SAMPLER_ADDRESS_MODE_REPEAT;
    sci.addressModeV = (wrapY == GL_CLAMP || wrapY == GL_CLAMP_TO_EDGE) ? VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE : VK_SAMPLER_ADDRESS_MODE_REPEAT;
    sci.addressModeW = VK_SAMPLER_ADDRESS_MODE_REPEAT;
    sci.minLod       = 0.0f;
    sci.maxLod       = (float)mipLevels;
    if (mipmap && s_vk.physFeatures.samplerAnisotropy &&
        r_ext_texture_filter_anisotropic && r_ext_texture_filter_anisotropic->integer) {
        float aniso = r_ext_max_anisotropy ? r_ext_max_anisotropy->value : 16.0f;
        float maxDev = s_vk.physProps.limits.maxSamplerAnisotropy;
        if (aniso > 16.0f) aniso = 16.0f;
        if (aniso > maxDev) aniso = maxDev;
        if (aniso > 1.0f) {
            sci.anisotropyEnable = VK_TRUE;
            sci.maxAnisotropy    = aniso;
        }
        if (r_mipLodBias) {
            sci.mipLodBias = r_mipLodBias->value;
        }
    }
    qvkCreateSampler(s_vk.device, &sci, NULL, &t->sampler);

    memset(&dsai, 0, sizeof(dsai));
    dsai.sType              = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO;
    dsai.descriptorPool     = s_vk.descPool;
    dsai.descriptorSetCount = 1;
    dsai.pSetLayouts        = &s_vk.descSetLayout;
    qvkAllocateDescriptorSets(s_vk.device, &dsai, &t->descSet);

    dii.sampler     = t->sampler;
    dii.imageView   = t->view;
    dii.imageLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;

    memset(&wds, 0, sizeof(wds));
    wds.sType           = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET;
    wds.dstSet          = t->descSet;
    wds.dstBinding      = 0;
    wds.descriptorCount = 1;
    wds.descriptorType  = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER;
    wds.pImageInfo      = &dii;
    qvkUpdateDescriptorSets(s_vk.device, 1, &wds, 0, NULL);

    t->used = qtrue;
    return (unsigned int)slot;
}

void VK_UpdateTexture(unsigned int texnum, int width, int height, const byte *rgba) {
    vkTexture_t *t;
    if (!s_vk.initialized || texnum == 0 || texnum >= VK_MAX_TEXTURES || !rgba) {
        return;
    }
    t = &s_vk.textures[texnum];
    if (!t->used || t->width != width || t->height != height) {
        return;
    }
    qvkDeviceWaitIdle(s_vk.device);
    VK_UploadImageBytes(t, width, height, rgba);
}

void VK_DestroyTexture(unsigned int texnum) {
    vkTexture_t *t;
    if (!s_vk.device || texnum == 0 || texnum >= VK_MAX_TEXTURES) {
        return;
    }
    t = &s_vk.textures[texnum];
    if (!t->used) {
        return;
    }
    if (t->descSet) {
        qvkDeviceWaitIdle(s_vk.device);
        qvkFreeDescriptorSets(s_vk.device, s_vk.descPool, 1, &t->descSet);
    }
    if (t->sampler) qvkDestroySampler(s_vk.device, t->sampler, NULL);
    if (t->view)    qvkDestroyImageView(s_vk.device, t->view, NULL);
    if (t->image)   qvkDestroyImage(s_vk.device, t->image, NULL);
    if (t->memory)  qvkFreeMemory(s_vk.device, t->memory, NULL);
    memset(t, 0, sizeof(*t));
}

void VK_DestroyAllTextures(void) {
    unsigned int i;
    for (i = 1; i < VK_MAX_TEXTURES; i++) {
        VK_DestroyTexture(i);
    }
}

void VK_ClearAttachments(qboolean clearColor, const float color[4], qboolean clearDepth) {
    vkFrameSync_t *f;
    VkClearAttachment atts[2];
    VkClearRect rect;
    uint32_t count = 0;

    if (!s_vk.initialized || (!clearColor && !clearDepth)) {
        return;
    }
    if (!s_vk.frameActive) {
        VK_BeginFrame();
        if (!s_vk.frameActive) {
            return;
        }
    }
    VK_EnsureScenePass();

    if (clearColor) {
        memset(&atts[count], 0, sizeof(VkClearAttachment));
        atts[count].aspectMask     = VK_IMAGE_ASPECT_COLOR_BIT;
        atts[count].colorAttachment = 0;
        if (color) {
            atts[count].clearValue.color.float32[0] = color[0];
            atts[count].clearValue.color.float32[1] = color[1];
            atts[count].clearValue.color.float32[2] = color[2];
            atts[count].clearValue.color.float32[3] = color[3];
        } else {
            atts[count].clearValue.color.float32[3] = 1.0f;
        }
        count++;
    }

    if (clearDepth) {
        s_vk.depthResolvedThisView = qfalse;
        memset(&atts[count], 0, sizeof(VkClearAttachment));
        atts[count].aspectMask = (s_vk.depthFormat == VK_FORMAT_D24_UNORM_S8_UINT || s_vk.depthFormat == VK_FORMAT_D32_SFLOAT_S8_UINT)
                                     ? (VK_IMAGE_ASPECT_DEPTH_BIT | VK_IMAGE_ASPECT_STENCIL_BIT)
                                     : VK_IMAGE_ASPECT_DEPTH_BIT;
        atts[count].clearValue.depthStencil.depth   = 0.0f;
        atts[count].clearValue.depthStencil.stencil = 0;
        count++;
    }

    memset(&rect, 0, sizeof(rect));
    rect.rect           = s_vk.scissor;
    rect.baseArrayLayer = 0;
    rect.layerCount     = 1;

    if (rect.rect.extent.width == 0 || rect.rect.extent.height == 0) {
        rect.rect.offset.x = 0;
        rect.rect.offset.y = 0;
        rect.rect.extent   = s_vk.sceneExtent;
    }

    f = &s_vk.frames[s_vk.frameIndex];
    qvkCmdClearAttachments(f->cmd, count, atts, 1, &rect);
}

void VK_Set3DViewport(int x, int y, int w, int h) {
    float sx = (s_vk.swapExtent.width > 0) ? ((float)s_vk.sceneExtent.width / (float)s_vk.swapExtent.width) : 1.0f;
    float sy = (s_vk.swapExtent.height > 0) ? ((float)s_vk.sceneExtent.height / (float)s_vk.swapExtent.height) : 1.0f;
    int vx = (int)lroundf((float)x * sx);
    int vw = (int)lroundf((float)w * sx);
    int vh = (int)lroundf((float)h * sy);
    int vy = (int)s_vk.sceneExtent.height - (int)lroundf((float)(y + h) * sy);
    if (vx < 0) { vw += vx; vx = 0; }
    if (vy < 0) { vh += vy; vy = 0; }
    if (vw < 1) vw = 1;
    if (vh < 1) vh = 1;

    s_vk.viewport.x      = (float)vx;
    s_vk.viewport.y      = (float)vy;
    s_vk.viewport.width  = (float)vw;
    s_vk.viewport.height = (float)vh;

    s_vk.scissor.offset.x      = vx;
    s_vk.scissor.offset.y      = vy;
    s_vk.scissor.extent.width  = (uint32_t)vw;
    s_vk.scissor.extent.height = (uint32_t)vh;
}

void VK_SetDepthRange(float minDepth, float maxDepth) {
    s_vk.viewport.minDepth = minDepth;
    s_vk.viewport.maxDepth = maxDepth;
}

void VK_SetProjectionMatrix(const float m[16]) {
    memcpy(s_vk.projMatrix, m, sizeof(s_vk.projMatrix));
    if (fabsf(m[15]) < 0.5f && fabsf(m[0]) > 1e-4f && fabsf(m[5]) > 1e-4f) {
        s_vk.viewTanHalfFovX = 1.0f / fabsf(m[0]);
        s_vk.viewTanHalfFovY = 1.0f / fabsf(m[5]);
    }
}

void VK_SetShadowEntityInfo(
    int entityIndex, qboolean isDynamic, qboolean skipShadow,
    const float origin[3], const float axis[3][3], float radius, const float lightDir[3])
{
    s_vk.curEntityDynamic    = isDynamic;
    s_vk.curEntitySkipShadow = skipShadow;
    if (!isDynamic || skipShadow || !origin || !axis) {
        s_vk.curEntitySlot = -1;
        return;
    }

    /* Column-major 4x4 model matrix from id Tech 3 origin + 3x3 axis */
    s_vk.curEntityModelMat[0]  = axis[0][0]; s_vk.curEntityModelMat[1]  = axis[0][1]; s_vk.curEntityModelMat[2]  = axis[0][2]; s_vk.curEntityModelMat[3]  = 0.0f;
    s_vk.curEntityModelMat[4]  = axis[1][0]; s_vk.curEntityModelMat[5]  = axis[1][1]; s_vk.curEntityModelMat[6]  = axis[1][2]; s_vk.curEntityModelMat[7]  = 0.0f;
    s_vk.curEntityModelMat[8]  = axis[2][0]; s_vk.curEntityModelMat[9]  = axis[2][1]; s_vk.curEntityModelMat[10] = axis[2][2]; s_vk.curEntityModelMat[11] = 0.0f;
    s_vk.curEntityModelMat[12] = origin[0];  s_vk.curEntityModelMat[13] = origin[1];  s_vk.curEntityModelMat[14] = origin[2];  s_vk.curEntityModelMat[15] = 1.0f;

    for (uint32_t i = 0; i < s_vk.numShadowEntities; i++) {
        if (s_vk.shadowEntities[i].entityIndex == entityIndex) {
            s_vk.curEntitySlot = (int)i;
            return;
        }
    }
    if (s_vk.numShadowEntities < VK_MAX_SHADOW_ENTITIES) {
        uint32_t slot = s_vk.numShadowEntities++;
        vkShadowEntityEntry_t *ent = &s_vk.shadowEntities[slot];
        float dx = origin[0] - s_vk.camOrigin[0];
        float dy = origin[1] - s_vk.camOrigin[1];
        float dz = origin[2] - s_vk.camOrigin[2];
        ent->entityIndex = entityIndex;
        ent->origin[0]   = origin[0];
        ent->origin[1]   = origin[1];
        ent->origin[2]   = origin[2];
        ent->radius      = radius;
        ent->distSq      = dx * dx + dy * dy + dz * dz;
        if (entityIndex >= 0 && entityIndex < 1024 && lightDir) {
            if (!s_vk.smoothedLightValid[entityIndex]) {
                s_vk.smoothedLightDirs[entityIndex][0] = lightDir[0];
                s_vk.smoothedLightDirs[entityIndex][1] = lightDir[1];
                s_vk.smoothedLightDirs[entityIndex][2] = lightDir[2];
                s_vk.smoothedLightValid[entityIndex] = qtrue;
            }
            VK_SofiaTonemap_SmoothLightDir(s_vk.smoothedLightDirs[entityIndex], lightDir, 0.016f, 6.0f, 35.0f);
            memcpy(ent->lightDir, s_vk.smoothedLightDirs[entityIndex], sizeof(ent->lightDir));
        } else {
            ent->lightDir[0] = 0.35f; ent->lightDir[1] = 0.35f; ent->lightDir[2] = 0.87f;
        }
        s_vk.curEntitySlot = (int)slot;
    } else {
        s_vk.curEntitySlot = -1;
    }
}

void VK_SetCameraBasis(const float origin[3], const float forward[3], const float right[3], const float up[3], const float sunDir[3], float timeSec) {
    if (origin)  memcpy(s_vk.camOrigin,    origin,  sizeof(s_vk.camOrigin));
    if (forward) memcpy(s_vk.camForward,   forward, sizeof(s_vk.camForward));
    if (right)   memcpy(s_vk.camRight,     right,   sizeof(s_vk.camRight));
    if (up)      memcpy(s_vk.camUp,        up,      sizeof(s_vk.camUp));
    if (sunDir)  memcpy(s_vk.engineSunDir, sunDir,  sizeof(s_vk.engineSunDir));
    s_vk.frameTimeSec = timeSec;
}

void VK_SetModelViewMatrix(const float m[16]) {
    memcpy(s_vk.mvMatrix, m, sizeof(s_vk.mvMatrix));
}

void VK_SetFog(qboolean enabled, const float color[3], float start, float end) {
    s_vk.fogEnabled = enabled;
    if (enabled && color) {
        s_vk.fogColor[0] = color[0];
        s_vk.fogColor[1] = color[1];
        s_vk.fogColor[2] = color[2];
        s_vk.fogStart    = start;
        s_vk.fogEnd      = end;
    }
}

void VK_SetStencilMode(int mode) {
    s_vk.stencilMode = mode;
}

void VK_SetClipPlane(qboolean enabled, const float eyePlane[4]) {
    s_vk.clipEnabled = enabled;
    if (enabled && eyePlane) {
        s_vk.clipEyePlane[0] = eyePlane[0];
        s_vk.clipEyePlane[1] = eyePlane[1];
        s_vk.clipEyePlane[2] = eyePlane[2];
        s_vk.clipEyePlane[3] = eyePlane[3];
    }
}

void VK_SetViewDepthBounds(float zNear, float zFar) {
    s_vk.viewZNear = (zNear > 0.001f) ? zNear : 4.0f;
    s_vk.viewZFar  = (zFar > s_vk.viewZNear + 1.0f) ? zFar : 2048.0f;
}

void VK_SetSoftParticleState(unsigned int softMode, float softRange) {
    s_vk.nextSoftMode  = softMode;
    s_vk.nextSoftRange = softRange;
}

static void VK_SnapshotSceneDepth(void) {
    vkFrameSync_t *f = &s_vk.frames[s_vk.frameIndex];
    VkImageAspectFlags aspectMask =
        (s_vk.depthFormat == VK_FORMAT_D24_UNORM_S8_UINT || s_vk.depthFormat == VK_FORMAT_D32_SFLOAT_S8_UINT)
            ? (VK_IMAGE_ASPECT_DEPTH_BIT | VK_IMAGE_ASPECT_STENCIL_BIT)
            : VK_IMAGE_ASPECT_DEPTH_BIT;
    VkImageMemoryBarrier barrier;
    VkRenderPassBeginInfo rpbi;
    VkViewport vp;
    VkRect2D sc;
    vkDepthResolvePush_t drPush;
    VkPipeline resolvePipe = (s_vk.msaaSamples > VK_SAMPLE_COUNT_1_BIT)
                                 ? s_vk.depthResolveMsPipeline
                                 : s_vk.depthResolvePipeline;

    if (!s_vk.inScenePass || !s_vk.depthResolveFramebuffer || !resolvePipe) {
        return;
    }

    qvkCmdEndRenderPass(f->cmd);

    memset(&barrier, 0, sizeof(barrier));
    barrier.sType                           = VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER;
    barrier.srcAccessMask                   = VK_ACCESS_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT;
    barrier.dstAccessMask                   = VK_ACCESS_SHADER_READ_BIT;
    barrier.oldLayout                       = VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL;
    barrier.newLayout                       = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;
    barrier.srcQueueFamilyIndex             = VK_QUEUE_FAMILY_IGNORED;
    barrier.dstQueueFamilyIndex             = VK_QUEUE_FAMILY_IGNORED;
    barrier.image                           = s_vk.depthImage;
    barrier.subresourceRange.aspectMask     = aspectMask;
    barrier.subresourceRange.levelCount     = 1;
    barrier.subresourceRange.layerCount     = 1;
    qvkCmdPipelineBarrier(f->cmd,
                          VK_PIPELINE_STAGE_LATE_FRAGMENT_TESTS_BIT,
                          VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT,
                          0, 0, NULL, 0, NULL, 1, &barrier);

    memset(&rpbi, 0, sizeof(rpbi));
    rpbi.sType             = VK_STRUCTURE_TYPE_RENDER_PASS_BEGIN_INFO;
    rpbi.renderPass        = s_vk.depthResolveRenderPass;
    rpbi.framebuffer       = s_vk.depthResolveFramebuffer;
    rpbi.renderArea.extent = s_vk.sceneExtent;
    qvkCmdBeginRenderPass(f->cmd, &rpbi, VK_SUBPASS_CONTENTS_INLINE);

    vp.x = 0.0f; vp.y = 0.0f;
    vp.width = (float)s_vk.sceneExtent.width;
    vp.height = (float)s_vk.sceneExtent.height;
    vp.minDepth = 0.0f; vp.maxDepth = 1.0f;
    sc.offset.x = 0; sc.offset.y = 0; sc.extent = s_vk.sceneExtent;

    drPush.zNear       = (s_vk.viewZNear > 0.001f) ? s_vk.viewZNear : 4.0f;
    drPush.zFar        = (s_vk.viewZFar > drPush.zNear + 1.0f) ? s_vk.viewZFar : 2048.0f;
    drPush.sampleCount = (uint32_t)s_vk.msaaSamples;
    drPush.isReversedZ = 1u;

    qvkCmdBindPipeline(f->cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, resolvePipe);
    qvkCmdSetViewport(f->cmd, 0, 1, &vp);
    qvkCmdSetScissor(f->cmd, 0, 1, &sc);
    qvkCmdPushConstants(f->cmd, s_vk.depthResolveLayout, VK_SHADER_STAGE_FRAGMENT_BIT, 0, sizeof(drPush), &drPush);
    qvkCmdBindDescriptorSets(f->cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, s_vk.depthResolveLayout, 0, 1, &s_vk.depthSampleDescSet, 0, NULL);
    qvkCmdDraw(f->cmd, 3, 1, 0, 0);
    qvkCmdEndRenderPass(f->cmd);

    barrier.srcAccessMask = VK_ACCESS_SHADER_READ_BIT;
    barrier.dstAccessMask = VK_ACCESS_DEPTH_STENCIL_ATTACHMENT_READ_BIT | VK_ACCESS_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT;
    barrier.oldLayout     = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;
    barrier.newLayout     = VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL;
    qvkCmdPipelineBarrier(f->cmd,
                          VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT,
                          VK_PIPELINE_STAGE_EARLY_FRAGMENT_TESTS_BIT,
                          0, 0, NULL, 0, NULL, 1, &barrier);

    memset(&rpbi, 0, sizeof(rpbi));
    rpbi.sType             = VK_STRUCTURE_TYPE_RENDER_PASS_BEGIN_INFO;
    rpbi.renderPass        = s_vk.sceneResumeRenderPass;
    rpbi.framebuffer       = s_vk.sceneFramebuffer;
    rpbi.renderArea.extent = s_vk.sceneExtent;
    qvkCmdBeginRenderPass(f->cmd, &rpbi, VK_SUBPASS_CONTENTS_INLINE);

    s_vk.depthResolvedThisView = qtrue;
}

qboolean VK_ShouldSplitPreTranslucentAo(void) {
    sofiaAoCompositePC_t pc;
    if (!s_vk.initialized || !s_vk.frameActive || !s_vk.inScenePass || s_vk.aoAppliedPreTranslucent) {
        return qfalse;
    }
    if (!s_vk.sceneOpaqueImage || !s_vk.aoCompositePipeline || !s_vk.aoCompositeFramebuffer) {
        return qfalse;
    }
    return VK_SofiaTonemap_GetPreTranslucentAoParams(&pc);
}

void VK_RunPreTranslucentAoComposite(void) {
    vkFrameSync_t *f = &s_vk.frames[s_vk.frameIndex];
    sofiaAoCompositePC_t compPC;
    VkDescriptorSet aoFinalSet = VK_NULL_HANDLE;
    VkDescriptorSet giFinalSet = VK_NULL_HANDLE;
    VkImageMemoryBarrier barriers[2];
    VkImageBlit blitRegion;
    VkRenderPassBeginInfo rpbi;
    qboolean aoRan;

    if (!VK_ShouldSplitPreTranslucentAo() || !VK_SofiaTonemap_GetPreTranslucentAoParams(&compPC)) {
        return;
    }

    /* End Phase 1 (Opaque) 3D render pass */
    qvkCmdEndRenderPass(f->cmd);

    /* Copy SceneHDR -> SceneHDR_Opaque */
    memset(barriers, 0, sizeof(barriers));
    barriers[0].sType = VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER;
    barriers[0].srcAccessMask = VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT;
    barriers[0].dstAccessMask = VK_ACCESS_TRANSFER_READ_BIT;
    barriers[0].oldLayout = (s_vk.msaaSamples > VK_SAMPLE_COUNT_1_BIT)
                                ? VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL
                                : VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;
    barriers[0].newLayout = VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL;
    barriers[0].srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
    barriers[0].dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
    barriers[0].image = s_vk.sceneColorImage;
    barriers[0].subresourceRange.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
    barriers[0].subresourceRange.levelCount = 1;
    barriers[0].subresourceRange.layerCount = 1;

    barriers[1].sType = VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER;
    barriers[1].srcAccessMask = 0;
    barriers[1].dstAccessMask = VK_ACCESS_TRANSFER_WRITE_BIT;
    barriers[1].oldLayout = VK_IMAGE_LAYOUT_UNDEFINED;
    barriers[1].newLayout = VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL;
    barriers[1].srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
    barriers[1].dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
    barriers[1].image = s_vk.sceneOpaqueImage;
    barriers[1].subresourceRange.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
    barriers[1].subresourceRange.levelCount = 1;
    barriers[1].subresourceRange.layerCount = 1;

    qvkCmdPipelineBarrier(f->cmd,
                          VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT,
                          VK_PIPELINE_STAGE_TRANSFER_BIT,
                          0, 0, NULL, 0, NULL, 2, barriers);

    memset(&blitRegion, 0, sizeof(blitRegion));
    blitRegion.srcSubresource.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
    blitRegion.srcSubresource.layerCount = 1;
    blitRegion.srcOffsets[1].x = (int32_t)s_vk.sceneExtent.width;
    blitRegion.srcOffsets[1].y = (int32_t)s_vk.sceneExtent.height;
    blitRegion.srcOffsets[1].z = 1;
    blitRegion.dstSubresource.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
    blitRegion.dstSubresource.layerCount = 1;
    blitRegion.dstOffsets[1].x = (int32_t)s_vk.sceneExtent.width;
    blitRegion.dstOffsets[1].y = (int32_t)s_vk.sceneExtent.height;
    blitRegion.dstOffsets[1].z = 1;
    qvkCmdBlitImage(f->cmd,
                    s_vk.sceneColorImage, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL,
                    s_vk.sceneOpaqueImage, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL,
                    1, &blitRegion, VK_FILTER_NEAREST);

    barriers[0].srcAccessMask = VK_ACCESS_TRANSFER_READ_BIT;
    barriers[0].dstAccessMask = VK_ACCESS_SHADER_READ_BIT;
    barriers[0].oldLayout     = VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL;
    barriers[0].newLayout     = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;

    barriers[1].srcAccessMask = VK_ACCESS_TRANSFER_WRITE_BIT;
    barriers[1].dstAccessMask = VK_ACCESS_SHADER_READ_BIT;
    barriers[1].oldLayout     = VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL;
    barriers[1].newLayout     = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;

    qvkCmdPipelineBarrier(f->cmd,
                          VK_PIPELINE_STAGE_TRANSFER_BIT,
                          VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT,
                          0, 0, NULL, 0, NULL, 2, barriers);

    /* Run AO / SSGI on pure opaque buffers */
    VK_GpuTimerBegin(f, VK_GPU_PASS_AO_SSGI);
    aoRan = VK_RecordAoPasses(f->cmd, s_vk.sceneOpaqueDescSet, &aoFinalSet, &giFinalSet);
    if (aoRan) VK_GpuTimerEnd(f, VK_GPU_PASS_AO_SSGI);

    if (aoRan && aoFinalSet) {
        VkViewport vp;
        VkRect2D sc;
        VkDescriptorSet depthSet;
        VkDescriptorSet acSets[4];
        VkImageAspectFlags aspectMask =
            (s_vk.depthFormat == VK_FORMAT_D24_UNORM_S8_UINT || s_vk.depthFormat == VK_FORMAT_D32_SFLOAT_S8_UINT)
                ? (VK_IMAGE_ASPECT_DEPTH_BIT | VK_IMAGE_ASPECT_STENCIL_BIT)
                : VK_IMAGE_ASPECT_DEPTH_BIT;
        VkImageMemoryBarrier dbar;

        if (s_vk.msaaSamples == VK_SAMPLE_COUNT_1_BIT) {
            memset(&dbar, 0, sizeof(dbar));
            dbar.sType = VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER;
            dbar.srcAccessMask = VK_ACCESS_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT;
            dbar.dstAccessMask = VK_ACCESS_SHADER_READ_BIT;
            dbar.oldLayout = VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL;
            dbar.newLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;
            dbar.srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
            dbar.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
            dbar.image = s_vk.depthImage;
            dbar.subresourceRange.aspectMask = aspectMask;
            dbar.subresourceRange.levelCount = 1;
            dbar.subresourceRange.layerCount = 1;
            qvkCmdPipelineBarrier(f->cmd, VK_PIPELINE_STAGE_LATE_FRAGMENT_TESTS_BIT,
                                  VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT, 0, 0, NULL, 0, NULL, 1, &dbar);
            depthSet = s_vk.depthSampleDescSet;
            compPC.flags |= 16u; /* reversedZ */
        } else {
            depthSet = s_vk.depthResolvedDescSet;
            compPC.flags |= 16u | 32u; /* reversedZ | inputIsLinearZ */
        }

        if (!r_hdr || !r_hdr->integer) {
            compPC.flags |= 1u; /* inputIsGamma */
        }
        compPC.zNear = (s_vk.viewZNear > 0.001f) ? s_vk.viewZNear : 4.0f;

        acSets[0] = s_vk.sceneOpaqueDescSet;
        acSets[1] = aoFinalSet;
        acSets[2] = giFinalSet ? giFinalSet : s_vk.sceneOpaqueDescSet;
        acSets[3] = depthSet;

        vp.x = 0.0f; vp.y = 0.0f;
        vp.width = (float)s_vk.sceneExtent.width;
        vp.height = (float)s_vk.sceneExtent.height;
        vp.minDepth = 0.0f; vp.maxDepth = 1.0f;
        sc.offset.x = 0; sc.offset.y = 0; sc.extent = s_vk.sceneExtent;

        memset(&rpbi, 0, sizeof(rpbi));
        rpbi.sType             = VK_STRUCTURE_TYPE_RENDER_PASS_BEGIN_INFO;
        rpbi.renderPass        = s_vk.aoCompositeRenderPass;
        rpbi.framebuffer       = s_vk.aoCompositeFramebuffer;
        rpbi.renderArea.extent = s_vk.sceneExtent;

        VK_GpuTimerBegin(f, VK_GPU_PASS_AO_COMPOSITE);
        qvkCmdBeginRenderPass(f->cmd, &rpbi, VK_SUBPASS_CONTENTS_INLINE);
        qvkCmdBindPipeline(f->cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, s_vk.aoCompositePipeline);
        qvkCmdSetViewport(f->cmd, 0, 1, &vp);
        qvkCmdSetScissor(f->cmd, 0, 1, &sc);
        qvkCmdPushConstants(f->cmd, s_vk.aoCompositeLayout, VK_SHADER_STAGE_FRAGMENT_BIT, 0, sizeof(compPC), &compPC);
        qvkCmdBindDescriptorSets(f->cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, s_vk.aoCompositeLayout, 0, 4, acSets, 0, NULL);
        qvkCmdDraw(f->cmd, 3, 1, 0, 0);
        qvkCmdEndRenderPass(f->cmd);
        VK_GpuTimerEnd(f, VK_GPU_PASS_AO_COMPOSITE);

        if (s_vk.msaaSamples == VK_SAMPLE_COUNT_1_BIT) {
            dbar.srcAccessMask = VK_ACCESS_SHADER_READ_BIT;
            dbar.dstAccessMask = VK_ACCESS_DEPTH_STENCIL_ATTACHMENT_READ_BIT | VK_ACCESS_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT;
            dbar.oldLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;
            dbar.newLayout = VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL;
            qvkCmdPipelineBarrier(f->cmd, VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT,
                                  VK_PIPELINE_STAGE_EARLY_FRAGMENT_TESTS_BIT, 0, 0, NULL, 0, NULL, 1, &dbar);
        }

        s_vk.aoAppliedPreTranslucent = qtrue;
    }

    /* Resume Phase 2 (Translucent / Smoke / Particles) 3D render pass */
    memset(&rpbi, 0, sizeof(rpbi));
    rpbi.sType             = VK_STRUCTURE_TYPE_RENDER_PASS_BEGIN_INFO;
    rpbi.renderPass        = s_vk.sceneResumeRenderPass;
    rpbi.framebuffer       = s_vk.sceneFramebuffer;
    rpbi.renderArea.extent = s_vk.sceneExtent;
    qvkCmdBeginRenderPass(f->cmd, &rpbi, VK_SUBPASS_CONTENTS_INLINE);
}

static void VK_ComputeMVP(float out[16]) {
    int c, r;
    float tmp[16];
    for (c = 0; c < 4; c++) {
        for (r = 0; r < 4; r++) {
            tmp[c * 4 + r] =
                s_vk.projMatrix[0 * 4 + r] * s_vk.mvMatrix[c * 4 + 0] +
                s_vk.projMatrix[1 * 4 + r] * s_vk.mvMatrix[c * 4 + 1] +
                s_vk.projMatrix[2 * 4 + r] * s_vk.mvMatrix[c * 4 + 2] +
                s_vk.projMatrix[3 * 4 + r] * s_vk.mvMatrix[c * 4 + 3];
        }
    }
    /* Convert Y up to Vulkan Y down; Z is already in Vulkan [0,1] Reversed-Z clip space */
    for (c = 0; c < 4; c++) {
        out[c * 4 + 0] = tmp[c * 4 + 0];
        out[c * 4 + 1] = -tmp[c * 4 + 1];
        out[c * 4 + 2] = tmp[c * 4 + 2];
        out[c * 4 + 3] = tmp[c * 4 + 3];
    }
}

static VkPipeline VK_GetOrCreatePipeline3D(unsigned int stateBits, int cullMode) {
    qboolean useA2C = (s_vk.msaaSamples > VK_SAMPLE_COUNT_1_BIT &&
                       (!r_alphaToCoverage || r_alphaToCoverage->integer)) ? qtrue : qfalse;
    unsigned int stateKey = stateBits & (
        GLS_SRCBLEND_BITS | GLS_DSTBLEND_BITS | GLS_DEPTHMASK_TRUE |
        GLS_DEPTHTEST_DISABLE | GLS_DEPTHFUNC_EQUAL | GLS_POLYGON_OFFSET |
        GLS_COLOR_NOMASK | (useA2C ? GLS_ATEST_BITS : 0u));
    int i;
    VkPipelineShaderStageCreateInfo stages[2];
    VkVertexInputBindingDescription binding;
    VkVertexInputAttributeDescription attrs[4];
    VkPipelineVertexInputStateCreateInfo vi;
    VkPipelineInputAssemblyStateCreateInfo ia;
    VkPipelineViewportStateCreateInfo vp;
    VkPipelineRasterizationStateCreateInfo rs;
    VkPipelineMultisampleStateCreateInfo ms;
    VkPipelineDepthStencilStateCreateInfo ds;
    VkPipelineColorBlendAttachmentState cba;
    VkPipelineColorBlendStateCreateInfo cb;
    VkDynamicState dynStates[3] = {
        VK_DYNAMIC_STATE_VIEWPORT,
        VK_DYNAMIC_STATE_SCISSOR,
        VK_DYNAMIC_STATE_DEPTH_BIAS
    };
    VkPipelineDynamicStateCreateInfo dyn;
    VkGraphicsPipelineCreateInfo gpci;
    VkPipeline pipeline = VK_NULL_HANDLE;

    for (i = 0; i < s_vk.numPipelines3D; i++) {
        if (s_vk.pipelines3D[i].stateKey == stateKey &&
            s_vk.pipelines3D[i].cullMode == cullMode &&
            s_vk.pipelines3D[i].stencilMode == s_vk.stencilMode) {
            return s_vk.pipelines3D[i].pipeline;
        }
    }

    memset(stages, 0, sizeof(stages));
    stages[0].sType  = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO;
    stages[0].stage  = VK_SHADER_STAGE_VERTEX_BIT;
    stages[0].module = s_vk.vert3D;
    stages[0].pName  = "main";

    stages[1].sType  = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO;
    stages[1].stage  = VK_SHADER_STAGE_FRAGMENT_BIT;
    stages[1].module = s_vk.frag3D;
    stages[1].pName  = "main";

    binding.binding   = 0;
    binding.stride    = sizeof(vkVertex3D_t);
    binding.inputRate = VK_VERTEX_INPUT_RATE_VERTEX;

    attrs[0].location = 0;
    attrs[0].binding  = 0;
    attrs[0].format   = VK_FORMAT_R32G32B32_SFLOAT;
    attrs[0].offset   = offsetof(vkVertex3D_t, x);

    attrs[1].location = 1;
    attrs[1].binding  = 0;
    attrs[1].format   = VK_FORMAT_R32G32_SFLOAT;
    attrs[1].offset   = offsetof(vkVertex3D_t, u0);

    attrs[2].location = 2;
    attrs[2].binding  = 0;
    attrs[2].format   = VK_FORMAT_R32G32_SFLOAT;
    attrs[2].offset   = offsetof(vkVertex3D_t, u1);

    attrs[3].location = 3;
    attrs[3].binding  = 0;
    attrs[3].format   = VK_FORMAT_R8G8B8A8_UNORM;
    attrs[3].offset   = offsetof(vkVertex3D_t, r);

    memset(&vi, 0, sizeof(vi));
    vi.sType                           = VK_STRUCTURE_TYPE_PIPELINE_VERTEX_INPUT_STATE_CREATE_INFO;
    vi.vertexBindingDescriptionCount   = 1;
    vi.pVertexBindingDescriptions      = &binding;
    vi.vertexAttributeDescriptionCount = 4;
    vi.pVertexAttributeDescriptions    = attrs;

    memset(&ia, 0, sizeof(ia));
    ia.sType    = VK_STRUCTURE_TYPE_PIPELINE_INPUT_ASSEMBLY_STATE_CREATE_INFO;
    ia.topology = VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST;

    memset(&vp, 0, sizeof(vp));
    vp.sType         = VK_STRUCTURE_TYPE_PIPELINE_VIEWPORT_STATE_CREATE_INFO;
    vp.viewportCount = 1;
    vp.scissorCount  = 1;

    memset(&rs, 0, sizeof(rs));
    rs.sType       = VK_STRUCTURE_TYPE_PIPELINE_RASTERIZATION_STATE_CREATE_INFO;
    rs.polygonMode = VK_POLYGON_MODE_FILL;
    if (cullMode == 1)      rs.cullMode = VK_CULL_MODE_FRONT_BIT;
    else if (cullMode == 2) rs.cullMode = VK_CULL_MODE_BACK_BIT;
    else                    rs.cullMode = VK_CULL_MODE_NONE;
    rs.frontFace       = VK_FRONT_FACE_COUNTER_CLOCKWISE;
    rs.depthBiasEnable = (stateKey & GLS_POLYGON_OFFSET) ? VK_TRUE : VK_FALSE;
    rs.lineWidth       = 1.0f;

    memset(&ms, 0, sizeof(ms));
    ms.sType                 = VK_STRUCTURE_TYPE_PIPELINE_MULTISAMPLE_STATE_CREATE_INFO;
    ms.rasterizationSamples  = s_vk.msaaSamples;
    ms.alphaToCoverageEnable = (useA2C && (stateKey & GLS_ATEST_BITS) != 0u) ? VK_TRUE : VK_FALSE;

    memset(&ds, 0, sizeof(ds));
    ds.sType            = VK_STRUCTURE_TYPE_PIPELINE_DEPTH_STENCIL_STATE_CREATE_INFO;
    ds.depthTestEnable  = (stateKey & GLS_DEPTHTEST_DISABLE) ? VK_FALSE : VK_TRUE;
    ds.depthWriteEnable = (stateKey & GLS_DEPTHMASK_TRUE) ? VK_TRUE : VK_FALSE;
    ds.depthCompareOp   = (stateKey & GLS_DEPTHFUNC_EQUAL) ? VK_COMPARE_OP_EQUAL : VK_COMPARE_OP_GREATER_OR_EQUAL;
    if (s_vk.stencilMode != 0) {
        ds.stencilTestEnable    = VK_TRUE;
        ds.front.failOp         = VK_STENCIL_OP_KEEP;
        ds.front.depthFailOp    = VK_STENCIL_OP_KEEP;
        ds.front.compareMask    = 0xFFu;
        if (s_vk.stencilMode == 3) {
            ds.front.compareOp  = VK_COMPARE_OP_NOT_EQUAL;
            ds.front.passOp     = VK_STENCIL_OP_KEEP;
            ds.front.writeMask  = 0x00u;
            ds.front.reference  = 0u;
        } else {
            ds.front.compareOp  = VK_COMPARE_OP_ALWAYS;
            ds.front.passOp     = (s_vk.stencilMode == 1) ? VK_STENCIL_OP_INCREMENT_AND_WRAP : VK_STENCIL_OP_DECREMENT_AND_WRAP;
            ds.front.writeMask  = 0xFFu;
            ds.front.reference  = 1u;
        }
        ds.back = ds.front;
    }

    memset(&cba, 0, sizeof(cba));
    cba.colorWriteMask = (stateKey & GLS_COLOR_NOMASK) ? 0 :
        (VK_COLOR_COMPONENT_R_BIT | VK_COLOR_COMPONENT_G_BIT |
         VK_COLOR_COMPONENT_B_BIT | VK_COLOR_COMPONENT_A_BIT);
    if (stateKey & (GLS_SRCBLEND_BITS | GLS_DSTBLEND_BITS)) {
        cba.blendEnable         = VK_TRUE;
        cba.srcColorBlendFactor = VK_MapSrcBlend(stateKey);
        cba.dstColorBlendFactor = VK_MapDstBlend(stateKey);
        cba.colorBlendOp        = VK_BLEND_OP_ADD;
        cba.srcAlphaBlendFactor = cba.srcColorBlendFactor;
        cba.dstAlphaBlendFactor = cba.dstColorBlendFactor;
        cba.alphaBlendOp        = VK_BLEND_OP_ADD;
    }

    memset(&cb, 0, sizeof(cb));
    cb.sType           = VK_STRUCTURE_TYPE_PIPELINE_COLOR_BLEND_STATE_CREATE_INFO;
    cb.attachmentCount = 1;
    cb.pAttachments    = &cba;

    memset(&dyn, 0, sizeof(dyn));
    dyn.sType             = VK_STRUCTURE_TYPE_PIPELINE_DYNAMIC_STATE_CREATE_INFO;
    dyn.dynamicStateCount = 3;
    dyn.pDynamicStates    = dynStates;

    memset(&gpci, 0, sizeof(gpci));
    gpci.sType               = VK_STRUCTURE_TYPE_GRAPHICS_PIPELINE_CREATE_INFO;
    gpci.stageCount          = 2;
    gpci.pStages             = stages;
    gpci.pVertexInputState   = &vi;
    gpci.pInputAssemblyState = &ia;
    gpci.pViewportState      = &vp;
    gpci.pRasterizationState = &rs;
    gpci.pMultisampleState   = &ms;
    gpci.pDepthStencilState  = &ds;
    gpci.pColorBlendState    = &cb;
    gpci.pDynamicState       = &dyn;
    gpci.layout              = s_vk.pipelineLayout3D;
    gpci.renderPass          = s_vk.sceneRenderPass;

    if (qvkCreateGraphicsPipelines(s_vk.device, s_vk.pipelineCache, 1, &gpci, NULL, &pipeline) != VK_SUCCESS) {
        return VK_NULL_HANDLE;
    }
    s_vk.pipelineCacheDirty = qtrue;

    if (s_vk.numPipelines3D < VK_MAX_PIPELINES_3D) {
        s_vk.pipelines3D[s_vk.numPipelines3D].stateKey    = stateKey;
        s_vk.pipelines3D[s_vk.numPipelines3D].cullMode    = cullMode;
        s_vk.pipelines3D[s_vk.numPipelines3D].stencilMode = s_vk.stencilMode;
        s_vk.pipelines3D[s_vk.numPipelines3D].pipeline    = pipeline;
        s_vk.numPipelines3D++;
    }
    return pipeline;
}

void VK_Draw3D(
    unsigned int tex0,
    unsigned int tex1,
    unsigned int mtMode,
    unsigned int stateBits,
    int cullMode,
    qboolean allowFog,
    const vkVertex3D_t *verts,
    int numVerts,
    const unsigned int *indices,
    int numIndices)
{
    vkFrameSync_t *f;
    uint32_t vbBytes, ibBytes, vbOff, ibOff;
    VkPipeline pipeline;
    VkDescriptorSet sets[3];
    VkDeviceSize devOffset;
    vkPush3D_t push;
    unsigned int atest;
    uint32_t reqSoftMode = s_vk.nextSoftMode;
    float reqSoftRange = s_vk.nextSoftRange;
    s_vk.nextSoftMode = 0u;

    if (!s_vk.initialized || numVerts <= 0 || numIndices <= 0) {
        return;
    }
    if (!s_vk.frameActive) {
        VK_BeginFrame();
        if (!s_vk.frameActive) {
            return;
        }
    }
    VK_EnsureScenePass();

    if (reqSoftMode != 0u && !s_vk.depthResolvedThisView) {
        VK_SnapshotSceneDepth();
    }

    f = &s_vk.frames[s_vk.frameIndex];
    vbBytes = (uint32_t)(numVerts * (int)sizeof(vkVertex3D_t));
    ibBytes = (uint32_t)(numIndices * (int)sizeof(unsigned int));
    vbOff   = (f->vbOffset + 15u) & ~15u;
    ibOff   = (f->ibOffset + 15u) & ~15u;

    if (vbOff + vbBytes > VK_RING_VB_SIZE || ibOff + ibBytes > VK_RING_IB_SIZE) {
        static qboolean warnedRingOverflow = qfalse;
        if (!warnedRingOverflow) {
            ri.Printf(PRINT_WARNING, "Vulkan: 3D ring buffer overflow (vb=%u/%u ib=%u/%u), dropping draw\n",
                vbOff + vbBytes, (unsigned)VK_RING_VB_SIZE, ibOff + ibBytes, (unsigned)VK_RING_IB_SIZE);
            warnedRingOverflow = qtrue;
        }
        return;
    }

    memcpy((byte *)f->vbMapped + vbOff, verts, vbBytes);
    memcpy((byte *)f->ibMapped + ibOff, indices, ibBytes);
    f->vbOffset = vbOff + vbBytes;
    f->ibOffset = ibOff + ibBytes;

    pipeline = VK_GetOrCreatePipeline3D(stateBits, cullMode);
    if (!pipeline) {
        return;
    }

    if (tex0 == 0 || tex0 >= VK_MAX_TEXTURES || !s_vk.textures[tex0].used) {
        tex0 = 1;
        if (!s_vk.textures[tex0].used) return;
    }
    if (tex1 == 0 || tex1 >= VK_MAX_TEXTURES || !s_vk.textures[tex1].used) {
        tex1 = tex0;
    }
    sets[0] = s_vk.textures[tex0].descSet;
    sets[1] = s_vk.textures[tex1].descSet;
    sets[2] = (s_vk.depthResolvedThisView && s_vk.depthResolvedDescSet)
                  ? s_vk.depthResolvedDescSet
                  : s_vk.textures[1].descSet;

    memset(&push, 0, sizeof(push));
    VK_ComputeMVP(push.mvp);
    if (allowFog && s_vk.fogEnabled) {
        push.fogColor[0]  = s_vk.fogColor[0];
        push.fogColor[1]  = s_vk.fogColor[1];
        push.fogColor[2]  = s_vk.fogColor[2];
        push.fogColor[3]  = s_vk.fogStart;
        push.fogParams[0] = s_vk.fogEnd;
        push.fogParams[1] = 1.0f;
    }
    if (s_vk.clipEnabled) {
        int j, r;
        for (j = 0; j < 4; j++) {
            float sum = 0.0f;
            for (r = 0; r < 4; r++) {
                sum += s_vk.mvMatrix[j * 4 + r] * s_vk.clipEyePlane[r];
            }
            push.clipPlane[j] = sum;
        }
        push.fogParams[3] = 1.0f;
    }
    atest = stateBits & GLS_ATEST_BITS;
    if (atest == GLS_ATEST_GT_0)      push.alphaTestMode = 1u;
    else if (atest == GLS_ATEST_LT_80) push.alphaTestMode = 2u;
    else if (atest == GLS_ATEST_GE_80) push.alphaTestMode = 3u;
    else                               push.alphaTestMode = 0u;
    push.mtMode = mtMode;
    push.fogParams[2] = VK_GetInvGamma(stateBits);
    push.softRange = reqSoftRange;
    push.softMode  = (s_vk.depthResolvedThisView && reqSoftMode != 0u) ? reqSoftMode : 0u;

    qvkCmdBindPipeline(f->cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, pipeline);
    qvkCmdSetViewport(f->cmd, 0, 1, &s_vk.viewport);
    qvkCmdSetScissor(f->cmd, 0, 1, &s_vk.scissor);
    if (stateBits & GLS_POLYGON_OFFSET) {
        qvkCmdSetDepthBias(f->cmd, -r_offsetUnits->value, 0.0f, -r_offsetFactor->value);
    } else {
        qvkCmdSetDepthBias(f->cmd, 0.0f, 0.0f, 0.0f);
    }
    qvkCmdPushConstants(f->cmd, s_vk.pipelineLayout3D,
                        VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT,
                        0, sizeof(vkPush3D_t), &push);
    qvkCmdBindDescriptorSets(f->cmd, VK_PIPELINE_BIND_POINT_GRAPHICS,
                             s_vk.pipelineLayout3D, 0, 3, sets, 0, NULL);

    devOffset = vbOff;
    qvkCmdBindVertexBuffers(f->cmd, 0, 1, &f->vb, &devOffset);
    qvkCmdBindIndexBuffer(f->cmd, f->ib, ibOff, VK_INDEX_TYPE_UINT32);
    qvkCmdDrawIndexed(f->cmd, (uint32_t)numIndices, 1, 0, 0, 0);
}

void VK_GetGpuTimings(float *outTotalMs, float *out3DMs, float *out2DMs) {
    if (outTotalMs) *outTotalMs = s_vk.gpuTotalMs;
    if (out3DMs)    *out3DMs    = s_vk.gpu3DMs;
    if (out2DMs)    *out2DMs    = s_vk.gpu2DMs;
}

void VK_GetGpuDiagnostics(vkGpuDiag_t *out) {
    static const char *s_passNames[VK_GPU_PASS_COUNT] = {
        "Total GPU Frame",
        "3D Scene (BSP/Models)",
        "Auto-Exposure (Compute)",
        "GTAO / SSGI + Denoise",
        "AO Composite (Pre-Trans)",
        "Dual-Filter Bloom",
        "God Rays (Volumetric)",
        "Shadows (CSM/Atlas/SSCS)",
        "Tonemap + Atmo Composite",
        "Anti-Aliasing (FXAA/SMAA)",
        "AMD FSR 1.0 EASU",
        "Final CAS / CA / Grain",
        "2D HUD / Console / ImGui"
    };
    int i, n, start;
    if (!out) return;
    memset(out, 0, sizeof(*out));
    out->timestampsSupported = (s_vk.timestampValidBits > 0 && s_vk.timestampPeriod > 0.0f) ? qtrue : qfalse;
    out->sceneWidth          = s_vk.sceneExtent.width;
    out->sceneHeight         = s_vk.sceneExtent.height;
    out->swapWidth           = s_vk.swapExtent.width;
    out->swapHeight          = s_vk.swapExtent.height;
    out->numShadowDraws      = s_vk.numShadowDraws;
    out->numShadowEntities   = s_vk.numShadowEntities;
    out->gpuTotalMs          = s_vk.gpuTotalMs;
    for (i = 0; i < VK_GPU_PASS_COUNT; i++) {
        out->passes[i].name   = s_passNames[i];
        out->passes[i].lastMs = s_vk.gpuPassLastMs[i];
        out->passes[i].avgMs  = s_vk.gpuPassAvgMs[i];
        out->passes[i].maxMs  = s_vk.gpuPassMaxMs[i];
        out->passes[i].active = s_vk.gpuPassActive[i];
        if (i >= VK_GPU_PASS_AUTO_EXPOSURE && i <= VK_GPU_PASS_FINAL_CAS && s_vk.gpuPassActive[i]) {
            out->postTotalMs += s_vk.gpuPassAvgMs[i];
        }
    }
    n = s_vk.gpuHistCount;
    if (n > 128) n = 128;
    start = (s_vk.gpuHistHead - n + 128) % 128;
    out->histCount = n;
    for (i = 0; i < n; i++) {
        out->histMs[i] = s_vk.gpuHistMs[(start + i) % 128];
    }
}

void VK_ResetGpuDiagnostics(void) {
    memset(s_vk.gpuPassAvgMs, 0, sizeof(s_vk.gpuPassAvgMs));
    memset(s_vk.gpuPassMaxMs, 0, sizeof(s_vk.gpuPassMaxMs));
    s_vk.gpuHistHead  = 0;
    s_vk.gpuHistCount = 0;
}
