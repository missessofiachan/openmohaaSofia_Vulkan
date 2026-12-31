#include <assert.h>
#include <math.h>
#include <stdio.h>
#include "sofia/client/snd_sofia_acoustics_math.h"
#include "sofia/client/snd_sofia_occlusion_math.h"
#include "sofia/client/snd_sofia_reverb_math.h"
#include "sofia/client/snd_sofia_worker_math.h"

int main(void)
{
    assert(SofiaAudio_IsFinite(1.0f) == 1);
    assert(SofiaAudio_IsFinite(NAN) == 0);
    assert(fabsf(SofiaOcc_Clamp(-1.0f, 0.0f, 1.0f) - 0.0f) < 1e-6f);
    assert(fabsf(SofiaOcc_Clamp(2.0f, 0.0f, 1.0f) - 1.0f) < 1e-6f);
    assert(fabsf(SofiaOcc_Clamp(0.4f, 0.0f, 1.0f) - 0.4f) < 1e-6f);

    assert(SofiaAudio_VoiceClarityGain(0, 1, 1, 0) == 1.0f);
    assert(SofiaAudio_VoiceClarityGain(1, 0, 1, 0) == 1.0f);
    assert(SofiaAudio_VoiceClarityGain(1, 1, 0, 0) == 1.0f);
    assert(SofiaAudio_VoiceClarityGain(1, 1, 1, 3999) == 1.2f);
    assert(SofiaAudio_VoiceClarityGain(1, 1, 1, 4000) == 1.0f);
    assert(SofiaAudio_VoiceClarityGain(1, 1, 1, (uint32_t)2 - (uint32_t)(UINT32_MAX - 1)) == 1.2f);
    assert(SofiaAudio_TinnitusGainHF(0, 1.0f) == 1.0f);
    assert(fabsf(SofiaAudio_TinnitusGainHF(1, 1.0f) - 0.7f) < 1e-6f);
    assert(SofiaAudio_TinnitusGainHF(1, -1.0f) == 1.0f);
    assert(fabsf(SofiaAudio_WeatherGainHF(0.0f) - 0.55f) < 1e-6f);
    assert(SofiaAudio_WeatherGainHF(0.5f) == 1.0f);
    assert(SofiaAudio_WeatherGainHF(2.0f) == 1.0f);
    assert(fabsf(SofiaAudio_LoopPhaseSeconds(7250, 3.0f) - 1.25f) < 1e-6f);
    assert(SofiaAudio_LoopPhaseSeconds(-1, 3.0f) == 0.0f);
    assert(SofiaAudio_LoopPhaseSeconds(1000, 0.0f) == 0.0f);
    {
        unsigned seed;
        int lower = 0, higher = 0;
        for (seed = 0; seed < 1000; ++seed) {
            float pitch, gain;
            SofiaAudio_MicroVariation(SOFIA_SND_ROLE_VOICE, 0, seed, 1.5f, &pitch, &gain);
            assert(pitch >= 0.97f && pitch <= 1.03f && gain == 1.0f);
            lower |= pitch < 1.0f;
            higher |= pitch > 1.0f;
        }
        assert(lower && higher);
        {
            float pitch, gain;
            SofiaAudio_MicroVariation(SOFIA_SND_ROLE_VOICE, 1, 42, 1.5f, &pitch, &gain);
            assert(pitch == 1.0f && gain == 1.0f);
            SofiaAudio_MicroVariation(SOFIA_SND_ROLE_VOICE, 0, 42, 0.0f, &pitch, &gain);
            assert(pitch == 1.0f && gain == 1.0f);
        }
    }
    {
        sofiaConcussionState_t concussion;
        float gain, highFreq;
        SofiaAudio_ConcussionReset(&concussion);
        SofiaAudio_ConcussionTrigger(&concussion, 0.0f, 384.0f, 1.0f);
        SofiaAudio_ConcussionTrigger(&concussion, 300.0f, 384.0f, 1.0f);
        assert(concussion.intensity == 1.0f);
        SofiaAudio_ConcussionModulators(&concussion, SOFIA_SND_ROLE_GUNFIRE, &gain, &highFreq);
        assert(gain < 1.0f && highFreq < 1.0f);
        SofiaAudio_ConcussionModulators(&concussion, SOFIA_SND_ROLE_VOICE, &gain, &highFreq);
        assert(gain == 1.0f && highFreq == 1.0f);
        SofiaAudio_ConcussionStep(&concussion, 0.75f);
        assert(fabsf(concussion.intensity - expf(-1.0f)) < 1e-6f);
    }
    {
        sofiaHotplugState_t hotplug = {0};
        assert(!SofiaAudio_HotplugShouldReopen(&hotplug, 0, 1000));
        assert(!SofiaAudio_HotplugShouldReopen(&hotplug, 0, 1249));
        assert(SofiaAudio_HotplugShouldReopen(&hotplug, 0, 1250));
        assert(!SofiaAudio_HotplugShouldReopen(&hotplug, 0, 1749));
        assert(SofiaAudio_HotplugShouldReopen(&hotplug, 0, 1750));
        assert(!SofiaAudio_HotplugShouldReopen(&hotplug, 1, 1800));
        assert(!SofiaAudio_HotplugShouldReopen(&hotplug, 0, UINT32_MAX - 100));
        assert(SofiaAudio_HotplugShouldReopen(&hotplug, 0, 149));
    }
    {
        sofiaHotplugState_t hotplug = {0};
        unsigned now;
        int reopened = 0;
        for (now = 16; now <= 500; now += 16) {
            if (SofiaAudio_HotplugShouldPoll(&hotplug, 1, now) &&
                SofiaAudio_HotplugShouldReopen(&hotplug, 0, now)) {
                reopened = 1;
                break;
            }
        }
        assert(reopened);
        assert(!SofiaAudio_HotplugShouldPoll(&hotplug, 0, now));
        assert(!hotplug.disconnected && !hotplug.attempted);
    }
    {
        sofiaDeviceChangeState_t change = {0};
        assert(!SofiaAudio_DeviceChangeShouldReopen(&change, 1, 1, 1000));
        assert(!SofiaAudio_DeviceChangeShouldReopen(&change, 1, 2, 1200));
        assert(!SofiaAudio_DeviceChangeShouldReopen(&change, 1, 2, 1449));
        assert(SofiaAudio_DeviceChangeShouldReopen(&change, 1, 2, 1450));
        assert(!SofiaAudio_DeviceChangeShouldReopen(&change, 1, 2, 1949));
        assert(SofiaAudio_DeviceChangeShouldReopen(&change, 1, 2, 1950));
        assert(!SofiaAudio_DeviceChangeShouldReopen(&change, 0, 3, 1960));
        assert(!SofiaAudio_DeviceChangeShouldReopen(&change, 1, 3, 3000));
        assert(!change.pending);
    }

    assert(fabsf(SofiaOcc_StepSmooth(0.0f, 1.0f, 0.05f) - 0.5f) < 1e-6f);
    assert(fabsf(SofiaOcc_StepSmooth(1.0f, 0.0f, 0.1f)) < 1e-6f);
    assert(fabsf(SofiaOcc_StepSmooth(0.2f, 0.3f, 0.05f) - 0.3f) < 1e-6f);
    {
        float gain, gainHF;
        SofiaOcc_CalcLowpassParams(0.0f, 0.0f, 1, &gain, &gainHF);
        assert(fabsf(gain - 0.85f) < 1e-6f);
        assert(fabsf(gainHF - 0.35f) < 1e-6f);
    }
    {
        float origin[3] = {0, 0, 0};
        float angles[3] = {0, 0, 0};
        uint32_t base = SofiaOcc_HashBmodel(2166136261u, 1, 2, origin, angles);
        origin[0] = 0.125f;
        assert(SofiaOcc_HashBmodel(2166136261u, 1, 2, origin, angles) != base);
        origin[0] = 0;
        angles[2] = 0.125f;
        assert(SofiaOcc_HashBmodel(2166136261u, 1, 2, origin, angles) != base);
        angles[2] = 0;
        assert(SofiaOcc_HashBmodel(2166136261u, 1, 3, origin, angles) != base);
    }
    {
        sofiaRevEnv_t outside = {1.0f, 1.0f, 0.0f};
        sofiaRevEnv_t below = {0.45f, 1.0f, 0.0f};
        sofiaRevEnv_t above = {0.45001f, 1.0f, 0.0f};
        sofiaRevParams_t outdoor = SofiaRev_CalcParams(outside, 0, 1.5f);
        assert(outdoor.gain <= 0.041f);
        assert(outdoor.decayTime <= 0.55f);
        assert(fabsf(SofiaRev_CalcParams(below, 0, 1.0f).gain -
                     SofiaRev_CalcParams(above, 0, 1.0f).gain) < 0.0001f);
    }
    {
        assert(SofiaRev_FootstepMaterialGainHF(SURF_METAL) == 1.0f);
        assert(SofiaRev_FootstepMaterialGainHF(SURF_SNOW) < SofiaRev_FootstepMaterialGainHF(SURF_DIRT));
        assert(SofiaRev_FootstepMaterialGainHF(SURF_DIRT) < SofiaRev_FootstepMaterialGainHF(SURF_WOOD));
        assert(SofiaRev_FootstepMaterialGainHF(0) == 1.0f);
    }
    {
        sofiaRevOverride_t override;
        assert(SofiaRev_ValidMapName("dm/mohdm1"));
        assert(!SofiaRev_ValidMapName("../config"));
        assert(!SofiaRev_ValidMapName("a//b"));
        assert(SofiaRev_ParseOverride("// test\nwetScale 0.5\ndecaySeconds 1.2\n", &override));
        assert(override.hasWetScale && override.hasDecaySeconds);
        assert(fabsf(override.wetScale - 0.5f) < 1e-6f);
        assert(fabsf(override.decaySeconds - 1.2f) < 1e-6f);
        assert(!SofiaRev_ParseOverride("wetScale NaN", &override));
        assert(!SofiaRev_ParseOverride("decaySeconds 20.1", &override));
        assert(!SofiaRev_ParseOverride("exec autoexec.cfg", &override));
    }

    printf("test_sofia_audio_math: all tests passed!\n");
    return 0;
}
