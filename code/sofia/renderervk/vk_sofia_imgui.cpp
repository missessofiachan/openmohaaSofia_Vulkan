#include "../sofia_config.h"

#if USE_SOFIA_IMGUI

#ifndef IMGUI_IMPL_VULKAN_NO_PROTOTYPES
#define IMGUI_IMPL_VULKAN_NO_PROTOTYPES
#endif

#include "vk_sofia_imgui.h"
#include "vk_sofia_tonemap.h"
#include "../../renderervk/tr_local.h"

#include <SDL3/SDL.h>
#include "imgui.h"
#include "imgui_impl_sdl3.h"
#include "imgui_impl_vulkan.h"

#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "../qcommon/cvar_sofia_manifest.h"
#include "../client/cl_sofia_discord_tables_mohaa.h"

static struct {
    qboolean                  initialized;
    qboolean                  open;
    SDL_Window               *window;
    PFN_vkGetInstanceProcAddr getProcAddr;
    VkInstance                instance;
    VkDevice                  device;
    VkDescriptorPool          descPool;
    PFN_vkDestroyDescriptorPool qvkDestroyDescriptorPool;
} s_imgui;

static PFN_vkVoidFunction SofiaImgui_LoadVkFunc(const char *funcName, void *userData)
{
    (void)userData;
    if (!s_imgui.getProcAddr) {
        return NULL;
    }
    return s_imgui.getProcAddr(s_imgui.instance, funcName);
}

static void SofiaImgui_ToggleOpen(void)
{
    s_imgui.open = s_imgui.open ? qfalse : qtrue;
    if (s_imgui.window) {
        if (s_imgui.open) {
            SDL_SetWindowRelativeMouseMode(s_imgui.window, false);
            SDL_SetWindowMouseGrab(s_imgui.window, false);
            SDL_ShowCursor();
        } else {
            SDL_HideCursor();
        }
    }
}

static void SofiaImgui_ApplyTheme(void)
{
    ImGuiStyle &style = ImGui::GetStyle();
    style.WindowRounding    = 6.0f;
    style.FrameRounding     = 4.0f;
    style.ScrollbarRounding = 4.0f;
    style.TabRounding       = 4.0f;
    style.WindowPadding     = ImVec2(12.0f, 10.0f);
    style.FramePadding      = ImVec2(8.0f, 4.0f);
    style.ItemSpacing       = ImVec2(8.0f, 5.0f);
    ImGui::StyleColorsDark();
    ImVec4 *colors = style.Colors;
    colors[ImGuiCol_WindowBg]       = ImVec4(0.08f, 0.09f, 0.11f, 0.94f);
    colors[ImGuiCol_TitleBgActive]  = ImVec4(0.16f, 0.24f, 0.34f, 1.00f);
    colors[ImGuiCol_Header]         = ImVec4(0.18f, 0.28f, 0.40f, 0.70f);
    colors[ImGuiCol_HeaderHovered]  = ImVec4(0.24f, 0.38f, 0.54f, 0.85f);
    colors[ImGuiCol_Button]         = ImVec4(0.20f, 0.32f, 0.46f, 0.80f);
    colors[ImGuiCol_ButtonHovered]  = ImVec4(0.28f, 0.44f, 0.62f, 1.00f);
    colors[ImGuiCol_Tab]            = ImVec4(0.14f, 0.20f, 0.28f, 0.90f);
    colors[ImGuiCol_TabSelected]    = ImVec4(0.24f, 0.38f, 0.54f, 1.00f);
}

