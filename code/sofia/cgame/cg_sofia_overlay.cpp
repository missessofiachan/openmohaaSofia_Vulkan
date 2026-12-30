#include "cg_sofia_overlay.h"

#if USE_SOFIA_OVERLAY

#include "../../cgame/cg_local.h"
#include <math.h>
#include <stdio.h>
#include <string.h>

#define MAX_SOFIA_MARKERS 32

typedef struct {
    char   type; /* 'O' = objective, 'N' = entry, 'E' = exit */
    vec3_t origin;
    char   label[64];
} sofiaMarker_t;

typedef struct {
    qboolean active;
    qboolean offscreen;
    float    sx;
    float    sy;
    float    distM;
} sofiaProjMarker_t;

static sofiaMarker_t s_navMarkers[MAX_SOFIA_MARKERS];
static int           s_numNavMarkers = 0;

static cvar_t *s_cg_sofiaObjectiveOverlay = NULL;
static cvar_t *s_cg_sofiaNavOverlay       = NULL;
static cvar_t *s_cg_sofiaOverlayMaxDist   = NULL;
static cvar_t *s_cg_sofiaOverlayScale     = NULL;
static cvar_t *s_cg_sofiaOverlayAlpha     = NULL;
static cvar_t *s_cg_sofiaOverlayFocusOnly = NULL;
static cvar_t *s_cg_sofiaOverlayShowDist  = NULL;
static cvar_t *s_cg_sofiaOverlayOffscreen = NULL;
static cvar_t *s_cg_sofiaOverlayLOS       = NULL;

static float SofiaOverlay_ClampF(float lo, float hi, float v)
{
    if (v < lo) return lo;
    if (v > hi) return hi;
    return v;
}

extern "C" void CG_SofiaOverlay_RegisterCvars(void)
{
    s_cg_sofiaObjectiveOverlay = cgi.Cvar_Get("cg_sofiaObjectiveOverlay", "1", CVAR_ARCHIVE);
    s_cg_sofiaNavOverlay       = cgi.Cvar_Get("cg_sofiaNavOverlay", "1", CVAR_ARCHIVE);
    s_cg_sofiaOverlayMaxDist   = cgi.Cvar_Get("cg_sofiaOverlayMaxDist", "200.0", CVAR_ARCHIVE);
    s_cg_sofiaOverlayScale     = cgi.Cvar_Get("cg_sofiaOverlayScale", "1.0", CVAR_ARCHIVE);
    s_cg_sofiaOverlayAlpha     = cgi.Cvar_Get("cg_sofiaOverlayAlpha", "0.85", CVAR_ARCHIVE);
    s_cg_sofiaOverlayFocusOnly = cgi.Cvar_Get("cg_sofiaOverlayFocusOnly", "0", CVAR_ARCHIVE);
    s_cg_sofiaOverlayShowDist  = cgi.Cvar_Get("cg_sofiaOverlayShowDist", "1", CVAR_ARCHIVE);
    s_cg_sofiaOverlayOffscreen = cgi.Cvar_Get("cg_sofiaOverlayOffscreen", "1", CVAR_ARCHIVE);
    s_cg_sofiaOverlayLOS       = cgi.Cvar_Get("cg_sofiaOverlayLOS", "0", CVAR_ARCHIVE);
}

extern "C" void CG_SofiaOverlay_Reset(void)
{
    s_numNavMarkers = 0;
    memset(s_navMarkers, 0, sizeof(s_navMarkers));
}

extern "C" void CG_SofiaOverlay_ParseMarkers(void)
{
    int argc = cgi.Argc();
    int i;
    s_numNavMarkers = 0;
    for (i = 1; i < argc && s_numNavMarkers < MAX_SOFIA_MARKERS; i++) {
        const char *tok = cgi.Argv(i);
        char        t   = 0;
        int         x = 0, y = 0, z = 0;
        char        lbl[64] = "";
        if (sscanf(tok, "%c,%d,%d,%d,%63s", &t, &x, &y, &z, lbl) >= 4) {
            int j;
            if (t != 'N' && t != 'E' && t != 'O') {
                continue;
            }
            s_navMarkers[s_numNavMarkers].type      = t;
            s_navMarkers[s_numNavMarkers].origin[0] = (float)x;
            s_navMarkers[s_numNavMarkers].origin[1] = (float)y;
            s_navMarkers[s_numNavMarkers].origin[2] = (float)z;
            for (j = 0; lbl[j]; j++) {
                if (lbl[j] == '~') lbl[j] = ' ';
            }
            Q_strncpyz(s_navMarkers[s_numNavMarkers].label, lbl, sizeof(s_navMarkers[0].label));
            s_numNavMarkers++;
        }
    }
}

