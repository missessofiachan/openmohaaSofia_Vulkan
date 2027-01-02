#include <assert.h>
#include <stdio.h>

#include "sofia/renderervk/vk_sofia_ao_split.h"

#define TEST_SS_PORTAL         1
#define TEST_SS_ENVIRONMENT    3
#define TEST_SS_OPAQUE         4
#define TEST_SS_DECAL          5
#define TEST_SS_SEE_THROUGH    6
#define TEST_SS_BANNER         7
#define TEST_SS_UNDERWATER     8
#define TEST_SS_BLEND0         9
#define TEST_SS_ALMOST_NEAREST 15
#define TEST_SS_NEAREST        16

#define TEST_SF_FACE           2
#define TEST_SF_POLY           6
#define TEST_SF_SPRITE         8

#define TEST_BLEND_MASK        0x000000FFu
#define TEST_DEPTHMASK_TRUE    0x00000100u

int main(void)
{
    unsigned int opaqueStage = TEST_DEPTHMASK_TRUE;
    unsigned int cutoutStage = TEST_DEPTHMASK_TRUE | 0x01u;
    unsigned int smokeStage  = 0x02u; /* blended, no depth write */

    /* Opaque world, sky, decals, and depth-writing cutouts stay in Phase 1 */
    assert(R_ClassifySurfaceTranslucent(TEST_SF_FACE, TEST_SS_PORTAL, 1, &opaqueStage,
        TEST_SS_DECAL, TEST_SS_UNDERWATER, TEST_SS_BANNER, TEST_SF_SPRITE, TEST_SF_POLY, TEST_BLEND_MASK, TEST_DEPTHMASK_TRUE) == 0);
    assert(R_ClassifySurfaceTranslucent(TEST_SF_FACE, TEST_SS_ENVIRONMENT, 1, &opaqueStage,
        TEST_SS_DECAL, TEST_SS_UNDERWATER, TEST_SS_BANNER, TEST_SF_SPRITE, TEST_SF_POLY, TEST_BLEND_MASK, TEST_DEPTHMASK_TRUE) == 0);
    assert(R_ClassifySurfaceTranslucent(TEST_SF_FACE, TEST_SS_OPAQUE, 1, &opaqueStage,
        TEST_SS_DECAL, TEST_SS_UNDERWATER, TEST_SS_BANNER, TEST_SF_SPRITE, TEST_SF_POLY, TEST_BLEND_MASK, TEST_DEPTHMASK_TRUE) == 0);
    assert(R_ClassifySurfaceTranslucent(TEST_SF_FACE, TEST_SS_DECAL, 1, &smokeStage,
        TEST_SS_DECAL, TEST_SS_UNDERWATER, TEST_SS_BANNER, TEST_SF_SPRITE, TEST_SF_POLY, TEST_BLEND_MASK, TEST_DEPTHMASK_TRUE) == 0);
    assert(R_ClassifySurfaceTranslucent(TEST_SF_FACE, TEST_SS_SEE_THROUGH, 1, &cutoutStage,
        TEST_SS_DECAL, TEST_SS_UNDERWATER, TEST_SS_BANNER, TEST_SF_SPRITE, TEST_SF_POLY, TEST_BLEND_MASK, TEST_DEPTHMASK_TRUE) == 0);

    /* Underwater, blended, smoke puffs, sprites, and polys route to Phase 2 */
    assert(R_ClassifySurfaceTranslucent(TEST_SF_FACE, TEST_SS_UNDERWATER, 1, &smokeStage,
        TEST_SS_DECAL, TEST_SS_UNDERWATER, TEST_SS_BANNER, TEST_SF_SPRITE, TEST_SF_POLY, TEST_BLEND_MASK, TEST_DEPTHMASK_TRUE) == 1);
    assert(R_ClassifySurfaceTranslucent(TEST_SF_FACE, TEST_SS_BLEND0, 1, &smokeStage,
        TEST_SS_DECAL, TEST_SS_UNDERWATER, TEST_SS_BANNER, TEST_SF_SPRITE, TEST_SF_POLY, TEST_BLEND_MASK, TEST_DEPTHMASK_TRUE) == 1);
    assert(R_ClassifySurfaceTranslucent(TEST_SF_SPRITE, TEST_SS_ALMOST_NEAREST, 1, &smokeStage,
        TEST_SS_DECAL, TEST_SS_UNDERWATER, TEST_SS_BANNER, TEST_SF_SPRITE, TEST_SF_POLY, TEST_BLEND_MASK, TEST_DEPTHMASK_TRUE) == 1);
    assert(R_ClassifySurfaceTranslucent(TEST_SF_POLY, TEST_SS_NEAREST, 1, &smokeStage,
        TEST_SS_DECAL, TEST_SS_UNDERWATER, TEST_SS_BANNER, TEST_SF_SPRITE, TEST_SF_POLY, TEST_BLEND_MASK, TEST_DEPTHMASK_TRUE) == 1);

    /* Mis-sorted shader with SS_OPAQUE but blended no-depth-write stage routes to Phase 2 */
    assert(R_ClassifySurfaceTranslucent(TEST_SF_FACE, TEST_SS_OPAQUE, 1, &smokeStage,
        TEST_SS_DECAL, TEST_SS_UNDERWATER, TEST_SS_BANNER, TEST_SF_SPRITE, TEST_SF_POLY, TEST_BLEND_MASK, TEST_DEPTHMASK_TRUE) == 1);

    puts("test_sofia_ao_split: all tests passed!");
    return 0;
}