void VK_SofiaImgui_Init(
    void                     *sdlWindow,
    PFN_vkGetInstanceProcAddr getProcAddr,
    VkInstance                instance,
    VkPhysicalDevice          physDevice,
    VkDevice                  device,
    uint32_t                  queueFamily,
    VkQueue                   queue,
    VkRenderPass              renderPass,
    uint32_t                  imageCount,
    VkPipelineCache           pipelineCache)
{
    PFN_vkCreateDescriptorPool qvkCreateDescriptorPool;
    VkDescriptorPoolSize poolSize;
    VkDescriptorPoolCreateInfo poolInfo;
    ImGui_ImplVulkan_InitInfo initInfo;

    if (s_imgui.initialized || !sdlWindow || !getProcAddr || !instance || !device) {
        return;
    }

    s_imgui.window                   = (SDL_Window *)sdlWindow;
    s_imgui.getProcAddr              = getProcAddr;
    s_imgui.instance                 = instance;
    s_imgui.device                   = device;
    s_imgui.qvkDestroyDescriptorPool = (PFN_vkDestroyDescriptorPool)getProcAddr(instance, "vkDestroyDescriptorPool");
    qvkCreateDescriptorPool          = (PFN_vkCreateDescriptorPool)getProcAddr(instance, "vkCreateDescriptorPool");
    if (!qvkCreateDescriptorPool || !s_imgui.qvkDestroyDescriptorPool) {
        return;
    }

    memset(&poolSize, 0, sizeof(poolSize));
    poolSize.type            = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER;
    poolSize.descriptorCount = 1000;

    memset(&poolInfo, 0, sizeof(poolInfo));
    poolInfo.sType         = VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO;
    poolInfo.flags         = VK_DESCRIPTOR_POOL_CREATE_FREE_DESCRIPTOR_SET_BIT;
    poolInfo.maxSets       = 1000;
    poolInfo.poolSizeCount = 1;
    poolInfo.pPoolSizes    = &poolSize;

    if (qvkCreateDescriptorPool(device, &poolInfo, NULL, &s_imgui.descPool) != VK_SUCCESS) {
        return;
    }

    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    ImGuiIO &io = ImGui::GetIO();
    io.IniFilename = NULL;
    SofiaImgui_ApplyTheme();

    ImGui_ImplVulkan_LoadFunctions(VK_API_VERSION_1_0, SofiaImgui_LoadVkFunc, NULL);
    ImGui_ImplSDL3_InitForVulkan(s_imgui.window);

    memset(&initInfo, 0, sizeof(initInfo));
    initInfo.Instance        = instance;
    initInfo.PhysicalDevice  = physDevice;
    initInfo.Device          = device;
    initInfo.QueueFamily     = queueFamily;
    initInfo.Queue           = queue;
    initInfo.PipelineCache   = pipelineCache;
    initInfo.DescriptorPool  = s_imgui.descPool;
    initInfo.RenderPass      = renderPass;
    initInfo.Subpass         = 0;
    initInfo.MinImageCount   = imageCount > 1 ? imageCount : 2;
    initInfo.ImageCount      = imageCount > 1 ? imageCount : 2;
    initInfo.MSAASamples     = VK_SAMPLE_COUNT_1_BIT;

    if (!ImGui_ImplVulkan_Init(&initInfo)) {
        ImGui_ImplSDL3_Shutdown();
        ImGui::DestroyContext();
        s_imgui.qvkDestroyDescriptorPool(device, s_imgui.descPool, NULL);
        s_imgui.descPool = VK_NULL_HANDLE;
        return;
    }

    s_imgui.initialized = qtrue;
    s_imgui.open        = qfalse;
}

void VK_SofiaImgui_OnSwapchainRecreate(VkRenderPass renderPass, uint32_t imageCount)
{
    (void)renderPass;
    if (!s_imgui.initialized) {
        return;
    }
    ImGui_ImplVulkan_SetMinImageCount(imageCount > 1 ? imageCount : 2);
}

void VK_SofiaImgui_Shutdown(void)
{
    if (!s_imgui.initialized) {
        return;
    }
    ImGui_ImplVulkan_Shutdown();
    ImGui_ImplSDL3_Shutdown();
    ImGui::DestroyContext();
    if (s_imgui.descPool != VK_NULL_HANDLE && s_imgui.qvkDestroyDescriptorPool) {
        s_imgui.qvkDestroyDescriptorPool(s_imgui.device, s_imgui.descPool, NULL);
        s_imgui.descPool = VK_NULL_HANDLE;
    }
    memset(&s_imgui, 0, sizeof(s_imgui));
}

qboolean VK_SofiaImgui_IsOpen(void)
{
    return (s_imgui.initialized && s_imgui.open) ? qtrue : qfalse;
}

qboolean VK_SofiaImgui_ProcessSDLEvent(const void *sdlEvent)
{
    const SDL_Event *ev = (const SDL_Event *)sdlEvent;
    if (!s_imgui.initialized || !ev) {
        return qfalse;
    }
    if (ev->type == SDL_EVENT_KEY_DOWN && !ev->key.repeat && ev->key.key == SDLK_F10) {
        SofiaImgui_ToggleOpen();
        return qtrue;
    }
    if (!s_imgui.open) {
        return qfalse;
    }
    if (ev->type == SDL_EVENT_KEY_DOWN && ev->key.key == SDLK_ESCAPE) {
        SofiaImgui_ToggleOpen();
        return qtrue;
    }
    ImGui_ImplSDL3_ProcessEvent(ev);
    return qtrue;
}

