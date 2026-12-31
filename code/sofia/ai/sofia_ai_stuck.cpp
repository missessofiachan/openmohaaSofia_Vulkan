#include "sofia_ai_stuck.h"

#include <cmath>

SofiaAiStuck::SofiaAiStuck()
    : m_lastSampleMs(0),
      m_stuckSinceMs(0),
      m_lastNowMs(0),
      m_wantsToMove(false),
      m_action(SofiaStuckAction::None) {
    Reset();
}

void SofiaAiStuck::Reset() {
    m_lastOrigin[0] = m_lastOrigin[1] = m_lastOrigin[2] = 0.0f;
    m_lastSampleMs = 0;
    m_stuckSinceMs = 0;
    m_lastNowMs = 0;
    m_wantsToMove = false;
    m_action = SofiaStuckAction::None;
    for (int i = 0; i < kMaxBlacklistedGoals; ++i) {
        m_blacklistPos[i][0] = m_blacklistPos[i][1] =
            m_blacklistPos[i][2] = 0.0f;
        m_blacklistUntil[i] = 0;
    }
}

void SofiaAiStuck::Update(bool wantsToMove, const float origin[3],
                          int nowMs, float sampleIntervalSec) {
    m_lastNowMs = nowMs;
    if (!wantsToMove || origin == nullptr) {
        m_wantsToMove = false;
        m_stuckSinceMs = 0;
        m_action = SofiaStuckAction::None;
        return;
    }
    m_wantsToMove = true;
    if (m_lastSampleMs == 0) {
        m_lastSampleMs = nowMs;
        m_stuckSinceMs = nowMs;
        m_lastOrigin[0] = origin[0];
        m_lastOrigin[1] = origin[1];
        m_lastOrigin[2] = origin[2];
        return;
    }
    if (nowMs - m_lastSampleMs < static_cast<int>(sampleIntervalSec * 1000.0f)) {
        return;
    }

    const float dx = origin[0] - m_lastOrigin[0];
    const float dy = origin[1] - m_lastOrigin[1];
    const float distance = std::sqrt(dx * dx + dy * dy);
    m_lastSampleMs = nowMs;
    m_lastOrigin[0] = origin[0];
    m_lastOrigin[1] = origin[1];
    m_lastOrigin[2] = origin[2];

    if (distance > 8.0f) {
        m_stuckSinceMs = nowMs;
        m_action = SofiaStuckAction::None;
        return;
    }

    const int duration = nowMs - m_stuckSinceMs;
    if (duration >= 2500) {
        m_action = SofiaStuckAction::BlacklistGoal;
    } else if (duration >= 1500) {
        m_action = SofiaStuckAction::ReverseAndRepath;
    } else if (duration >= 850) {
        m_action = SofiaStuckAction::JumpOrCrouch;
    } else if (duration >= 400) {
        m_action = ((duration / 400) & 1)
            ? SofiaStuckAction::StrafeRight
            : SofiaStuckAction::StrafeLeft;
    } else {
        m_action = SofiaStuckAction::None;
    }
}

SofiaStuckAction SofiaAiStuck::Action() const {
    return m_action;
}

void SofiaAiStuck::BlacklistGoal(const float pos[3], int nowMs) {
    if (pos == nullptr) return;
    int slot = 0;
    for (int i = 0; i < kMaxBlacklistedGoals; ++i) {
        if (m_blacklistUntil[i] <= nowMs) {
            slot = i;
            break;
        }
    }
    m_blacklistPos[slot][0] = pos[0];
    m_blacklistPos[slot][1] = pos[1];
    m_blacklistPos[slot][2] = pos[2];
    m_blacklistUntil[slot] = nowMs + 10000;
}

bool SofiaAiStuck::IsGoalBlacklisted(const float pos[3], int nowMs) const {
    if (pos == nullptr) return false;
    for (int i = 0; i < kMaxBlacklistedGoals; ++i) {
        if (m_blacklistUntil[i] <= nowMs) continue;
        const float dx = pos[0] - m_blacklistPos[i][0];
        const float dy = pos[1] - m_blacklistPos[i][1];
        const float dz = pos[2] - m_blacklistPos[i][2];
        if (dx * dx + dy * dy + dz * dz < 256.0f) {
            return true;
        }
    }
    return false;
}

int SofiaAiStuck::StuckDurationMs() const {
    if (m_stuckSinceMs == 0) return 0;
    return m_lastNowMs - m_stuckSinceMs;
}
