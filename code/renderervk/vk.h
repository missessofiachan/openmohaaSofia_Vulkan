#ifndef VK_H
#define VK_H

#define VK_NO_PROTOTYPES
#include <vulkan/vulkan.h>
#include <stdint.h>

#include "../qcommon/q_shared.h"
#include "../renderercommon/tr_common.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct vkVertex2D_s {
    float   x, y;
    float   u, v;
    uint8_t r, g, b, a;
} vkVertex2D_t;

typedef struct vkVertex3D_s {
    float   x, y, z;
    float   u0, v0;
    float   u1, v1;
    uint8_t r, g, b, a;
} vkVertex3D_t;

typedef qboolean (*vkCreateSurfaceFn)(VkInstance instance, VkSurfaceKHR *outSurface, void *userData);

qboolean VK_Init(
    PFN_vkGetInstanceProcAddr getInstanceProcAddr,
    const char * const *instanceExts,
    uint32_t instanceExtCount,
    vkCreateSurfaceFn createSurfaceFn,
    void *userData);

void VK_Shutdown(void);

void VK_BeginFrame(void);
void VK_EndFrame(void);

void VK_Set2DWindow(int x, int y, int w, int h, float left, float right, float bottom, float top);
void VK_SetScissor(int x, int y, int w, int h);

void VK_ClearAttachments(qboolean clearColor, const float color[4], qboolean clearDepth);
void VK_Set3DViewport(int x, int y, int w, int h);
void VK_SetDepthRange(float minDepth, float maxDepth);
void VK_SetProjectionMatrix(const float m[16]);
void VK_SetCameraBasis(const float origin[3], const float forward[3], const float right[3], const float up[3], const float sunDir[3], float timeSec);
void VK_SetShadowEntityInfo(int entityIndex, qboolean isDynamic, qboolean skipShadow, const float origin[3], const float axis[3][3], float radius, const float lightDir[3]);
void VK_SetModelViewMatrix(const float m[16]);
void VK_SetFog(qboolean enabled, const float color[3], float start, float end);
void VK_SetStencilMode(int mode);
void VK_SetClipPlane(qboolean enabled, const float eyePlane[4]);
void VK_SetViewDepthBounds(float zNear, float zFar);
void VK_SetSoftParticleState(unsigned int softMode, float softRange);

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
    int numIndices);

void VK_Draw2D(
    unsigned int texnum,
    unsigned int stateBits,
    const vkVertex2D_t *verts,
    int numVerts,
    const unsigned int *indices,
    int numIndices);

unsigned int VK_CreateTexture(int width, int height, const byte *rgba, qboolean mipmap, int wrapX, int wrapY);
void         VK_UpdateTexture(unsigned int texnum, int width, int height, const byte *rgba);
void         VK_DestroyTexture(unsigned int texnum);
void         VK_DestroyAllTextures(void);

void         VK_GetGpuTimings(float *outTotalMs, float *out3DMs, float *out2DMs);

#ifdef __cplusplus
}
#endif

qboolean VK_ShouldSplitPreTranslucentAo(void);
void VK_RunPreTranslucentAoComposite(void);

#endif /* VK_H */
