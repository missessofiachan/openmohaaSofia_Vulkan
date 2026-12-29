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

    printf("test_sofia_audio_math: all tests passed!\n");
    return 0;
}
