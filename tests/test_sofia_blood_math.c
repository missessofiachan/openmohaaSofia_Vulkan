#include <assert.h>
#include <math.h>
#include <stdio.h>
#include "sofia/cgame/cg_sofia_blood_math.h"

static void test_weapon_tiers(void)
{
    /* Light: Pistols, Revolvers, SMGs, De Lisle, Melee */
    const char *lightWeapons[] = {
        "models/weapons/colt45.tik", "Colt 45",
        "models/weapons/p38.tik", "Walther P38",
        "models/weapons/silencedpistol.tik", "Hi-Standard Silenced",
        "models/weapons/Webley_Revolver.tik", "Webley Revolver",
        "models/weapons/Nagant_revolver.tik", "Nagant Revolver", "nagantrev",
        "models/weapons/It_W_Beretta.tik", "Beretta",
        "models/weapons/thompsonsmg.tik", "Thompson",
        "models/weapons/mp40.tik", "MP40",
        "models/weapons/sten.tik", "Sten Mark II",
        "models/weapons/ppsh_smg.tik", "PPSH SMG",
        "models/weapons/It_W_Moschetto.tik", "Moschetto",
        "models/weapons/DeLisle.tik", "DeLisle", "De Lisle Carbine",
        "melee_bash", "pistolwhip"
    };
    size_t i;
    for (i = 0; i < sizeof(lightWeapons) / sizeof(lightWeapons[0]); i++) {
        assert(CG_SofiaBlood_ProfileForWeapon(lightWeapons[i]).tier == SOFIA_BLOOD_TIER_LIGHT);
    }

    /* Heavy: Rifles, Snipers, ARs, LMGs, Mounted MGs */
    const char *heavyWeapons[] = {
        "models/weapons/m1_garand.tik", "M1 Garand",
        "models/weapons/kar98.tik", "Mauser KAR 98K",
        "models/weapons/KAR98sniper.tik", "KAR98 - Sniper",
        "models/weapons/springfield.tik", "Springfield '03 Sniper",
        "models/weapons/enfield.tik", "Lee-Enfield",
        "models/weapons/Uk_W_L42A1.tik", "Enfield L42A1",
        "models/weapons/Mosin_Nagant_Rifle.tik", "Mosin Nagant Rifle",
        "models/weapons/G43.tik", "G 43", "Gewehr 43",
        "models/weapons/svt_rifle.tik", "SVT 40",
        "models/weapons/It_W_Carcano.tik", "Carcano",
        "models/weapons/bar.tik", "BAR",
        "models/weapons/mp44.tik", "StG 44",
        "models/weapons/FG42.tik", "FG 42",
        "models/weapons/Uk_W_Vickers.tik", "Vickers-Berthier",
        "models/weapons/It_W_Breda.tik", "Breda",
        "models/statweapons/It_W_Breda_gun.tik", "breda38", "it_w_breda38",
        "models/statweapons/mg42_gun.tik", "MG42", "mg42carryable", "mg42_mounted",
        "models/vehicles/jeep_30cal.tik", "Jeep .30 Cal", ".30 Cal",
        "models/vehicles/PanzerIV_w_mg42.tik", "Tank .42 Cal",
        "dtm", "tank_dtm", "shermanturretmini", "shermanturrethatch", "abturretmini"
    };
    for (i = 0; i < sizeof(heavyWeapons) / sizeof(heavyWeapons[0]); i++) {
        assert(CG_SofiaBlood_ProfileForWeapon(heavyWeapons[i]).tier == SOFIA_BLOOD_TIER_HEAVY);
    }

    /* Shotgun */
    const char *shotgunWeapons[] = {
        "models/weapons/shotgun.tik", "Shotgun", "Winchester M12", "trench_gun"
    };
    for (i = 0; i < sizeof(shotgunWeapons) / sizeof(shotgunWeapons[0]); i++) {
        assert(CG_SofiaBlood_ProfileForWeapon(shotgunWeapons[i]).tier == SOFIA_BLOOD_TIER_SHOTGUN);
    }

    /* Ordnance: Explosives, Rockets, Mortars, AT/AA/Tank Cannons */
    const char *ordnanceWeapons[] = {
        "models/weapons/m2frag_grenade.tik", "Frag Grenade",
        "models/weapons/steilhandgranate.tik", "Stielhandgranate",
        "models/weapons/mills_grenade.tik", "Mills Grenade",
        "models/weapons/Russian_F1_grenade.tik", "F1 Grenade",
        "models/weapons/It_W_Bomba.tik", "it_w_bombamano", "bomba_a_mano", "It_W_BombaBreda.tik",
        "models/weapons/LandmineAllies.tik", "Gr_W_Mine.tik", "US_W_Mine.tik",
        "models/weapons/bazooka.tik", "Bazooka",
        "models/weapons/panzerschreck.tik", "Panzerschreck",
        "models/weapons/Uk_W_Piat.tik", "PIAT",
        "models/weapons/kar98_mortar.tik", "Gewehrgranate",
        "models/statweapons/P_granatwerfer_cannon.tik", "Granatwerfer",
        "models/statweapons/P_nebelwerfer_cannon.tik", "Nebelwerfer",
        "models/statweapons/P_flak88_cannon.tik", "Flak 88",
        "models/statweapons/P_aagun_cannon.tik", "AA Gun (Flakvierling 38)", "flak38",
        "models/vehicles/PzB41_turret.tik", "PzB41 Anti-Tank", "spzb41", "halftrack_at",
        "models/statweapons/P_bohler_cannon.tik", "P_usemodello37_cannon.tik",
        "models/statweapons/AX_W_15cm_cannon.tik", "It_W_K5.tik",
        "cannone47", "it_w_cannone47", "Obice",
        "models/vehicles/tigercannon.tik", "panzer_cannon", "t34_cannon",
        "shermanturretmain", "abturretmain", "It_V_CarroP40_Turret.tik", "Uk_V_Churchill_Turret.tik"
    };
    for (i = 0; i < sizeof(ordnanceWeapons) / sizeof(ordnanceWeapons[0]); i++) {
        assert(CG_SofiaBlood_ProfileForWeapon(ordnanceWeapons[i]).tier == SOFIA_BLOOD_TIER_ORDNANCE);
    }

    /* Utility / Smoke exclusions & fallback */
    const char *defaultWeapons[] = {
        NULL, "", "unknown_mod_weapon",
        "models/weapons/M18_smoke_grenade.tik", "M18 Smoke Grenade",
        "models/weapons/RDG-1_Smoke_grenade.tik", "RDG-1 Smoke Grenade",
        "models/weapons/nebelhandgranate.tik", "Nebelhandgranate",
        "Binoculars", "Spy Camera", "Papers", "id_papers",
        "Minedetector", "mine_detector", "Minensuchgerat", "detonator", "unarmed"
    };
    for (i = 0; i < sizeof(defaultWeapons) / sizeof(defaultWeapons[0]); i++) {
        assert(CG_SofiaBlood_ProfileForWeapon(defaultWeapons[i]).tier == SOFIA_BLOOD_TIER_DEFAULT);
    }
}