static int SofiaImgui_StrContainsCI(const char *hay, const char *needle)
{
    size_t i, j;
    if (!needle || !needle[0]) return 1;
    if (!hay) return 0;
    for (i = 0; hay[i]; i++) {
        for (j = 0; needle[j]; j++) {
            if (!hay[i + j]) return 0;
            if (tolower((unsigned char)hay[i + j]) != tolower((unsigned char)needle[j])) break;
        }
        if (!needle[j]) return 1;
    }
    return 0;
}

static int SofiaImgui_IsBoolCvar(const sofiaCvarEntry_t *e)
{
    return (strstr(e->description, "0/1") != NULL) ? 1 : 0;
}

static void SofiaImgui_DrawSettingsTab(void)
{
    static char searchBuf[128] = "";
    static int  presetIdx      = 0;
    static const char *presets[] = {
        "rtcw", "powertrip", "casual", "balanced", "tough", "hardcore", "wolfenstein", "quake", "cod"
    };
    const char *currentSection = "Engine";
    bool sectionOpen           = true;
    size_t i;

    ImGui::InputTextWithHint("##cvar_search", "Filter Sofia CVars...", searchBuf, sizeof(searchBuf));
    ImGui::SameLine();
    if (ImGui::Button("Save to sofia_cvars.cfg")) {
        ri.Cmd_ExecuteText(EXEC_APPEND, "sofia_save_cvars\n");
    }
    ImGui::SameLine();
    if (ImGui::Button("Apply Latched (vid_restart)")) {
        ri.Cmd_ExecuteText(EXEC_APPEND, "vid_restart\n");
    }

    ImGui::SetNextItemWidth(160.0f);
    ImGui::Combo("##health_preset", &presetIdx, presets, (int)(sizeof(presets) / sizeof(presets[0])));
    ImGui::SameLine();
    if (ImGui::Button("Apply Health Preset")) {
        char cmd[64];
        snprintf(cmd, sizeof(cmd), "sofia_health_preset %s\n", presets[presetIdx]);
        ri.Cmd_ExecuteText(EXEC_APPEND, cmd);
    }
    ImGui::Separator();

    ImGui::BeginChild("SettingsScroll", ImVec2(0, 0), false);
    for (i = 0; i < sizeof(s_sofiaCvarManifest) / sizeof(s_sofiaCvarManifest[0]); i++) {
        const sofiaCvarEntry_t *e = &s_sofiaCvarManifest[i];
        const char *sec = Cvar_SofiaSection(e->name);
        cvar_t *cv;
        if (sec) {
            currentSection = sec;
            if (!searchBuf[0]) {
                sectionOpen = ImGui::CollapsingHeader(currentSection, ImGuiTreeNodeFlags_DefaultOpen);
            } else {
                sectionOpen = true;
            }
        }
        if (!sectionOpen) {
            continue;
        }
        if (searchBuf[0] &&
            !SofiaImgui_StrContainsCI(e->name, searchBuf) &&
            !SofiaImgui_StrContainsCI(e->description, searchBuf)) {
            continue;
        }

        cv = ri.Cvar_Get(e->name, e->defaultValue, 0);
        if (!cv) {
            continue;
        }

        ImGui::PushID((int)i);
        if (SofiaImgui_IsBoolCvar(e)) {
            bool b = (cv->integer != 0);
            if (ImGui::Checkbox(e->name, &b)) {
                ri.Cvar_Set(e->name, b ? "1" : "0");
            }
        } else if (!strcmp(e->name, "g_sofiaAiHardcore")) {
            int v = cv->integer;
            if (ImGui::SliderInt(e->name, &v, 0, 4)) {
                char buf[16];
                snprintf(buf, sizeof(buf), "%d", v);
                ri.Cvar_Set(e->name, buf);
            }
        } else if (!strcmp(e->name, "g_sofiaHealthRegen")) {
            static const char *modes[] = {"0: Off", "1: Full", "2: Segmented (20%)"};
            int v = cv->integer;
            if (v < 0) v = 0;
            if (v > 2) v = 2;
            if (ImGui::Combo(e->name, &v, modes, 3)) {
                char buf[16];
                snprintf(buf, sizeof(buf), "%d", v);
                ri.Cvar_Set(e->name, buf);
            }
        } else if (!strcmp(e->name, "g_sofiaSprintMult") ||
                   !strcmp(e->name, "g_sofiaStaminaMax") ||
                   !strcmp(e->name, "g_sofiaStaminaDrain") ||
                   !strcmp(e->name, "g_sofiaStaminaRegen") ||
                   !strcmp(e->name, "g_sofiaStaminaJumpCost") ||
                   !strcmp(e->name, "g_sofiaSlideSpeedMult") ||
                   !strcmp(e->name, "g_sofiaSlideDuration") ||
                   !strcmp(e->name, "g_sofiaSlideCooldown") ||
                   !strcmp(e->name, "g_sofiaSlideStaminaCost")) {
            float minV = 0.0f, maxV = 10.0f;
            const char *fmt = "%.2f";
            if (!strcmp(e->name, "g_sofiaSprintMult")) { minV = 1.0f; maxV = 2.5f; }
            else if (!strcmp(e->name, "g_sofiaStaminaMax")) { minV = 5.0f; maxV = 60.0f; fmt = "%.1f s"; }
            else if (!strcmp(e->name, "g_sofiaStaminaDrain")) { minV = 0.1f; maxV = 5.0f; fmt = "%.2f/s"; }
            else if (!strcmp(e->name, "g_sofiaStaminaRegen")) { minV = 0.1f; maxV = 5.0f; fmt = "%.2f/s"; }
            else if (!strcmp(e->name, "g_sofiaStaminaJumpCost")) { minV = 0.0f; maxV = 10.0f; fmt = "%.1f"; }
            else if (!strcmp(e->name, "g_sofiaSlideSpeedMult")) { minV = 1.0f; maxV = 3.0f; }
            else if (!strcmp(e->name, "g_sofiaSlideDuration")) { minV = 0.25f; maxV = 2.0f; fmt = "%.2f s"; }
            else if (!strcmp(e->name, "g_sofiaSlideCooldown")) { minV = 0.0f; maxV = 3.0f; fmt = "%.2f s"; }
            else if (!strcmp(e->name, "g_sofiaSlideStaminaCost")) { minV = 0.0f; maxV = 10.0f; fmt = "%.1f"; }
            float f = cv->value;
            ImGui::SetNextItemWidth(160.0f);
            if (ImGui::SliderFloat(e->name, &f, minV, maxV, fmt)) {
                char buf[32];
                snprintf(buf, sizeof(buf), "%.3f", f);
                ri.Cvar_Set(e->name, buf);
            }
        } else {
            char valBuf[128];
            snprintf(valBuf, sizeof(valBuf), "%s", cv->string ? cv->string : e->defaultValue);
            ImGui::SetNextItemWidth(160.0f);
            if (ImGui::InputText(e->name, valBuf, sizeof(valBuf), ImGuiInputTextFlags_EnterReturnsTrue)) {
                ri.Cvar_Set(e->name, valBuf);
            }
        }
        if (e->flags & CVAR_LATCH) {
            ImGui::SameLine();
            ImGui::TextDisabled("[restart]");
        }
        if (ImGui::IsItemHovered()) {
            ImGui::SetTooltip("%s\nDefault: %s", e->description, e->defaultValue);
        }
        ImGui::PopID();
    }
    ImGui::EndChild();
}

