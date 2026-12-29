#include <assert.h>
#include <math.h>
#include <stdio.h>
#include "renderervk/vk_viewdist_math.h"

static void test_scale_clamping(void) {
    assert(fabsf(R_SofiaClampViewDistScale(0.0f) - 1.0f) < 1e-6f);
    assert(fabsf(R_SofiaClampViewDistScale(-5.0f) - 1.0f) < 1e-6f);
    assert(fabsf(R_SofiaClampViewDistScale(0.5f) - 1.0f) < 1e-6f);
    assert(fabsf(R_SofiaClampViewDistScale(NAN) - 1.0f) < 1e-6f);
    assert(fabsf(R_SofiaClampViewDistScale(1.25f) - 1.25f) < 1e-6f);
    assert(fabsf(R_SofiaClampViewDistScale(4.0f) - 4.0f) < 1e-6f);
    assert(fabsf(R_SofiaClampViewDistScale(8.0f) - 8.0f) < 1e-6f);
    assert(fabsf(R_SofiaClampViewDistScale(100.0f) - 8.0f) < 1e-6f);
}

static void test_vanilla_parity(void) {
    sofiaViewDistResult_t r = R_SofiaComputeViewDistances(
        4096.0f, 737.28f, 1, 5000.0f, 0, 1.0f, 0, 1);
    assert(fabsf(r.effectiveFogDist - 4096.0f) < 1e-4f);
    assert(fabsf(r.effectiveFogBias - 737.28f) < 1e-4f);
    assert(fabsf(r.effectiveCullDist - 4096.0f) < 1e-4f);
    assert(fabsf(r.effectiveZFar - 5000.0f) < 1e-4f);
}

static void test_popin_fix_padding(void) {
    static const float scales[4] = { 1.0f, 1.25f, 1.5f, 2.0f };
    size_t i;
    for (i = 0; i < sizeof(scales) / sizeof(scales[0]); i++) {
        sofiaViewDistResult_t r = R_SofiaComputeViewDistances(
            4096.0f, 737.28f, 1, 2048.0f, 0, scales[i], 1, 1);
        assert(fabsf(r.effectiveFogDist - 4096.0f * scales[i]) < 1e-3f);
        assert(fabsf(r.effectiveFogBias - 737.28f * scales[i]) < 1e-3f);
        assert(r.effectiveCullDist > r.effectiveFogDist);
        assert(r.effectiveZFar > r.effectiveCullDist);
    }
}

static void test_indoor_no_fog(void) {
    sofiaViewDistResult_t r = R_SofiaComputeViewDistances(
        0.0f, 0.0f, 0, 8192.0f, 0, 2.0f, 1, 1);
    assert(r.effectiveFogDist == 0.0f);
    assert(r.effectiveFogBias == 0.0f);
    assert(r.effectiveCullDist == 0.0f);
    assert(fabsf(r.effectiveZFar - 8192.0f) < 1e-4f);
}

static void test_sky_portal_untouched(void) {
    sofiaViewDistResult_t r = R_SofiaComputeViewDistances(
        1500.0f, 270.0f, 1, 2048.0f, 1, 2.0f, 1, 1);
    assert(fabsf(r.effectiveFogDist - 1500.0f) < 1e-4f);
    assert(fabsf(r.effectiveFogBias - 270.0f) < 1e-4f);
    assert(fabsf(r.effectiveCullDist - 1500.0f) < 1e-4f);
    assert(fabsf(r.effectiveZFar - 2048.0f) < 1e-4f);
}

static void test_zfar_ceilings(void) {
    sofiaViewDistResult_t stdR = R_SofiaComputeViewDistances(
        30000.0f, 5000.0f, 1, 40000.0f, 0, 2.0f, 1, 0);
    sofiaViewDistResult_t revR = R_SofiaComputeViewDistances(
        30000.0f, 5000.0f, 1, 40000.0f, 0, 2.0f, 1, 1);
    assert(stdR.effectiveZFar <= VK_ZFAR_MAX_STD_DEPTH);
    assert(revR.effectiveZFar <= VK_ZFAR_MAX_REVERSED_Z);
    assert(revR.effectiveZFar > stdR.effectiveZFar);

    assert(fabsf(R_SofiaPopInFadeScale(1.25f, 0) - 1.0f) < 1e-6f);
    assert(fabsf(R_SofiaPopInFadeScale(1.25f, 1) - 2.5f) < 1e-6f);
    assert(fabsf(R_SofiaPopInFadeScale(2.0f, 1) - 4.0f) < 1e-6f);

    assert(R_SofiaShouldBypassPVS(0, 1, 8.0f) == 0);
    assert(R_SofiaShouldBypassPVS(1, 0, 1.0f) == 1);
    assert(R_SofiaShouldBypassPVS(-1, 1, 1.25f) == 0);
    assert(R_SofiaShouldBypassPVS(-1, 1, 2.0f) == 1);
    assert(R_SofiaShouldBypassPVS(-1, 1, 8.0f) == 1);
    assert(R_SofiaShouldBypassPVS(-1, 0, 8.0f) == 0);
}

int main(void) {
    test_scale_clamping();
    test_vanilla_parity();
    test_popin_fix_padding();
    test_indoor_no_fog();
    test_sky_portal_untouched();
    test_zfar_ceilings();
    printf("test_sofia_viewdist: all tests passed!\n");
    return 0;
}
