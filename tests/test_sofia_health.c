#include <assert.h>
#include <math.h>
#include <stdio.h>
#include <string.h>

#include "sofia/game/g_sofia_health.h"

static sofiaHealthOptions_t defaults(void)
{
    const sofiaHealthOptions_t options = {1, 0, -1, 0, 2.5f, 100, 20, 0, 1, 1, 1, 1};
    return options;
}

static void check_close(float actual, float expected)
{
    assert(fabsf(actual - expected) < 0.001f);
}

static void test_default_regeneration(void)
{
    sofiaHealthState_t state = {0};
    sofiaHealthOptions_t options = defaults();
    float health = 52;
    SofiaHealth_Reset(&state, 0, options.delay);
    assert(!SofiaHealth_Tick(&state, 2, &health, 100, &options, 0, 0));
    assert(SofiaHealth_Tick(&state, 3, &health, 100, &options, 0, 0));
    check_close(health, 61);
    SofiaHealth_Damaged(&state, 3.1f, options.delay);
    health = 40;
    assert(!SofiaHealth_Tick(&state, 5, &health, 100, &options, 0, 0));
    assert(SofiaHealth_Tick(&state, 6, &health, 100, &options, 0, 0));
    check_close(health, 47);
    health = 10;
    assert(SofiaHealth_Tick(&state, 7, &health, 100, &options, 0, 0));
    check_close(health, 15);
    assert(!SofiaHealth_Tick(&state, 8, &health, 100, &options, 0, 0));
    assert(SofiaHealth_Tick(&state, 9, &health, 100, &options, 0, 0));
    options.regenMode = 0;
    assert(!SofiaHealth_Tick(&state, 10, &health, 100, &options, 0, 0));
    check_close(health, 20);
    health = 0;
    options.regenMode = 1;
    assert(!SofiaHealth_Tick(&state, 11, &health, 100, &options, 0, 0));
    check_close(health, 0);
}

static void test_segments_and_scaling(void)
{
    sofiaHealthState_t state = {0};
    sofiaHealthOptions_t options = defaults();
    float health;
    int max;
    options.regenMode = 2;
    for (max = 1; max <= 500; ++max) {
        int time;
        health = max * 0.37f;
        SofiaHealth_Reset(&state, 0, options.delay);
        for (time = 3; time <= 20; ++time)
            SofiaHealth_Tick(&state, (float)time, &health, (float)max, &options, 0, 0);
        check_close(health, max * 0.4f);
    }
    options.segmentPercent = 25;
    options.ratePercent = 10;
    health = 90;
    SofiaHealth_Reset(&state, 0, 0);
    SofiaHealth_Tick(&state, 1, &health, 250, &options, 0, 0);
    check_close(health, 115);
    SofiaHealth_Tick(&state, 2, &health, 250, &options, 0, 0);
    check_close(health, 125);
    SofiaHealth_Tick(&state, 3, &health, 250, &options, 0, 0);
    check_close(health, 125);
}

static void test_custom_regeneration(void)
{
    sofiaHealthState_t state = {0};
    sofiaHealthOptions_t options = defaults();
    float health = 20;
    options.delay = 4;
    options.capPercent = 50;
    options.ratePercent = 5;
    options.onlyStill = 1;
    options.stillMultiplier = 2;
    options.crouchMultiplier = 1.5f;
    SofiaHealth_Reset(&state, 0, options.delay);
    assert(!SofiaHealth_Tick(&state, 3, &health, 100, &options, 1, 1));
    assert(!SofiaHealth_Tick(&state, 4, &health, 100, &options, 0, 1));
    assert(SofiaHealth_Tick(&state, 5, &health, 100, &options, 1, 1));
    check_close(health, 35);
    assert(SofiaHealth_Tick(&state, 6, &health, 100, &options, 1, 0));
    check_close(health, 45);
    assert(SofiaHealth_Tick(&state, 7, &health, 100, &options, 1, 0));
    check_close(health, 50);
    assert(!SofiaHealth_Tick(&state, 8, &health, 100, &options, 1, 1));
    options.ratePercent = NAN;
    options.capPercent = INFINITY;
    options.onlyStill = 0;
    options.stillMultiplier = NAN;
    options.crouchMultiplier = NAN;
    health = 60;
    SofiaHealth_Tick(&state, 9, &health, 100, &options, 1, 1);
    check_close(health, 69);
    options.ratePercent = 0.00000001f;
    assert(!SofiaHealth_Tick(&state, 10, &health, 100, &options, 0, 0));
    check_close(health, 69);
}

static void test_decay_and_reset(void)
{
    sofiaHealthState_t state = {0};
    sofiaHealthOptions_t options = defaults();
    float health = 200;
    check_close(SofiaHealth_PickupCap(250, 0), 250);
    check_close(SofiaHealth_PickupCap(250, 1), 500);
    options.regenMode = 0;
    options.overheal = 1;
    SofiaHealth_Reset(&state, 0, 2.5f);
    SofiaHealth_Tick(&state, 1, &health, 100, &options, 0, 0);
    check_close(health, 199);
    options.overheal = 0;
    SofiaHealth_Tick(&state, 2, &health, 100, &options, 0, 0);
    check_close(health, 199);
    options.decay = 1;
    options.decayPercent = 5;
    options.decayInterval = 2;
    SofiaHealth_Tick(&state, 3, &health, 100, &options, 0, 0);
    check_close(health, 194);
    SofiaHealth_Tick(&state, 4, &health, 100, &options, 0, 0);
    check_close(health, 194);
    health = 102;
    SofiaHealth_Tick(&state, 5, &health, 100, &options, 0, 0);
    check_close(health, 100);
    options.regenMode = 1;
    health = 50;
    state.initialized = 0;
    assert(!SofiaHealth_Tick(&state, 10, &health, 100, &options, 0, 0));
    assert(!SofiaHealth_Tick(&state, 12, &health, 100, &options, 0, 0));
    assert(SofiaHealth_Tick(&state, 13, &health, 100, &options, 0, 0));
    check_close(health, 59);
    SofiaHealth_Tick(&state, 1, &health, 100, &options, 0, 0);
    check_close(health, 59);
}

static void test_modes_and_presets(void)
{
    const sofiaHealthPreset_t *preset = SofiaHealth_FindPreset("rtcw");
    assert(SofiaHealth_EnabledForMode(1, 1, 0));
    assert(!SofiaHealth_EnabledForMode(0, 1, 0));
    assert(!SofiaHealth_EnabledForMode(1, 0, 1));
    assert(SofiaHealth_EnabledForMode(0, 0, 1));
    assert(preset && !strcmp(preset->rate, "0") && !strcmp(preset->decay, "-1"));
    assert(SofiaHealth_FindPreset("wolfenstein"));
    assert(SofiaHealth_FindPreset("cod"));
    assert(!SofiaHealth_FindPreset("invalid"));
    assert(!SofiaHealth_FindPreset(NULL));
}

int main(void)
{
    test_default_regeneration();
    test_segments_and_scaling();
    test_custom_regeneration();
    test_decay_and_reset();
    test_modes_and_presets();
    puts("test_sofia_health: all tests passed");
    return 0;
}
