#include "cg_sofia_blood_internal.h"

#if USE_SOFIA_BLOOD

#define MAX_SOFIA_CORPSE_CANDIDATES 16

typedef struct {
    int                active;
    int                entNum;
    vec3_t             lastOrigin;
    int                settleStartMs;
    sofia_blood_tier_t tier;
} sofiaCorpseCandidate_t;

typedef struct {
    int    active;
    int    entNum;
    int    spawnTimeMs;
    vec3_t origin;
    vec3_t normal;
    float  startDelaySec;
    float  growDurationSec;
    float  startRadius;
    float  maxRadius;
    float  targetAlpha;
    float  rollDeg;
    int    variant;
    float  lightRgb[3];
} sofiaCorpsePool_t;

static sofiaCorpseCandidate_t s_corpseCandidates[MAX_SOFIA_CORPSE_CANDIDATES];
static sofiaCorpsePool_t      s_corpsePools[SOFIA_BLOOD_MAX_CORPSE_POOLS];
static int                    s_corpsePoolHead = 0;

static void CG_SofiaBlood_GetCorpseAnchor(int entNum, vec3_t outPos)
{
    centity_t   *cent = &cg_entities[entNum];
    refEntity_t *pREnt;
    dtiki_t     *tiki;
    int          iTag = -1;

    VectorCopy(cent->lerpOrigin, outPos);
    pREnt = cgi.R_GetRenderEntity(entNum);
    tiki  = (cent->currentState.modelindex > 0)
                ? cgi.R_Model_GetHandle(cgs.model_draw[cent->currentState.modelindex])
                : NULL;
    if (pREnt && tiki) {
        iTag = cgi.Tag_NumForName(tiki, "Bip01 Pelvis");
        if (iTag < 0) iTag = cgi.Tag_NumForName(tiki, "Bip01 Spine");
        if (iTag < 0) iTag = cgi.Tag_NumForName(tiki, "Bip01 Spine1");
        if (iTag >= 0) {
            orientation_t oTag = cgi.TIKI_Orientation(pREnt, iTag);
            int           i;
            for (i = 0; i < 3; i++) {
                VectorMA(outPos, oTag.origin[i], pREnt->axis[i], outPos);
            }
        }
    }
}

void CG_SofiaBloodPools_Reset(void)
{
    memset(s_corpseCandidates, 0, sizeof(s_corpseCandidates));
    memset(s_corpsePools, 0, sizeof(s_corpsePools));
    s_corpsePoolHead = 0;
}

