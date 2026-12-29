#include <assert.h>
#include <math.h>
#include <stdio.h>
#include "renderervk/vk_depth_math.h"
#include "renderervk/vk_soft_particles_math.h"

/* Exact GLS_* bit definitions from code/renderervk/tr_local.h */
#define TEST_GLS_SRC_ZERO               0x00000001u
#define TEST_GLS_SRC_ONE                0x00000002u
#define TEST_GLS_SRC_DST_COLOR          0x00000003u
#define TEST_GLS_SRC_ALPHA              0x00000005u
#define TEST_GLS_DST_ZERO               0x00000010u
#define TEST_GLS_DST_ONE                0x00000020u
#define TEST_GLS_DST_ONE_MINUS_SRC_CLR  0x00000040u
#define TEST_GLS_DST_ONE_MINUS_SRC_ALP  0x00000060u
#define TEST_GLS_DEPTHMASK_TRUE         0x00000100u
#define TEST_GLS_DEPTHTEST_DISABLE      0x00000800u
#define TEST_GLS_DEPTHFUNC_EQUAL        0x00001000u
#define TEST_GLS_POLYGON_OFFSET         0x10000000u

static void test_blend_classification(void) {
    assert(VK_ClassifySoftParticleBlend(TEST_GLS_SRC_ALPHA | TEST_GLS_DST_ONE_MINUS_SRC_ALP) == VK_SOFT_FADE_ALPHA);
    assert(VK_ClassifySoftParticleBlend(TEST_GLS_SRC_ALPHA | TEST_GLS_DST_ONE) == VK_SOFT_FADE_ALPHA);
    assert(VK_ClassifySoftParticleBlend(TEST_GLS_SRC_ONE | TEST_GLS_DST_ONE) == VK_SOFT_FADE_RGB);
    assert(VK_ClassifySoftParticleBlend(TEST_GLS_SRC_ONE | TEST_GLS_DST_ONE_MINUS_SRC_CLR) == VK_SOFT_FADE_RGB);
    assert(VK_ClassifySoftParticleBlend(TEST_GLS_SRC_ZERO | TEST_GLS_DST_ONE_MINUS_SRC_CLR) == VK_SOFT_FADE_RGB);
    assert(VK_ClassifySoftParticleBlend(TEST_GLS_SRC_DST_COLOR | TEST_GLS_DST_ZERO) == VK_SOFT_FADE_MULT_ONE);
    assert(VK_ClassifySoftParticleBlend(0u) == VK_SOFT_FADE_NONE);
}

static void test_eligibility(void) {
    unsigned int alphaBlend = TEST_GLS_SRC_ALPHA | TEST_GLS_DST_ONE_MINUS_SRC_ALP;
    unsigned int addBlend   = TEST_GLS_SRC_ONE | TEST_GLS_DST_ONE;

    /* Eligible particle sprites/mist */
    assert(VK_IsSoftParticleEligible(1, 1, 0, 0, 0, 0, 1, alphaBlend) == VK_SOFT_FADE_ALPHA);
    assert(VK_IsSoftParticleEligible(1, 1, 0, 0, 0, 0, 1, addBlend) == VK_SOFT_FADE_RGB);

    /* Rejected cases */
    assert(VK_IsSoftParticleEligible(0, 1, 0, 0, 0, 0, 1, alphaBlend) == VK_SOFT_FADE_NONE); /* disabled */
    assert(VK_IsSoftParticleEligible(1, 0, 0, 0, 0, 0, 1, alphaBlend) == VK_SOFT_FADE_NONE); /* depth not ready */
    assert(VK_IsSoftParticleEligible(1, 1, 1, 0, 0, 0, 1, alphaBlend) == VK_SOFT_FADE_NONE); /* 2D */
    assert(VK_IsSoftParticleEligible(1, 1, 0, 1, 0, 0, 1, alphaBlend) == VK_SOFT_FADE_NONE); /* sky */
    assert(VK_IsSoftParticleEligible(1, 1, 0, 0, 1, 0, 1, alphaBlend) == VK_SOFT_FADE_NONE); /* sky portal */
    assert(VK_IsSoftParticleEligible(1, 1, 0, 0, 0, 1, 1, alphaBlend) == VK_SOFT_FADE_NONE); /* RF_DEPTHHACK */
    assert(VK_IsSoftParticleEligible(1, 1, 0, 0, 0, 0, 0, alphaBlend) == VK_SOFT_FADE_NONE); /* BSP glass/world */
    assert(VK_IsSoftParticleEligible(1, 1, 0, 0, 0, 0, 1, alphaBlend | TEST_GLS_DEPTHMASK_TRUE) == VK_SOFT_FADE_NONE);
    assert(VK_IsSoftParticleEligible(1, 1, 0, 0, 0, 0, 1, alphaBlend | TEST_GLS_DEPTHTEST_DISABLE) == VK_SOFT_FADE_NONE);
    assert(VK_IsSoftParticleEligible(1, 1, 0, 0, 0, 0, 1, alphaBlend | TEST_GLS_DEPTHFUNC_EQUAL) == VK_SOFT_FADE_NONE);
    assert(VK_IsSoftParticleEligible(1, 1, 0, 0, 0, 0, 1, alphaBlend | TEST_GLS_POLYGON_OFFSET) == VK_SOFT_FADE_NONE);
}

static void test_linearize_and_fade(void) {
    const float zNear = 4.0f;
    const float zFar  = 16384.0f;
    const float range = 24.0f;
    float f0, fMid, fFull, prev;
    float d;

    /* Standard-Z endpoints */
    assert(fabsf(VK_LinearizeStandardZ(0.0f, zNear, zFar) - zNear) < 1e-3f);
    assert(fabsf(VK_LinearizeStandardZ(1.0f, zNear, zFar) - zFar) < 1e-1f);

    /* Reversed-Z endpoints */
    assert(fabsf(VK_LinearizeReversedZ(1.0f, zNear, zFar) - zNear) < 1e-3f);
    assert(fabsf(VK_LinearizeReversedZ(0.0f, zNear, zFar) - zFar) < 1e-1f);

    /* Soft fade curve */
    f0    = VK_ComputeSoftParticleFade(100.0f, 100.0f, range);
    fMid  = VK_ComputeSoftParticleFade(112.0f, 100.0f, range);
    fFull = VK_ComputeSoftParticleFade(124.0f, 100.0f, range);
    assert(f0 == 0.0f);
    assert(fabsf(fMid - 0.5f) < 1e-5f);
    assert(fFull == 1.0f);
    assert(VK_ComputeSoftParticleFade(90.0f, 100.0f, range) == 0.0f);

    prev = -1.0f;
    for (d = 0.0f; d <= range; d += 2.0f) {
        float f = VK_ComputeSoftParticleFade(100.0f + d, 100.0f, range);
        assert(f >= prev);
        prev = f;
    }
}

int main(void) {
    test_blend_classification();
    test_eligibility();
    test_linearize_and_fade();
    printf("test_sofia_soft_particles: all tests passed!\n");
    return 0;
}