static int SofiaImgui_GetMapExpansion(const char *mapName)
{
    if (!mapName) return 0;
    if (strncmp(mapName, "m1", 2) == 0 || strncmp(mapName, "m2", 2) == 0 ||
        strncmp(mapName, "m3", 2) == 0 || strncmp(mapName, "m4", 2) == 0 ||
        strncmp(mapName, "m5", 2) == 0 || strncmp(mapName, "m6", 2) == 0 ||
        strncmp(mapName, "training", 8) == 0) {
        return 0; /* Allied Assault */
    }
    if (strncmp(mapName, "m1l", 3) != 0 &&
        (strncmp(mapName, "ba", 2) == 0 || strncmp(mapName, "ar", 2) == 0 || strncmp(mapName, "be", 2) == 0)) {
        return 1; /* Spearhead */
    }
    if (strncmp(mapName, "tun", 3) == 0 || strncmp(mapName, "sic", 3) == 0 ||
        strncmp(mapName, "ita", 3) == 0 || strncmp(mapName, "anz", 3) == 0 ||
        strncmp(mapName, "mon", 3) == 0) {
        return 2; /* Breakthrough */
    }
    return 3; /* Multiplayer / Other */
}

static void SofiaImgui_DrawLevelLoaderTab(void)
{
    static int  expFilter  = 0;
    static char searchBuf[128] = "";
    static bool useDevmap  = false;
    static const char *expNames[] = {"Allied Assault (main)", "Spearhead (mainta)", "Breakthrough (maintt)", "Multiplayer / Other"};
    const char *lastChapter = NULL;
    bool chapterOpen        = true;
    size_t i;

    ImGui::SetNextItemWidth(220.0f);
    ImGui::Combo("Expansion", &expFilter, expNames, 4);
    ImGui::SameLine();
    ImGui::Checkbox("devmap (cheats)", &useDevmap);
    ImGui::InputTextWithHint("##map_search", "Filter chapter or level name...", searchBuf, sizeof(searchBuf));
    ImGui::Separator();

    ImGui::BeginChild("LevelsScroll", ImVec2(0, 0), false);
    for (i = 0; i < sizeof(s_sofiaMohaaMapTable) / sizeof(s_sofiaMohaaMapTable[0]); i++) {
        const sofiaMohaaMapEntry_t *m = &s_sofiaMohaaMapTable[i];
        int exp = (m->flags & MAP_FLAG_MP) ? 3 : SofiaImgui_GetMapExpansion(m->map);
        if (exp != expFilter) {
            continue;
        }
        if (searchBuf[0] &&
            !SofiaImgui_StrContainsCI(m->map, searchBuf) &&
            !SofiaImgui_StrContainsCI(m->mission_group, searchBuf) &&
            !SofiaImgui_StrContainsCI(m->level_name, searchBuf)) {
            continue;
        }

        if (!lastChapter || strcmp(lastChapter, m->mission_group) != 0) {
            lastChapter = m->mission_group;
            chapterOpen = ImGui::CollapsingHeader(lastChapter, ImGuiTreeNodeFlags_DefaultOpen);
        }
        if (!chapterOpen) {
            continue;
        }

        ImGui::PushID((int)i);
        if (ImGui::Button("Load")) {
            char cmd[128];
            const char *verb = (m->flags & MAP_FLAG_MP) ? "map" : (useDevmap ? "devmap" : "spmap");
            snprintf(cmd, sizeof(cmd), "%s %s\n", verb, m->map);
            ri.Cmd_ExecuteText(EXEC_APPEND, cmd);
            SofiaImgui_ToggleOpen();
        }
        ImGui::SameLine();
        ImGui::Text("%s", m->level_name);
        ImGui::SameLine();
        ImGui::TextDisabled("[%s]  %s", m->map, m->location_year ? m->location_year : "");
        ImGui::PopID();
    }
    ImGui::EndChild();
}

