#include <assert.h>
#include <math.h>
#include <stdio.h>
#include "sofia/qcommon/sofia_weapon_registry.h"
#include "sofia/game/g_sofia_ballistics_math.h"

static void test_weapon_registry_and_profiles(void)
{
    assert(SofiaWeaponRegistry_ResolveId("models/weapons/Webley_Revolver.tik") == SOFIA_WEAPON_WEBLEY);
    assert(SofiaWeaponRegistry_ResolveId("Webley Revolver") == SOFIA_WEAPON_WEBLEY);
    assert(SofiaWeaponRegistry_ResolveId("models/weapons/colt45.tik") == SOFIA_WEAPON_COLT45);
    assert(SofiaWeaponRegistry_ResolveId("models/weapons/Nagant_revolver.tik") == SOFIA_WEAPON_NAGANT_REVOLVER);
    assert(SofiaWeaponRegistry_ResolveId("models/weapons/It_W_Beretta.tik") == SOFIA_WEAPON_BERETTA_M1934);
    assert(SofiaWeaponRegistry_ResolveId("models/weapons/silencedpistol.tik") == SOFIA_WEAPON_HISTANDARD_HDM);
    assert(SofiaWeaponRegistry_ResolveId("models/weapons/p38.tik") == SOFIA_WEAPON_WALTHER_P38);

    assert(SofiaWeaponRegistry_ResolveId("models/weapons/thompsonsmg.tik") == SOFIA_WEAPON_THOMPSON);
    assert(SofiaWeaponRegistry_ResolveId("models/weapons/sten.tik") == SOFIA_WEAPON_STEN);
    assert(SofiaWeaponRegistry_ResolveId("models/weapons/mp40.tik") == SOFIA_WEAPON_MP40);
    assert(SofiaWeaponRegistry_ResolveId("MP41") == SOFIA_WEAPON_MP40);
    assert(SofiaWeaponRegistry_ResolveId("models/weapons/It_W_Moschetto.tik") == SOFIA_WEAPON_MOSCHETTO);
    assert(SofiaWeaponRegistry_ResolveId("Beretta M38") == SOFIA_WEAPON_MOSCHETTO);
    assert(SofiaWeaponRegistry_ResolveId("Beretta Model 38") == SOFIA_WEAPON_MOSCHETTO);
    assert(SofiaWeaponRegistry_ResolveId("models/weapons/ppsh_smg.tik") == SOFIA_WEAPON_PPSH41);
    assert(SofiaWeaponRegistry_ResolveId("High Standard") == SOFIA_WEAPON_HISTANDARD_HDM);
    assert(SofiaWeaponRegistry_ResolveId("Silenced Pistol") == SOFIA_WEAPON_HISTANDARD_HDM);

    assert(SofiaWeaponRegistry_ResolveId("models/weapons/DeLisle.tik") == SOFIA_WEAPON_DELISLE);
    assert(SofiaWeaponRegistry_ResolveId("models/weapons/It_W_Carcano.tik") == SOFIA_WEAPON_CARCANO);
    assert(SofiaWeaponRegistry_ResolveId("models/weapons/enfield.tik") == SOFIA_WEAPON_LEE_ENFIELD);
    assert(SofiaWeaponRegistry_ResolveId("weapons/enfield_lite.tik") == SOFIA_WEAPON_LEE_ENFIELD);
    assert(SofiaWeaponRegistry_ResolveId("models/weapons/Uk_W_L42A1.tik") == SOFIA_WEAPON_ENFIELD_SNIPER);
    assert(SofiaWeaponRegistry_ResolveId("Enfield Sniper") == SOFIA_WEAPON_ENFIELD_SNIPER);
    assert(SofiaWeaponRegistry_ResolveId("No. 4(T)") == SOFIA_WEAPON_ENFIELD_SNIPER);
    assert(SofiaWeaponRegistry_ResolveId("models/weapons/G43.tik") == SOFIA_WEAPON_G43);
    assert(SofiaWeaponRegistry_ResolveId("models/weapons/kar98.tik") == SOFIA_WEAPON_KAR98K);
    assert(SofiaWeaponRegistry_ResolveId("weapons/kar98_lite.tik") == SOFIA_WEAPON_KAR98K);
    assert(SofiaWeaponRegistry_ResolveId("models/weapons/kar98_mortar.tik") == SOFIA_WEAPON_KAR98K);
    assert(SofiaWeaponRegistry_ResolveId("models/weapons/KAR98sniper.tik") == SOFIA_WEAPON_KAR98K_SNIPER);
    assert(SofiaWeaponRegistry_ResolveId("KAR98 Sniper") == SOFIA_WEAPON_KAR98K_SNIPER);
    assert(SofiaWeaponRegistry_ResolveId("models/weapons/svt_rifle.tik") == SOFIA_WEAPON_SVT40);
    assert(SofiaWeaponRegistry_ResolveId("models/weapons/m1_garand.tik") == SOFIA_WEAPON_M1_GARAND);
    assert(SofiaWeaponRegistry_ResolveId("weapons/m1_garand_lite.tik") == SOFIA_WEAPON_M1_GARAND);
    assert(SofiaWeaponRegistry_ResolveId("models/weapons/springfield.tik") == SOFIA_WEAPON_SPRINGFIELD);
    assert(SofiaWeaponRegistry_ResolveId("models/weapons/Mosin_Nagant_Rifle.tik") == SOFIA_WEAPON_MOSIN);
    assert(SofiaWeaponRegistry_ResolveId("weapons/Mosin_Nagant_Rifle_lite.tik") == SOFIA_WEAPON_MOSIN);

    assert(SofiaWeaponRegistry_ResolveId("models/weapons/It_W_Breda.tik") == SOFIA_WEAPON_BREDA30);
    assert(SofiaWeaponRegistry_ResolveId("models/weapons/mp44.tik") == SOFIA_WEAPON_STG44);
    assert(SofiaWeaponRegistry_ResolveId("models/weapons/FG42.tik") == SOFIA_WEAPON_FG42);
    assert(SofiaWeaponRegistry_ResolveId("models/weapons/Uk_W_Vickers.tik") == SOFIA_WEAPON_VICKERS_BERTHIER);
    assert(SofiaWeaponRegistry_ResolveId("Bren") == SOFIA_WEAPON_VICKERS_BERTHIER);
    assert(SofiaWeaponRegistry_ResolveId("models/weapons/bar.tik") == SOFIA_WEAPON_BAR);
    assert(SofiaWeaponRegistry_ResolveId("models/weapons/shotgun.tik") == SOFIA_WEAPON_TRENCHGUN);

    assert(SofiaWeaponRegistry_ResolveId("models/statweapons/mg42_gun.tik") == SOFIA_WEAPON_MG42);
    assert(SofiaWeaponRegistry_ResolveId("weapons/mg42carryable.tik") == SOFIA_WEAPON_MG42);
    assert(SofiaWeaponRegistry_ResolveId("models/statweapons/It_W_Breda_gun.tik") == SOFIA_WEAPON_BREDA38);
    assert(SofiaWeaponRegistry_ResolveId("models/vehicles/jeep_30cal.tik") == SOFIA_WEAPON_M1919_30CAL);
    assert(SofiaWeaponRegistry_ResolveId("models/vehicles/t34_dtm.tik") == SOFIA_WEAPON_DTM);
    assert(SofiaWeaponRegistry_ResolveId("models/statweapons/P_aagun_cannon.tik") == SOFIA_WEAPON_FLAK_20MM);
    assert(SofiaWeaponRegistry_ResolveId("models/vehicles/PzB41_turret.tik") == SOFIA_WEAPON_PZB41);

    /* Smoke / utility exclusions */
    assert(SofiaWeaponRegistry_ResolveId("models/weapons/M18_smoke_grenade.tik") == SOFIA_WEAPON_NONE);
    assert(SofiaWeaponRegistry_ResolveId("Binoculars") == SOFIA_WEAPON_NONE);
    assert(SofiaWeaponRegistry_ResolveId("It_W_BombaBreda.tik") == SOFIA_WEAPON_NONE);

    /* Historical speed hierarchy */
    assert(SofiaBallistics_GetWeaponProfile(SOFIA_WEAPON_STEN).isSubsonic == 0);
    assert(SofiaBallistics_GetWeaponProfile(SOFIA_WEAPON_STEN).muzzleSpeed == 6400.0f);
    assert(SofiaBallistics_GetWeaponProfile(SOFIA_WEAPON_DELISLE).isSubsonic == 1);
    assert(SofiaBallistics_GetWeaponProfile(SOFIA_WEAPON_DELISLE).muzzleSpeed == 4400.0f);
    assert(SofiaBallistics_GetWeaponProfile(SOFIA_WEAPON_SPRINGFIELD).muzzleSpeed >
           SofiaBallistics_GetWeaponProfile(SOFIA_WEAPON_CARCANO).muzzleSpeed);
    assert(SofiaBallistics_GetWeaponProfile(SOFIA_WEAPON_NONE).isBallistic == 1);
}

