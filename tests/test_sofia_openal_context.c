#include <assert.h>
#include <stdlib.h>
#include <string.h>

#include "client/qal.h"
#include "client/client.h"
#include "sofia/client/snd_sofia_occlusion.h"
#include "sofia/client/snd_sofia_acoustics.h"

static cvar_t vars[32];
static char names[32][64];
static int count;
clientActive_t cl;
clientConnection_t clc;

cvar_t *Cvar_Get(const char *name, const char *value, int flags)
{
    int i;
    (void)flags;
    for (i = 0; i < count; ++i) {
        if (!strcmp(names[i], name)) return &vars[i];
    }
    assert(count < 32);
    strncpy(names[count], name, sizeof(names[count]) - 1);
    vars[count].integer = atoi(value);
    vars[count].value = (float)atof(value);
    return &vars[count++];
}

int main(void)
{
    ALCdevice *device = alcOpenDevice(NULL);
    int limiter;
    assert(device);
    S_SofiaOcc_RegisterCvars();
    for (limiter = 0; limiter <= 1; ++limiter) {
        ALCint attrs[16] = {ALC_FREQUENCY, 22050, ALC_SYNC, ALC_FALSE};
        int n = 4;
        ALCcontext *context;
        cvar_t *setting = Cvar_Get("s_sofiaLimiter", "1", 0);
        setting->integer = limiter;
#ifdef ALC_SOFT_output_mode
        if (alcIsExtensionPresent(device, "ALC_SOFT_output_mode")) {
            attrs[n++] = ALC_OUTPUT_MODE_SOFT;
            attrs[n++] = ALC_STEREO_SOFT;
        }
#endif
        if (S_SofiaOcc_BuildContextAttrs(device, attrs + n, 16 - n)) {
            while (attrs[n]) n += 2;
        }
        n = S_SofiaAcoustics_AppendContextAttribs(device, attrs, n, 16);
        assert(n < 16 && attrs[n] == 0);
        context = alcCreateContext(device, attrs);
        assert(context && alcMakeContextCurrent(context));
        if (alcIsExtensionPresent(device, "ALC_SOFT_output_limiter")) {
            ALCint actual = -1;
            alcGetIntegerv(device, ALC_OUTPUT_LIMITER_SOFT, 1, &actual);
            assert(actual == limiter);
        } else {
            puts("test_sofia_openal_context: output limiter extension unavailable; state check skipped");
        }
        if (alcIsExtensionPresent(device, "ALC_SOFT_HRTF")) {
            LPALCRESETDEVICESOFT reset = (LPALCRESETDEVICESOFT)alcGetProcAddress(device, "alcResetDeviceSOFT");
            ALCint requested[] = {ALC_HRTF_SOFT, ALC_FALSE, 0};
            ALCint actual = -1;
            assert(reset && reset(device, requested));
            alcGetIntegerv(device, ALC_HRTF_SOFT, 1, &actual);
            assert(actual == ALC_FALSE);
        }
        alcMakeContextCurrent(NULL);
        alcDestroyContext(context);
    }
    {
        vec3_t origin = {0, 0, 0};
        float highFreq = 1.0f;
        float gain = 0.0f;
        cvar_t *duck = Cvar_Get("s_sofiaBlastDuck", "1", 0);
        cvar_t *tinnitus = Cvar_Get("s_sofiaTinnitus", "0", 0);
        duck->value = 0.0f;
        tinnitus->integer = 1;
        cl.snap.valid = qtrue;
        cl.snap.ps.stats[STAT_HEALTH] = 100;
        S_SofiaAcoustics_OnSourceStart(0, 0, SOFIA_SND_ROLE_EXPLOSION, qfalse,
                                      qfalse, origin, origin, 1.0f, NULL, NULL);
        S_SofiaAcoustics_ModulateDirect(SOFIA_SND_ROLE_FOLEY, qfalse, 0.0f, 1.0f, &highFreq, &gain);
        assert(highFreq < 1.0f && gain == 1.0f);
        tinnitus->integer = 0;
        S_SofiaAcoustics_ModulateDirect(SOFIA_SND_ROLE_FOLEY, qfalse, 0.0f, 1.0f, &highFreq, &gain);
        assert(highFreq == 1.0f);

        duck->value = 1.0f;
        clc.state = CA_ACTIVE;
        S_SofiaAcoustics_OnSourceStart(0, 0, SOFIA_SND_ROLE_EXPLOSION, qfalse,
                                      qfalse, origin, origin, 1.0f, NULL, NULL);
        S_SofiaAcoustics_ModulateDirect(SOFIA_SND_ROLE_AMBIENT, qfalse, 0.0f, 1.0f, &highFreq, &gain);
        assert(gain < 1.0f && highFreq < 1.0f);
        {
            float firstGain = gain;
            vec3_t farther = {300, 0, 0};
            S_SofiaAcoustics_OnSourceStart(1, 0, SOFIA_SND_ROLE_EXPLOSION, qfalse,
                                          qfalse, farther, origin, 1.0f, NULL, NULL);
            S_SofiaAcoustics_ModulateDirect(SOFIA_SND_ROLE_AMBIENT, qfalse, 0.0f, 1.0f, &highFreq, &gain);
            assert(gain == firstGain);
            S_SofiaAcoustics_Frame(0.5f);
            S_SofiaAcoustics_ModulateDirect(SOFIA_SND_ROLE_AMBIENT, qfalse, 0.0f, 1.0f, &highFreq, &gain);
            assert(gain > firstGain && gain < 1.0f);
        }
        S_SofiaAcoustics_ModulateDirect(SOFIA_SND_ROLE_VOICE, qfalse, 0.0f, 1.0f, &highFreq, &gain);
        assert(gain == 1.0f);
        S_SofiaAcoustics_ModulateDirect(SOFIA_SND_ROLE_AMBIENT, qtrue, 0.0f, 1.0f, &highFreq, &gain);
        assert(gain == 1.0f);
        duck->value = 0.0f;
        S_SofiaAcoustics_ModulateDirect(SOFIA_SND_ROLE_AMBIENT, qfalse, 0.0f, 1.0f, &highFreq, &gain);
        assert(gain == 1.0f);
        {
            float pitch = 1.0f;
            gain = 0.5f;
            S_SofiaAcoustics_OnSourceStart(2, 0, SOFIA_SND_ROLE_VOICE, qfalse,
                                          qfalse, origin, origin, 1.0f, &pitch, &gain);
            assert(pitch >= 0.98f && pitch <= 1.02f && pitch != 1.0f);
            assert(gain == 0.5f);
        }
    }
    assert(alcCloseDevice(device));
    puts("test_sofia_openal_context: all tests passed!");
    return 0;
}
