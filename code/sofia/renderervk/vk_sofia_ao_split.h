#ifndef VK_SOFIA_AO_SPLIT_H
#define VK_SOFIA_AO_SPLIT_H

#ifdef __cplusplus
extern "C" {
#endif

/*
 * Pure-C surface classification for splitting the 3D world render pass at
 * the Opaque -> Translucent boundary before pre-translucent AO/SSGI.
 *
 * Keeps sky (SS_PORTAL, SS_PORTALSKY, SS_ENVIRONMENT), opaque geometry
 * (SS_OPAQUE), wall/floor decals (SS_DECAL), and depth-writing alpha-tested
 * cutouts (SS_SEE_THROUGH with GLS_DEPTHMASK_TRUE) in Phase 1 (Opaque).
 * Routes SS_UNDERWATER, SS_BLEND0..SS_NEAREST, smoke/explosion sprites/polys,
 * and blended no-depth-write stages into Phase 2 (Translucent).
 */
static inline int R_ClassifySurfaceTranslucent(
    int                 surfaceType,
    int                 shaderSort,
    int                 numStages,
    const unsigned int *stageStateBits,
    int                 ssDecal,
    int                 ssUnderWater,
    int                 ssBanner,
    int                 sfSprite,
    int                 sfPoly,
    unsigned int        blendBitsMask,
    unsigned int        depthMaskBit )
{
    int i;

    if ( shaderSort == ssDecal ) {
        return 0;
    }

    if ( shaderSort >= ssUnderWater ) {
        return 1;
    }

    if ( ( surfaceType == sfSprite || surfaceType == sfPoly ) && shaderSort >= ssBanner ) {
        return 1;
    }

    if ( stageStateBits && numStages > 0 ) {
        for ( i = 0; i < numStages; i++ ) {
            unsigned int bits = stageStateBits[i];
            if ( ( bits & blendBitsMask ) != 0u && ( bits & depthMaskBit ) == 0u ) {
                return 1;
            }
        }
    }

    return 0;
}

#ifdef __cplusplus
}
#endif

#endif /* VK_SOFIA_AO_SPLIT_H */