static void test_trajectory_bloom_penetration(void)
{
    sofiaBallisticProfile_t garand = SofiaBallistics_GetWeaponProfile(SOFIA_WEAPON_M1_GARAND);
    sofiaBallisticProfile_t colt   = SofiaBallistics_GetWeaponProfile(SOFIA_WEAPON_COLT45);

    /* Trajectory step & drag */
    float pos[3] = {0.0f, 0.0f, 0.0f};
    float vel[3] = {garand.muzzleSpeed, 0.0f, 0.0f};
    float nextPos[3];
    SofiaBallistics_Step(pos, vel, 0.02f, 512.0f, garand.gravityScale, garand.dragCoeff, nextPos);
    assert(nextPos[0] > 0.0f && nextPos[2] < 0.0f);
    assert(vel[0] < garand.muzzleSpeed);

    /* Zeroing offset */
    assert(SofiaBallistics_CalcZeroOffsetZ(garand.muzzleSpeed, 512.0f, garand.gravityScale, garand.zeroDist) > 0.0f);

    /* Damage falloff */
    assert(SofiaBallistics_DamageScale(garand.muzzleSpeed * 0.5f, garand.muzzleSpeed, garand.minDamageRatio) >=
           garand.minDamageRatio);

    /* Dynamic bloom ordering */
    {
        float sZoom = SofiaBallistics_ComputeSpreadRad(&garand, 0.0f, 0.0f, 0, 1, 0, 0);
        float sCrch = SofiaBallistics_ComputeSpreadRad(&garand, 0.0f, 0.0f, 1, 0, 0, 0);
        float sStnd = SofiaBallistics_ComputeSpreadRad(&garand, 0.0f, 0.0f, 0, 0, 0, 0);
        float sRun  = SofiaBallistics_ComputeSpreadRad(&garand, 0.0f, 250.0f, 0, 0, 0, 0);
        float sAir  = SofiaBallistics_ComputeSpreadRad(&garand, 0.0f, 250.0f, 0, 0, 1, 0);
        assert(sZoom < sCrch && sCrch < sStnd && sStnd < sRun && sRun < sAir);

        float b = SofiaBallistics_AddBloom(0.0f, garand.bloomPerShot);
        assert(b > 0.0f);
        assert(SofiaBallistics_DecayBloom(b, garand.bloomRecoveryRate, 0.5f) < b);
    }

    /* Penetration & ricochet */
    {
        float md, sm, dm;
        assert(SofiaBallistics_EvalPenetration(SURF_WOOD, garand.penetrationPower, 12000.0f, &md, &sm, &dm) == 1);
        assert(SofiaBallistics_EvalPenetration(SURF_WOOD, colt.penetrationPower, 4000.0f, &md, &sm, &dm) == 0);
        assert(SofiaBallistics_EvalPenetration(SURF_ROCK, garand.penetrationPower, 12000.0f, &md, &sm, &dm) == 0);

        float d[3]    = {0.98f, 0.0f, -0.199f}; /* ~11.5 deg grazing */
        float n[3]    = {0.0f, 0.0f, 1.0f};
        float refl[3], ns;
        assert(SofiaBallistics_EvalRicochet(d, n, SURF_METAL, 10000.0f, refl, &ns) == 1);
        assert(refl[2] > 0.0f && ns < 10000.0f);
    }
}

