// Sofia AI Aim System Implementation
// Handles aim request arbitration, angle computation, micro-sway, and smooth angle slewing.
#include "sofia_ai_aim.h"
#include "g_sofia_ai_math.h"

#include <climits>
#include <cmath>

namespace {

constexpr float kRadToDeg        = 57.295779513082320876f;
constexpr float kMinPitch        = -89.0f;
constexpr float kMaxPitch        =  89.0f;
constexpr float kDefaultTurnRate = 360.0f;
constexpr float kMaxSwayDeg      =  15.0f;

float ClampFloat(float v, float lo, float hi) {
    if (v < lo) return lo;
    if (v > hi) return hi;
    return v;
}

bool IsFiniteVec3(const float v[3]) {
    return std::isfinite(v[0]) && std::isfinite(v[1]) && std::isfinite(v[2]);
}

} // namespace

SofiaAiAim::SofiaAiAim() {
    Reset();
}

void SofiaAiAim::Reset() {
    for (int i = 0; i < kMaxSlots; ++i) {
        m_slots[i] = AimRequest();
        m_slots[i].priority = static_cast<AimPriority>(i);
    }
    m_trackInit = false;
    m_trackPos[0] = m_trackPos[1] = m_trackPos[2] = 0.0f;
    m_trackVel[0] = m_trackVel[1] = m_trackVel[2] = 0.0f;
    m_burstTightness = 0.0f;
}

bool SofiaAiAim::Submit(AimPriority prio,
                        const float pos[3],
                        int nowMs,
                        int durationMs,
                        float maxTurnDegPerSec,
                        float swayAmpDeg) {
    const int idx = static_cast<int>(prio);
    if (idx < 0 || idx >= kMaxSlots || pos == nullptr) {
        return false;
    }
    if (durationMs <= 0 || !IsFiniteVec3(pos)) {
        return false;
    }

    float turnRate = maxTurnDegPerSec;
    if (!std::isfinite(turnRate) || turnRate <= 0.0f) {
        turnRate = kDefaultTurnRate;
    }

    float sway = swayAmpDeg;
    if (!std::isfinite(sway) || sway < 0.0f) {
        sway = 0.0f;
    } else if (sway > kMaxSwayDeg) {
        sway = kMaxSwayDeg;
    }

    const int expireMs = (durationMs > INT_MAX - nowMs) ? INT_MAX : (nowMs + durationMs);

    AimRequest& slot = m_slots[idx];
    slot.priority         = prio;
    slot.targetPos[0]     = pos[0];
    slot.targetPos[1]     = pos[1];
    slot.targetPos[2]     = pos[2];
    slot.submitTimeMs     = nowMs;
    slot.expireTimeMs     = expireMs;
    slot.maxTurnDegPerSec = turnRate;
    slot.swayAmpDeg       = sway;
    slot.active           = true;
    return true;
}

void SofiaAiAim::Clear(AimPriority prio) {
    const int idx = static_cast<int>(prio);
    if (idx < 0 || idx >= kMaxSlots) {
        return;
    }
    m_slots[idx].active = false;
}

void SofiaAiAim::ClearBelow(AimPriority minPrio) {
    const int limit = static_cast<int>(minPrio);
    for (int i = 0; i < kMaxSlots && i < limit; ++i) {
        m_slots[i].active = false;
    }
}

bool SofiaAiAim::Resolve(int nowMs,
                         float outTarget[3],
                         float& outMaxTurnDegPerSec,
                         AimPriority* outPriority,
                         float* outSwayAmpDeg) const {
    if (outTarget == nullptr) {
        return false;
    }

    for (int i = kMaxSlots - 1; i >= 0; --i) {
        const AimRequest& slot = m_slots[i];
        if (!slot.active) {
            continue;
        }
        if (nowMs < slot.submitTimeMs || nowMs >= slot.expireTimeMs) {
            continue;
        }

        outTarget[0]        = slot.targetPos[0];
        outTarget[1]        = slot.targetPos[1];
        outTarget[2]        = slot.targetPos[2];
        outMaxTurnDegPerSec = slot.maxTurnDegPerSec;
        if (outPriority != nullptr) {
            *outPriority = slot.priority;
        }
        if (outSwayAmpDeg != nullptr) {
            *outSwayAmpDeg = slot.swayAmpDeg;
        }
        return true;
    }

    return false;
}

