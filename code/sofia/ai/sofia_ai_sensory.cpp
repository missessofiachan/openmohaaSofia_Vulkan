#include "sofia_ai_sensory.h"
#include "g_sofia_ai_math.h"

#include <climits>
#include <cmath>

SofiaAiSensory::SofiaAiSensory()
    : m_damageReflexReadyMs(0),
      m_latestSoundMs(0),
      m_latestSoundScore(0.0f) {
    Reset();
}

void SofiaAiSensory::Reset() {
    for (int i = 0; i < kMaxRecords; ++i) {
        m_records[i] = SofiaSensoryRecord();
    }
    m_damageOrigin[0] = m_damageOrigin[1] = m_damageOrigin[2] = 0.0f;
    m_damageReflexReadyMs = -1;
    m_latestSoundPos[0] = m_latestSoundPos[1] = m_latestSoundPos[2] = 0.0f;
    m_latestSoundMs = 0;
    m_latestSoundScore = 0.0f;
}

void SofiaAiSensory::UpdateVision(int entNum, bool isEnemy,
                                  const float pos[3], const float vel[3],
                                  bool visible, int nowMs,
                                  float fovAngleDeg, float baseReactionMs,
                                  float anglePenaltyMs) {
    if (pos == nullptr || vel == nullptr || entNum < 0) {
        return;
    }

    int slot = -1;
    for (int i = 0; i < kMaxRecords; ++i) {
        if (m_records[i].entNum == entNum) {
            slot = i;
            break;
        }
        if (slot == -1 && m_records[i].entNum < 0) {
            slot = i;
        }
    }
    if (slot == -1) {
        slot = nowMs % kMaxRecords;
    }

    SofiaSensoryRecord& r = m_records[slot];
    const bool wasVisible = r.currentlyVisible;
    if (r.entNum != entNum) {
        r = SofiaSensoryRecord();
        r.entNum = entNum;
        r.isEnemy = isEnemy;
        r.firstSeenMs = visible ? nowMs : 0;
    }
    r.isEnemy = isEnemy;
    r.currentlyVisible = visible;
    if (visible) {
        r.hasSeen = true;
        r.lastKnownPos[0] = pos[0];
        r.lastKnownPos[1] = pos[1];
        r.lastKnownPos[2] = pos[2];
        r.lastKnownVel[0] = vel[0];
        r.lastKnownVel[1] = vel[1];
        r.lastKnownVel[2] = vel[2];
        r.lastSeenMs = nowMs;
        r.threatScore += 1.0f;
        if (!wasVisible) {
            float fov = std::isfinite(fovAngleDeg) ? fovAngleDeg : 0.0f;
            if (fov < 0.0f) fov = 0.0f;
            float base = std::isfinite(baseReactionMs) ? baseReactionMs : 220.0f;
            float penalty = std::isfinite(anglePenaltyMs) ? anglePenaltyMs : 1.5f;
            if (base < 0.0f) base = 0.0f;
            if (penalty < 0.0f) penalty = 0.0f;
            r.reactionReadyMs = nowMs + static_cast<int>(base + fov * penalty);
        }
    }
}

void SofiaAiSensory::UpdateSound(int sourceEntNum, const float pos[3],
                                 int nowMs, float intensity,
                                 float maxDistance, bool isThreat) {
    if (pos == nullptr || !std::isfinite(intensity) ||
        !std::isfinite(maxDistance) || maxDistance <= 0.0f) {
        return;
    }
    float score = intensity;
    if (score < 0.0f) score = 0.0f;
    if (isThreat) score += 1.0f;
    if (m_latestSoundMs == 0 || nowMs - m_latestSoundMs > 5000 ||
        score >= m_latestSoundScore) {
        m_latestSoundPos[0] = pos[0];
        m_latestSoundPos[1] = pos[1];
        m_latestSoundPos[2] = pos[2];
        m_latestSoundMs = nowMs;
        m_latestSoundScore = score;
    }
    (void)sourceEntNum;
}

void SofiaAiSensory::UpdateDamageReflex(const float damageOrigin[3],
                                        int nowMs, float damageAmount) {
    if (damageOrigin == nullptr || !std::isfinite(damageAmount) ||
        damageAmount <= 0.0f) {
        return;
    }
    m_damageOrigin[0] = damageOrigin[0];
    m_damageOrigin[1] = damageOrigin[1];
    m_damageOrigin[2] = damageOrigin[2];
    m_damageReflexReadyMs = nowMs + 150 + static_cast<int>(damageAmount * 25.0f);
    if (m_damageReflexReadyMs > nowMs + 250) {
        m_damageReflexReadyMs = nowMs + 250;
    }
}

