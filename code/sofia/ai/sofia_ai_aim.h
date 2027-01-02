// Sofia AI Aim System
// Provides prioritized aim requests and utilities for computing look angles,
// lead positions, micro-sway, and smooth angle slewing. header file

#pragma once

#include <cstdint>

enum class AimPriority : uint8_t {
    Idle       = 0,
    LookAround = 1,
    FollowPath = 2,
    SoundCheck = 3,
    HoldCorner = 4,
    Combat     = 5,
    Critical   = 6, // Planting/defusing, ladder mount, grenade throw
    Scripted   = 7  // SP Morpheus .scr forced aim, cutscenes, MG42/turret locks
};

struct AimRequest {
    AimPriority priority         = AimPriority::Idle;
    float       targetPos[3]     = {0.0f, 0.0f, 0.0f};
    int         submitTimeMs     = 0;
    int         expireTimeMs     = 0;
    float       maxTurnDegPerSec = 360.0f;
    float       swayAmpDeg       = 0.0f;
    bool        active           = false;
};

class SofiaAiAim {
public:
    static constexpr int kMaxSlots = 8;

    SofiaAiAim();

    void Reset();

    // Submits or refreshes an aim request for its priority tier.
    // Ignores non-finite positions, non-positive durations, or invalid priorities.
    bool Submit(AimPriority prio,
                const float pos[3],
                int nowMs,
                int durationMs,
                float maxTurnDegPerSec = 360.0f,
                float swayAmpDeg = 0.0f);

    void Clear(AimPriority prio);
    void ClearBelow(AimPriority minPrio);

    // Resolves the highest-priority unexpired request at nowMs.
    // Returns false if no request is active (output params are left untouched).
    bool Resolve(int nowMs,
                 float outTarget[3],
                 float& outMaxTurnDegPerSec,
                 AimPriority* outPriority = nullptr,
                 float* outSwayAmpDeg = nullptr) const;

    AimPriority ActivePriority(int nowMs) const;
    const char* PriorityName(AimPriority prio) const;

    // Converts a world-space delta into id Tech 3 Euler angles:
    //   outAngles[0] = pitch (negative looks up, positive looks down)
    //   outAngles[1] = yaw   (-180 to 180 degrees)
    //   outAngles[2] = roll  (0)
    static void ComputeLookAngles(const float eyePos[3],
                                  const float targetPos[3],
                                  float outAngles[3]);

    // Computes an exact linear-velocity intercept point for non-hitscan
    // projectiles (bullets, rockets), clamped to maxLeadSec.
    static void ComputeLeadPosition(const float shooterPos[3],
                                    const float targetPos[3],
                                    const float targetVel[3],
                                    float projectileSpeed,
                                    float maxLeadSec,
                                    float outLeadPos[3]);

    // Combines linear velocity lead with ballistic gravity drop.
    // projectileSpeed <= 0 is treated as hitscan and copies targetPos.
    static void ComputeBallisticAimPoint(const float shooterPos[3],
                                         const float targetPos[3],
                                         const float targetVel[3],
                                         float projectileSpeed,
                                         float gravity,
                                         float maxLeadSec,
                                         float outAimPos[3]);

    // Adds subtle, deterministic hand sway so bots/actors do not stay pixel-locked.
    static void ApplyMicroSway(const float baseAngles[3],
                               int nowMs,
                               int entitySeed,
                               float swayAmpDeg,
                               float outAngles[3]);

    // Smoothly slews currentAngles toward desiredAngles along the shortest arc,
    // clamped by maxTurnDegPerSec * dtSec, with pitch clamped to [-89, 89].
    static void SlewAngles(const float currentAngles[3],
                           const float desiredAngles[3],
                           float maxTurnDegPerSec,
                           float dtSec,
                           float outAngles[3]);

    // Euclidean pitch/yaw error in degrees across the +/-180 yaw seam.
    // Useful for gating fire commands until the crosshair catches up.
    static float AngularErrorDeg(const float anglesA[3],
                                 const float anglesB[3]);

    static float NormalizeAngle180(float deg);

    void StepSmoothTarget(const float target[3], float dtSec, float outPos[3]);
    void ApplyFlinchImpulse(float impulseX, float impulseY);
    float BurstTightness() const { return m_burstTightness; }

private:
    AimRequest m_slots[kMaxSlots];
    bool m_trackInit = false;
    float m_trackPos[3] = {0.0f, 0.0f, 0.0f};
    float m_trackVel[3] = {0.0f, 0.0f, 0.0f};
    float m_burstTightness = 0.0f;
};