static void test_shootable_trigger_passthrough(void)
{
    const float impact[3] = {10.0f, 20.0f, 30.0f};
    const float velocity[3] = {300.0f, 400.0f, 0.0f};
    const float stationary[3] = {0.0f, 0.0f, 0.0f};
    float next[3] = {0.0f, 0.0f, 0.0f};

    assert(SofiaBallistics_ContinuePastShootableTrigger(
        CONTENTS_CLAYPIDGEON, impact, velocity, next));
    assert(fabsf(next[0] - 12.4f) < 1e-5f);
    assert(fabsf(next[1] - 23.2f) < 1e-5f);
    assert(fabsf(next[2] - 30.0f) < 1e-5f);
    assert(!SofiaBallistics_ContinuePastShootableTrigger(1, impact, velocity, next));
    assert(!SofiaBallistics_ContinuePastShootableTrigger(
        CONTENTS_CLAYPIDGEON, impact, stationary, next));

    /* Thin-surface passthrough (glass, foliage, water, claypidgeon) */
    assert(SofiaBallistics_ContinuePastThinHit(0, SURF_GLASS, impact, velocity, next));
    assert(fabsf(next[0] - 12.4f) < 1e-5f);
    assert(SofiaBallistics_ContinuePastThinHit(CONTENTS_WATER, 0, impact, velocity, next));
    assert(!SofiaBallistics_ContinuePastThinHit(1, SURF_ROCK, impact, velocity, next));
}