extern "C" void CG_SofiaOverlay_Draw(void)
{
    sofiaMarker_t     markers[MAX_SOFIA_MARKERS];
    sofiaProjMarker_t proj[MAX_SOFIA_MARKERS];
    int               count = 0;
    int               i, bestIdx = -1;
    float             vidW, vidH, halfW, halfH;
    float             scale, alphaMult, maxDist, bestDist;
    float             tanHalfFovX, tanHalfFovY;
    float             dotOut, dotIn;

    if (!s_cg_sofiaObjectiveOverlay) {
        CG_SofiaOverlay_RegisterCvars();
    }
    if (!s_cg_sofiaObjectiveOverlay->integer && !s_cg_sofiaNavOverlay->integer) {
        return;
    }
    if (!cg.snap) {
        return;
    }

    /* 1. Pull live named objectives straight from CS_OBJECTIVES (matches HUD) */
    if (s_cg_sofiaObjectiveOverlay->integer) {
        for (i = 0; i < MAX_OBJECTIVES && count < MAX_SOFIA_MARKERS; i++) {
            const char *cs = CG_ConfigString(CS_OBJECTIVES + i);
            const char *flagsStr, *locStr, *textStr, *locText;
            int         flags = 0;
            float       lx = 0.0f, ly = 0.0f, lz = 0.0f;

            if (!cs || !cs[0]) continue;
            flagsStr = Info_ValueForKey(cs, "flags");
            flags    = flagsStr[0] ? atoi(flagsStr) : 0;
            if (flags == OBJ_FLAG_NONE || (flags & OBJ_FLAG_HIDDEN) || (flags & OBJ_FLAG_COMPLETED)) {
                continue;
            }
            locStr = Info_ValueForKey(cs, "loc");
            if (!locStr[0] || sscanf(locStr, "%f %f %f", &lx, &ly, &lz) != 3) {
                continue;
            }
            if (fabsf(lx) < 1e-2f && fabsf(ly) < 1e-2f && fabsf(lz) < 1e-2f) {
                continue;
            }
            textStr = Info_ValueForKey(cs, "text");
            locText = (textStr && textStr[0]) ? cgi.LV_ConvertString(textStr) : "OBJECTIVE";

            markers[count].type      = 'O';
            markers[count].origin[0] = lx;
            markers[count].origin[1] = ly;
            markers[count].origin[2] = lz;
            Q_strncpyz(markers[count].label, locText, sizeof(markers[count].label));
            count++;
        }
    }

    /* 2. Append nav (ENTRY / EXIT) markers if enabled */
    if (s_cg_sofiaNavOverlay->integer) {
        for (i = 0; i < s_numNavMarkers && count < MAX_SOFIA_MARKERS; i++) {
            if (s_navMarkers[i].type == 'N' || s_navMarkers[i].type == 'E') {
                markers[count++] = s_navMarkers[i];
            }
        }
    }

    if (count <= 0) {
        return;
    }

    tanHalfFovX = tanf(DEG2RAD(cg.refdef.fov_x * 0.5f));
    tanHalfFovY = tanf(DEG2RAD(cg.refdef.fov_y * 0.5f));
    if (tanHalfFovX <= 0.0f || tanHalfFovY <= 0.0f) {
        return;
    }

    vidW      = (float)cgs.glconfig.vidWidth;
    vidH      = (float)cgs.glconfig.vidHeight;
    halfW     = vidW * 0.5f;
    halfH     = vidH * 0.5f;
    scale     = SofiaOverlay_ClampF(0.5f, 2.5f, s_cg_sofiaOverlayScale->value);
    alphaMult = SofiaOverlay_ClampF(0.1f, 1.5f, s_cg_sofiaOverlayAlpha->value);
    maxDist   = s_cg_sofiaOverlayMaxDist->value;
    bestDist  = 48.0f * scale;
    dotOut    = 10.0f * scale;
    dotIn     = 6.0f * scale;

    for (i = 0; i < count; i++) {
        sofiaMarker_t *m = &markers[i];
        vec3_t         delta;
        float          fwd, right, up, sx, sy, distM, cdist;
        qboolean       offscreen = qfalse;

        proj[i].active = qfalse;
        VectorSubtract(m->origin, cg.refdef.vieworg, delta);
        distM = VectorLength(delta) * 0.0254f;
        if (maxDist > 0.0f && distM > maxDist) {
            continue;
        }

        if (s_cg_sofiaOverlayLOS->integer) {
            trace_t tr;
            int     skip = cg.snap ? cg.snap->ps.clientNum : ENTITYNUM_NONE;
            CG_Trace(&tr, cg.refdef.vieworg, vec3_origin, vec3_origin, m->origin, skip, MASK_SOLID, qfalse, qfalse, "SofiaOverlayLOS");
            if (tr.fraction < 0.99f) {
                continue;
            }
        }

        fwd   = DotProduct(delta, cg.refdef.viewaxis[0]);
        right = -DotProduct(delta, cg.refdef.viewaxis[1]);
        up    = DotProduct(delta, cg.refdef.viewaxis[2]);

        if (fwd <= 1.0f) {
            offscreen = qtrue;
            sx        = halfW + (right >= 0.0f ? (halfW - 18.0f) : -(halfW - 18.0f));
            sy        = halfH - (up >= 0.0f ? (halfH - 18.0f) : -(halfH - 18.0f));
        } else {
            sx = halfW * (1.0f + (right / (fwd * tanHalfFovX)));
            sy = halfH * (1.0f - (up / (fwd * tanHalfFovY)));
            if (sx < 18.0f || sx > vidW - 18.0f || sy < 18.0f || sy > vidH - 18.0f) {
                offscreen = qtrue;
                sx        = SofiaOverlay_ClampF(18.0f, vidW - 18.0f, sx);
                sy        = SofiaOverlay_ClampF(18.0f, vidH - 18.0f, sy);
            }
        }

        if (offscreen && !s_cg_sofiaOverlayOffscreen->integer) {
            continue;
        }

        proj[i].active    = qtrue;
        proj[i].offscreen = offscreen;
        proj[i].sx        = sx;
        proj[i].sy        = sy;
        proj[i].distM     = distM;

        if (!offscreen) {
            cdist = sqrtf((sx - halfW) * (sx - halfW) + (sy - halfH) * (sy - halfH));
            if (cdist < bestDist) {
                bestDist = cdist;
                bestIdx  = i;
            }
        }
    }

    for (i = 0; i < count; i++) {
        sofiaMarker_t *m = &markers[i];
        float          sx, sy, distM, alpha;
        qboolean       offscreen;
        const char    *tag;
        char           line[96];
        vec4_t         bgColor, accentColor, textColor;

        if (!proj[i].active) {
            continue;
        }

        sx        = proj[i].sx;
        sy        = proj[i].sy;
        distM     = proj[i].distM;
        offscreen = proj[i].offscreen;

        alpha = offscreen ? 0.28f : 0.65f;
        if (!offscreen && distM > 15.0f) {
            float t = (distM - 15.0f) / 30.0f;
            if (t > 1.0f) t = 1.0f;
            alpha = 0.65f - 0.35f * t;
        }
        alpha *= alphaMult;
        if (alpha > 1.0f) alpha = 1.0f;

        if (m->type == 'N') {
            tag            = m->label[0] ? m->label : "ENTRY";
            accentColor[0] = 0.25f;
            accentColor[1] = 0.92f;
            accentColor[2] = 0.55f;
            accentColor[3] = alpha;
        } else if (m->type == 'O') {
            tag            = m->label[0] ? m->label : "OBJECTIVE";
            accentColor[0] = 0.85f;
            accentColor[1] = 0.45f;
            accentColor[2] = 1.0f;
            accentColor[3] = alpha;
        } else {
            tag            = m->label[0] ? m->label : "EXIT";
            accentColor[0] = 1.0f;
            accentColor[1] = 0.52f;
            accentColor[2] = 0.18f;
            accentColor[3] = alpha;
        }

        bgColor[0] = 0.04f;
        bgColor[1] = 0.05f;
        bgColor[2] = 0.07f;
        bgColor[3] = 0.60f * alpha;

        if (offscreen) {
            cgi.R_SetColor(accentColor);
            cgi.R_DrawBox(sx - dotIn * 0.5f, sy - dotIn * 0.5f, dotIn, dotIn);
            continue;
        }

        cgi.R_SetColor(bgColor);
        cgi.R_DrawBox(sx - dotOut * 0.5f, sy - dotOut * 0.5f, dotOut, dotOut);
        cgi.R_SetColor(accentColor);
        cgi.R_DrawBox(sx - dotIn * 0.5f, sy - dotIn * 0.5f, dotIn, dotIn);

        if ((!s_cg_sofiaOverlayFocusOnly->integer || i == bestIdx) && cgs.media.hudDrawFont) {
            float pillAlpha = (i == bestIdx) ? 0.90f * alphaMult : alpha;
            float h         = 18.0f * scale;
            float w, x0, y0;
            if (pillAlpha > 1.0f) pillAlpha = 1.0f;

            if (s_cg_sofiaOverlayShowDist->integer) {
                Com_sprintf(line, sizeof(line), "%s %dm", tag, (int)(distM + 0.5f));
            } else {
                Q_strncpyz(line, tag, sizeof(line));
            }

            w  = ((float)strlen(line) * 7.2f + 14.0f) * scale;
            x0 = SofiaOverlay_ClampF(4.0f, vidW - w - 4.0f, sx - w * 0.5f);
            y0 = SofiaOverlay_ClampF(4.0f, vidH - h - 4.0f, sy + 8.0f * scale);

            bgColor[3]     = 0.60f * pillAlpha;
            accentColor[3] = pillAlpha;
            textColor[0]   = 0.94f;
            textColor[1]   = 0.95f;
            textColor[2]   = 0.97f;
            textColor[3]   = 0.92f * pillAlpha;

            cgi.R_SetColor(bgColor);
            cgi.R_DrawBox(x0, y0, w, h);
            cgi.R_SetColor(accentColor);
            cgi.R_DrawBox(x0, y0, 3.0f * scale, h);
            cgi.R_SetColor(textColor);
            cgi.R_DrawString(cgs.media.hudDrawFont, line, x0 + 6.0f * scale, y0 + 2.0f * scale, -1, 0);
        }
    }
    cgi.R_SetColor(NULL);
}

#endif /* USE_SOFIA_OVERLAY */