static void test_randomization_and_ordering(void)
{
    sofia_blood_tier_t tiers[5] = {
        SOFIA_BLOOD_TIER_LIGHT,
        SOFIA_BLOOD_TIER_HEAVY,
        SOFIA_BLOOD_TIER_SHOTGUN,
        SOFIA_BLOOD_TIER_ORDNANCE,
        SOFIA_BLOOD_TIER_DEFAULT
    };
    float meanRadius[5] = {0};
    float meanTrace[5]  = {0};
    int   tIdx;

    for (tIdx = 0; tIdx < 5; tIdx++) {
        sofia_blood_weapon_profile_t prof = CG_SofiaBlood_MakeProfile(tiers[tIdx]);
        uint32_t rng = 0x12345678u + (uint32_t)tIdx * 997u;
        int      minCount = 99, maxCount = -1;
        int      seenArch[3] = {0, 0, 0};
        int      lastVar = -1;
        int      s;

        for (s = 0; s < 200; s++) {
            sofia_blood_impact_plan_t plan;
            int var;
            CG_SofiaBlood_PlanImpact(&prof, 1.0f, (s & 1), &rng, &plan);
            assert(plan.wallDecalCount >= 0 && plan.wallDecalCount <= SOFIA_BLOOD_MAX_WALL_DECALS);
            assert(plan.floorDecalCount >= 0 && plan.floorDecalCount <= SOFIA_BLOOD_MAX_FLOOR_DECALS);
            assert(plan.traceDistance > 0.0f && !isnan(plan.traceDistance));
            assert(plan.mistRadiusScale > 0.0f && !isnan(plan.mistRadiusScale));
            assert(plan.wallDecalRadii[0] > 0.0f && !isnan(plan.wallDecalRadii[0]));

            if (plan.wallDecalCount < minCount) minCount = plan.wallDecalCount;
            if (plan.wallDecalCount > maxCount) maxCount = plan.wallDecalCount;
            seenArch[plan.sprayArchetype] = 1;

            var = CG_SofiaBlood_PickShaderVariant(4, lastVar, &rng);
            assert(var >= 0 && var < 4);
            assert(var != lastVar);
            lastVar = var;

            meanRadius[tIdx] += plan.wallDecalRadii[0];
            meanTrace[tIdx]  += plan.traceDistance;
        }
        meanRadius[tIdx] /= 200.0f;
        meanTrace[tIdx]  /= 200.0f;
        assert(maxCount > minCount);
        assert(seenArch[0] + seenArch[1] + seenArch[2] >= 2);
    }

    /* Statistical tier ordering: HEAVY > LIGHT, SHOTGUN < DEFAULT, ORDNANCE >= HEAVY */
    assert(meanRadius[1] > meanRadius[0]);
    assert(meanTrace[1] > meanTrace[0]);
    assert(meanRadius[2] < meanRadius[4]);
    assert(meanRadius[3] >= meanRadius[1]);
}

