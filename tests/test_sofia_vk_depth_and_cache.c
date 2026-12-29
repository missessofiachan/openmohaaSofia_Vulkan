#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "renderervk/vk_pipeline_cache.h"
#include "renderervk/vk_depth_math.h"

static void test_render_scale_clamping(void) {
    uint32_t w = 0, h = 0;

    /* Normal 1.0x */
    VK_CalcScaledExtent(1920, 1080, 1.0f, 16384, &w, &h);
    assert(w == 1920 && h == 1080);

    /* Supersampling 2.0x on 1080p -> 4K */
    VK_CalcScaledExtent(1920, 1080, 2.0f, 16384, &w, &h);
    assert(w == 3840 && h == 2160);

    /* Clamp above 2.0x */
    VK_CalcScaledExtent(1920, 1080, 4.0f, 16384, &w, &h);
    assert(w == 3840 && h == 2160);

    /* Clamp below 0.5x */
    VK_CalcScaledExtent(1920, 1080, 0.1f, 16384, &w, &h);
    assert(w == 960 && h == 540);

    /* Cap to maxImageDimension2D (e.g., 4096) */
    VK_CalcScaledExtent(3840, 2160, 2.0f, 4096, &w, &h);
    assert(w == 4096 && h == 4096);

    /* Cap to 8192 even if device supports 32768 */
    VK_CalcScaledExtent(6000, 4000, 2.0f, 32768, &w, &h);
    assert(w == 8192 && h == 8000);

    /* Minimum 64x64 */
    VK_CalcScaledExtent(64, 64, 0.5f, 16384, &w, &h);
    assert(w == 64 && h == 64);
}

static void test_pipeline_cache_validation(void) {
    uint8_t uuid[VK_PIPE_UUID_SIZE] = {1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16};
    uint8_t badUuid[VK_PIPE_UUID_SIZE] = {1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,99};
    uint8_t blob[16] = {0xAA, 0xBB, 0xCC, 0xDD, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12};
    uint8_t buf[sizeof(vkPipelineCacheHeader_t) + sizeof(blob)];
    vkPipelineCacheHeader_t hdr;
    const uint8_t *outBlob = NULL;
    size_t outSize = 0;

    VK_BuildPipelineCacheHeader(&hdr, 0x10DEu, 0x2704u, uuid, blob, sizeof(blob));
    memcpy(buf, &hdr, sizeof(hdr));
    memcpy(buf + sizeof(hdr), blob, sizeof(blob));

    /* Valid */
    assert(VK_ValidatePipelineCacheBlob(buf, sizeof(buf), 0x10DEu, 0x2704u, uuid, &outBlob, &outSize) == 1);
    assert(outSize == sizeof(blob));
    assert(memcmp(outBlob, blob, sizeof(blob)) == 0);

    /* Wrong UUID */
    assert(VK_ValidatePipelineCacheBlob(buf, sizeof(buf), 0x10DEu, 0x2704u, badUuid, &outBlob, &outSize) == 0);

    /* Wrong vendor/device */
    assert(VK_ValidatePipelineCacheBlob(buf, sizeof(buf), 0x1002u, 0x2704u, uuid, &outBlob, &outSize) == 0);
    assert(VK_ValidatePipelineCacheBlob(buf, sizeof(buf), 0x10DEu, 0x9999u, uuid, &outBlob, &outSize) == 0);

    /* Truncated */
    assert(VK_ValidatePipelineCacheBlob(buf, sizeof(buf) - 1, 0x10DEu, 0x2704u, uuid, &outBlob, &outSize) == 0);

    /* Corrupt checksum */
    buf[sizeof(hdr) + 3] ^= 0xFFu;
    assert(VK_ValidatePipelineCacheBlob(buf, sizeof(buf), 0x10DEu, 0x2704u, uuid, &outBlob, &outSize) == 0);

    /* Reject previous formatVersion (v1) */
    memcpy(buf + sizeof(hdr), blob, sizeof(blob));
    hdr.version = VK_PIPE_CACHE_VERSION - 1u;
    memcpy(buf, &hdr, sizeof(hdr));
    assert(VK_ValidatePipelineCacheBlob(buf, sizeof(buf), 0x10DEu, 0x2704u, uuid, &outBlob, &outSize) == 0);
}

static float project_reversed_z(const float proj[16], float zEye) {
    /* Eye space point (0, 0, zEye, 1) */
    float clipZ = proj[2 * 4 + 2] * zEye + proj[3 * 4 + 2];
    float clipW = proj[2 * 4 + 3] * zEye + proj[3 * 4 + 3];
    return clipZ / clipW;
}

static void test_reversed_z_projection(void) {
    static const float zFars[3] = { 4096.0f, 16384.0f, 32768.0f };
    const float zNear = 4.0f;
    size_t i;

    for (i = 0; i < sizeof(zFars) / sizeof(zFars[0]); i++) {
        float zFar = zFars[i];
        float proj[16];
        float zNearNdc, zFarNdc, prevNdc;
        const float dists[7] = { 4.0f, 8.0f, 32.0f, 128.0f, 512.0f, 2048.0f, zFar };
        size_t j;

        VK_BuildReversedZProjection(proj, -zNear, zNear, -zNear, zNear, zNear, zFar);

        zNearNdc = project_reversed_z(proj, -zNear);
        zFarNdc  = project_reversed_z(proj, -zFar);
        assert(fabsf(zNearNdc - 1.0f) < 1e-5f);
        assert(fabsf(zFarNdc - 0.0f) < 1e-5f);

        prevNdc = 2.0f;
        for (j = 0; j < sizeof(dists) / sizeof(dists[0]); j++) {
            float ndc = project_reversed_z(proj, -dists[j]);
            assert(ndc < prevNdc);
            prevNdc = ndc;
        }
    }
}

static void test_reversed_z_linearize(void) {
    const float zNear = 4.0f;
    const float zFar  = 32768.0f;
    const float dists[7] = { 4.0f, 16.0f, 256.0f, 2048.0f, 4096.0f, 16384.0f, 32768.0f };
    float proj[16];
    size_t i;

    VK_BuildReversedZProjection(proj, -zNear, zNear, -zNear, zNear, zNear, zFar);
    for (i = 0; i < sizeof(dists) / sizeof(dists[0]); i++) {
        float d = dists[i];
        float ndc = project_reversed_z(proj, -d);
        float reconstructed = VK_LinearizeReversedZ(ndc, zNear, zFar);
        float relErr = fabsf(reconstructed - d) / d;
        assert(relErr < 1e-4f);
    }
}

static void test_depthhack_viewport(void) {
    assert(fabsf(VK_MapDepthHackViewport(0.0f, VK_DEPTHHACK_MIN_DEPTH, VK_DEPTHHACK_MAX_DEPTH) - 0.7f) < 1e-6f);
    assert(fabsf(VK_MapDepthHackViewport(1.0f, VK_DEPTHHACK_MIN_DEPTH, VK_DEPTHHACK_MAX_DEPTH) - 1.0f) < 1e-6f);
    assert(fabsf(VK_MapDepthHackViewport(0.5f, VK_DEPTHHACK_MIN_DEPTH, VK_DEPTHHACK_MAX_DEPTH) - 0.85f) < 1e-6f);
}

int main(void) {
    test_render_scale_clamping();
    test_pipeline_cache_validation();
    test_reversed_z_projection();
    test_reversed_z_linearize();
    test_depthhack_viewport();
    printf("test_sofia_vk_m4: all tests passed!\n");
    return 0;
}
