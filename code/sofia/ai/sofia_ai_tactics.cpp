#include "sofia_ai_tactics.h"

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
    if (ContainsInsensitive(weaponName, "bazooka") ||
        ContainsInsensitive(weaponName, "panzerschreck") ||
        ContainsInsensitive(weaponName, "piat") ||
        ContainsInsensitive(weaponName, "rocket"))
        return SofiaWeaponArchetype::RocketAT;
    if (ContainsInsensitive(weaponName, "kar98") ||
        ContainsInsensitive(weaponName, "springfield") ||
        ContainsInsensitive(weaponName, "enfield") ||
        ContainsInsensitive(weaponName, "mosin") ||
        ContainsInsensitive(weaponName, "bolt"))
        return SofiaWeaponArchetype::BoltRifle;
    if (ContainsInsensitive(weaponName, "garand") ||
        ContainsInsensitive(weaponName, "g43") ||
        ContainsInsensitive(weaponName, "svt") ||
    ContainsInsensitive(weaponName, "semi") ||
    ContainsInsensitive(weaponName, "rifle"))
        return SofiaWeaponArchetype::SemiRifle;
    if (ContainsInsensitive(weaponName, "thompson") ||
        ContainsInsensitive(weaponName, "mp40") ||
        ContainsInsensitive(weaponName, "sten") ||
        ContainsInsensitive(weaponName, "ppsh") ||
        ContainsInsensitive(weaponName, "smg"))
        return SofiaWeaponArchetype::SMG;
    if (ContainsInsensitive(weaponName, "bar") ||
        ContainsInsensitive(weaponName, "stg44") ||
        ContainsInsensitive(weaponName, "fg42") ||
        ContainsInsensitive(weaponName, "bren") ||
        ContainsInsensitive(weaponName, "lmg"))
        return SofiaWeaponArchetype::AssaultLMG;
    if (ContainsInsensitive(weaponName, "shotgun"))
        return SofiaWeaponArchetype::Shotgun;
    if (ContainsInsensitive(weaponName, "sniper"))
        return SofiaWeaponArchetype::Sniper;
    if (ContainsInsensitive(weaponName, "grenade"))
        return SofiaWeaponArchetype::Grenade;
    return SofiaWeaponArchetype::Pistol;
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