void VK_SofiaImgui_Render(VkCommandBuffer cmd)
{
    if (!s_imgui.initialized || !s_imgui.open) {
        return;
    }

    ImGui_ImplVulkan_NewFrame();
    ImGui_ImplSDL3_NewFrame();
    ImGui::NewFrame();

    ImGui::SetNextWindowSize(ImVec2(760.0f, 560.0f), ImGuiCond_FirstUseEver);
    bool open = true;
    if (ImGui::Begin("Sofia Edition Control Panel [F10]", &open)) {
        if (ImGui::BeginTabBar("SofiaTabs")) {
            if (ImGui::BeginTabItem("Sofia Settings")) {
                SofiaImgui_DrawSettingsTab();
                ImGui::EndTabItem();
            }
            if (ImGui::BeginTabItem("Campaign & Level Loader")) {
                SofiaImgui_DrawLevelLoaderTab();
                ImGui::EndTabItem();
            }
            if (ImGui::BeginTabItem("Shader & Graphics")) {
                VK_SofiaTonemap_DrawImGuiTab();
                ImGui::EndTabItem();
            }
            ImGui::EndTabBar();
        }
    }
    ImGui::End();

    if (!open) {
        SofiaImgui_ToggleOpen();
    }

    ImGui::Render();
    ImGui_ImplVulkan_RenderDrawData(ImGui::GetDrawData(), cmd);
}

#endif /* USE_SOFIA_IMGUI */