AimPriority SofiaAiAim::ActivePriority(int nowMs) const {
    for (int i = kMaxSlots - 1; i >= 0; --i) {
        const AimRequest& slot = m_slots[i];
        if (slot.active && nowMs >= slot.submitTimeMs && nowMs < slot.expireTimeMs) {
            return slot.priority;
        }
    }
    return AimPriority::Idle;
}

const char* SofiaAiAim::PriorityName(AimPriority prio) const {
    switch (prio) {
        case AimPriority::Idle:       return "Idle";
        case AimPriority::LookAround: return "LookAround";
        case AimPriority::FollowPath: return "FollowPath";
        case AimPriority::SoundCheck: return "SoundCheck";
        case AimPriority::HoldCorner: return "HoldCorner";
        case AimPriority::Combat:     return "Combat";
        case AimPriority::Critical:   return "Critical";
        case AimPriority::Scripted:   return "Scripted";
        default:                      return "Unknown";
    }
}

float SofiaAiAim::NormalizeAngle180(float deg) {
    if (!std::isfinite(deg)) {
        return 0.0f;
    }
    deg = std::fmod(deg, 360.0f);
    if (deg > 180.0f) {
        deg -= 360.0f;
    } else if (deg < -180.0f) {
        deg += 360.0f;
    }
    return deg;
}

void SofiaAiAim::ComputeLookAngles(const float eyePos[3],
                                   const float targetPos[3],
                                   float outAngles[3]) {
    if (eyePos == nullptr || targetPos == nullptr || outAngles == nullptr) {
        return;
    }

    const float dx = targetPos[0] - eyePos[0];
    const float dy = targetPos[1] - eyePos[1];
    const float dz = targetPos[2] - eyePos[2];

    const float horizSq = dx * dx + dy * dy;
    if (horizSq < 1e-8f && std::fabs(dz) < 1e-4f) {
        outAngles[0] = 0.0f;
        outAngles[1] = 0.0f;
        outAngles[2] = 0.0f;
        return;
    }

    const float horiz = std::sqrt(horizSq);
    const float pitch = ClampFloat(-std::atan2(dz, horiz) * kRadToDeg, kMinPitch, kMaxPitch);
    const float yaw   = (horizSq < 1e-8f) ? 0.0f : (std::atan2(dy, dx) * kRadToDeg);

    outAngles[0] = pitch;
    outAngles[1] = NormalizeAngle180(yaw);
    outAngles[2] = 0.0f;
}

