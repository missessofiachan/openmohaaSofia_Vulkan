#include "cg_sofia_crosshair.h"

#if USE_SOFIA_BALLISTICS

#include "../qcommon/sofia_weapon_registry.h"
#include "../game/g_sofia_ballistics_math.h"
#include "../../cgame/cg_local.h"

static cvar_t *s_cg_sofiaCrosshairSpread;
static cvar_t *s_cg_sofiaCrosshairColor;
static float   s_clientBloom     = 0.0f;
static int     s_lastBloomTimeMs = 0;
static int     s_lastVMAnimChg   = -1;
static float   s_smoothedGapPx   = 8.0f;

static int CG_SofiaCrosshair_IsZoomedOrOptic(void)
{
    const char *weaponstring = "";
    if (!cg.snap) {
        return 0;
    }
    if (cg.snap->ps.activeItems[1] >= 0) {
        weaponstring = CG_ConfigString(CS_WEAPONS + cg.snap->ps.activeItems[1]);
    }
    if (!Q_stricmp(weaponstring, "Spy Camera") || !Q_stricmp(weaponstring, "Binoculars")) {
        return 1;
    }
    if (cg.snap->ps.stats[STAT_INZOOM] && cg.snap->ps.stats[STAT_INZOOM] <= 30) {
        return 1;
    }
    return 0;
}

extern "C" void CG_SofiaCrosshair_RegisterCvars(void)
{
    s_cg_sofiaCrosshairSpread = cgi.Cvar_Get("cg_sofiaCrosshairSpread", "1", CVAR_ARCHIVE);
    s_cg_sofiaCrosshairColor  = cgi.Cvar_Get("cg_sofiaCrosshairColor", "1", CVAR_ARCHIVE);
}

extern "C" void CG_SofiaCrosshair_Reset(void)
{
    s_clientBloom     = 0.0f;
    s_lastBloomTimeMs = 0;
    s_lastVMAnimChg   = -1;
    s_smoothedGapPx   = 8.0f;
}

