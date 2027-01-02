#include "cg_sofia_zoom.h"
#include "../qcommon/sofia_simple_zoom.h"
#include "../game/g_sofia_reload_cancel.h"
#include "../../cgame/cg_local.h"

static cvar_t *s_g_sofiaSimpleZoom      = NULL;
static cvar_t *s_cg_sofiaZoomHold       = NULL;
static cvar_t *s_cg_sofiaZoomFovScale   = NULL;
static cvar_t *s_cg_sofiaZoomSpeed      = NULL;
static cvar_t *s_cg_sofiaZoomSensScale  = NULL;
static cvar_t *s_cg_sofiaZoomViewmodel  = NULL;
static cvar_t *s_g_sofiaZoomSpreadMult  = NULL;

static float s_zoomFrac       = 0.0f;
static int   s_lastWeaponItem = -1;
static int   s_prevRightDown  = 0;
static int   s_rightToggled   = 0;

extern "C" void CG_SofiaSimpleZoom_RegisterCvars(void)
{
    s_g_sofiaSimpleZoom     = cgi.Cvar_Get("g_sofiaSimpleZoom", "1", CVAR_ARCHIVE);
    s_cg_sofiaZoomHold      = cgi.Cvar_Get("cg_sofiaZoomHold", "1", CVAR_ARCHIVE);
    s_cg_sofiaZoomFovScale  = cgi.Cvar_Get("cg_sofiaZoomFovScale", "0.72", CVAR_ARCHIVE);
    s_cg_sofiaZoomSpeed     = cgi.Cvar_Get("cg_sofiaZoomSpeed", "10.0", CVAR_ARCHIVE);
    s_cg_sofiaZoomSensScale = cgi.Cvar_Get("cg_sofiaZoomSensScale", "1.0", CVAR_ARCHIVE);
    s_cg_sofiaZoomViewmodel = cgi.Cvar_Get("cg_sofiaZoomViewmodel", "1", CVAR_ARCHIVE);
    s_g_sofiaZoomSpreadMult = cgi.Cvar_Get("g_sofiaZoomSpreadMult", "0.75", CVAR_ARCHIVE);
}

extern "C" void CG_SofiaSimpleZoom_Reset(void)
{
    s_zoomFrac       = 0.0f;
    s_lastWeaponItem = -1;
    s_prevRightDown  = 0;
    s_rightToggled   = 0;
}

