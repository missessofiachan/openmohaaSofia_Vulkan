#include "sofia_ai_blackboard.h"

#include <cmath>

SofiaAiBlackboard::SofiaAiBlackboard()
    : m_claimCount(0),
      m_lastGrenadeMs(-100000) {
    Reset();
}

void SofiaAiBlackboard::Reset() {
    m_claimCount = 0;
    m_lastGrenadeMs = -100000;
    m_lastGrenadePos[0] = m_lastGrenadePos[1] = m_lastGrenadePos[2] = 0.0f;
    m_threatEntNum = -1;
    m_threatPos[0] = m_threatPos[1] = m_threatPos[2] = 0.0f;
    m_threatAvailableMs = 0;
    m_threatExpiresMs = 0;
    m_threatShareRadius = 0.0f;
    for (int i = 0; i < kMaxClaims; ++i) {
        m_claimAgent[i] = -1;
        m_claimPos[i][0] = m_claimPos[i][1] = m_claimPos[i][2] = 0.0f;
        m_claimUntil[i] = 0;
    }
}

bool SofiaAiBlackboard::TryClaimZone(int agentEntNum, const float zonePos[3],
                                     int nowMs, int maxUsers, float radius) {
    if (zonePos == nullptr || maxUsers <= 0 || !std::isfinite(radius) ||
        radius <= 0.0f) {
        return false;
    }

    m_claimCount = 0;
    int existing = -1;
    int users = 0;
    for (int i = 0; i < kMaxClaims; ++i) {
        if (m_claimUntil[i] <= nowMs) {
            m_claimAgent[i] = -1;
            continue;
        }
        const float dx = zonePos[0] - m_claimPos[i][0];
        const float dy = zonePos[1] - m_claimPos[i][1];
        const float dz = zonePos[2] - m_claimPos[i][2];
        if (dx * dx + dy * dy + dz * dz <= radius * radius) {
            ++users;
            if (m_claimAgent[i] == agentEntNum) existing = i;
        }
        ++m_claimCount;
    }

    if (existing >= 0) return true;
    if (users >= maxUsers) return false;

    for (int i = 0; i < kMaxClaims; ++i) {
        if (m_claimAgent[i] < 0) {
            m_claimAgent[i] = agentEntNum;
            m_claimPos[i][0] = zonePos[0];
            m_claimPos[i][1] = zonePos[1];
            m_claimPos[i][2] = zonePos[2];
            m_claimUntil[i] = nowMs + 10000;
            return true;
        }
    }
    return false;
}

void SofiaAiBlackboard::ReleaseZone(int agentEntNum) {
    for (int i = 0; i < kMaxClaims; ++i) {
        if (m_claimAgent[i] == agentEntNum) {
            m_claimAgent[i] = -1;
            m_claimUntil[i] = 0;
        }
    }
}

SofiaSquadRole SofiaAiBlackboard::AssignSquadRole(int agentEntNum,
                                                  int squadIndex,
                                                  int squadSize) {
    (void)agentEntNum;
    if (squadSize <= 0) return SofiaSquadRole::Assault;
    if (squadIndex == 0) return SofiaSquadRole::Suppress;
    if (squadIndex == 1) return SofiaSquadRole::Flank;
    if (squadIndex == squadSize - 1) return SofiaSquadRole::Objective;
    return (squadIndex & 1)
        ? SofiaSquadRole::Flank
        : SofiaSquadRole::Suppress;
}

bool SofiaAiBlackboard::TryReserveGrenade(const float zonePos[3], int nowMs,
                                          int globalCooldownMs,
                                          int zoneCooldownMs) {
    if (zonePos == nullptr) return false;
    if (nowMs - m_lastGrenadeMs < globalCooldownMs) return false;

    const float dx = zonePos[0] - m_lastGrenadePos[0];
    const float dy = zonePos[1] - m_lastGrenadePos[1];
    const float dz = zonePos[2] - m_lastGrenadePos[2];
    if (nowMs - m_lastGrenadeMs < zoneCooldownMs &&
        dx * dx + dy * dy + dz * dz < 65536.0f) {
        return false;
    }

    m_lastGrenadeMs = nowMs;
    m_lastGrenadePos[0] = zonePos[0];
    m_lastGrenadePos[1] = zonePos[1];
    m_lastGrenadePos[2] = zonePos[2];
    return true;
}

void SofiaAiBlackboard::PublishThreat(int entNum, const float pos[3],
                                     int nowMs, float shareRadius) {
    if (entNum < 0 || pos == nullptr || !std::isfinite(shareRadius) ||
        shareRadius <= 0.0f) {
        return;
    }
    m_threatEntNum = entNum;
    m_threatPos[0] = pos[0];
    m_threatPos[1] = pos[1];
    m_threatPos[2] = pos[2];
    m_threatAvailableMs = nowMs + 400;
    m_threatExpiresMs = nowMs + 3500;
    m_threatShareRadius = shareRadius;
}

bool SofiaAiBlackboard::ReadThreat(const float agentPos[3], int nowMs,
                                   int& outEntNum, float outPos[3]) const {
    if (agentPos == nullptr || m_threatEntNum < 0 ||
        nowMs < m_threatAvailableMs || nowMs >= m_threatExpiresMs) {
        return false;
    }
    const float dx = agentPos[0] - m_threatPos[0];
    const float dy = agentPos[1] - m_threatPos[1];
    const float dz = agentPos[2] - m_threatPos[2];
    if (dx * dx + dy * dy + dz * dz >
        m_threatShareRadius * m_threatShareRadius) {
        return false;
    }
    outEntNum = m_threatEntNum;
    outPos[0] = m_threatPos[0];
    outPos[1] = m_threatPos[1];
    outPos[2] = m_threatPos[2];
    return true;
}
