#include "sofia_ai_aim.h"

#include <cmath>
#include <cstdio>
#include <limits>

namespace {

int g_failures = 0;

void Check(bool cond, const char* expr, int line) {
    if (!cond) {
        std::fprintf(stderr, "[FAIL] line %d: %s\n", line, expr);
        ++g_failures;
    }
}

bool Near(float a, float b, float eps = 0.05f) {
    return std::fabs(a - b) <= eps;
}

#define EXPECT_TRUE(x)    Check((x), #x, __LINE__)
#define EXPECT_FALSE(x)   Check(!(x), "!(" #x ")", __LINE__)
#define EXPECT_NEAR(a, b) Check(Near((a), (b)), #a " ~= " #b, __LINE__)

void TestPriorityAndScriptedOverride() {
    SofiaAiAim aim;
    const float pathPos[3]     = {100.0f, 0.0f, 0.0f};
    const float enemyPos[3]    = {20.0f, -10.0f, 16.0f};
    const float scriptedPos[3] = {500.0f, 500.0f, 32.0f};

    EXPECT_TRUE(aim.Submit(AimPriority::FollowPath, pathPos,     1000, 3000, 220.0f, 0.5f));
    EXPECT_TRUE(aim.Submit(AimPriority::Combat,     enemyPos,    1000, 1000, 420.0f, 0.8f));
    EXPECT_TRUE(aim.Submit(AimPriority::Scripted,   scriptedPos, 1000,  400, 600.0f, 0.0f));

    float out[3] = {};
    float turn = 0.0f;
    float sway = -1.0f;
    AimPriority prio = AimPriority::Idle;

    // t = 1200: SP Scripted wins over Combat
    EXPECT_TRUE(aim.Resolve(1200, out, turn, &prio, &sway));
    EXPECT_TRUE(prio == AimPriority::Scripted);
    EXPECT_NEAR(out[0], 500.0f);
    EXPECT_NEAR(sway, 0.0f);

    // t = 1400: Scripted expired, falls back to Combat
    EXPECT_TRUE(aim.Resolve(1400, out, turn, &prio, &sway));
    EXPECT_TRUE(prio == AimPriority::Combat);
    EXPECT_NEAR(out[0], 20.0f);

    // t = 2000: Combat expired, falls back to FollowPath
    EXPECT_TRUE(aim.Resolve(2000, out, turn, &prio, &sway));
    EXPECT_TRUE(prio == AimPriority::FollowPath);
    EXPECT_NEAR(out[0], 100.0f);

    // t = 4000: all expired
    EXPECT_FALSE(aim.Resolve(4000, out, turn, &prio, &sway));
}

void TestClearAndInvalidInputs() {
    SofiaAiAim aim;
    const float good[3] = {10.0f, 20.0f, 30.0f};
    const float bad[3]  = {std::numeric_limits<float>::quiet_NaN(), 0.0f, 0.0f};

    EXPECT_FALSE(aim.Submit(AimPriority::Combat, good, 100, 0, 360.0f));
    EXPECT_FALSE(aim.Submit(AimPriority::Combat, good, 100, -50, 360.0f));
    EXPECT_FALSE(aim.Submit(AimPriority::Combat, bad,  100, 500, 360.0f));

    EXPECT_TRUE(aim.Submit(AimPriority::LookAround, good, 100, 1000, 150.0f));
    EXPECT_TRUE(aim.Submit(AimPriority::Combat,     good, 100, 1000, 400.0f));

    aim.ClearBelow(AimPriority::Combat);
    EXPECT_TRUE(aim.ActivePriority(200) == AimPriority::Combat);

    aim.Clear(AimPriority::Combat);
    EXPECT_TRUE(aim.ActivePriority(200) == AimPriority::Idle);
}

void TestLookAnglesAndShortestArcSlew() {
    const float eye[3] = {0.0f, 0.0f, 0.0f};
    const float up45[3] = {100.0f, 0.0f, 100.0f};
    float ang[3] = {};

    SofiaAiAim::ComputeLookAngles(eye, up45, ang);
    EXPECT_NEAR(ang[0], -45.0f);
    EXPECT_NEAR(ang[1], 0.0f);

    float cur[3] = {0.0f, 175.0f, 0.0f};
    const float des[3] = {0.0f, -175.0f, 0.0f};
    float out[3] = {};

    SofiaAiAim::SlewAngles(cur, des, 40.0f, 0.1f, out);
    EXPECT_NEAR(out[1], 179.0f);

    cur[1] = out[1];
    SofiaAiAim::SlewAngles(cur, des, 40.0f, 0.1f, out);
    EXPECT_NEAR(out[1], -177.0f);
}

void TestBallisticLeadAndAngularError() {
    const float shooter[3] = {0.0f, 0.0f, 0.0f};
    const float target[3]  = {0.0f, 300.0f, 0.0f};
    const float vel[3]     = {400.0f, 0.0f, 0.0f};
    float lead[3] = {};

    SofiaAiAim::ComputeLeadPosition(shooter, target, vel, 500.0f, 2.0f, lead);
    EXPECT_NEAR(lead[0], 400.0f);
    EXPECT_NEAR(lead[1], 300.0f);

    float ballistic[3] = {};
    SofiaAiAim::ComputeBallisticAimPoint(shooter, target, vel, 500.0f,
                                         800.0f, 2.0f, ballistic);
    EXPECT_TRUE(ballistic[0] > 399.0f);
    EXPECT_NEAR(ballistic[1], 300.0f);
    EXPECT_TRUE(ballistic[2] > 0.0f);

    SofiaAiAim::ComputeBallisticAimPoint(shooter, target, vel, 0.0f,
                                         800.0f, 2.0f, ballistic);
    EXPECT_NEAR(ballistic[0], 0.0f);
    EXPECT_NEAR(ballistic[1], 300.0f);
    EXPECT_NEAR(ballistic[2], 0.0f);

    const float a[3] = {0.0f,  178.0f, 0.0f};
    const float b[3] = {3.0f, -178.0f, 0.0f};
    EXPECT_NEAR(SofiaAiAim::AngularErrorDeg(a, b), 5.0f);
}

void TestMicroSwayDeterminism() {
    const float base[3] = {10.0f, 45.0f, 0.0f};
    float outA[3] = {};
    float outB[3] = {};

    SofiaAiAim::ApplyMicroSway(base, 12345, 7, 2.0f, outA);
    SofiaAiAim::ApplyMicroSway(base, 12345, 7, 2.0f, outB);

    EXPECT_NEAR(outA[0], outB[0]);
    EXPECT_NEAR(outA[1], outB[1]);
    EXPECT_TRUE(std::fabs(outA[0] - base[0]) <= 2.01f);
    EXPECT_TRUE(std::fabs(outA[1] - base[1]) <= 2.01f);
}

} // namespace

int main() {
    TestPriorityAndScriptedOverride();
    TestClearAndInvalidInputs();
    TestLookAnglesAndShortestArcSlew();
    TestBallisticLeadAndAngularError();
    TestMicroSwayDeterminism();

    if (g_failures == 0) {
        std::printf("[PASS] test_sofia_ai_aim (5/5 suites passed)\n");
        return 0;
    }
    std::fprintf(stderr, "[FAIL] test_sofia_ai_aim (%d assertion(s) failed)\n", g_failures);
    return 1;
}