static void test_distance_falloff_and_bridge_sniping(void)
{
    sofiaBallisticProfile_t springfield = SofiaBallistics_GetWeaponProfile(SOFIA_WEAPON_SPRINGFIELD);
    sofiaBallisticProfile_t kar98s      = SofiaBallistics_GetWeaponProfile(SOFIA_WEAPON_KAR98K_SNIPER);
    sofiaBallisticProfile_t enfields    = SofiaBallistics_GetWeaponProfile(SOFIA_WEAPON_ENFIELD_SNIPER);
    sofiaBallisticProfile_t g43         = SofiaBallistics_GetWeaponProfile(SOFIA_WEAPON_G43);
    sofiaBallisticProfile_t svt40       = SofiaBallistics_GetWeaponProfile(SOFIA_WEAPON_SVT40);
    sofiaBallisticProfile_t garand      = SofiaBallistics_GetWeaponProfile(SOFIA_WEAPON_M1_GARAND);
    sofiaBallisticProfile_t bar         = SofiaBallistics_GetWeaponProfile(SOFIA_WEAPON_BAR);
    sofiaBallisticProfile_t thompson    = SofiaBallistics_GetWeaponProfile(SOFIA_WEAPON_THOMPSON);
    sofiaBallisticProfile_t silenced    = SofiaBallistics_GetWeaponProfile(SOFIA_WEAPON_HISTANDARD_HDM);
    sofiaBallisticProfile_t shotgun     = SofiaBallistics_GetWeaponProfile(SOFIA_WEAPON_TRENCHGUN);
    sofiaBallisticProfile_t mg42        = SofiaBallistics_GetWeaponProfile(SOFIA_WEAPON_MG42);
    sofiaBallisticProfile_t fallback    = SofiaBallistics_GetWeaponProfile(SOFIA_WEAPON_NONE);

    /* Close (500u): 100% damage across all classes */
    assert(SofiaBallistics_DistanceDamageScale(500.0f, springfield.falloffStartDist, springfield.falloffEndDist, springfield.minDamageRatio) == 1.0f);
    assert(SofiaBallistics_DistanceDamageScale(500.0f, garand.falloffStartDist, garand.falloffEndDist, garand.minDamageRatio) == 1.0f);
    assert(SofiaBallistics_DistanceDamageScale(500.0f, bar.falloffStartDist, bar.falloffEndDist, bar.minDamageRatio) == 1.0f);
    assert(SofiaBallistics_DistanceDamageScale(500.0f, thompson.falloffStartDist, thompson.falloffEndDist, thompson.minDamageRatio) == 1.0f);
    assert(SofiaBallistics_DistanceDamageScale(500.0f, silenced.falloffStartDist, silenced.falloffEndDist, silenced.minDamageRatio) == 1.0f);
    assert(SofiaBallistics_DistanceDamageScale(500.0f, shotgun.falloffStartDist, shotgun.falloffEndDist, shotgun.minDamageRatio) == 1.0f);

    /* Mid (1500u), Long (3000u), Extreme Sniper (4500u, 6000u) */
    assert(SofiaBallistics_DistanceDamageScale(1500.0f, bar.falloffStartDist, bar.falloffEndDist, bar.minDamageRatio) == 1.0f);
    assert(SofiaBallistics_DistanceDamageScale(3000.0f, garand.falloffStartDist, garand.falloffEndDist, garand.minDamageRatio) == 1.0f);
    assert(SofiaBallistics_DistanceDamageScale(3000.0f, mg42.falloffStartDist, mg42.falloffEndDist, mg42.minDamageRatio) == 1.0f);
    assert(SofiaBallistics_DistanceDamageScale(4500.0f, springfield.falloffStartDist, springfield.falloffEndDist, springfield.minDamageRatio) == 1.0f);
    assert(SofiaBallistics_DistanceDamageScale(4500.0f, kar98s.falloffStartDist, kar98s.falloffEndDist, kar98s.minDamageRatio) == 1.0f);
    assert(SofiaBallistics_DistanceDamageScale(4500.0f, enfields.falloffStartDist, enfields.falloffEndDist, enfields.minDamageRatio) == 1.0f);
    assert(SofiaBallistics_DistanceDamageScale(6000.0f, springfield.falloffStartDist, springfield.falloffEndDist, springfield.minDamageRatio) >= 0.90f);
    assert(SofiaBallistics_DistanceDamageScale(4000.0f, g43.falloffStartDist, g43.falloffEndDist, g43.minDamageRatio) == 1.0f);
    assert(SofiaBallistics_DistanceDamageScale(4200.0f, svt40.falloffStartDist, svt40.falloffEndDist, svt40.minDamageRatio) == 1.0f);

    /* Minimum floors */
    assert(thompson.minDamageRatio >= 0.50f);
    assert(silenced.minDamageRatio >= 0.50f);
    assert(bar.minDamageRatio >= 0.70f);
    assert(garand.minDamageRatio >= 0.80f);
    assert(springfield.minDamageRatio >= 0.88f);
    assert(fallback.falloffStartDist >= 2500.0f && fallback.minDamageRatio >= 0.75f);

    /* Simulated Springfield flight across The Bridge (4000u - 6000u) at sv_gravity = 800 */
    {
        float pos[3] = {0.0f, 0.0f, 0.0f};
        float zeroZ  = SofiaBallistics_CalcZeroOffsetZ(springfield.muzzleSpeed, 800.0f, springfield.gravityScale, springfield.zeroDist);
        float dirZ   = zeroZ / springfield.zeroDist;
        float norm   = sqrtf(1.0f + dirZ * dirZ);
        float vel[3] = {springfield.muzzleSpeed / norm, 0.0f, springfield.muzzleSpeed * (dirZ / norm)};
        float nextPos[3];
        float t = 0.0f;
        float zAt5000 = 0.0f;
        int   passed6000 = 0;

        while (t < springfield.maxLifeSec) {
            SofiaBallistics_Step(pos, vel, 0.02f, 800.0f, springfield.gravityScale, springfield.dragCoeff, nextPos);
            pos[0] = nextPos[0];
            pos[1] = nextPos[1];
            pos[2] = nextPos[2];
            t += 0.02f;
            if (pos[0] >= 5000.0f && zAt5000 == 0.0f) {
                zAt5000 = pos[2];
            }
            if (pos[0] >= 6000.0f) {
                passed6000 = 1;
                break;
            }
        }
        assert(passed6000 == 1);
        assert(fabsf(zAt5000) < 12.0f);
    }

    /* Penetration: glass & grill retain high damage */
    {
        float md, sm, dm;
        assert(SofiaBallistics_EvalPenetration(SURF_GLASS, springfield.penetrationPower, 18000.0f, &md, &sm, &dm) == 1);
        assert(dm >= 0.95f && sm >= 0.95f);
        assert(SofiaBallistics_EvalPenetration(SURF_GRILL, springfield.penetrationPower, 18000.0f, &md, &sm, &dm) == 1);
        assert(dm >= 0.88f && sm >= 0.90f);
    }
}

int main(void)
{
    test_weapon_registry_and_profiles();
    test_trajectory_bloom_penetration();
    test_shootable_trigger_passthrough();
    test_distance_falloff_and_bridge_sniping();
    printf("test_sofia_ballistics: all tests passed!\n");
    return 0;
}
