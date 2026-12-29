#include "cg_sofia_blood.h"

#if USE_SOFIA_BLOOD

#include "cg_sofia_blood_math.h"
#include "../../cgame/cg_local.h"

#define MAX_SOFIA_BLOOD_MIST 64

typedef struct {
    int    startTime;
    int    duration;
    float  startSize;
    float  endSize;
    float  maxAlpha;
    vec3_t origin;
    vec3_t velocity;
} sofiaBloodMist_t;

static cvar_t          *s_cg_sofiaBlood;
static cvar_t          *s_cg_sofiaBloodScale;
static qhandle_t        s_sofiaBloodMarkShaders[4];
static qhandle_t        s_sofiaBloodMistShader;
static sofiaBloodMist_t s_sofiaBloodMist[MAX_SOFIA_BLOOD_MIST];
static int              s_sofiaBloodMistHead;

extern "C" void CG_SofiaBlood_RegisterCvars(void)
{
    s_cg_sofiaBlood      = cgi.Cvar_Get("cg_sofiaBlood", "1", CVAR_ARCHIVE);
    s_cg_sofiaBloodScale = cgi.Cvar_Get("cg_sofiaBloodScale", "1.0", CVAR_ARCHIVE);
}

extern "C" void CG_SofiaBlood_RegisterMedia(void)
{
    s_sofiaBloodMarkShaders[0] = cgi.R_RegisterShader("sofia_blood_splat0");
    s_sofiaBloodMarkShaders[1] = cgi.R_RegisterShader("sofia_blood_splat1");
    s_sofiaBloodMarkShaders[2] = cgi.R_RegisterShader("sofia_blood_splat2");
    s_sofiaBloodMarkShaders[3] = cgi.R_RegisterShader("sofia_blood_splat3");
    s_sofiaBloodMistShader     = cgi.R_RegisterShader("sofia_blood_mist");
}

extern "C" void CG_SofiaBlood_AddMist(void)
{
    int        i;
    polyVert_t verts[4];
    vec3_t     right, up;

    if (!s_cg_sofiaBlood || !s_cg_sofiaBlood->integer || !s_sofiaBloodMistShader) {
        return;
    }

    VectorCopy(cg.refdef.viewaxis[1], right);
    VectorCopy(cg.refdef.viewaxis[2], up);

    for (i = 0; i < MAX_SOFIA_BLOOD_MIST; i++) {
        const sofiaBloodMist_t *p = &s_sofiaBloodMist[i];
        int                     elapsed;
        float                   t, dt, radius;
        vec3_t                  center, rVec, uVec;
        byte                    aByte;

        if (p->duration <= 0 || cg.time < p->startTime) {
            continue;
        }
        elapsed = cg.time - p->startTime;
        if (elapsed >= p->duration) {
            continue;
        }

        t      = (float)elapsed / (float)p->duration;
        dt     = (float)elapsed * 0.001f;
        VectorMA(p->origin, dt, p->velocity, center);
        center[2] -= CG_SofiaBlood_ComputeGravityDrop(dt);

        radius = CG_SofiaBlood_ComputeMistRadius(p->startSize, p->endSize, t);
        aByte  = (byte)CG_SofiaBlood_ComputeMistAlphaByte(p->maxAlpha, t);
        if (aByte == 0) {
            continue;
        }

        VectorScale(right, radius, rVec);
        VectorScale(up, radius, uVec);

        VectorSubtract(center, rVec, verts[0].xyz);
        VectorAdd(verts[0].xyz, uVec, verts[0].xyz);
        verts[0].st[0] = 0.0f;
        verts[0].st[1] = 0.0f;

        VectorAdd(center, rVec, verts[1].xyz);
        VectorAdd(verts[1].xyz, uVec, verts[1].xyz);
        verts[1].st[0] = 1.0f;
        verts[1].st[1] = 0.0f;

        VectorAdd(center, rVec, verts[2].xyz);
        VectorSubtract(verts[2].xyz, uVec, verts[2].xyz);
        verts[2].st[0] = 1.0f;
        verts[2].st[1] = 1.0f;

        VectorSubtract(center, rVec, verts[3].xyz);
        VectorSubtract(verts[3].xyz, uVec, verts[3].xyz);
        verts[3].st[0] = 0.0f;
        verts[3].st[1] = 1.0f;

        for (int v = 0; v < 4; v++) {
            verts[v].modulate[0] = 220;
            verts[v].modulate[1] = 220;
            verts[v].modulate[2] = 220;
            verts[v].modulate[3] = aByte;
        }

        cgi.R_AddPolyToScene(s_sofiaBloodMistShader, 4, verts, 0);
    }
}

