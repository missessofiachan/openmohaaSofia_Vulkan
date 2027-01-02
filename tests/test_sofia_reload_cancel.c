#include <assert.h>
#include <stdio.h>

#include "sofia/game/g_sofia_reload_cancel.h"

int main(void)
{
    /* Eligibility guardrails: human, alive, not on turret, not in vehicle, not bot */
    assert(SofiaReloadCancel_IsEligiblePlayer(1, 0, 0, 0, 0) == 1);
    assert(SofiaReloadCancel_IsEligiblePlayer(0, 0, 0, 0, 0) == 0);
    assert(SofiaReloadCancel_IsEligiblePlayer(1, 1, 0, 0, 0) == 0);
    assert(SofiaReloadCancel_IsEligiblePlayer(1, 0, 1, 0, 0) == 0);
    assert(SofiaReloadCancel_IsEligiblePlayer(1, 0, 0, 1, 0) == 0);
    assert(SofiaReloadCancel_IsEligiblePlayer(1, 0, 0, 0, 1) == 0);

    /* Mode 0 (vanilla): no cancel */
    assert(SofiaReloadCancel_AllowSwitchCancel(0) == 0);
    assert(SofiaReloadCancel_AllowSprintCancel(0, 1) == 0);
    assert(SofiaReloadCancel_AllowSingleFireCancel(0, 1, 3) == 0);

    /* Mode 1: weapon switch only */
    assert(SofiaReloadCancel_AllowSwitchCancel(1) == 1);
    assert(SofiaReloadCancel_AllowSprintCancel(1, 1) == 0);
    assert(SofiaReloadCancel_AllowSingleFireCancel(1, 1, 3) == 0);

    /* Mode 2: switch + sprint + single-shell fire (only when >=1 round chambered) */
    assert(SofiaReloadCancel_AllowSwitchCancel(2) == 1);
    assert(SofiaReloadCancel_AllowSprintCancel(2, 0) == 0);
    assert(SofiaReloadCancel_AllowSprintCancel(2, 1) == 1);
    assert(SofiaReloadCancel_AllowSingleFireCancel(2, 0, 5) == 0);
    assert(SofiaReloadCancel_AllowSingleFireCancel(2, 1, 0) == 0);
    assert(SofiaReloadCancel_AllowSingleFireCancel(2, 1, 1) == 1);

    /* Reload animation & sound cutoff logic */
    assert(SofiaReloadCancel_IsReloadAnim(SOFIA_VM_ANIM_RELOAD) == 1);
    assert(SofiaReloadCancel_IsReloadAnim(SOFIA_VM_ANIM_RELOAD_SINGLE) == 1);
    assert(SofiaReloadCancel_IsReloadAnim(SOFIA_VM_ANIM_RELOAD_END) == 1);
    assert(SofiaReloadCancel_IsReloadAnim(0) == 0);

    /* Early transition from reload -> idle/putaway or weapon change stops sound */
    assert(SofiaReloadCancel_ShouldStopReloadSound(SOFIA_VM_ANIM_RELOAD, 0, 0, 0.4f, 2.0f) == 1);
    assert(SofiaReloadCancel_ShouldStopReloadSound(SOFIA_VM_ANIM_RELOAD, 0, 1, 1.98f, 2.0f) == 1);
    /* Normal completion at end of reload anim does not cut off */
    assert(SofiaReloadCancel_ShouldStopReloadSound(SOFIA_VM_ANIM_RELOAD, 0, 0, 1.98f, 2.0f) == 0);
    /* Non-reload anims do not trigger reload sound cutoff */
    assert(SofiaReloadCancel_ShouldStopReloadSound(0, 1, 1, 0.1f, 0.5f) == 0);

    puts("test_sofia_reload_cancel: all tests passed!");
    return 0;
}
