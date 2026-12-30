#define USE_SOFIA_AUDIO    0
#define USE_SOFIA_DISCORD  0
#define USE_SOFIA_PROFILER 0
#define USE_SOFIA_BLOOD    0
#define USE_SOFIA_PK3CACHE 0
#define USE_SOFIA_QOL      0
#define USE_SOFIA_BALLISTICS 0

#include <assert.h>
#include <stdio.h>
#include "sofia/sofia_config.h"
#include "sofia/client/cl_sofia_discord.h"
#include "sofia/qcommon/com_sofia_profiler.h"
#include "sofia/cgame/cg_sofia_blood.h"
#include "sofia/cgame/cg_sofia_crosshair.h"
#include "sofia/game/g_sofia_ballistics_math.h"

int main(void)
{
    vec3_t pos = { 0.0f, 0.0f, 0.0f };
    vec3_t nrm = { 0.0f, 0.0f, 1.0f };

    CL_SofiaDiscordInit();
    CL_SofiaDiscordTick();
    CL_SofiaDiscordShutdown();

    Com_SofiaProfiler_Init();
    assert(Com_SofiaProfiler_IsEnabled() == qfalse);
    Com_SofiaProfiler_BeginFrame();
    SOFIA_PROF_BEGIN(0);
    SOFIA_PROF_END(0);
    Com_SofiaProfiler_EndFrame(1);
    Com_SofiaProfiler_Shutdown();

    CG_SofiaBlood_RegisterCvars();
    CG_SofiaBlood_RegisterMedia();
    CG_SofiaBlood_Reset();
    CG_SofiaBlood_SpawnImpact(pos, nrm, 1);
    CG_SofiaBlood_AddMist();
    CG_SofiaBlood_Draw2D();
    CG_SofiaCrosshair_RegisterCvars();
    CG_SofiaCrosshair_Reset();
    (void)CG_SofiaCrosshair_Draw(0);

    printf("test_sofia_compile_guards: all USE_SOFIA_*=0 stubs compiled cleanly!\n");
    return 0;
}
