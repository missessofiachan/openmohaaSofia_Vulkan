#pragma once

struct SofiaSensoryRecord {
    int entNum = -1;
    bool isEnemy = false;
    float lastKnownPos[3] = {0.0f, 0.0f, 0.0f};
    float lastKnownVel[3] = {0.0f, 0.0f, 0.0f};
    int firstSeenMs = 0;
    int lastSeenMs = 0;
    bool hasSeen = false;
    bool currentlyVisible = false;
    bool wasDamaged = false;
    float threatScore = 0.0f;
    int reactionReadyMs = 0;
};

class SofiaAiSensory {
public:
    static constexpr int kMaxRecords = 64;

    SofiaAiSensory();
    void Reset();
    void UpdateVision(int entNum, bool isEnemy,
                      const float pos[3], const float vel[3],
                      bool visible, int nowMs,
                      float fovAngleDeg, float baseReactionMs,
                      float anglePenaltyMs);
    void UpdateSound(int sourceEntNum, const float pos[3],
                     int nowMs, float intensity,
                     float maxDistance, bool isThreat);
    void UpdateDamageReflex(const float damageOrigin[3],
                            int nowMs, float damageAmount);

    bool SelectDamageReflex(int nowMs, float outPos[3]) const;
    bool SelectCombatTarget(int nowMs, float maxMemoryMs,
                            int& outEntNum, float outPos[3]) const;
    bool SelectHoldCornerTarget(int nowMs, float maxMemoryMs,
                                float outPos[3]) const;
    bool SelectInvestigateSoundTarget(int nowMs, float outPos[3]) const;

    void ApplyFlinchDelay(int nowMs, float reactionMult);
    bool SelectExtrapolatedTarget(int nowMs, float maxMemoryMs,
                                  float lookaheadSec, float maxDist,
                                  float outPos[3]) const;

private:
    SofiaSensoryRecord m_records[kMaxRecords];
    float m_damageOrigin[3];
    int m_damageReflexReadyMs;
    float m_latestSoundPos[3];
    int m_latestSoundMs;
    float m_latestSoundScore;
};