static void test_realism_math(void)
{
    /* Wall transfer attenuation */
    float r1, a1, s1, r2, a2, s2, r3, a3, s3;
    CG_SofiaBlood_ComputeWallTransfer(0.10f, 20.0f, 0.90f, &r1, &a1, &s1);
    CG_SofiaBlood_ComputeWallTransfer(0.50f, 20.0f, 0.90f, &r2, &a2, &s2);
    CG_SofiaBlood_ComputeWallTransfer(0.90f, 20.0f, 0.90f, &r3, &a3, &s3);
    assert(r1 > r2 && r2 > r3);
    assert(a1 >= a2 && a2 > a3);
    assert(s1 < s2 && s2 < s3);

    /* Surface flags */
    {
        float rm, am;
        int   drip;
        assert(CG_SofiaBlood_EvalSurface(SURF_SKY, &rm, &am, &drip) == 0);
        assert(CG_SofiaBlood_EvalSurface(SURF_NOIMPACT, &rm, &am, &drip) == 0);
        assert(CG_SofiaBlood_EvalSurface(SURF_NODRAW, &rm, &am, &drip) == 0);
        assert(CG_SofiaBlood_EvalSurface(SURF_SNOW, &rm, &am, &drip) == 1 && rm > 1.05f && drip == 0);
        assert(CG_SofiaBlood_EvalSurface(SURF_ROCK, &rm, &am, &drip) == 1 && rm < 1.0f && drip == 1);
    }

    /* World light clamping */
    {
        float rgb[3];
        CG_SofiaBlood_ModulateWorldLight(0.56f, 0.08f, 0.09f, 0.0f, 0.0f, 0.0f, 0.18f, rgb);
        assert(fabsf(rgb[0] - 0.56f * 0.18f) < 1e-5f);
        CG_SofiaBlood_ModulateWorldLight(0.56f, 0.08f, 0.09f, 2.5f, 2.5f, 2.5f, 0.18f, rgb);
        assert(fabsf(rgb[0] - 0.56f) < 1e-5f);
    }

    /* Aerodynamic drag decelerates vs linear */
    assert(CG_SofiaBlood_ComputeDragDisplacement(100.0f, 6.0f, 0.5f) < 50.0f);
    assert(CG_SofiaBlood_ComputeDropletGravityDrop(1.0f, 220.0f) > 100.0f);

    /* Drip ring buffer */
    {
        sofia_blood_drip_queue_t q;
        float pos[3] = {10.0f, 20.0f, 30.0f};
        float lgt[3] = {0.5f, 0.5f, 0.5f};
        float outP[3], outS, outL[3];
        int   i;
        CG_SofiaBlood_DripQueueReset(&q);
        for (i = 0; i < 20; i++) {
            CG_SofiaBlood_DripQueuePush(&q, pos, 1000 + i, 2, 10.0f, lgt);
        }
        assert(CG_SofiaBlood_DripQueueStep(&q, 1400, outP, &outS, outL) == 1);
    }

    /* Peripheral lens fleck 70% exclusion + zoom/range suppression */
    {
        uint32_t rng = 0xCAFEBABEu;
        int      i;
        assert(CG_SofiaBlood_ShouldTriggerLensFleck(40.0f, 0.8f, 1, SOFIA_BLOOD_TIER_SHOTGUN) == 0);
        assert(CG_SofiaBlood_ShouldTriggerLensFleck(180.0f, 0.8f, 0, SOFIA_BLOOD_TIER_SHOTGUN) == 0);
        assert(CG_SofiaBlood_ShouldTriggerLensFleck(40.0f, 0.8f, 0, SOFIA_BLOOD_TIER_SHOTGUN) == 1);
        for (i = 0; i < 50; i++) {
            float nx, ny, r;
            CG_SofiaBlood_GeneratePeripheralFleckPos(&rng, &nx, &ny);
            r = sqrtf(nx * nx + ny * ny);
            assert(r >= 0.70f && r <= 0.96f);
        }
    }

    /* Burst throttle */
    {
        sofia_blood_burst_throttle_t bt = {0};
        float p[3] = {0.0f, 0.0f, 0.0f};
        int   gm, gd, gs, gr, totM = 0, i;
        for (i = 0; i < 8; i++) {
            CG_SofiaBlood_BurstAcquire(&bt, 1000, p, 3, 1, 2, 1, &gm, &gd, &gs, &gr);
            totM += gm;
        }
        assert(totM <= 8);
    }
}

