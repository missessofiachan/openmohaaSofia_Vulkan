#include "cg_sofia_blood_internal.h"

#if USE_SOFIA_BLOOD

#define MAX_SOFIA_LENS_FLECKS 12

typedef struct {
    int   startTime;
    int   duration;
    float normX;
    float normY;
    float sizePx;
    float maxAlpha;
    int   variant;
} sofiaLensFleck_t;

static sofiaLensFleck_t s_sofiaLensFlecks[MAX_SOFIA_LENS_FLECKS];
static int              s_sofiaLensFleckHead = 0;
static int              s_lastLensVariant    = -1;
static int              s_lastLensTimeMs     = -10000;

void CG_SofiaBloodLens_Reset(void)
{
    memset(s_sofiaLensFlecks, 0, sizeof(s_sofiaLensFlecks));
    s_sofiaLensFleckHead = 0;
    s_lastLensTimeMs     = -10000;
    s_lastLensVariant    = -1;
}

void CG_SofiaBloodLens_OnImpact(const vec3_t pos, sofia_blood_tier_t tier, float scale)
{
    vec3_t toImp;
    float  dist;
    int    i;

    if (!g_cg_sofiaBloodLens || !g_cg_sofiaBloodLens->integer) {
        return;
    }

    VectorSubtract(pos, cg.refdef.vieworg, toImp);
    dist = VectorNormalize(toImp);
    if (!CG_SofiaBlood_ShouldTriggerLensFleck(
            dist, DotProduct(toImp, cg.refdef.viewaxis[0]),
            CG_SofiaBlood_IsZoomedOrOptic(), tier)) {
        return;
    }

    if ((cg.time - s_lastLensTimeMs) < 180) {
        for (i = 0; i < MAX_SOFIA_LENS_FLECKS; i++) {
            if (s_sofiaLensFlecks[i].duration > 0 && cg.time - s_sofiaLensFlecks[i].startTime < s_sofiaLensFlecks[i].duration) {
                s_sofiaLensFlecks[i].startTime = cg.time;
            }
        }
    } else {
        int   count   = 2 + (int)(CG_SofiaBlood_NextRandU32(&g_sofiaRngState) % 3);
        float baseSec = (g_cg_sofiaBloodLensTime && g_cg_sofiaBloodLensTime->value > 0.0f)
                            ? g_cg_sofiaBloodLensTime->value
                            : 1.8f;
        int   baseMs;
        if (baseSec < 0.4f) baseSec = 0.4f;
        if (baseSec > 6.0f) baseSec = 6.0f;
        baseMs           = (int)(baseSec * 1000.0f);
        s_lastLensTimeMs = cg.time;
        for (i = 0; i < count; i++) {
            sofiaLensFleck_t *f = &s_sofiaLensFlecks[s_sofiaLensFleckHead % MAX_SOFIA_LENS_FLECKS];
            s_sofiaLensFleckHead++;
            f->startTime = cg.time;
            f->duration  = baseMs + (int)(CG_SofiaBlood_NextRandU32(&g_sofiaRngState) % 400);
            CG_SofiaBlood_GeneratePeripheralFleckPos(&g_sofiaRngState, &f->normX, &f->normY);
            f->sizePx    = CG_SofiaBlood_RandRange(&g_sofiaRngState, 0.26f, 0.40f) * scale;
            f->maxAlpha  = CG_SofiaBlood_ClampLensAlpha(scale);
            s_lastLensVariant = CG_SofiaBlood_PickShaderVariant(
                SOFIA_BLOOD_LENS_VARIANTS, s_lastLensVariant, &g_sofiaRngState
            );
            f->variant = s_lastLensVariant;
        }
    }
}

void CG_SofiaBloodLens_Draw2D(void)
{
    int   i;
    float w, h, cx, cy, halfW, halfH;

    if (!g_cg_sofiaBlood || !g_cg_sofiaBlood->integer || !g_cg_sofiaBloodLens || !g_cg_sofiaBloodLens->integer || !cg.snap) {
        return;
    }
    if (CG_SofiaBlood_IsZoomedOrOptic()) {
        return;
    }

    w     = (float)cgs.glconfig.vidWidth;
    h     = (float)cgs.glconfig.vidHeight;
    cx    = w * 0.5f;
    cy    = h * 0.5f;
    halfW = w * 0.5f;
    halfH = h * 0.5f;

    for (i = 0; i < MAX_SOFIA_LENS_FLECKS; i++) {
        const sofiaLensFleck_t *f = &s_sofiaLensFlecks[i];
        int                     elapsed;
        float                   t, alpha, sz;
        vec4_t                  col;
        qhandle_t               shader;

        if (f->duration <= 0 || cg.time < f->startTime) {
            continue;
        }
        elapsed = cg.time - f->startTime;
        if (elapsed >= f->duration) {
            continue;
        }
        shader = g_sofiaLensShaders[f->variant & 7];
        if (!shader) {
            shader = g_sofiaBloodPools[SOFIA_BLOOD_POOL_CLUSTER][f->variant & 3];
        }
        if (!shader) {
            continue;
        }

        t     = (float)elapsed / (float)f->duration;
        alpha = f->maxAlpha * (1.0f - t) * (1.0f - t);
        if (alpha <= 0.01f) {
            continue;
        }

        sz     = f->sizePx * h;
        col[0] = 1.0f;
        col[1] = 1.0f;
        col[2] = 1.0f;
        col[3] = alpha;

        cgi.R_SetColor(col);
        cgi.R_DrawStretchPic(
            cx + f->normX * halfW - sz * 0.5f,
            cy + f->normY * halfH - sz * 0.5f,
            sz,
            sz,
            0.0f, 0.0f, 1.0f, 1.0f,
            shader
        );
    }
    cgi.R_SetColor(NULL);
}

#endif /* USE_SOFIA_BLOOD */