void SofiaAiAim::ComputeLeadPosition(const float shooterPos[3],
                                     const float targetPos[3],
                                     const float targetVel[3],
                                     float projectileSpeed,
                                     float maxLeadSec,
                                     float outLeadPos[3]) {
    if (shooterPos == nullptr || targetPos == nullptr || outLeadPos == nullptr) {
        return;
    }

    outLeadPos[0] = targetPos[0];
    outLeadPos[1] = targetPos[1];
    outLeadPos[2] = targetPos[2];

    if (targetVel == nullptr ||
        !IsFiniteVec3(shooterPos) || !IsFiniteVec3(targetPos) || !IsFiniteVec3(targetVel) ||
        !std::isfinite(projectileSpeed) || projectileSpeed <= 1e-3f ||
        !std::isfinite(maxLeadSec) || maxLeadSec <= 0.0f) {
        return;
    }

    const float rx = targetPos[0] - shooterPos[0];
    const float ry = targetPos[1] - shooterPos[1];
    const float rz = targetPos[2] - shooterPos[2];

    const float vx = targetVel[0];
    const float vy = targetVel[1];
    const float vz = targetVel[2];

    const float rDotR = rx * rx + ry * ry + rz * rz;
    if (rDotR < 1e-6f) {
        return;
    }

    const float vDotV = vx * vx + vy * vy + vz * vz;
    const float rDotV = rx * vx + ry * vy + rz * vz;
    const float sSq   = projectileSpeed * projectileSpeed;

    const float a = vDotV - sSq;
    const float b = 2.0f * rDotV;
    const float c = rDotR;

    float t = std::sqrt(rDotR) / projectileSpeed;

    if (std::fabs(a) < 1e-4f) {
        if (b < -1e-4f) {
            t = -c / b;
        }
    } else {
        const float disc = b * b - 4.0f * a * c;
        if (disc >= 0.0f) {
            const float sqrtDisc = std::sqrt(disc);
            const float inv2a = 0.5f / a;
            const float t1 = (-b - sqrtDisc) * inv2a;
            const float t2 = (-b + sqrtDisc) * inv2a;

            if (t1 > 0.0f && t2 > 0.0f) {
                t = (t1 < t2) ? t1 : t2;
            } else if (t1 > 0.0f) {
                t = t1;
            } else if (t2 > 0.0f) {
                t = t2;
            }
        }
    }

    t = ClampFloat(t, 0.0f, maxLeadSec);
    outLeadPos[0] = targetPos[0] + vx * t;
    outLeadPos[1] = targetPos[1] + vy * t;
    outLeadPos[2] = targetPos[2] + vz * t;
}

void SofiaAiAim::ComputeBallisticAimPoint(const float shooterPos[3],
                                          const float targetPos[3],
                                          const float targetVel[3],
                                          float projectileSpeed,
                                          float gravity,
                                          float maxLeadSec,
                                          float outAimPos[3]) {
    if (outAimPos == nullptr) {
        return;
    }
    if (shooterPos == nullptr || targetPos == nullptr) {
        if (targetPos != nullptr) {
            outAimPos[0] = targetPos[0];
            outAimPos[1] = targetPos[1];
            outAimPos[2] = targetPos[2];
        }
        return;
    }

    outAimPos[0] = targetPos[0];
    outAimPos[1] = targetPos[1];
    outAimPos[2] = targetPos[2];

    if (!IsFiniteVec3(shooterPos) || !IsFiniteVec3(targetPos) ||
        !std::isfinite(projectileSpeed) || projectileSpeed <= 0.0f) {
        return;
    }

    ComputeLeadPosition(shooterPos, targetPos, targetVel, projectileSpeed,
                        maxLeadSec, outAimPos);

    if (!std::isfinite(gravity) || gravity == 0.0f) {
        return;
    }

    const float dx = outAimPos[0] - shooterPos[0];
    const float dy = outAimPos[1] - shooterPos[1];
    const float dz = outAimPos[2] - shooterPos[2];
    const float distance = std::sqrt(dx * dx + dy * dy + dz * dz);
    float flightTime = distance / projectileSpeed;
    flightTime = ClampFloat(flightTime, 0.0f, maxLeadSec);
    outAimPos[2] += 0.5f * gravity * flightTime * flightTime;
    if (!std::isfinite(outAimPos[2])) {
        outAimPos[2] = targetPos[2];
    }
}

