#include "cg_sofia_blood_internal.h"

#if USE_SOFIA_BLOOD

#define MAX_SOFIA_TERRAIN_DECALS 96

typedef struct {
    int       active;
    int       spawnTimeMs;
    vec3_t    origin;
    vec3_t    normal;
    float     radius;
    float     rollDeg;
    float     alpha;
    float     lightRgb[3];
    qhandle_t shader;
} sofiaTerrainDecal_t;

static sofiaTerrainDecal_t      s_terrainDecals[MAX_SOFIA_TERRAIN_DECALS];
static int                      s_terrainDecalHead = 0;
static sofia_blood_drip_queue_t s_sofiaDripQueue;

static void CG_SofiaBlood_PushTerrainDecal(
    qhandle_t    shader,
    const vec3_t origin,
    const vec3_t normal,
    float        radius,
    float        rollDeg,
    float        alpha,
    const float  worldLight[3])
{
    sofiaTerrainDecal_t *d;
    if (!shader) return;
    d = &s_terrainDecals[s_terrainDecalHead % MAX_SOFIA_TERRAIN_DECALS];
    s_terrainDecalHead = (s_terrainDecalHead + 1) % MAX_SOFIA_TERRAIN_DECALS;
    d->active      = 1;
    d->spawnTimeMs = cg.time;
    VectorCopy(origin, d->origin);
    VectorCopy(normal, d->normal);
    d->radius  = radius;
    d->rollDeg = rollDeg;
    d->alpha   = alpha;
    d->shader  = shader;
    CG_SofiaBlood_ModulateWorldLight(0.96f, 0.88f, 0.88f, worldLight[0], worldLight[1], worldLight[2], 0.35f, d->lightRgb);
}

void CG_SofiaBloodDecals_Reset(void)
{
    memset(s_terrainDecals, 0, sizeof(s_terrainDecals));
    s_terrainDecalHead = 0;
    CG_SofiaBlood_DripQueueReset(&s_sofiaDripQueue);
}