extern "C" qboolean CG_SofiaCrosshair_Draw(int targetRelation)
{
    const char             *wname = "";
    sofiaWeaponId_t         wid;
    sofiaBallisticProfile_t prof;
    float                   dtSec, horizSpeed, spreadRad, fovY, tanHalfFov, targetGap;
    int                     isCrouched, isZoomed, isAirborne, isTurret;
    float                   cx, cy, tickLen, tickThick;
    vec4_t                  shadowCol = {0.0f, 0.0f, 0.0f, 0.65f};
    vec4_t                  tickCol;
    qhandle_t               blank = 0; /* 0 = solid white in R_DrawStretchPic */

    if (!s_cg_sofiaCrosshairSpread || !s_cg_sofiaCrosshairSpread->integer || !cg.snap) {
        return qfalse;
    }
    if (CG_SofiaCrosshair_IsZoomedOrOptic()) {
        return qfalse;
    }

    if (cg.snap->ps.activeItems[1] >= 0) {
        wname = CG_ConfigString(CS_WEAPONS + cg.snap->ps.activeItems[1]);
    }
    wid  = SofiaWeaponRegistry_ResolveId(wname);
    prof = SofiaBallistics_GetWeaponProfile(wid);

    if (cg.snap->ps.iViewModelAnimChanged != s_lastVMAnimChg) {
        s_lastVMAnimChg = cg.snap->ps.iViewModelAnimChanged;
        if (cg.snap->ps.iViewModelAnim == VM_ANIM_FIRE ||
            cg.snap->ps.iViewModelAnim == VM_ANIM_FIRE_SECONDARY) {
            s_clientBloom = SofiaBallistics_AddBloom(s_clientBloom, prof.bloomPerShot);
        }
    }

    dtSec = (s_lastBloomTimeMs > 0) ? ((float)(cg.time - s_lastBloomTimeMs) * 0.001f) : 0.0f;
    if (dtSec < 0.0f) {
        dtSec = 0.0f;
    }
    s_lastBloomTimeMs = cg.time;
    s_clientBloom     = SofiaBallistics_DecayBloom(s_clientBloom, prof.bloomRecoveryRate, dtSec);

    horizSpeed = sqrtf(
        cg.snap->ps.velocity[0] * cg.snap->ps.velocity[0] +
        cg.snap->ps.velocity[1] * cg.snap->ps.velocity[1]
    );
    isCrouched = (cg.snap->ps.pm_flags & PMF_DUCKED) ? 1 : 0;
    isZoomed   = (cg.snap->ps.stats[STAT_INZOOM] > 0 && cg.snap->ps.stats[STAT_INZOOM] <= 30) ? 1 : 0;
    isAirborne = (cg.snap->ps.groundEntityNum == ENTITYNUM_NONE) ? 1 : 0;
    isTurret   = (cg.snap->ps.pm_flags & PMF_TURRET) ? 1 : 0;

    spreadRad = SofiaBallistics_ComputeSpreadRad(
        &prof, s_clientBloom, horizSpeed, isCrouched, isZoomed, isAirborne, isTurret
    );

    fovY       = (cg.refdef.fov_y > 1.0f) ? cg.refdef.fov_y : 75.0f;
    tanHalfFov = tanf(DEG2RAD(fovY * 0.5f));
    targetGap  = (tanHalfFov > 1e-4f)
                     ? (tanf(spreadRad) / tanHalfFov) * ((float)cgs.glconfig.vidHeight * 0.5f)
                     : 8.0f;
    if (targetGap < 4.0f) {
        targetGap = 4.0f;
    }
    if (targetGap > (float)cgs.glconfig.vidHeight * 0.16f) {
        targetGap = (float)cgs.glconfig.vidHeight * 0.16f;
    }
    s_smoothedGapPx += (targetGap - s_smoothedGapPx) * (dtSec > 0.0f ? (1.0f - expf(-18.0f * dtSec)) : 1.0f);

    cx        = (float)cgs.glconfig.vidWidth * 0.5f;
    cy        = (float)cgs.glconfig.vidHeight * 0.5f;
    tickLen   = 7.0f * cgs.uiHiResScale[0];
    tickThick = 2.0f * cgs.uiHiResScale[0];
    if (tickLen < 5.0f) tickLen = 5.0f;
    if (tickThick < 1.5f) tickThick = 1.5f;

    if (s_cg_sofiaCrosshairColor && s_cg_sofiaCrosshairColor->integer && targetRelation == 1) {
        tickCol[0] = 0.35f;
        tickCol[1] = 0.92f;
        tickCol[2] = 0.42f;
        tickCol[3] = 0.90f;
    } else if (s_cg_sofiaCrosshairColor && s_cg_sofiaCrosshairColor->integer && targetRelation == 2) {
        tickCol[0] = 0.95f;
        tickCol[1] = 0.25f;
        tickCol[2] = 0.22f;
        tickCol[3] = 0.92f;
    } else {
        tickCol[0] = 0.95f;
        tickCol[1] = 0.95f;
        tickCol[2] = 0.92f;
        tickCol[3] = 0.88f;
    }

    cgi.R_SetColor(shadowCol);
    cgi.R_DrawStretchPic(cx - s_smoothedGapPx - tickLen - 1.0f, cy - tickThick * 0.5f - 1.0f, tickLen + 2.0f, tickThick + 2.0f, 0, 0, 1, 1, blank);
    cgi.R_DrawStretchPic(cx + s_smoothedGapPx - 1.0f,           cy - tickThick * 0.5f - 1.0f, tickLen + 2.0f, tickThick + 2.0f, 0, 0, 1, 1, blank);
    cgi.R_DrawStretchPic(cx - tickThick * 0.5f - 1.0f, cy - s_smoothedGapPx - tickLen - 1.0f, tickThick + 2.0f, tickLen + 2.0f, 0, 0, 1, 1, blank);
    cgi.R_DrawStretchPic(cx - tickThick * 0.5f - 1.0f, cy + s_smoothedGapPx - 1.0f,           tickThick + 2.0f, tickLen + 2.0f, 0, 0, 1, 1, blank);

    cgi.R_SetColor(tickCol);
    cgi.R_DrawStretchPic(cx - s_smoothedGapPx - tickLen, cy - tickThick * 0.5f, tickLen, tickThick, 0, 0, 1, 1, blank);
    cgi.R_DrawStretchPic(cx + s_smoothedGapPx,           cy - tickThick * 0.5f, tickLen, tickThick, 0, 0, 1, 1, blank);
    cgi.R_DrawStretchPic(cx - tickThick * 0.5f, cy - s_smoothedGapPx - tickLen, tickThick, tickLen, 0, 0, 1, 1, blank);
    cgi.R_DrawStretchPic(cx - tickThick * 0.5f, cy + s_smoothedGapPx,           tickThick, tickLen, 0, 0, 1, 1, blank);
    cgi.R_SetColor(NULL);

    return qtrue;
}

#endif /* USE_SOFIA_BALLISTICS */
