//# Escalating stuck-recovery ladder
#pragma once

enum class SofiaStuckAction : int {
    None = 0,
    StrafeLeft,
    StrafeRight,
    JumpOrCrouch,
    ReverseAndRepath,
    BlacklistGoal
};

class SofiaAiStuck {
public:
    static constexpr int kMaxBlacklistedGoals = 8;

    SofiaAiStuck();
    void Reset();
    void Update(bool wantsToMove, const float origin[3], int nowMs,
                float sampleIntervalSec);
    SofiaStuckAction Action() const;
    bool IsGoalBlacklisted(const float pos[3], int nowMs) const;
    void BlacklistGoal(const float pos[3], int nowMs);
    int StuckDurationMs() const;

private:
    float m_lastOrigin[3];
    int m_lastSampleMs;
    int m_stuckSinceMs;
    int m_lastNowMs;
    bool m_wantsToMove;
    SofiaStuckAction m_action;
    float m_blacklistPos[kMaxBlacklistedGoals][3];
    int m_blacklistUntil[kMaxBlacklistedGoals];
};