extern "C" void CG_SofiaBlood_SpawnImpact(const vec3_t pos, const vec3_t norm, int large)
{
    trace_t   tr;
    vec3_t    start, end;
    float     scale;
    qhandle_t shader;

    if (!s_cg_sofiaBlood || !s_cg_sofiaBlood->integer) {
        return;
    }

    shader = s_sofiaBloodMarkShaders[rand() & 3];
    if (!shader) {
        return;
    }

    scale = CG_SofiaBlood_ClampScale(s_cg_sofiaBloodScale ? s_cg_sofiaBloodScale->value : 1.0f);

    /* Subtle red mist puffs at impact point */
    {
        int count = large ? 3 : 2;
        int m;
        for (m = 0; m < count; m++) {
            sofiaBloodMist_t *p = &s_sofiaBloodMist[s_sofiaBloodMistHead % MAX_SOFIA_BLOOD_MIST];
            s_sofiaBloodMistHead++;
            p->startTime = cg.time;
            p->duration  = 240 + (rand() % 80);
            p->startSize = (large ? 7.0f : 5.0f) * scale;
            p->endSize   = (large ? 22.0f : 16.0f) * scale;
            p->maxAlpha  = large ? 0.72f : 0.60f;
            VectorCopy(pos, p->origin);
            p->origin[0] += crandom() * 3.0f;
            p->origin[1] += crandom() * 3.0f;
            p->origin[2] += crandom() * 3.0f;
            p->velocity[0] = norm[0] * 24.0f + crandom() * 18.0f;
            p->velocity[1] = norm[1] * 24.0f + crandom() * 18.0f;
            p->velocity[2] = norm[2] * 24.0f + 12.0f + random() * 16.0f;
        }
    }

    /* Wall / cover splatter behind target */
    VectorMA(pos, -112.0f, norm, end);
    CG_Trace(&tr, pos, vec3_origin, vec3_origin, end, ENTITYNUM_NONE, MASK_MARK, qfalse, qtrue, "CG_SofiaBloodWall");
    if (tr.fraction < 1.0f && !tr.startsolid && !(tr.surfaceFlags & (SURF_NOIMPACT | SURF_SKY))) {
        float wallSize = (large ? 20.0f : 13.0f) * scale * (0.85f + 0.3f * random());
        CG_ImpactMark(
            shader, tr.endpos, tr.plane.normal, random() * 360.0f,
            wallSize, wallSize, 0.9f, 0.9f, 0.9f, 0.92f,
            qtrue, qfalse, qtrue, qfalse, 0.5f, 0.5f
        );
    }

    /* Floor / snow / terrain splatter below target */
    VectorCopy(pos, start);
    start[0] += crandom() * 12.0f;
    start[1] += crandom() * 12.0f;
    VectorCopy(start, end);
    end[2] -= 96.0f;
    CG_Trace(&tr, start, vec3_origin, vec3_origin, end, ENTITYNUM_NONE, MASK_MARK, qfalse, qtrue, "CG_SofiaBloodFloor");
    if (tr.fraction < 1.0f && !tr.startsolid && !(tr.surfaceFlags & (SURF_NOIMPACT | SURF_SKY))) {
        qhandle_t shader2   = s_sofiaBloodMarkShaders[rand() & 3];
        float     floorSize = (large ? 18.0f : 12.0f) * scale * (0.85f + 0.3f * random());
        CG_ImpactMark(
            shader2, tr.endpos, tr.plane.normal, random() * 360.0f,
            floorSize, floorSize, 0.9f, 0.9f, 0.9f, 0.92f,
            qtrue, qfalse, qtrue, qfalse, 0.5f, 0.5f
        );
    }
}

#endif /* USE_SOFIA_BLOOD */
