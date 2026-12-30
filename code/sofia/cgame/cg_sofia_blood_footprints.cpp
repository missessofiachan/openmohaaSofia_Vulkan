#include "cg_sofia_blood_internal.h"

#if USE_SOFIA_BLOOD

typedef struct {
    int    active;
    int    spawnTimeMs;
    vec3_t origin;
    vec3_t normal;
    float  yawDeg;
    float  halfSize;
    float  alpha;
    int    isRight;
    float  lightRgb[3];
} sofiaFootprint_t;

static sofiaFootprint_t s_footprints[SOFIA_BLOOD_MAX_FOOTPRINTS];
static int              s_footprintHead      = 0;
static int              s_bootStepsRemaining = 0;
static int              s_bootIsRight        = 0;
static vec3_t           s_bootLastPos        = {0.0f, 0.0f, 0.0f};
static float            s_bootStrideAccum    = 0.0f;
static int              s_bootInPool         = 0;
static int              s_bootHasLastPos     = 0;

void CG_SofiaBloodFootprints_Reset(void)
{
    memset(s_footprints, 0, sizeof(s_footprints));
    s_footprintHead      = 0;
    s_bootStepsRemaining = 0;
    s_bootIsRight        = 0;
    s_bootStrideAccum    = 0.0f;
    s_bootInPool         = 0;
    s_bootHasLastPos     = 0;
}