int main(void)
{
    assert(fabsf(CG_SofiaBlood_ClampScale(0.0f) - 1.0f) < 1e-6f);
    assert(fabsf(CG_SofiaBlood_ClampScale(-2.0f) - 1.0f) < 1e-6f);
    assert(fabsf(CG_SofiaBlood_ClampScale(0.1f) - 0.25f) < 1e-6f);
    assert(fabsf(CG_SofiaBlood_ClampScale(1.5f) - 1.5f) < 1e-6f);
    assert(fabsf(CG_SofiaBlood_ClampScale(5.0f) - 3.0f) < 1e-6f);

    assert(fabsf(CG_SofiaBlood_ComputeMistRadius(5.0f, 15.0f, 0.0f) - 5.0f) < 1e-6f);
    assert(fabsf(CG_SofiaBlood_ComputeMistRadius(5.0f, 15.0f, 0.5f) - 10.0f) < 1e-6f);
    assert(fabsf(CG_SofiaBlood_ComputeMistRadius(5.0f, 15.0f, 1.0f) - 15.0f) < 1e-6f);

    assert(CG_SofiaBlood_ComputeMistAlphaByte(0.72f, 0.0f) > 180);
    assert(CG_SofiaBlood_ComputeMistAlphaByte(0.72f, 1.0f) == 0);
    assert(CG_SofiaBlood_ComputeMistAlphaByte(0.72f, 0.5f) < CG_SofiaBlood_ComputeMistAlphaByte(0.72f, 0.0f));

    assert(CG_SofiaBlood_ComputeGravityDrop(0.0f) == 0.0f);
    assert(fabsf(CG_SofiaBlood_ComputeGravityDrop(1.0f) - 45.0f) < 1e-5f);

    test_weapon_tiers();
    test_randomization_and_ordering();
    test_realism_math();

    /* Exit direction vertical clamp (prevents upward-streaming blood) */
    {
        float inUp[3] = {0.4f, 0.0f, 1.0f};
        float outDir[3];
        CG_SofiaBlood_ClampExitDir(inUp, outDir);
        assert(outDir[2] <= 0.45f);
    }

    /* 5-pool routing & per-pool anti-repeat selection */
    {
        uint32_t rng = 0x13579BDFu;
        int      pool, i;
        assert(SOFIA_BLOOD_POOL_COUNT == 5);
        assert(CG_SofiaBlood_SelectWallPool(SOFIA_BLOOD_TIER_SHOTGUN, 0.10f, 0) == SOFIA_BLOOD_POOL_CLUSTER);
        assert(CG_SofiaBlood_SelectWallPool(SOFIA_BLOOD_TIER_LIGHT, 0.70f, 0) == SOFIA_BLOOD_POOL_CLUSTER);
        assert(CG_SofiaBlood_SelectWallPool(SOFIA_BLOOD_TIER_HEAVY, 0.15f, 0) == SOFIA_BLOOD_POOL_STREAK);
        assert(CG_SofiaBlood_SelectWallPool(SOFIA_BLOOD_TIER_LIGHT, 0.15f, 1) == SOFIA_BLOOD_POOL_STREAK);
        assert(CG_SofiaBlood_SelectWallPool(SOFIA_BLOOD_TIER_LIGHT, 0.15f, 0) == SOFIA_BLOOD_POOL_PRIMARY);

        for (pool = 0; pool < SOFIA_BLOOD_POOL_COUNT; pool++) {
            int lastVar = -1;
            for (i = 0; i < 40; i++) {
                int v = CG_SofiaBlood_PickShaderVariant(SOFIA_BLOOD_POOL_VARIANTS, lastVar, &rng);
                assert(v >= 0 && v < SOFIA_BLOOD_POOL_VARIANTS && v != lastVar);
                lastVar = v;
            }
        }
    }

    /* Lens 8-variant anti-repeat & alpha clamp */
    {
        uint32_t rng = 0x2468ACE0u;
        int      lastLens = -1, i;
        assert(SOFIA_BLOOD_LENS_VARIANTS == 8);
        assert(fabsf(CG_SofiaBlood_ClampLensAlpha(0.25f) - 0.45f) < 1e-6f);
        assert(fabsf(CG_SofiaBlood_ClampLensAlpha(3.0f) - 0.85f) < 1e-6f);
        for (i = 0; i < 40; i++) {
            int v = CG_SofiaBlood_PickShaderVariant(SOFIA_BLOOD_LENS_VARIANTS, lastLens, &rng);
            assert(v >= 0 && v < SOFIA_BLOOD_LENS_VARIANTS && v != lastLens);
            lastLens = v;
        }
    }

    /* Corpse blood pools: tier probabilities, ease-out growth, stair/ledge footprint */
    {
        uint32_t rng = 0x99887766u;
        int      lightSpawns = 0, heavySpawns = 0, s, lastSoak = -1;
        for (s = 0; s < 300; s++) {
            sofia_blood_corpse_plan_t pl, ph;
            SofiaBlood_PlanCorpsePool(SOFIA_BLOOD_TIER_LIGHT, 1.0f, lastSoak, &rng, &pl);
            SofiaBlood_PlanCorpsePool(SOFIA_BLOOD_TIER_HEAVY, 1.0f, lastSoak, &rng, &ph);
            if (pl.shouldSpawn) {
                lightSpawns++;
                assert(pl.maxRadius <= 32.0f && pl.startRadius < pl.maxRadius);
                assert(pl.soakVariant != lastSoak);
                lastSoak = pl.soakVariant;
            }
            if (ph.shouldSpawn) {
                heavySpawns++;
                assert(ph.maxRadius <= 32.0f && ph.startRadius < ph.maxRadius);
            }
        }
        assert(lightSpawns < heavySpawns);

        {
            sofia_blood_corpse_eval_t e0 = SofiaBlood_EvalCorpsePool(0.5f, 1.5f, 8.0f, 4.0f, 20.0f, 0.82f);
            sofia_blood_corpse_eval_t e1 = SofiaBlood_EvalCorpsePool(3.5f, 1.5f, 8.0f, 4.0f, 20.0f, 0.82f);
            sofia_blood_corpse_eval_t e2 = SofiaBlood_EvalCorpsePool(12.0f, 1.5f, 8.0f, 4.0f, 20.0f, 0.82f);
            assert(e0.active == 0);
            assert(e1.active == 1 && e2.active == 1);
            assert(e1.radius > 4.0f && e1.radius < e2.radius && fabsf(e2.radius - 20.0f) < 1e-4f);
            assert(e1.oxidation > e2.oxidation && fabsf(e2.oxidation - 0.82f) < 1e-4f);
        }

        {
            float cN[3] = {0.0f, 0.0f, 1.0f}, cP[3] = {0.0f, 0.0f, 10.0f};
            int   cHit[4] = {1, 1, 1, 1};
            float cNZ[4]  = {1.0f, 1.0f, 1.0f, 1.0f};
            float cZ[4]   = {10.0f, 10.5f, 9.5f, 10.0f};
            assert(SofiaBlood_ValidatePoolFootprint(1, 0, cN, cP, cHit, cNZ, cZ) == 1);
            assert(SofiaBlood_ValidatePoolFootprint(1, SURF_SKY, cN, cP, cHit, cNZ, cZ) == 0);
            cN[2] = 0.70f;
            assert(SofiaBlood_ValidatePoolFootprint(1, 0, cN, cP, cHit, cNZ, cZ) == 0);
            cN[2] = 1.0f;
            cZ[2] = 4.0f; /* 6-unit stair drop */
            assert(SofiaBlood_ValidatePoolFootprint(1, 0, cN, cP, cHit, cNZ, cZ) == 0);
        }

        /* Restrained blood footprints from fresh corpse pools */
        {
            float pPos[3] = {5.0f, 0.0f, 10.0f};
            float poolPos[3] = {0.0f, 0.0f, 10.0f};
            float velXY[2] = {100.0f, 0.0f};
            float outPosL[3], outPosR[3], yawL = 0.0f, yawR = 0.0f, hs = 0.0f;
            uint32_t fRng = 0x12345u;
            int nextS = 0;
            float a6, a5, a1, aSoft;
            float cN[3] = {0.0f, 0.0f, 1.0f}, cP[3] = {0.0f, 0.0f, 10.0f};

            assert(SofiaBlood_CheckPoolStep(pPos, 1, 0, poolPos, 16.0f, 10.0f, 45.0f) == 1);
            assert(SofiaBlood_CheckPoolStep(pPos, 1, 0, poolPos, 16.0f, 50.0f, 45.0f) == 0);
            assert(SofiaBlood_CheckPoolStep(pPos, 0, 0, poolPos, 16.0f, 10.0f, 45.0f) == 0);
            assert(SofiaBlood_CheckPoolStep(pPos, 1, 1, poolPos, 16.0f, 10.0f, 45.0f) == 0);

            a6 = SofiaBlood_EvalFootprintStep(6, 0, 1.0f, &nextS);
            assert(nextS == 5 && a6 <= 0.85f && a6 > 0.70f);
            a5 = SofiaBlood_EvalFootprintStep(5, 0, 1.0f, &nextS);
            assert(nextS == 4 && a5 < a6);
            a1 = SofiaBlood_EvalFootprintStep(1, 0, 1.0f, &nextS);
            assert(nextS == 0 && a1 < a5 && a1 > 0.0f);
            aSoft = SofiaBlood_EvalFootprintStep(6, 1, 1.0f, &nextS);
            assert(nextS == 4 && aSoft == a6);

            SofiaBlood_ComputeBootPose(pPos, velXY, 90.0f, 0, 1.0f, &fRng, outPosL, &yawL, &hs);
            SofiaBlood_ComputeBootPose(pPos, velXY, 90.0f, 1, 1.0f, &fRng, outPosR, &yawR, &hs);
            assert(outPosL[1] > pPos[1] && outPosR[1] < pPos[1]);
            assert(hs >= 5.0f && hs <= 9.5f);

            assert(SofiaBlood_ValidateBootSurface(1, 0, cN, cP, 1, 1.0f, 10.5f, 1, 1.0f, 9.5f) == 1);
            assert(SofiaBlood_ValidateBootSurface(1, SURF_SKY, cN, cP, 1, 1.0f, 10.0f, 1, 1.0f, 10.0f) == 0);
            assert(SofiaBlood_ValidateBootSurface(1, 0, cN, cP, 1, 1.0f, 14.0f, 1, 1.0f, 10.0f) == 0);
        }
    }

    printf("test_sofia_blood_math: all tests passed!\n");
    return 0;
}
