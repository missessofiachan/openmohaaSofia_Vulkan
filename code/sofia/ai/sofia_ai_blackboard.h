#pragma once

enum class SofiaTeam : int {
    Allies = 0,
    Axis = 1
};

enum class SofiaSquadRole : int {
    Objective = 0,
    Assault,
    Suppress,
    Flank
};

class SofiaAiBlackboard {
public:
    static constexpr int kMaxClaims = 16;

    SofiaAiBlackboard();
    void Reset();
    bool TryClaimZone(int agentEntNum, const float zonePos[3],
                      int nowMs, int maxUsers, float radius);
    void ReleaseZone(int agentEntNum);
    SofiaSquadRole AssignSquadRole(int agentEntNum, int squadIndex,
                                   int squadSize);
    bool TryReserveGrenade(const float zonePos[3], int nowMs,
                           int globalCooldownMs, int zoneCooldownMs);
    void PublishThreat(int entNum, const float pos[3], int nowMs,
                       float shareRadius);
    bool ReadThreat(const float agentPos[3], int nowMs,
                    int& outEntNum, float outPos[3]) const;

private:
    int m_claimAgent[kMaxClaims];
    float m_claimPos[kMaxClaims][3];
    int m_claimUntil[kMaxClaims];
    int m_claimCount;
    int m_lastGrenadeMs;
    float m_lastGrenadePos[3];
    int m_threatEntNum;
    float m_threatPos[3];
    int m_threatAvailableMs;
    int m_threatExpiresMs;
    float m_threatShareRadius;
};
