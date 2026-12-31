#ifndef G_SOFIA_HEALTH_H
#define G_SOFIA_HEALTH_H

#include <math.h>
#include <string.h>

typedef struct {
    const char *name, *mode, *cap, *segment, *rate, *delay, *decay;
} sofiaHealthPreset_t;

static inline const sofiaHealthPreset_t *SofiaHealth_FindPreset(const char *name)
{
    static const sofiaHealthPreset_t presets[] = {
        {"rtcw", "1", "100", "20", "0", "2.5", "-1"},
        {"powertrip", "1", "100", "20", "15", "2", "0"},
        {"casual", "1", "50", "20", "10", "3", "0"},
        {"balanced", "1", "25", "20", "5", "5", "0"},
        {"tough", "1", "20", "20", "2", "5", "0"},
        {"hardcore", "1", "15", "20", "1", "7", "0"},
        {"wolfenstein", "2", "100", "20", "5", "5", "1"},
        {"quake", "2", "100", "25", "5", "3", "0"},
        {"cod", "1", "100", "20", "20", "5", "0"}
    };
    unsigned int i;
    if (!name) return NULL;
    for (i = 0; i < sizeof(presets) / sizeof(presets[0]); ++i) {
        if (strcmp(name, presets[i].name) == 0) return &presets[i];
    }
    return NULL;
}

typedef struct {
    float regenReadyTime;
    float nextTickTime;
    float nextDecayTime;
    float feedbackUntil;
    int initialized;
} sofiaHealthState_t;

typedef struct {
    int regenMode;
    int overheal;
    int decay;
    int onlyStill;
    float delay;
    float capPercent;
    float segmentPercent;
    float ratePercent;
    float decayPercent;
    float decayInterval;
    float crouchMultiplier;
    float stillMultiplier;
} sofiaHealthOptions_t;

static inline float SofiaHealth_Clamp(float value, float minimum, float maximum, float fallback)
{
    if (!isfinite(value)) return fallback;
    if (value < minimum) return minimum;
    if (value > maximum) return maximum;
    return value;
}

static inline int SofiaHealth_EnabledForMode(int singlePlayer, int spEnabled, int mpEnabled)
{
    return singlePlayer ? spEnabled != 0 : mpEnabled != 0;
}

static inline void SofiaHealth_Reset(sofiaHealthState_t *state, float now, float delay)
{
    state->regenReadyTime = now + SofiaHealth_Clamp(delay, 0.0f, 30.0f, 2.5f);
    state->nextTickTime = now + 1.0f;
    state->nextDecayTime = now + 1.0f;
    state->feedbackUntil = 0.0f;
    state->initialized = 1;
}

static inline void SofiaHealth_Damaged(sofiaHealthState_t *state, float now, float delay)
{
    if (!state->initialized) {
        SofiaHealth_Reset(state, now, delay);
    }
    state->regenReadyTime = now + SofiaHealth_Clamp(delay, 0.0f, 30.0f, 2.5f);
}

static inline float SofiaHealth_PickupCap(float maxHealth, int overheal)
{
    return maxHealth * (overheal == 1 ? 2.0f : 1.0f);
}

/* Returns true only for actual regeneration, not pickup healing or decay. */
static inline int SofiaHealth_Tick(
    sofiaHealthState_t *state, float now, float *health, float maxHealth,
    const sofiaHealthOptions_t *options, int still, int crouching)
{
    float cap, amount, interval, rate, oldHealth;
    int decayEnabled;

    if (!state->initialized || now < state->nextTickTime - 1.0f) {
        SofiaHealth_Reset(state, now, options->delay);
    }
    if (*health <= 0.0f || maxHealth <= 0.0f) return 0;

    interval = SofiaHealth_Clamp(options->decayInterval, 0.1f, 60.0f, 1.0f);
    decayEnabled = options->decay < 0 ? options->overheal == 1 : options->decay == 1;
    if (!decayEnabled || *health <= maxHealth) {
        state->nextDecayTime = now + interval;
    } else if (now >= state->nextDecayTime) {
        *health -= maxHealth * SofiaHealth_Clamp(options->decayPercent, 0.0f, 100.0f, 1.0f) / 100.0f;
        if (*health < maxHealth) *health = maxHealth;
        state->nextDecayTime = now + interval;
    }

    if (now < state->nextTickTime) return 0;
    state->nextTickTime = now + 1.0f;
    if ((options->regenMode != 1 && options->regenMode != 2) ||
        now < state->regenReadyTime || *health >= maxHealth || (options->onlyStill && !still)) return 0;

    cap = maxHealth * SofiaHealth_Clamp(options->capPercent, 1.0f, 100.0f, 100.0f) / 100.0f;
    if (options->regenMode == 2) {
        float segment = maxHealth * SofiaHealth_Clamp(options->segmentPercent, 1.0f, 100.0f, 20.0f) / 100.0f;
        cap = ceilf(*health / segment) * segment;
        if (cap > maxHealth) cap = maxHealth;
    }
    if (*health >= cap) return 0;

    rate = SofiaHealth_Clamp(options->ratePercent, 0.0f, 100.0f, 0.0f);
    if (rate > 0.0f) {
        amount = rate / 100.0f;
        state->regenReadyTime = now + 1.0f;
    } else if (*health >= maxHealth * 0.75f) {
        amount = 0.10f;
        state->regenReadyTime = now + 0.5f;
    } else if (*health >= maxHealth * 0.50f) {
        amount = 0.09f;
        state->regenReadyTime = now + 0.75f;
    } else if (*health >= maxHealth * 0.25f) {
        amount = 0.07f;
        state->regenReadyTime = now + 1.0f;
    } else {
        amount = 0.05f;
        state->regenReadyTime = now + 1.5f;
    }
    if (still) amount *= SofiaHealth_Clamp(options->stillMultiplier, 0.0f, 5.0f, 1.0f);
    if (crouching) amount *= SofiaHealth_Clamp(options->crouchMultiplier, 0.0f, 5.0f, 1.0f);
    if (amount <= 0.0f) return 0;
    oldHealth = *health;
    *health += maxHealth * amount;
    if (*health > cap) *health = cap;
    return *health > oldHealth;
}

#endif