void SofiaAiAim::ApplyMicroSway(const float baseAngles[3],
                                int nowMs,
                                int entitySeed,
                                float swayAmpDeg,
                                float outAngles[3]) {
    if (baseAngles == nullptr || outAngles == nullptr) {
        return;
    }

    const float basePitch = ClampFloat(NormalizeAngle180(baseAngles[0]), kMinPitch, kMaxPitch);
    const float baseYaw   = NormalizeAngle180(baseAngles[1]);

    if (!std::isfinite(swayAmpDeg) || swayAmpDeg <= 0.0f) {
        outAngles[0] = basePitch;
        outAngles[1] = baseYaw;
        outAngles[2] = 0.0f;
        return;
    }

    const float amp   = ClampFloat(swayAmpDeg, 0.0f, kMaxSwayDeg);
    const float tSec  = static_cast<float>(nowMs) * 0.001f;
    const float phase = static_cast<float>(entitySeed & 0xFF) * 0.137f;

    const float pitchOff = std::sin(tSec * 2.1f + phase) * (amp * 0.65f);
    const float yawOff   = std::cos(tSec * 1.7f + phase * 1.3f) * amp;

    outAngles[0] = ClampFloat(basePitch + pitchOff, kMinPitch, kMaxPitch);
    outAngles[1] = NormalizeAngle180(baseYaw + yawOff);
    outAngles[2] = 0.0f;
}

void SofiaAiAim::SlewAngles(const float currentAngles[3],
                            const float desiredAngles[3],
                            float maxTurnDegPerSec,
                            float dtSec,
                            float outAngles[3]) {
    if (currentAngles == nullptr || desiredAngles == nullptr || outAngles == nullptr) {
        return;
    }

    const float curPitch = ClampFloat(NormalizeAngle180(currentAngles[0]), kMinPitch, kMaxPitch);
    const float curYaw   = NormalizeAngle180(currentAngles[1]);

    if (!std::isfinite(maxTurnDegPerSec) || !std::isfinite(dtSec) ||
        maxTurnDegPerSec <= 0.0f || dtSec <= 0.0f) {
        outAngles[0] = curPitch;
        outAngles[1] = curYaw;
        outAngles[2] = 0.0f;
        return;
    }

    const float desPitch = ClampFloat(NormalizeAngle180(desiredAngles[0]), kMinPitch, kMaxPitch);
    const float desYaw   = NormalizeAngle180(desiredAngles[1]);

    const float maxStep    = maxTurnDegPerSec * dtSec;
    const float pitchDelta = desPitch - curPitch;
    const float yawDelta   = NormalizeAngle180(desYaw - curYaw);

    const float pitchStep = ClampFloat(pitchDelta, -maxStep, maxStep);
    const float yawStep   = ClampFloat(yawDelta,   -maxStep, maxStep);

    outAngles[0] = ClampFloat(curPitch + pitchStep, kMinPitch, kMaxPitch);
    outAngles[1] = NormalizeAngle180(curYaw + yawStep);
    outAngles[2] = 0.0f;
}

float SofiaAiAim::AngularErrorDeg(const float anglesA[3],
                                  const float anglesB[3]) {
    if (anglesA == nullptr || anglesB == nullptr) {
        return 0.0f;
    }
    const float dp = NormalizeAngle180(anglesB[0] - anglesA[0]);
    const float dy = NormalizeAngle180(anglesB[1] - anglesA[1]);
    return std::sqrt(dp * dp + dy * dy);
}

void SofiaAiAim::StepSmoothTarget(const float target[3], float dtSec, float outPos[3]) {
    if (target == nullptr || outPos == nullptr) {
        return;
    }
    if (!m_trackInit) {
        m_trackPos[0] = target[0];
        m_trackPos[1] = target[1];
        m_trackPos[2] = target[2];
        m_trackVel[0] = m_trackVel[1] = m_trackVel[2] = 0.0f;
        m_trackInit = true;
    } else {
        SofiaAI_StepAimTrack(m_trackPos, m_trackVel, target, dtSec, 36.0f, 10.5f, 96.0f);
        m_burstTightness = SofiaAI_BurstTighten(m_burstTightness, dtSec, 1);
    }
    outPos[0] = m_trackPos[0];
    outPos[1] = m_trackPos[1];
    outPos[2] = m_trackPos[2];
}

void SofiaAiAim::ApplyFlinchImpulse(float impulseX, float impulseY) {
    m_trackVel[0] += impulseX;
    m_trackVel[1] += impulseY;
    m_burstTightness = 0.0f;
}