void CG_SofiaBloodDecals_SpawnImpact(
    const vec3_t pos, const vec3_t exitDir,
    const sofia_blood_weapon_profile_t *prof,
    const sofia_blood_impact_plan_t *plan,
    float scale, const float worldLight[3], int gSat, int gDrip)
{
    int   i;
    float decalChance = g_cg_sofiaBloodDecalChance ? g_cg_sofiaBloodDecalChance->value : 1.0f;

    /* Wall / cover splatters (1 primary + throttled satellites) */
    {
        int totalWall = (plan->wallDecalCount > 0 && decalChance > 0.0f) ? (1 + gSat) : 0;
        for (i = 0; i < totalWall; i++) {
            trace_t tr;
            vec3_t  traceDir, end;
            float   rMult = 1.0f, aMult = 1.0f;
            int     allowRun = 0;
            if (decalChance < 1.0f && CG_SofiaBlood_RandFloat01(&g_sofiaRngState) >= decalChance) {
                continue;
            }

            CG_SofiaBlood_BuildConeDir(exitDir, plan->wallConeAnglesDeg[i], plan->wallConeAzimuthDeg[i], traceDir);
            VectorMA(pos, plan->traceDistance, traceDir, end);
            CG_Trace(&tr, pos, vec3_origin, vec3_origin, end, ENTITYNUM_NONE, MASK_SOLID, qfalse, qfalse, "CG_SofiaBloodWall");

            if (tr.fraction < 1.0f && !tr.startsolid &&
                CG_SofiaBlood_EvalSurface(tr.surfaceFlags, &rMult, &aMult, &allowRun)) {
                float              attRad, attAlpha, extraSpread;
                sofia_blood_pool_t wallPool = CG_SofiaBlood_SelectWallPool(prof->tier, tr.fraction, i > 0);
                qhandle_t          shader   = CG_SofiaBlood_PickPoolShader(wallPool, NULL);

                CG_SofiaBlood_ComputeWallTransfer(
                    tr.fraction, plan->wallDecalRadii[i], 0.90f, &attRad, &attAlpha, &extraSpread
                );
                if (shader) {
                    float finalRad = attRad * rMult;
                    CG_ImpactMark(
                        shader, tr.endpos, tr.plane.normal,
                        CG_SofiaBlood_RandRange(&g_sofiaRngState, 0.0f, 360.0f),
                        finalRad, finalRad, 0.96f, 0.88f, 0.88f, attAlpha * aMult,
                        (g_cg_sofiaBloodTime && g_cg_sofiaBloodTime->value > 0.0f) ? qtrue : qfalse,
                        qfalse, qtrue, qfalse, 0.5f, 0.5f
                    );
                }
            }
        }
    }

    /* Floor / snow / terrain splatters below target */
    for (i = 0; i < plan->floorDecalCount; i++) {
        trace_t tr;
        vec3_t  start, end;
        float   rMult = 1.0f, aMult = 1.0f;
        int     allowRun = 0;
        if (decalChance <= 0.0f || (decalChance < 1.0f && CG_SofiaBlood_RandFloat01(&g_sofiaRngState) >= decalChance)) {
            continue;
        }

        VectorCopy(pos, start);
        start[0] += plan->floorScatterX[i];
        start[1] += plan->floorScatterY[i];
        VectorCopy(start, end);
        end[2] -= 104.0f;
        CG_Trace(&tr, start, vec3_origin, vec3_origin, end, ENTITYNUM_NONE, MASK_SOLID, qfalse, qfalse, "CG_SofiaBloodFloor");

        if (tr.fraction < 1.0f && !tr.startsolid &&
            CG_SofiaBlood_EvalSurface(tr.surfaceFlags, &rMult, &aMult, &allowRun)) {
            qhandle_t shader = CG_SofiaBlood_PickPoolShader(SOFIA_BLOOD_POOL_SOAK, NULL);
            if (shader) {
                float finalRad = plan->floorDecalRadii[i] * rMult;
                float roll     = CG_SofiaBlood_RandRange(&g_sofiaRngState, 0.0f, 360.0f);
                CG_ImpactMark(
                    shader, tr.endpos, tr.plane.normal, roll,
                    finalRad, finalRad, 0.96f, 0.88f, 0.88f, 0.92f * aMult,
                    (g_cg_sofiaBloodTime && g_cg_sofiaBloodTime->value > 0.0f) ? qtrue : qfalse,
                    qfalse, qtrue, qfalse, 0.5f, 0.5f
                );
            }
        }
    }

    /* Delayed secondary gravity drips */
    if (gDrip > 0) {
        int dripCount = 2 + (int)(CG_SofiaBlood_NextRandU32(&g_sofiaRngState) % 3);
        CG_SofiaBlood_DripQueuePush(
            &s_sofiaDripQueue, pos, cg.time, dripCount, 12.0f * prof->decalScale * scale, worldLight
        );
    }
}

