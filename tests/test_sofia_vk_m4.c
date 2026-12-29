#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "renderervk/vk_m4_math.h"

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
}

int main(void) {
    test_render_scale_clamping();
    test_pipeline_cache_validation();
    printf("test_sofia_vk_m4: all tests passed!\n");
    return 0;
}