void CG_SofiaBloodFootprints_UpdateAndRender(void)
{
    const playerState_t *ps;
    int                  onGround, inWater, skipBoot;
    float                bloodScale;

    if (!g_cg_sofiaBloodFootprints || !g_cg_sofiaBloodFootprints->integer ||
        !g_sofiaBootShaders[0] || !g_sofiaBootShaders[1] || !cg.snap) {
        return;
    }

    ps         = &cg.snap->ps;
    onGround   = (ps->groundEntityNum != ENTITYNUM_NONE);
    inWater    = (CG_PointContents(ps->origin, -1) & MASK_WATER) ? 1 : 0;
    skipBoot   = (ps->stats[STAT_HEALTH] <= 0) || (ps->pm_flags & PMF_TURRET);
    bloodScale = g_cg_sofiaBloodScale ? g_cg_sofiaBloodScale->value : 1.0f;

    if (inWater || skipBoot) {
        s_bootStepsRemaining = 0;
        s_bootInPool         = 0;
        s_bootHasLastPos     = 0;
    } else {
        int inFreshPool = CG_SofiaBloodPools_IsPlayerInFreshPool(ps->origin, onGround, inWater);

        if (inFreshPool) {
            s_bootStepsRemaining = 5 + (int)(CG_SofiaBlood_NextRandU32(&g_sofiaRngState) & 1u);
            s_bootInPool         = 1;
            s_bootStrideAccum    = 14.0f;
        } else {
            s_bootInPool = 0;
        }

        if (onGround && s_bootStepsRemaining > 0 && !s_bootInPool) {
            if (s_bootHasLastPos) {
                float dx = ps->origin[0] - s_bootLastPos[0];
                float dy = ps->origin[1] - s_bootLastPos[1];
                s_bootStrideAccum += sqrtf(dx * dx + dy * dy);
            }
            VectorCopy(ps->origin, s_bootLastPos);
            s_bootHasLastPos = 1;

            if (s_bootStrideAccum >= 22.0f) {
                vec3_t  bootPos, traceStart, traceEnd;
                float   velXY[2] = {ps->velocity[0], ps->velocity[1]};
                float   yawDeg = 0.0f, halfSize = 6.5f;
                trace_t trC, trT, trH;
                float   yawRad, fwdX, fwdY;

                s_bootStrideAccum = 0.0f;
                SofiaBlood_ComputeBootPose(
                    ps->origin, velXY, cg.refdefViewAngles[YAW],
                    s_bootIsRight, bloodScale, &g_sofiaRngState,
                    bootPos, &yawDeg, &halfSize
                );

                yawRad = yawDeg * (3.14159265f / 180.0f);
                fwdX   = cosf(yawRad);
                fwdY   = sinf(yawRad);

                VectorSet(traceStart, bootPos[0], bootPos[1], bootPos[2] + 18.0f);
                VectorSet(traceEnd,   bootPos[0], bootPos[1], bootPos[2] - 36.0f);
                CG_Trace(&trC, traceStart, vec3_origin, vec3_origin, traceEnd, ps->clientNum, MASK_SOLID, qfalse, qfalse, "SofiaFootC");

                VectorSet(traceStart, bootPos[0] + fwdX * 5.5f, bootPos[1] + fwdY * 5.5f, bootPos[2] + 18.0f);
                VectorSet(traceEnd,   bootPos[0] + fwdX * 5.5f, bootPos[1] + fwdY * 5.5f, bootPos[2] - 36.0f);
                CG_Trace(&trT, traceStart, vec3_origin, vec3_origin, traceEnd, ps->clientNum, MASK_SOLID, qfalse, qfalse, "SofiaFootT");

                VectorSet(traceStart, bootPos[0] - fwdX * 5.5f, bootPos[1] - fwdY * 5.5f, bootPos[2] + 18.0f);
                VectorSet(traceEnd,   bootPos[0] - fwdX * 5.5f, bootPos[1] - fwdY * 5.5f, bootPos[2] - 36.0f);
                CG_Trace(&trH, traceStart, vec3_origin, vec3_origin, traceEnd, ps->clientNum, MASK_SOLID, qfalse, qfalse, "SofiaFootH");

                if (SofiaBlood_ValidateBootSurface(
                        trC.fraction < 1.0f, trC.surfaceFlags, trC.plane.normal, trC.endpos,
                        trT.fraction < 1.0f, trT.plane.normal[2], trT.endpos[2],
                        trH.fraction < 1.0f, trH.plane.normal[2], trH.endpos[2])) {
                    int   isSoft    = (trC.surfaceFlags & (SURF_SNOW | SURF_DIRT | SURF_MUD | SURF_GRASS | SURF_SAND)) ? 1 : 0;
                    int   nextSteps = 0;
                    float alpha     = SofiaBlood_EvalFootprintStep(s_bootStepsRemaining, isSoft, bloodScale, &nextSteps);
                    s_bootStepsRemaining = nextSteps;

                    if (alpha > 0.01f) {
                        sofiaFootprint_t *fp = &s_footprints[s_footprintHead % SOFIA_BLOOD_MAX_FOOTPRINTS];
                        float             light[3];
                        vec3_t            lightPos;
                        s_footprintHead = (s_footprintHead + 1) % SOFIA_BLOOD_MAX_FOOTPRINTS;
                        fp->active      = 1;
                        fp->spawnTimeMs = cg.time;
                        VectorCopy(trC.endpos, fp->origin);
                        VectorCopy(trC.plane.normal, fp->normal);
                        fp->yawDeg   = yawDeg;
                        fp->halfSize = halfSize;
                        fp->alpha    = alpha;
                        fp->isRight  = s_bootIsRight;
                        VectorMA(trC.endpos, 2.0f, trC.plane.normal, lightPos);
                        CG_SofiaBlood_SampleWorldLight(lightPos, light);
                        CG_SofiaBlood_ModulateWorldLight(1.0f, 1.0f, 1.0f, light[0], light[1], light[2], 0.35f, fp->lightRgb);
                    }
                }
                s_bootIsRight = !s_bootIsRight;
            }
        } else {
            VectorCopy(ps->origin, s_bootLastPos);
            s_bootHasLastPos = 1;
        }
    }

    {
        float lifeMs = (g_cg_sofiaBloodTime && g_cg_sofiaBloodTime->value > 0.0f)
                           ? (g_cg_sofiaBloodTime->value * 1000.0f)
                           : 0.0f;
        int f;
        for (f = 0; f < SOFIA_BLOOD_MAX_FOOTPRINTS; f++) {
            sofiaFootprint_t *fp = &s_footprints[f];
            float             ageMs, fade = 1.0f;
            polyVert_t        fVerts[4];
            vec3_t            center, fVec, rVec, fwd, fRight;
            float             yawRad;
            byte              rB, gB, bB, aB;
            int               v;

            if (!fp->active) continue;
            ageMs = (float)(cg.time - fp->spawnTimeMs);
            if (ageMs < 0.0f) continue;
            if (lifeMs > 0.0f) {
                if (ageMs >= lifeMs) {
                    fp->active = 0;
                    continue;
                }
                if (ageMs > lifeMs - 2000.0f) {
                    fade = (lifeMs - ageMs) / 2000.0f;
                    if (fade < 0.0f) fade = 0.0f;
                }
            }

            yawRad = fp->yawDeg * (3.14159265f / 180.0f);
            VectorSet(fwd, cosf(yawRad), sinf(yawRad), 0.0f);
            CrossProduct(fwd, fp->normal, fRight);
            VectorNormalize(fRight);
            CrossProduct(fp->normal, fRight, fwd);
            VectorNormalize(fwd);

            VectorMA(fp->origin, 1.0f, fp->normal, center);
            VectorScale(fwd, fp->halfSize, fVec);
            VectorScale(fRight, fp->halfSize, rVec);

            VectorSubtract(center, rVec, fVerts[0].xyz);
            VectorAdd(fVerts[0].xyz, fVec, fVerts[0].xyz);
            fVerts[0].st[0] = 0.0f; fVerts[0].st[1] = 0.0f;

            VectorAdd(center, rVec, fVerts[1].xyz);
            VectorAdd(fVerts[1].xyz, fVec, fVerts[1].xyz);
            fVerts[1].st[0] = 1.0f; fVerts[1].st[1] = 0.0f;

            VectorAdd(center, rVec, fVerts[2].xyz);
            VectorSubtract(fVerts[2].xyz, fVec, fVerts[2].xyz);
            fVerts[2].st[0] = 1.0f; fVerts[2].st[1] = 1.0f;

            VectorSubtract(center, rVec, fVerts[3].xyz);
            VectorSubtract(fVerts[3].xyz, fVec, fVerts[3].xyz);
            fVerts[3].st[0] = 0.0f; fVerts[3].st[1] = 1.0f;

            rB = (byte)(fp->lightRgb[0] * 255.0f);
            gB = (byte)(fp->lightRgb[1] * 255.0f);
            bB = (byte)(fp->lightRgb[2] * 255.0f);
            aB = (byte)(fp->alpha * fade * 255.0f);
            for (v = 0; v < 4; v++) {
                fVerts[v].modulate[0] = rB;
                fVerts[v].modulate[1] = gB;
                fVerts[v].modulate[2] = bB;
                fVerts[v].modulate[3] = aB;
            }
            cgi.R_AddPolyToScene(g_sofiaBootShaders[fp->isRight ? 1 : 0], 4, fVerts, 0);
        }
    }
}

#endif /* USE_SOFIA_BLOOD */