void CG_SofiaBloodPools_UpdateAndRender(void)
{
    int c, p;
    if (!cg.snap) {
        return;
    }

    for (c = 0; c < cg.snap->numEntities; c++) {
        const entityState_t *es = &cg.snap->entities[c];
        int                  entNum = es->number;
        int                  alreadyTracked = 0;
        if (entNum == cg.snap->ps.clientNum || !(es->eFlags & EF_DEAD)) {
            continue;
        }
        for (p = 0; p < SOFIA_BLOOD_MAX_CORPSE_POOLS; p++) {
            if (s_corpsePools[p].active && s_corpsePools[p].entNum == entNum) {
                alreadyTracked = 1;
                break;
            }
        }
        if (!alreadyTracked) {
            for (p = 0; p < MAX_SOFIA_CORPSE_CANDIDATES; p++) {
                if (s_corpseCandidates[p].active && s_corpseCandidates[p].entNum == entNum) {
                    alreadyTracked = 1;
                    break;
                }
            }
        }
        if (!alreadyTracked) {
            for (p = 0; p < MAX_SOFIA_CORPSE_CANDIDATES; p++) {
                if (!s_corpseCandidates[p].active) {
                    s_corpseCandidates[p].active        = 1;
                    s_corpseCandidates[p].entNum        = entNum;
                    CG_SofiaBlood_GetCorpseAnchor(entNum, s_corpseCandidates[p].lastOrigin);
                    s_corpseCandidates[p].settleStartMs = cg.time;
                    s_corpseCandidates[p].tier          = g_sofiaLastWoundTier;
                    break;
                }
            }
        }
    }

    for (c = 0; c < MAX_SOFIA_CORPSE_CANDIDATES; c++) {
        sofiaCorpseCandidate_t *cand = &s_corpseCandidates[c];
        vec3_t                  curOrg, delta;
        if (!cand->active) {
            continue;
        }
        CG_SofiaBlood_GetCorpseAnchor(cand->entNum, curOrg);
        VectorSubtract(curOrg, cand->lastOrigin, delta);
        if (VectorLength(delta) > 2.0f) {
            VectorCopy(curOrg, cand->lastOrigin);
            cand->settleStartMs = cg.time;
            continue;
        }
        if ((cg.time - cand->settleStartMs) < 900) {
            continue;
        }

        {
            sofia_blood_corpse_plan_t plan;
            float                     scale      = CG_SofiaBlood_ClampScale(g_cg_sofiaBloodScale ? g_cg_sofiaBloodScale->value : 1.0f);
            float                     poolChance = g_cg_sofiaBloodPoolChance ? g_cg_sofiaBloodPoolChance->value : 1.0f;
            SofiaBlood_PlanCorpsePoolWithChance(cand->tier, scale, poolChance, g_sofiaLastPoolVariant[SOFIA_BLOOD_POOL_SOAK], &g_sofiaRngState, &plan);
            cand->active = 0;
            if (!plan.shouldSpawn) {
                continue;
            }

            {
                int tooClose = 0;
                for (p = 0; p < SOFIA_BLOOD_MAX_CORPSE_POOLS; p++) {
                    if (s_corpsePools[p].active) {
                        vec3_t d;
                        VectorSubtract(curOrg, s_corpsePools[p].origin, d);
                        if (d[0] * d[0] + d[1] * d[1] < (20.0f * 20.0f)) {
                            tooClose = 1;
                            break;
                        }
                    }
                }
                if (tooClose) {
                    continue;
                }
            }

            {
                trace_t trC, trP;
                vec3_t  start, end;
                int     cornerHit[4] = {0, 0, 0, 0};
                float   cornerNZ[4]  = {0.0f, 0.0f, 0.0f, 0.0f};
                float   cornerZ[4]   = {0.0f, 0.0f, 0.0f, 0.0f};
                static const float ox[4] = {1.0f, -1.0f, 0.0f, 0.0f};
                static const float oy[4] = {0.0f, 0.0f, 1.0f, -1.0f};
                float   off = plan.maxRadius * 0.65f;
                int     k;

                VectorSet(start, curOrg[0], curOrg[1], curOrg[2] + 16.0f);
                VectorSet(end, curOrg[0], curOrg[1], curOrg[2] - 64.0f);
                CG_Trace(&trC, start, vec3_origin, vec3_origin, end, ENTITYNUM_NONE, MASK_SOLID, qfalse, qfalse, "CG_SofiaCorpsePoolC");

                for (k = 0; k < 4; k++) {
                    float dx = ox[k] * off;
                    float dy = oy[k] * off;
                    float planeDz = (trC.plane.normal[2] > 0.2f)
                                        ? (-(trC.plane.normal[0] * dx + trC.plane.normal[1] * dy) / trC.plane.normal[2])
                                        : 0.0f;
                    VectorSet(start, curOrg[0] + dx, curOrg[1] + dy, curOrg[2] + 24.0f);
                    VectorSet(end, curOrg[0] + dx, curOrg[1] + dy, curOrg[2] - 64.0f);
                    CG_Trace(&trP, start, vec3_origin, vec3_origin, end, ENTITYNUM_NONE, MASK_SOLID, qfalse, qfalse, "CG_SofiaCorpsePoolP");
                    cornerHit[k] = (trP.fraction < 1.0f && !trP.startsolid) ? 1 : 0;
                    cornerNZ[k]  = trP.plane.normal[2];
                    cornerZ[k]   = trP.endpos[2] - planeDz;
                }

                if (SofiaBlood_ValidatePoolFootprint(
                        (trC.fraction < 1.0f && !trC.startsolid) ? 1 : 0,
                        trC.surfaceFlags, trC.plane.normal, trC.endpos,
                        cornerHit, cornerNZ, cornerZ)) {
                    sofiaCorpsePool_t *pool = &s_corpsePools[s_corpsePoolHead % SOFIA_BLOOD_MAX_CORPSE_POOLS];
                    float              wl[3];
                    s_corpsePoolHead++;
                    g_sofiaLastPoolVariant[SOFIA_BLOOD_POOL_SOAK] = plan.soakVariant;
                    pool->active          = 1;
                    pool->entNum          = cand->entNum;
                    pool->spawnTimeMs     = cg.time;
                    VectorCopy(trC.endpos, pool->origin);
                    VectorCopy(trC.plane.normal, pool->normal);
                    pool->startDelaySec   = plan.startDelaySec;
                    pool->growDurationSec = plan.growDurationSec;
                    pool->startRadius     = plan.startRadius;
                    pool->maxRadius       = plan.maxRadius;
                    pool->targetAlpha     = plan.targetAlpha;
                    pool->rollDeg         = plan.rollDeg;
                    pool->variant         = plan.soakVariant;
                    CG_SofiaBlood_SampleWorldLight(trC.endpos, wl);
                    CG_SofiaBlood_ModulateWorldLight(0.96f, 0.88f, 0.88f, wl[0], wl[1], wl[2], 0.35f, pool->lightRgb);
                }
            }
        }
    }

    for (p = 0; p < SOFIA_BLOOD_MAX_CORPSE_POOLS; p++) {
        const sofiaCorpsePool_t  *pool = &s_corpsePools[p];
        sofia_blood_corpse_eval_t ev;
        qhandle_t                 shader;
        vec3_t                    axisRight, axisUp, center, rVec, uVec, tmpR;
        polyVert_t                pVerts[4];
        byte                      rB, gB, bB, aB;
        int                       v;

        if (!pool->active) {
            continue;
        }
        ev = SofiaBlood_EvalCorpsePool(
            (float)(cg.time - pool->spawnTimeMs) * 0.001f,
            pool->startDelaySec, pool->growDurationSec,
            pool->startRadius, pool->maxRadius, pool->targetAlpha
        );
        if (!ev.active) {
            continue;
        }
        shader = g_sofiaBloodPools[SOFIA_BLOOD_POOL_SOAK][pool->variant & 3];
        if (!shader) {
            continue;
        }

        PerpendicularVector(tmpR, pool->normal);
        RotatePointAroundVector(axisRight, pool->normal, tmpR, pool->rollDeg);
        CrossProduct(pool->normal, axisRight, axisUp);
        VectorScale(axisRight, ev.radius, rVec);
        VectorScale(axisUp, ev.radius, uVec);
        VectorMA(pool->origin, 1.25f, pool->normal, center);

        VectorSubtract(center, rVec, pVerts[0].xyz);
        VectorAdd(pVerts[0].xyz, uVec, pVerts[0].xyz);
        pVerts[0].st[0] = 0.0f; pVerts[0].st[1] = 0.0f;

        VectorAdd(center, rVec, pVerts[1].xyz);
        VectorAdd(pVerts[1].xyz, uVec, pVerts[1].xyz);
        pVerts[1].st[0] = 1.0f; pVerts[1].st[1] = 0.0f;

        VectorAdd(center, rVec, pVerts[2].xyz);
        VectorSubtract(pVerts[2].xyz, uVec, pVerts[2].xyz);
        pVerts[2].st[0] = 1.0f; pVerts[2].st[1] = 1.0f;

        VectorSubtract(center, rVec, pVerts[3].xyz);
        VectorSubtract(pVerts[3].xyz, uVec, pVerts[3].xyz);
        pVerts[3].st[0] = 0.0f; pVerts[3].st[1] = 1.0f;

        rB = (byte)(pool->lightRgb[0] * ev.oxidation * 255.0f);
        gB = (byte)(pool->lightRgb[1] * ev.oxidation * 255.0f);
        bB = (byte)(pool->lightRgb[2] * ev.oxidation * 255.0f);
        aB = (byte)(ev.alpha * 255.0f);
        for (v = 0; v < 4; v++) {
            pVerts[v].modulate[0] = rB;
            pVerts[v].modulate[1] = gB;
            pVerts[v].modulate[2] = bB;
            pVerts[v].modulate[3] = aB;
        }
        cgi.R_AddPolyToScene(shader, 4, pVerts, 0);
    }
}

int CG_SofiaBloodPools_IsPlayerInFreshPool(const vec3_t playerPos, int onGround, int inWater)
{
    int p;
    for (p = 0; p < SOFIA_BLOOD_MAX_CORPSE_POOLS; p++) {
        const sofiaCorpsePool_t  *pool = &s_corpsePools[p];
        float                     ageSec;
        sofia_blood_corpse_eval_t ev;
        if (!pool->active) continue;
        ageSec = (float)(cg.time - pool->spawnTimeMs) * 0.001f;
        ev = SofiaBlood_EvalCorpsePool(
            ageSec, pool->startDelaySec, pool->growDurationSec,
            pool->startRadius, pool->maxRadius, pool->targetAlpha
        );
        if (ev.active && SofiaBlood_CheckPoolStep(
                playerPos, onGround, inWater, pool->origin, ev.radius, ageSec, 45.0f)) {
            return 1;
        }
    }
    return 0;
}

#endif /* USE_SOFIA_BLOOD */
