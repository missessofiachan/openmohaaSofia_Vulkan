#include "sofia_ai_tactics.h"
#include "../qcommon/sofia_weapon_registry.h"

#include <cmath>
#include <cctype>

namespace {

bool ContainsInsensitive(const char* text, const char* needle) {
    if (text == nullptr || needle == nullptr || *needle == '\0') return false;
    for (const char* start = text; *start; ++start) {
        const char* a = start;
        const char* b = needle;
        while (*a && *b &&
               std::tolower(static_cast<unsigned char>(*a)) ==
                   std::tolower(static_cast<unsigned char>(*b))) {
            ++a;
            ++b;
        }
        if (*b == '\0') return true;
    }
    return false;
}

}

SofiaWeaponArchetype SofiaAiTactics::ArchetypeFromWeaponName(const char* weaponName) {
    if (weaponName == nullptr) return SofiaWeaponArchetype::Pistol;

    switch (SofiaWeaponRegistry_ResolveId(weaponName)) {
        case SOFIA_WEAPON_SPRINGFIELD:
        case SOFIA_WEAPON_KAR98K_SNIPER:
        case SOFIA_WEAPON_ENFIELD_SNIPER:
            return SofiaWeaponArchetype::Sniper;
        case SOFIA_WEAPON_M1_GARAND:
        case SOFIA_WEAPON_G43:
        case SOFIA_WEAPON_SVT40:
            return SofiaWeaponArchetype::SemiRifle;
        case SOFIA_WEAPON_KAR98K:
        case SOFIA_WEAPON_LEE_ENFIELD:
        case SOFIA_WEAPON_MOSIN:
        case SOFIA_WEAPON_CARCANO:
        case SOFIA_WEAPON_DELISLE:
            return SofiaWeaponArchetype::BoltRifle;
        case SOFIA_WEAPON_THOMPSON:
        case SOFIA_WEAPON_STEN:
        case SOFIA_WEAPON_MP40:
        case SOFIA_WEAPON_MOSCHETTO:
        case SOFIA_WEAPON_PPSH41:
            return SofiaWeaponArchetype::SMG;
        case SOFIA_WEAPON_BAR:
        case SOFIA_WEAPON_STG44:
        case SOFIA_WEAPON_FG42:
        case SOFIA_WEAPON_VICKERS_BERTHIER:
        case SOFIA_WEAPON_BREDA30:
        case SOFIA_WEAPON_MG42:
        case SOFIA_WEAPON_BREDA38:
        case SOFIA_WEAPON_M1919_30CAL:
        case SOFIA_WEAPON_DTM:
        case SOFIA_WEAPON_FLAK_20MM:
        case SOFIA_WEAPON_PZB41:
            return SofiaWeaponArchetype::AssaultLMG;
        case SOFIA_WEAPON_TRENCHGUN:
            return SofiaWeaponArchetype::Shotgun;
        case SOFIA_WEAPON_WEBLEY:
        case SOFIA_WEAPON_COLT45:
        case SOFIA_WEAPON_NAGANT_REVOLVER:
        case SOFIA_WEAPON_BERETTA_M1934:
        case SOFIA_WEAPON_HISTANDARD_HDM:
        case SOFIA_WEAPON_WALTHER_P38:
            return SofiaWeaponArchetype::Pistol;
        case SOFIA_WEAPON_NONE:
        default:
            break;
    }

    if (ContainsInsensitive(weaponName, "bazooka") ||
        ContainsInsensitive(weaponName, "panzerschreck") ||
        ContainsInsensitive(weaponName, "piat") ||
        ContainsInsensitive(weaponName, "rocket"))
        return SofiaWeaponArchetype::RocketAT;
    if (ContainsInsensitive(weaponName, "grenade"))
        return SofiaWeaponArchetype::Grenade;
    if (ContainsInsensitive(weaponName, "sniper"))
        return SofiaWeaponArchetype::Sniper;
    if (ContainsInsensitive(weaponName, "bolt"))
        return SofiaWeaponArchetype::BoltRifle;
    if (ContainsInsensitive(weaponName, "semi") ||
        ContainsInsensitive(weaponName, "rifle"))
        return SofiaWeaponArchetype::SemiRifle;
    if (ContainsInsensitive(weaponName, "smg"))
        return SofiaWeaponArchetype::SMG;
    if (ContainsInsensitive(weaponName, "lmg"))
        return SofiaWeaponArchetype::AssaultLMG;
    if (ContainsInsensitive(weaponName, "shotgun"))
        return SofiaWeaponArchetype::Shotgun;
    return SofiaWeaponArchetype::Pistol;
}

