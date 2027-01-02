#include "../../cgame/cg_local.h"

extern "C" void CG_SofiaStamina_Draw2D(void)
{
    static cvar_t   *s_barCvar     = NULL;
    static qhandle_t s_whiteShader = 0;

    if (!s_barCvar) {
        s_barCvar = cgi.Cvar_Get("cg_sofiaStaminaBar", "1", CVAR_ARCHIVE);
    }
    if (!s_barCvar || !s_barCvar->integer) {
        return;
    }
    if (!cg.snap || cg.snap->ps.stats[STAT_HEALTH] <= 0) {
        return;
    }

    int pct = cg.snap->ps.stats[STAT_SOFIA_STAMINA];
    if (pct >= 100) {
        return;
    }
    if (pct < 0) {
        pct = 0;
    }

    if (!s_whiteShader) {
        s_whiteShader = cgi.R_RegisterShader("*white");
    }
    if (!s_whiteShader) {
        return;
    }

    float w    = (float)cgs.glconfig.vidWidth;
    float h    = (float)cgs.glconfig.vidHeight;
    float bgX  = w * 0.40f;
    float bgY  = h * 0.93f;
    float bgW  = w * 0.20f;
    float bgH  = h * 0.006f;
    if (bgH < 3.0f) {
        bgH = 3.0f;
    }

    vec4_t bgCol = {0.0f, 0.0f, 0.0f, 0.45f};
    cgi.R_SetColor(bgCol);
    cgi.R_DrawStretchPic(bgX, bgY, bgW, bgH, 0.0f, 0.0f, 1.0f, 1.0f, s_whiteShader);

    if (pct > 0) {
        vec4_t fillCol;
        if (pct > 50) {
            fillCol[0] = 0.55f;
            fillCol[1] = 0.85f;
            fillCol[2] = 0.45f;
            fillCol[3] = 0.85f;
        } else if (pct >= 25) {
            fillCol[0] = 0.95f;
            fillCol[1] = 0.80f;
            fillCol[2] = 0.30f;
            fillCol[3] = 0.85f;
        } else {
            fillCol[0] = 0.90f;
            fillCol[1] = 0.30f;
            fillCol[2] = 0.25f;
            fillCol[3] = 0.90f;
        }
        cgi.R_SetColor(fillCol);
        cgi.R_DrawStretchPic(bgX, bgY, bgW * ((float)pct / 100.0f), bgH, 0.0f, 0.0f, 1.0f, 1.0f, s_whiteShader);
    }

    cgi.R_SetColor(NULL);
}