extern "C" void CG_SofiaSimpleZoom_Update(float dtSec)
{
    usercmd_t   cmd;
    int         cmdNum;
    const char *wname = "";
    int         activeItem;
    int         hasNativeZoom;
    int         weaponEligible;
    int         isDead;
    int         isSpectator;
    int         isCinematicOrCam;
    int         isNonWalk;
    int         isTurret;
    int         isSprinting;
    int         isReloadingOrSwitching;
    int         snapImmediate;
    int         wantZoom;
    float       speed;

    if (!cg.snap) {
        s_zoomFrac       = 0.0f;
        s_lastWeaponItem = -1;
        return;
    }

    activeItem = cg.snap->ps.activeItems[1];
    if (activeItem >= 0) {
        wname = CG_ConfigString(CS_WEAPONS + activeItem);
    }

    hasNativeZoom = (cg.predicted_player_state.stats[STAT_INZOOM] != 0) ? 1 : 0;
    isDead        = (cg.predicted_player_state.stats[STAT_HEALTH] <= 0) ? 1 : 0;
    isSpectator   = (cg.predicted_player_state.stats[STAT_TEAM] == TEAM_SPECTATOR) ? 1 : 0;
    isCinematicOrCam = ((cg.snap->ps.pm_flags & PMF_CAMERA_VIEW) != 0 ||
                        cg.predicted_player_state.stats[STAT_CINEMATIC] != 0) ? 1 : 0;
    isNonWalk = (cg.predicted_player_state.pm_type != PM_NORMAL) ? 1 : 0;
    isTurret  = ((cg.snap->ps.pm_flags & PMF_TURRET) != 0) ? 1 : 0;

    snapImmediate = (hasNativeZoom || isDead || isSpectator || isCinematicOrCam || isNonWalk) ? 1 : 0;

    memset(&cmd, 0, sizeof(cmd));
    cmdNum = cgi.GetCurrentCmdNumber();
    if (cmdNum > 0) {
        cgi.GetUserCmd(cmdNum, &cmd);
    }

    isSprinting = ((cmd.buttons & BUTTON_SOFIA_SPRINT) != 0 && cmd.forwardmove > 0) ? 1 : 0;

    {
        int vmAnim      = cg.snap->ps.iViewModelAnim;
        int switched    = (s_lastWeaponItem != -1 && activeItem != s_lastWeaponItem) ? 1 : 0;
        s_lastWeaponItem = activeItem;
        isReloadingOrSwitching = (SofiaReloadCancel_IsReloadAnim(vmAnim) ||
                                  vmAnim == VM_ANIM_PUTAWAY ||
                                  switched) ? 1 : 0;
    }

    weaponEligible = SofiaSimpleZoom_IsWeaponEligible(wname, NULL, hasNativeZoom, 0, isTurret, 0);

    {
        int mode2     = (s_g_sofiaSimpleZoom && s_g_sofiaSimpleZoom->integer == 2) ? 1 : 0;
        int holdMode  = (!s_cg_sofiaZoomHold || s_cg_sofiaZoomHold->integer != 0) ? 1 : 0;
        int rightDown = (mode2 && (cmd.buttons & BUTTON_ATTACKRIGHT) != 0) ? 1 : 0;
        int rightWant = 0;

        if (!mode2 || isDead || isSpectator || isCinematicOrCam || isNonWalk ||
            hasNativeZoom || isSprinting || isReloadingOrSwitching || !weaponEligible) {
            s_rightToggled = 0;
        }
        if (mode2) {
            if (!holdMode) {
                if (rightDown && !s_prevRightDown) {
                    s_rightToggled = !s_rightToggled;
                }
                rightWant = s_rightToggled;
            } else {
                s_rightToggled = 0;
                rightWant      = rightDown;
            }
        }
        s_prevRightDown = rightDown;

        wantZoom = SofiaSimpleZoom_CanBeActive(
            (s_g_sofiaSimpleZoom && s_g_sofiaSimpleZoom->integer) ? 1 : 0,
            1,
            isDead,
            isSpectator,
            isCinematicOrCam,
            isNonWalk,
            0,
            isTurret,
            hasNativeZoom,
            isSprinting,
            0,
            isReloadingOrSwitching,
            weaponEligible
        ) && (((cmd.buttons & BUTTON_SOFIA_ZOOM) != 0) || rightWant);
    }

    speed      = s_cg_sofiaZoomSpeed ? s_cg_sofiaZoomSpeed->value : 10.0f;
    s_zoomFrac = SofiaSimpleZoom_StepFrac(s_zoomFrac, wantZoom ? 1.0f : 0.0f, speed, dtSec, snapImmediate);
}

extern "C" float CG_SofiaSimpleZoom_GetFrac(void)
{
    return s_zoomFrac;
}

extern "C" float CG_SofiaSimpleZoom_ApplyFov(float baseCameraFov)
{
    float scale;
    if (s_zoomFrac <= 0.0f) {
        return baseCameraFov;
    }
    scale = s_cg_sofiaZoomFovScale ? s_cg_sofiaZoomFovScale->value : 0.72f;
    return SofiaSimpleZoom_ComputeFov(baseCameraFov, scale, s_zoomFrac);
}

extern "C" float CG_SofiaSimpleZoom_ComputeSensitivity(float curFovY, float baseFovY)
{
    float sensScale = s_cg_sofiaZoomSensScale ? s_cg_sofiaZoomSensScale->value : 1.0f;
    return SofiaSimpleZoom_ComputeSensMult(curFovY, baseFovY, sensScale, s_zoomFrac);
}

extern "C" void CG_SofiaSimpleZoom_ApplyViewmodelMovement(vec3_t vSway, vec3_t vExtraOffset)
{
    float swayScale;
    int   tuckEnabled;

    if (vExtraOffset) {
        vExtraOffset[0] = 0.0f;
        vExtraOffset[1] = 0.0f;
        vExtraOffset[2] = 0.0f;
    }

    if (s_zoomFrac <= 0.0f) {
        return;
    }

    swayScale = 1.0f - 0.70f * s_zoomFrac;
    if (vSway) {
        vSway[0] *= swayScale;
        vSway[1] *= swayScale;
        vSway[2] *= swayScale;
    }

    tuckEnabled = (s_cg_sofiaZoomViewmodel && s_cg_sofiaZoomViewmodel->integer != 0) ? 1 : 0;
    if (vExtraOffset) {
        SofiaSimpleZoom_ComputeViewmodelTuck(s_zoomFrac, tuckEnabled, vExtraOffset);
    }
}

extern "C" float CG_SofiaSimpleZoom_GetSpreadMult(void)
{
    float mult = s_g_sofiaZoomSpreadMult ? s_g_sofiaZoomSpreadMult->value : 0.75f;
    return SofiaSimpleZoom_LerpSpreadMult(mult, s_zoomFrac);
}