float SofiaAiTactics::PreferredDistance(SofiaWeaponArchetype weapon) {
    switch (weapon) {
        case SofiaWeaponArchetype::BoltRifle:
        case SofiaWeaponArchetype::Sniper:
            return 1200.0f;
        case SofiaWeaponArchetype::SMG:
        case SofiaWeaponArchetype::Shotgun:
            return 350.0f;
        case SofiaWeaponArchetype::AssaultLMG:
        case SofiaWeaponArchetype::SemiRifle:
            return 750.0f;
        case SofiaWeaponArchetype::RocketAT:
            return 850.0f;
        case SofiaWeaponArchetype::Grenade:
            return 550.0f;
        case SofiaWeaponArchetype::Pistol:
        default:
            return 300.0f;
    }
}

SofiaTacticsOutput SofiaAiTactics::EvaluateCombatTactics(const SofiaTacticsInput& in) {
    SofiaTacticsOutput out;
    if (in.reloading || in.ammoFraction <= 0.0f) {
        out.action = SofiaTacticAction::FallBackReload;
        out.burstSeconds = 0.0f;
        return out;
    }

    switch (in.weapon) {
        case SofiaWeaponArchetype::BoltRifle:
        case SofiaWeaponArchetype::Sniper:
            out.idealMinRange = 600.0f;
            out.idealMaxRange = 2400.0f;
            out.burstSeconds = 1.2f;
            out.action = (in.targetDistance < out.idealMinRange)
                ? SofiaTacticAction::AdvanceToRange
                : SofiaTacticAction::HoldAndCrouch;
            break;
        case SofiaWeaponArchetype::SMG:
        case SofiaWeaponArchetype::Shotgun:
            out.idealMinRange = 80.0f;
            out.idealMaxRange = 900.0f;
            out.burstSeconds = 0.35f;
            out.action = SofiaTacticAction::StrafeWeave;
            if (in.targetDistance > out.idealMaxRange)
                out.action = SofiaTacticAction::AdvanceToRange;
            break;
        case SofiaWeaponArchetype::AssaultLMG:
            out.idealMinRange = 300.0f;
            out.idealMaxRange = 1800.0f;
            out.burstSeconds = 0.8f;
            out.action = SofiaTacticAction::HoldAndCrouch;
            break;
        case SofiaWeaponArchetype::RocketAT:
            out.idealMinRange = 250.0f;
            out.idealMaxRange = 2200.0f;
            out.burstSeconds = 2.5f;
            out.action = (in.targetDistance < out.idealMinRange)
                ? SofiaTacticAction::FallBackReload
                : SofiaTacticAction::HoldAndCrouch;
            break;
        case SofiaWeaponArchetype::Pistol:
            out.idealMinRange = 40.0f;
            out.idealMaxRange = 700.0f;
            out.burstSeconds = 0.45f;
            out.action = SofiaTacticAction::StrafeWeave;
            break;
        case SofiaWeaponArchetype::Grenade:
            out.idealMinRange = 300.0f;
            out.idealMaxRange = 1400.0f;
            out.burstSeconds = 0.5f;
            out.action = SofiaTacticAction::PeekCorner;
            break;
        default:
            out.idealMinRange = 300.0f;
            out.idealMaxRange = 1800.0f;
            out.burstSeconds = 0.6f;
            out.action = SofiaTacticAction::HoldAndCrouch;
            break;
    }
    return out;
}

SofiaTacticAction SofiaAiTactics::CheckRocketClearance(float targetDistance,
                                                       float forwardClearance) {
    if (!std::isfinite(targetDistance) || !std::isfinite(forwardClearance) ||
        targetDistance < 250.0f || forwardClearance < targetDistance) {
        return SofiaTacticAction::HoldFireAndSidestep;
    }
    return SofiaTacticAction::HoldAndCrouch;
}

SofiaTacticAction SofiaAiTactics::CheckFriendlyFire(const float muzzle[3],
                                                    const float target[3],
                                                    const float allyPos[3],
                                                    float allyRadius) {
    if (muzzle == nullptr || target == nullptr || allyPos == nullptr ||
        !std::isfinite(allyRadius) || allyRadius <= 0.0f) {
        return SofiaTacticAction::HoldAndCrouch;
    }
    float tx = target[0] - muzzle[0];
    float ty = target[1] - muzzle[1];
    float tz = target[2] - muzzle[2];
    float lenSq = tx * tx + ty * ty + tz * tz;
    if (lenSq < 1e-6f) return SofiaTacticAction::HoldAndCrouch;
    float ax = allyPos[0] - muzzle[0];
    float ay = allyPos[1] - muzzle[1];
    float az = allyPos[2] - muzzle[2];
    float t = (ax * tx + ay * ty + az * tz) / lenSq;
    if (t < 0.0f) t = 0.0f;
    if (t > 1.0f) t = 1.0f;
    float cx = muzzle[0] + tx * t - allyPos[0];
    float cy = muzzle[1] + ty * t - allyPos[1];
    float cz = muzzle[2] + tz * t - allyPos[2];
    float distSq = cx * cx + cy * cy + cz * cz;
    if (distSq < allyRadius * allyRadius) {
        return SofiaTacticAction::HoldFireAndSidestep;
    }
    return SofiaTacticAction::HoldAndCrouch;
}