void CG_SofiaBloodDecals_StepAndRender(void)
{
    /* Render active terrain-safe blood decals */
    {
        float lifeMs = (g_cg_sofiaBloodTime && g_cg_sofiaBloodTime->value > 0.0f)
                           ? (g_cg_sofiaBloodTime->value * 1000.0f)
                           : 0.0f;
        int dIdx;
        for (dIdx = 0; dIdx < MAX_SOFIA_TERRAIN_DECALS; dIdx++) {
            sofiaTerrainDecal_t *d = &s_terrainDecals[dIdx];
            float ageMs, fade = 1.0f;
            vec3_t axisRight, axisUp, center, rVec, uVec, tmpR;
            polyVert_t dVerts[4];
            byte rB, gB, bB, aB;
            int v;

            if (!d->active || !d->shader) continue;
            ageMs = (float)(cg.time - d->spawnTimeMs);
            if (ageMs < 0.0f) continue;
            if (lifeMs > 0.0f) {
                if (ageMs >= lifeMs) {
                    d->active = 0;
                    continue;
                }
                if (ageMs > lifeMs - 2000.0f) {
                    fade = (lifeMs - ageMs) / 2000.0f;
                    if (fade < 0.0f) fade = 0.0f;
                }
            }

            PerpendicularVector(tmpR, d->normal);
            RotatePointAroundVector(axisRight, d->normal, tmpR, d->rollDeg);
            CrossProduct(d->normal, axisRight, axisUp);
            VectorScale(axisRight, d->radius, rVec);
            VectorScale(axisUp, d->radius, uVec);
            VectorMA(d->origin, 1.25f, d->normal, center);

            VectorSubtract(center, rVec, dVerts[0].xyz);
            VectorAdd(dVerts[0].xyz, uVec, dVerts[0].xyz);
            dVerts[0].st[0] = 0.0f; dVerts[0].st[1] = 0.0f;

            VectorAdd(center, rVec, dVerts[1].xyz);
            VectorAdd(dVerts[1].xyz, uVec, dVerts[1].xyz);
            dVerts[1].st[0] = 1.0f; dVerts[1].st[1] = 0.0f;

            VectorAdd(center, rVec, dVerts[2].xyz);
            VectorSubtract(dVerts[2].xyz, uVec, dVerts[2].xyz);
            dVerts[2].st[0] = 1.0f; dVerts[2].st[1] = 1.0f;

            VectorSubtract(center, rVec, dVerts[3].xyz);
            VectorSubtract(dVerts[3].xyz, uVec, dVerts[3].xyz);
            dVerts[3].st[0] = 0.0f; dVerts[3].st[1] = 1.0f;

            rB = (byte)(d->lightRgb[0] * 255.0f);
            gB = (byte)(d->lightRgb[1] * 255.0f);
            bB = (byte)(d->lightRgb[2] * 255.0f);
            aB = (byte)(d->alpha * fade * 255.0f);
            for (v = 0; v < 4; v++) {
                dVerts[v].modulate[0] = rB;
                dVerts[v].modulate[1] = gB;
                dVerts[v].modulate[2] = bB;
                dVerts[v].modulate[3] = aB;
            }
            cgi.R_AddPolyToScene(d->shader, 4, dVerts, 0);
        }
    }

    /* Step delayed gravity drips onto floor / snow */
    {
        float dripPos[3];
        float dripScale;
        float dripLight[3];
        while (CG_SofiaBlood_DripQueueStep(&s_sofiaDripQueue, cg.time, dripPos, &dripScale, dripLight)) {
            trace_t tr;
            vec3_t  start, end;
            VectorCopy(dripPos, start);
            start[0] += CG_SofiaBlood_RandRange(&g_sofiaRngState, -6.0f, 6.0f);
            start[1] += CG_SofiaBlood_RandRange(&g_sofiaRngState, -6.0f, 6.0f);
            VectorCopy(start, end);
            end[2] -= 104.0f;
            CG_Trace(&tr, start, vec3_origin, vec3_origin, end, ENTITYNUM_NONE, MASK_SOLID, qfalse, qfalse, "CG_SofiaBloodDrip");
            if (tr.fraction < 1.0f && !tr.startsolid) {
                float rMult = 1.0f, aMult = 1.0f;
                int   allowRun = 0;
                if (CG_SofiaBlood_EvalSurface(tr.surfaceFlags, &rMult, &aMult, &allowRun)) {
                    qhandle_t shader = CG_SofiaBlood_PickPoolShader(SOFIA_BLOOD_POOL_SOAK, NULL);
                    if (shader) {
                        float sz = dripScale * CG_SofiaBlood_RandRange(&g_sofiaRngState, 0.30f, 0.55f) * rMult;
                        CG_ImpactMark(
                            shader, tr.endpos, tr.plane.normal,
                            CG_SofiaBlood_RandRange(&g_sofiaRngState, 0.0f, 360.0f),
                            sz, sz, 0.96f, 0.88f, 0.88f, 0.90f * aMult,
                            (g_cg_sofiaBloodTime && g_cg_sofiaBloodTime->value > 0.0f) ? qtrue : qfalse,
                            qfalse, qtrue, qfalse, 0.5f, 0.5f
                        );
                    }
                }
            }
        }
    }
}

#endif /* USE_SOFIA_BLOOD */
