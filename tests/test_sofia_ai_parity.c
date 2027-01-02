#include <assert.h>
#include <math.h>
#include <stdio.h>
#include <string.h>

#include "sofia/ai/ai_sofia_belief.h"
#include "sofia/ai/ai_sofia_director.h"
#include "sofia/ai/ai_sofia_morale.h"
#include "sofia/ai/ai_sofia_planner.h"
#include "sofia/ai/ai_sofia_telemetry.h"
#include "sofia/ai/ai_sofia_utility.h"
#include "sofia/ai/g_sofia_ai_math.h"

static void test_belief_and_planner(void)
{
    sofiaSquadBelief_t b;
    float origin[3] = {100.0f, 200.0f, 0.0f};
    float obs[3]    = {200.0f, 200.0f, 0.0f};
    float target[3] = {0.0f, 0.0f, 0.0f};
    sofiaPortalGraph_t g;
    float p0[3] = {0.0f, 0.0f, 0.0f};
    float p1[3] = {200.0f, 0.0f, 0.0f};
    float p2[3] = {150.0f, 250.0f, 0.0f};
    int sec;

    SofiaBelief_Reset(&b, origin, NULL, 1000);
    SofiaBelief_Expand(&b, 3000, 900.0f, 180.0f);
    assert(b.beliefRadius > 64.0f);
    SofiaBelief_MarkSectorCleared(&b, obs);
    sec = SofiaBelief_PickUnclearedSector(&b, 0);
    assert(sec != 0);
    SofiaBelief_SectorTarget(&b, sec, target);
    assert(fabsf(target[0] - origin[0]) > 1.0f || fabsf(target[1] - origin[1]) > 1.0f);

    SofiaPlanner_Init(&g);
    assert(SofiaPlanner_AddPortal(&g, p0, PORTAL_OPEN) == 0);
    assert(SofiaPlanner_AddPortal(&g, p1, PORTAL_OPEN) == 1);
    assert(SofiaPlanner_AddPortal(&g, p2, PORTAL_OPEN) == 2);
    SofiaPlanner_BuildAdjacency(&g, 400.0f);
    assert(SofiaPlanner_SelectPlan(&g, 0, p0, origin, 2000) == PLAN_PIN_AND_FLANK);
    assert(SofiaPlanner_SelectPlan(&g, 1, p0, origin, 2500) == PLAN_FALLBACK_REGROUP);
}

static void test_morale_director_utility_telemetry(void)
{
    sofiaMoraleState_t m;
    sofiaDynamicScripting_t ds;
    sofiaDirector_t dir;
    sofiaUtilityInput_t uin;
    sofiaTelemRing_t ring;
    sofiaTelemRecord_t rec;
    char json[512];
    float sup = 1.0f, bnd = 1.0f, psh = 1.0f;

    SofiaMorale_Init(&m);
    assert(m.band == MORALE_STEADY);
    SofiaMorale_OnAllyDeath(&m, 100.0f, 640.0f, 1.0f);
    SofiaMorale_OnLoneSurvivor(&m);
    assert(m.band != MORALE_STEADY);
    SofiaMorale_UtilityBias(&m, &sup, &bnd, &psh);
    assert(sup > 1.0f && psh < 1.0f);

    SofiaDir_InitScripting(&ds);
    SofiaDir_UpdatePlaybook(&ds, PLAYBOOK_SUPPRESS_FLANK, 0.2f);
    SofiaDir_InitDirector(&dir);
    SofiaDir_UpdateDirector(&dir, 0.8f, 0.1f, 3500);
    assert(dir.state == DIRECTOR_PEAK);

    memset(&uin, 0, sizeof(uin));
    uin.distToPlayer     = 450.0f;
    uin.preferredDist    = 500.0f;
    uin.needsReload      = 1;
    uin.playbookMult[0]  = 1.0f;
    uin.playbookMult[1]  = 1.0f;
    uin.playbookMult[2]  = 1.0f;
    uin.playbookMult[3]  = 1.0f;
    assert(SofiaUtil_SelectAction(&uin, NULL) == UTILITY_RELOAD_COVER);

    SofiaTelem_Init(&ring);
    memset(&rec, 0, sizeof(rec));
    strcpy(rec.map, "m5l3");
    rec.timeMs = 1000;
    SofiaTelem_Push(&ring, &rec);
    assert(ring.count == 1);
    assert(SofiaTelem_FormatJSONL(&rec, json, sizeof(json)) > 0);
    assert(strstr(json, "\"map\":\"m5l3\"") != NULL);
}

static void test_math_and_hardcore(void)
{
    sofiaPersona_t p;
    sofiaAiDifficultyProfile_t d0 = SofiaAI_DifficultyProfile(0);
    sofiaAiDifficultyProfile_t d4 = SofiaAI_DifficultyProfile(4);

    assert(d4.accuracyMult < d0.accuracyMult);
    assert(d4.reactionScale < d0.reactionScale);
    assert(d4.aggressionBonus > d0.aggressionBonus);

    SofiaAI_ComputePersona(7, 128, -256, 32, &p);
    assert(p.reactionMult >= 0.80f && p.reactionMult <= 1.25f);
    assert(SofiaAI_IsPinnedHysteresis(0.80f, 0) == 1);
    assert(SofiaAI_IsPinnedHysteresis(0.55f, 1) == 1);
    assert(SofiaAI_IsPinnedHysteresis(0.45f, 1) == 0);
}

int main(void)
{
    test_belief_and_planner();
    test_morale_director_utility_telemetry();
    test_math_and_hardcore();
    printf("test_sofia_ai_parity: all tests passed!\n");
    return 0;
}
