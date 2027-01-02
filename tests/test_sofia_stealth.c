#include <assert.h>
#include <math.h>
#include <stdio.h>

#include "sofia/game/g_sofia_stealth_math.h"
#include "sofia/game/g_sofia_acoustic_path_math.h"

static int mock_trace_clear(const float start[3], const float end[3], int passEntNum, float *outFraction, int *outSurfFlags, void *ctx)
{
    (void)start;
    (void)end;
    (void)passEntNum;
    (void)ctx;
    if (outFraction) *outFraction = 1.0f;
    if (outSurfFlags) *outSurfFlags = 0;
    return 0;
}

static int mock_trace_center_blocked(const float start[3], const float end[3], int passEntNum, float *outFraction, int *outSurfFlags, void *ctx)
{
    (void)passEntNum;
    (void)ctx;
    if (fabsf(start[0] - end[0]) < 1.0f && fabsf(start[2] - end[2]) < 1.0f) {
        if (outFraction) *outFraction = 0.5f;
        if (outSurfFlags) *outSurfFlags = SURF_WOOD;
        return 1;
    }
    if (outFraction) *outFraction = 1.0f;
    if (outSurfFlags) *outSurfFlags = 0;
    return 0;
}

static void test_guardrails(void)
{
    /* Normal unalerted enemy guard: stealth filter MUST apply (bypass == 0) */
    assert(SofiaStealth_ShouldBypassFilter(1, 1, 0, 0, 0, 0, 0) == 0);

    /* Guardrails: bypass == 1 for disabled, non-actor, ai_off, scripted, disguised, active combat, same team */
    assert(SofiaStealth_ShouldBypassFilter(0, 1, 0, 0, 0, 0, 0) == 1);
    assert(SofiaStealth_ShouldBypassFilter(1, 0, 0, 0, 0, 0, 0) == 1);
    assert(SofiaStealth_ShouldBypassFilter(1, 1, 1, 0, 0, 0, 0) == 1);
    assert(SofiaStealth_ShouldBypassFilter(1, 1, 0, 1, 0, 0, 0) == 1);
    assert(SofiaStealth_ShouldBypassFilter(1, 1, 0, 0, 1, 0, 0) == 1);
    assert(SofiaStealth_ShouldBypassFilter(1, 1, 0, 0, 0, 1, 0) == 1);
    assert(SofiaStealth_ShouldBypassFilter(1, 1, 0, 0, 0, 0, 1) == 1);
}

static void test_visibility_suspicion_and_hearing(void)
{
    float sunDir[3];
    float visDarkCrouch = SofiaStealth_CalcVisibility(0.15f, 1, 0.0f);
    float visLitSprint  = SofiaStealth_CalcVisibility(1.0f, 0, 320.0f);
    float s = 0.0f;
    sofiaAcousticPath_t path;
    float src[3] = {0.0f, 200.0f, 0.0f};
    float lst[3] = {0.0f, 0.0f, 0.0f};

    assert(visDarkCrouch < visLitSprint);
    assert(SofiaStealth_ApplyProximityVis(0.12f, 50.0f, 180.0f) > 0.40f);
    assert(SofiaStealth_ApplyMuzzleFlash(0.20f, 100, 1500) > 0.80f);
    assert(SofiaStealth_SunDirFromAngles(45.0f, 45.0f, sunDir) == 1);

    s = SofiaStealth_StepSuspicion(s, 1, 0.8f, 300.0f, 1500.0f, 0.5f);
    assert(s > 0.0f);
    assert(SofiaStealth_HighAlertFillMult(1) > SofiaStealth_HighAlertFillMult(0));
    assert(SofiaStealth_ShouldDeescalate(0.02f, 30000, 30000) == 1);

    assert(SofiaStealth_CalcNoiseRadius(300.0f, 1, 0, 0, 0, 0) > SofiaStealth_CalcNoiseRadius(300.0f, 0, 0, 1, 1, 1));
    assert(SofiaStealth_GunfireRadius(1, 0, 0) < SofiaStealth_GunfireRadius(0, 0, 0));
    assert(SofiaStealth_IsCloseGunfire(0, 0, 150.0f) == 1);
    assert(SofiaStealth_IsCloseGunfire(1, 0, 150.0f) == 0);

    SofiaAcoustic_EvalPath(src, lst, 0, mock_trace_clear, NULL, &path);
    assert(path.type == SOFIA_ACOUSTIC_CLEAR);

    SofiaAcoustic_EvalPath(src, lst, 0, mock_trace_center_blocked, NULL, &path);
    assert(path.type != SOFIA_ACOUSTIC_CLEAR);
}

int main(void)
{
    test_guardrails();
    test_visibility_suspicion_and_hearing();
    printf("test_sofia_stealth: all tests passed!\n");
    return 0;
}
