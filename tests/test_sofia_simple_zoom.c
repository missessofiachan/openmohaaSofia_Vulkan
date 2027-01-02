#include <assert.h>
#include <math.h>
#include <stdio.h>

#include "sofia/qcommon/sofia_simple_zoom.h"

int main(void)
{
    float vmOfs[3];
    float frac;
    float fov;
    float sens1, sens2;

    /* 1. Weapon eligibility: non-scoped firearms across AA, SH, BT */
    assert(SofiaSimpleZoom_IsWeaponEligible("M1 Garand", NULL, 0, 0, 0, 0) == 1);
    assert(SofiaSimpleZoom_IsWeaponEligible("Thompson", NULL, 0, 0, 0, 0) == 1);
    assert(SofiaSimpleZoom_IsWeaponEligible("MP40", NULL, 0, 0, 0, 0) == 1);
    assert(SofiaSimpleZoom_IsWeaponEligible("Colt 45", NULL, 0, 0, 0, 0) == 1);
    assert(SofiaSimpleZoom_IsWeaponEligible("Walther P38", NULL, 0, 0, 0, 0) == 1);
    assert(SofiaSimpleZoom_IsWeaponEligible("Shotgun", NULL, 0, 0, 0, 0) == 1);
    assert(SofiaSimpleZoom_IsWeaponEligible("BAR", NULL, 0, 0, 0, 0) == 1);
    assert(SofiaSimpleZoom_IsWeaponEligible("StG 44", NULL, 0, 0, 0, 0) == 1);
    assert(SofiaSimpleZoom_IsWeaponEligible("PPSh-41", NULL, 0, 0, 0, 0) == 1);
    assert(SofiaSimpleZoom_IsWeaponEligible("Lee-Enfield", NULL, 0, 0, 0, 0) == 1);
    assert(SofiaSimpleZoom_IsWeaponEligible("SVT-40", NULL, 0, 0, 0, 0) == 1);

    /* 2. Exclusions: scoped snipers, binoculars, papers, grenades, bazooka, turrets */
    assert(SofiaSimpleZoom_IsWeaponEligible("Springfield '03 Sniper", NULL, 1, 0, 0, 0) == 0);
    assert(SofiaSimpleZoom_IsWeaponEligible("Kar98 - Sniper", NULL, 0, 0, 0, 0) == 0);
    assert(SofiaSimpleZoom_IsWeaponEligible("No. 4 (T) Sniper", NULL, 0, 0, 0, 0) == 0);
    assert(SofiaSimpleZoom_IsWeaponEligible("Binoculars", NULL, 0, 1, 0, 0) == 0);
    assert(SofiaSimpleZoom_IsWeaponEligible("Papers", NULL, 0, 1, 0, 0) == 0);
    assert(SofiaSimpleZoom_IsWeaponEligible("Frag Grenade", NULL, 0, 0, 0, 1) == 0);
    assert(SofiaSimpleZoom_IsWeaponEligible("Bazooka", NULL, 0, 0, 0, 1) == 0);
    assert(SofiaSimpleZoom_IsWeaponEligible("Panzerschreck", NULL, 0, 0, 0, 1) == 0);
    assert(SofiaSimpleZoom_IsWeaponEligible("MG42", NULL, 0, 0, 1, 0) == 0);
    assert(SofiaSimpleZoom_IsWeaponEligible("Unarmed", NULL, 0, 0, 0, 0) == 0);

    /* 3. State & auto-cancel guardrails */
    assert(SofiaSimpleZoom_CanBeActive(1, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1) == 1);
    assert(SofiaSimpleZoom_CanBeActive(0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1) == 0); /* cvar off */
    assert(SofiaSimpleZoom_CanBeActive(1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1) == 0); /* AI/bot */
    assert(SofiaSimpleZoom_CanBeActive(1, 1, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1) == 0); /* dead */
    assert(SofiaSimpleZoom_CanBeActive(1, 1, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 1) == 0); /* spectator */
    assert(SofiaSimpleZoom_CanBeActive(1, 1, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 1) == 0); /* cinematic */
    assert(SofiaSimpleZoom_CanBeActive(1, 1, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 1) == 0); /* ladder */
    assert(SofiaSimpleZoom_CanBeActive(1, 1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 1) == 0); /* vehicle */
    assert(SofiaSimpleZoom_CanBeActive(1, 1, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1) == 0); /* turret */
    assert(SofiaSimpleZoom_CanBeActive(1, 1, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 1) == 0); /* native scope */
    assert(SofiaSimpleZoom_CanBeActive(1, 1, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 1) == 0); /* sprint */
    assert(SofiaSimpleZoom_CanBeActive(1, 1, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 1) == 0); /* slide */
    assert(SofiaSimpleZoom_CanBeActive(1, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 1) == 0); /* reload/switch */
    assert(SofiaSimpleZoom_CanBeActive(1, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0) == 0); /* ineligible weapon */

    /* 4. Smooth interpolation & FOV bounds */
    frac = SofiaSimpleZoom_StepFrac(0.0f, 1.0f, 10.0f, 0.05f, 0);
    assert(frac > 0.0f && frac < 1.0f);
    assert(SofiaSimpleZoom_StepFrac(frac, 0.0f, 10.0f, 0.05f, 1) == 0.0f); /* immediate snap */

    fov = SofiaSimpleZoom_ComputeFov(90.0f, 0.72f, 1.0f);
    assert(fabsf(fov - 64.8f) < 0.01f);
    assert(fabsf(SofiaSimpleZoom_ComputeFov(90.0f, 0.72f, 0.0f) - 90.0f) < 0.001f);

    /* 5. Focal-length sensitivity scaling */
    sens1 = SofiaSimpleZoom_ComputeSensMult(64.8f, 90.0f, 1.0f, 1.0f);
    sens2 = SofiaSimpleZoom_ComputeSensMult(45.0f, 90.0f, 1.0f, 1.0f);
    assert(sens1 > 0.5f && sens1 < 0.8f);
    assert(sens2 < sens1);

    /* 6. Clamping & viewmodel tuck */
    assert(SofiaSimpleZoom_ClampFovScale(0.1f) == 0.45f);
    assert(SofiaSimpleZoom_ClampFovScale(2.0f) == 0.95f);
    assert(SofiaSimpleZoom_ClampSpreadMult(0.1f) == 0.35f);
    assert(SofiaSimpleZoom_ClampMoveMult(0.1f) == 0.50f);
    assert(SofiaSimpleZoom_ClampViewmodelFov(0.0f) == 0.0f);
    assert(SofiaSimpleZoom_ClampViewmodelFov(30.0f) == 50.0f);
    assert(SofiaSimpleZoom_ClampViewmodelFov(150.0f) == 115.0f);
    assert(fabsf(SofiaSimpleZoom_LerpSpreadMult(0.75f, 0.0f) - 1.0f) < 0.001f);
    assert(fabsf(SofiaSimpleZoom_LerpSpreadMult(0.75f, 1.0f) - 0.75f) < 0.001f);

    SofiaSimpleZoom_ComputeViewmodelTuck(1.0f, 1, vmOfs);
    assert(vmOfs[0] > 0.0f && vmOfs[1] > 0.0f && vmOfs[2] < 0.0f);
    SofiaSimpleZoom_ComputeViewmodelTuck(1.0f, 0, vmOfs);
    assert(vmOfs[0] == 0.0f && vmOfs[1] == 0.0f && vmOfs[2] == 0.0f);

    puts("test_sofia_simple_zoom: all tests passed!");
    return 0;
}