bool SofiaAiSensory::SelectDamageReflex(int nowMs, float outPos[3]) const {
    if (outPos == nullptr || m_damageReflexReadyMs < 0 ||
        nowMs < m_damageReflexReadyMs ||
        nowMs > m_damageReflexReadyMs + 1000) {
        return false;
    }
    outPos[0] = m_damageOrigin[0];
    outPos[1] = m_damageOrigin[1];
    outPos[2] = m_damageOrigin[2];
    return true;
}

bool SofiaAiSensory::SelectCombatTarget(int nowMs, float maxMemoryMs,
                                        int& outEntNum, float outPos[3]) const {
    if (outPos == nullptr) return false;
    int best = -1;
    float bestThreat = -1.0f;
    for (int i = 0; i < kMaxRecords; ++i) {
        const SofiaSensoryRecord& r = m_records[i];
        if (!r.isEnemy || r.entNum < 0 || !r.currentlyVisible) continue;
        if (nowMs < r.reactionReadyMs) continue;
        if (nowMs - r.lastSeenMs > static_cast<int>(maxMemoryMs)) continue;
        if (r.threatScore > bestThreat) {
            bestThreat = r.threatScore;
            best = i;
        }
    }
    if (best < 0) return false;
    outEntNum = m_records[best].entNum;
    outPos[0] = m_records[best].lastKnownPos[0];
    outPos[1] = m_records[best].lastKnownPos[1];
    outPos[2] = m_records[best].lastKnownPos[2];
    return true;
}

bool SofiaAiSensory::SelectHoldCornerTarget(int nowMs, float maxMemoryMs,
                                            float outPos[3]) const {
    if (outPos == nullptr) return false;
    int best = -1;
    int bestSeen = -1;
    for (int i = 0; i < kMaxRecords; ++i) {
        const SofiaSensoryRecord& r = m_records[i];
        if (!r.isEnemy || r.entNum < 0 || !r.hasSeen ||
            r.currentlyVisible) continue;
        if (nowMs - r.lastSeenMs > static_cast<int>(maxMemoryMs)) continue;
        if (r.lastSeenMs > bestSeen) {
            bestSeen = r.lastSeenMs;
            best = i;
        }
    }
    if (best < 0) return false;
    outPos[0] = m_records[best].lastKnownPos[0];
    outPos[1] = m_records[best].lastKnownPos[1];
    outPos[2] = m_records[best].lastKnownPos[2];
    return true;
}

bool SofiaAiSensory::SelectInvestigateSoundTarget(int nowMs, float outPos[3]) const {
    if (outPos == nullptr || m_latestSoundMs == 0 ||
        nowMs - m_latestSoundMs > 5000) {
        return false;
    }
    outPos[0] = m_latestSoundPos[0];
    outPos[1] = m_latestSoundPos[1];
    outPos[2] = m_latestSoundPos[2];
    return true;
}

void SofiaAiSensory::ApplyFlinchDelay(int nowMs, float reactionMult) {
    const int flinchMs = SofiaAI_FlinchFloorMs(reactionMult);
    const int readyAt = nowMs + flinchMs;
    for (int i = 0; i < kMaxRecords; ++i) {
        if (m_records[i].entNum >= 0 && m_records[i].isEnemy &&
            m_records[i].reactionReadyMs < readyAt) {
            m_records[i].reactionReadyMs = readyAt;
        }
    }
}

bool SofiaAiSensory::SelectExtrapolatedTarget(int nowMs, float maxMemoryMs,
                                              float lookaheadSec, float maxDist,
                                              float outPos[3]) const {
    if (outPos == nullptr) return false;
    int best = -1;
    int bestSeen = -1;
    for (int i = 0; i < kMaxRecords; ++i) {
        const SofiaSensoryRecord& r = m_records[i];
        if (!r.isEnemy || r.entNum < 0 || !r.hasSeen ||
            r.currentlyVisible) continue;
        if (nowMs - r.lastSeenMs > static_cast<int>(maxMemoryMs)) continue;
        if (r.lastSeenMs > bestSeen) {
            bestSeen = r.lastSeenMs;
            best = i;
        }
    }
    if (best < 0) return false;
    SofiaAI_ExtrapolateLKP(m_records[best].lastKnownPos,
                           m_records[best].lastKnownVel,
                           lookaheadSec, maxDist, outPos);
    return true;
}
