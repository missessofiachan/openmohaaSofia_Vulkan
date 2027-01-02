#define _POSIX_C_SOURCE 200809L
#include <assert.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

#include "sofia/qcommon/cvar_sofia_manifest.h"

static char testHome[] = "/tmp/test_sofia_cvars_XXXXXX";
static const char *presetArgument;
static int presetSetCount;
static const char *decayValue;
static const char *regenValue;
static const char *latchedRenderer = "vulkan";

int Cmd_Argc(void) { return 2; }
char *Cmd_Argv(int arg) { return (char *)(arg == 1 ? presetArgument : "sofia_health_preset"); }
void QDECL Com_Printf(const char *fmt, ...) { (void)fmt; }
void Cvar_Set(const char *name, const char *value)
{
    ++presetSetCount;
    if (!strcmp(name, "g_sofiaOverhealDecay")) decayValue = value;
    if (!strcmp(name, "g_sofiaHealthRegen")) regenValue = value;
    assert(strcmp(name, "g_sofiaHealthSP") && strcmp(name, "g_sofiaHealthMP"));
}

char *Cvar_VariableString(const char *name)
{
    size_t i;
    if (!strcmp(name, "fs_homeconfigpath")) {
        return testHome;
    }
    if (!strcmp(name, "g_sofiaAiMP")) {
        return "0";
    }
    if (!strcmp(name, "cl_renderer")) {
        return "opengl1";
    }
    for (i = 0; i < sizeof(s_sofiaCvarManifest) / sizeof(s_sofiaCvarManifest[0]); ++i) {
        if (!strcmp(name, s_sofiaCvarManifest[i].name)) {
            return (char *)s_sofiaCvarManifest[i].defaultValue;
        }
    }
    return "";
}

const char *Cvar_VariableLatchedString(const char *name)
{
    if (!strcmp(name, "cl_renderer")) {
        return latchedRenderer;
    }
    return Cvar_VariableString(name);
}

size_t QDECL Com_sprintf(char *dest, size_t size, const char *fmt, ...)
{
    int result;
    va_list args;
    va_start(args, fmt);
    result = vsnprintf(dest, size, fmt, args);
    va_end(args);
    assert(result >= 0);
    return (size_t)result;
}

qboolean FS_CreatePath(const char *path)
{
    char directory[MAX_OSPATH];
    (void)path;
    assert(snprintf(directory, sizeof(directory), "%s/%s", testHome, BASEGAME) > 0);
    assert(mkdir(directory, 0700) == 0);
    return qfalse;
}

int main(void)
{
    char path[MAX_OSPATH];
    char directory[MAX_OSPATH];
    char contents[32768];
    size_t length;
    FILE *file;

    assert(mkdtemp(testHome) != NULL);
    assert(Cvar_SofiaConfigExists() == qfalse);
    Cvar_SofiaSetStartupSettled(qtrue);
    Cvar_WriteSofiaVariables();
    assert(Cvar_SofiaConfigExists() == qtrue);
    assert(snprintf(directory, sizeof(directory), "%s/%s", testHome, BASEGAME) > 0);
    assert(snprintf(path, sizeof(path), "%s/sofia_cvars.cfg", directory) > 0);
    file = fopen(path, "rb");
    assert(file != NULL);
    length = fread(contents, 1, sizeof(contents) - 1, file);
    assert(!ferror(file) && feof(file));
    contents[length] = '\0';
    assert(fclose(file) == 0);

    assert(strstr(contents, "// --- Engine ---\nseta cl_renderer \"vulkan\"") != NULL);

    /* Simulate expansion startup before startup settles: must not overwrite existing config */
    Cvar_SofiaSetStartupSettled(qfalse);
    latchedRenderer = "opengl1";
    Cvar_WriteSofiaVariables();
    file = fopen(path, "rb");
    assert(file != NULL);
    length = fread(contents, 1, sizeof(contents) - 1, file);
    contents[length] = '\0';
    assert(fclose(file) == 0);
    assert(strstr(contents, "seta cl_renderer \"vulkan\"") != NULL);
    latchedRenderer = "vulkan";
    Cvar_SofiaSetStartupSettled(qtrue);
    assert(strstr(contents, "// --- Graphics ---\nseta r_ext_texture_filter_anisotropic ") != NULL);
    assert(strstr(contents, "// --- Health ---\nseta g_sofiaHealthSP \"1\"") != NULL);
    assert(strstr(contents, "seta g_sofiaHealthMP \"1\"") != NULL);
    assert(strstr(contents, "seta g_sofiaHealthRegen \"0\"") != NULL);
    assert(strstr(contents, "seta g_sofiaOverheal \"0\"") != NULL);
    assert(strstr(contents, "seta g_sofiaHealthDelay \"2.5\"") != NULL);
    assert(strstr(contents, "seta g_sofiaOverhealDecay \"-1\"") != NULL);
    assert(strstr(contents, "seta g_sofiaHealthSound \"0\"") != NULL);
#if USE_SOFIA_AUDIO
    assert(strstr(contents, "seta s_sofiaVoiceClarity \"0\"") != NULL);
    assert(strstr(contents, "seta s_sofiaTinnitus \"0\"") != NULL);
    assert(strstr(contents, "seta s_sofiaOcclusionDebug \"0\"") != NULL);
    assert(strstr(contents, "seta s_sofiaReverbDebug \"0\"") != NULL);
#else
    assert(strstr(contents, "seta s_sofiaOcclusionDebug ") == NULL);
    assert(strstr(contents, "seta s_sofiaReverbDebug ") == NULL);
#endif
#if USE_SOFIA_AI
    assert(strstr(contents, "// --- Sofia AI ---\nseta g_sofiaAiMP \"0\"") != NULL);
    assert(strstr(contents, "seta g_sofiaAiSP \"1\"") != NULL);
    assert(strstr(contents, "seta g_sofiaAiGrenadeFlush \"1\"") != NULL);
    assert(strstr(contents, "seta g_sofiaAiHardcore \"0\"") != NULL);
    assert(strstr(contents, "seta g_sofiaDynamicScripting \"1\"") != NULL);
    assert(strstr(contents, "seta g_sofiaDirector \"1\"") != NULL);
    assert(strstr(contents, "seta g_sofiaMorale \"1\"") != NULL);
    assert(strstr(contents, "seta g_sofiaRoomPlanner \"1\"") != NULL);
    assert(strstr(contents, "seta g_sofiaAiTelemetry \"0\"") != NULL);
#else
    assert(strstr(contents, "// --- Sofia AI ---") == NULL);
    assert(strstr(contents, "seta g_sofiaAiMP ") == NULL);
#endif
#if USE_SOFIA_STEALTH
    assert(strstr(contents, "seta g_sofiaStealth \"1\"") != NULL);
#else
    assert(strstr(contents, "seta g_sofiaStealth ") == NULL);
#endif
    presetArgument = "wolfenstein";
    Cvar_SofiaHealthPreset_f();
    assert(presetSetCount == 11 && !strcmp(decayValue, "1") && !strcmp(regenValue, "2"));
    presetArgument = "cod";
    Cvar_SofiaHealthPreset_f();
    assert(presetSetCount == 22 && !strcmp(decayValue, "0") && !strcmp(regenValue, "1"));
    presetArgument = "invalid";
    Cvar_SofiaHealthPreset_f();
    assert(presetSetCount == 22);

    assert(unlink(path) == 0);
    assert(rmdir(directory) == 0);
    assert(rmdir(testHome) == 0);
    puts("test_sofia_cvar_manifest: all tests passed!");
    return 0;
}
