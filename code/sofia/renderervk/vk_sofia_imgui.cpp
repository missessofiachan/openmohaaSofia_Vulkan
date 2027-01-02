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
#include "../qcommon/com_sofia_profiler.h"
#include "../client/cl_sofia_discord_tables_mohaa.h"

static struct {
    qboolean                  initialized;
    qboolean                  open;
    qboolean                  showOverlay;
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
        "powertrip", "casual", "balanced", "tough", "hardcore", "wolfenstein", "quake", "cod"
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
    {
        cvar_t *activeR = ri.Cvar_Get("cl_renderer_active", "", 0);
        cvar_t *fbReason = ri.Cvar_Get("cl_renderer_fallback_reason", "", 0);
        if (activeR && activeR->string && activeR->string[0]) {
            ImGui::SameLine();
            ImGui::Text("Active Renderer: %s", activeR->string);
            if (fbReason && fbReason->string && fbReason->string[0]) {
                ImGui::TextColored(ImVec4(1.0f, 0.7f, 0.2f, 1.0f), "Fallback Reason: %s", fbReason->string);
            }
        }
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
        } else if (!strcmp(e->name, "com_maxfps")) {
            cvar_t *cv = ri.Cvar_Get(e->name, e->defaultValue, 0);
            int fpsVal = cv ? cv->integer : 85;
            if (fpsVal < 0) fpsVal = 0;
            if (fpsVal > 1000) fpsVal = 1000;
            ImGui::SetNextItemWidth(220.0f);
            if (ImGui::SliderInt("com_maxfps", &fpsVal, 0, 1000, fpsVal == 0 ? "Uncapped (0)" : "%d FPS")) {
                char buf[16];
                snprintf(buf, sizeof(buf), "%d", fpsVal);
                ri.Cvar_Set(e->name, buf);
            }
            ImGui::Indent(12.0f);
            if (ImGui::SmallButton("Uncapped")) { ri.Cvar_Set(e->name, "0"); }
            ImGui::SameLine();
            if (ImGui::SmallButton("60")) { ri.Cvar_Set(e->name, "60"); }
            ImGui::SameLine();
            if (ImGui::SmallButton("120")) { ri.Cvar_Set(e->name, "120"); }
            ImGui::SameLine();
            if (ImGui::SmallButton("142 (G-Sync)")) { ri.Cvar_Set(e->name, "142"); }
            ImGui::SameLine();
            if (ImGui::SmallButton("237")) { ri.Cvar_Set(e->name, "237"); }
            ImGui::SameLine();
            if (ImGui::SmallButton("1000")) { ri.Cvar_Set(e->name, "1000"); }
            ImGui::Unindent(12.0f);
            {
                cvar_t *vs = ri.Cvar_Get("r_swapInterval", "0", 0);
                int si = vs ? vs->integer : 0;
                if (si < 0 || si > 2) si = 0;
                const char *vsItems[] = { "0: Off (Immediate / Uncapped)", "1: VSync (FIFO)", "2: Mailbox (Fast VSync)" };
                ImGui::SetNextItemWidth(220.0f);
                if (ImGui::Combo("VSync / Present Mode", &si, vsItems, 3)) {
                    char buf[16];
                    snprintf(buf, sizeof(buf), "%d", si);
                    ri.Cvar_Set("r_swapInterval", buf);
                }
            }
        } else if (!strcmp(e->name, "r_sofiaViewmodelFov")) {
            cvar_t *fovCv = ri.Cvar_Get("cg_fov", "80", CVAR_ARCHIVE);
            float worldFov = fovCv ? fovCv->value : 80.0f;
            if (worldFov < 65.0f) worldFov = 65.0f;
            if (worldFov > 120.0f) worldFov = 120.0f;
            ImGui::SetNextItemWidth(160.0f);
            if (ImGui::SliderFloat("Field of View (cg_fov)", &worldFov, 65.0f, 120.0f, "%.0f deg")) {
                char buf[16];
                snprintf(buf, sizeof(buf), "%.0f", worldFov);
                ri.Cvar_Set("cg_fov", buf);
            }
            ImGui::SameLine();
            if (ImGui::SmallButton("80##fov")) { ri.Cvar_Set("cg_fov", "80"); }
            ImGui::SameLine();
            if (ImGui::SmallButton("90##fov")) { ri.Cvar_Set("cg_fov", "90"); }
            ImGui::SameLine();
            if (ImGui::SmallButton("100##fov")) { ri.Cvar_Set("cg_fov", "100"); }
            ImGui::SameLine();
            if (ImGui::SmallButton("110##fov")) { ri.Cvar_Set("cg_fov", "110"); }

            float vmFov = cv->value;
            if (vmFov < 0.0f) vmFov = 0.0f;
            if (vmFov > 115.0f) vmFov = 115.0f;
            ImGui::SetNextItemWidth(160.0f);
            if (ImGui::SliderFloat(e->name, &vmFov, 0.0f, 115.0f, vmFov <= 0.0f ? "Match World (0)" : "%.0f deg")) {
                char buf[16];
                if (vmFov > 0.0f && vmFov < 50.0f) vmFov = 50.0f;
                snprintf(buf, sizeof(buf), "%.0f", vmFov);
                ri.Cvar_Set(e->name, buf);
            }
            ImGui::SameLine();
            if (ImGui::SmallButton("Match World##vmfov")) { ri.Cvar_Set(e->name, "0"); }
        } else if (!strcmp(e->name, "g_sofiaSimpleZoom")) {
            int val = cv->integer;
            if (val < 0) val = 0;
            if (val > 2) val = 2;
            const char *items[] = { "0: Off (Vanilla)", "1: Dedicated Key Only", "2: Dedicated Key + Right-Click" };
            ImGui::SetNextItemWidth(220.0f);
            if (ImGui::Combo("Simple Zoom Mode (g_sofiaSimpleZoom)", &val, items, 3)) {
                char buf[16];
                snprintf(buf, sizeof(buf), "%d", val);
                ri.Cvar_Set(e->name, buf);
            }
            ImGui::TextDisabled("Bind +sofia_zoom / sofia_zoom_toggle; in mode 2 bind sofia_melee for rifle-butt melee");
        } else if (!strcmp(e->name, "cg_sofiaZoomHold")) {
            int val = (cv->integer != 0) ? 1 : 0;
            const char *items[] = { "Toggle (0)", "Hold (1)" };
            ImGui::SetNextItemWidth(160.0f);
            if (ImGui::Combo("Zoom Input Mode (cg_sofiaZoomHold)", &val, items, 2)) {
                ri.Cvar_Set(e->name, val ? "1" : "0");
            }
        } else if (!strcmp(e->name, "cg_sofiaZoomViewmodel")) {
            bool on = (cv->integer != 0);
            if (ImGui::Checkbox("Subtle Viewmodel Tuck & Reduced Sway (cg_sofiaZoomViewmodel)", &on)) {
                ri.Cvar_Set(e->name, on ? "1" : "0");
            }
        } else if (!strcmp(e->name, "g_sofiaReloadCancel")) {
            cvar_t *cv = ri.Cvar_Get(e->name, e->defaultValue, 0);
            int val = cv ? cv->integer : 1;
            if (val < 0) val = 0;
            if (val > 2) val = 2;
            const char *items[] = { "Off (Vanilla)", "Weapon Switch", "Weapon Switch + Sprint/Fire" };
            ImGui::SetNextItemWidth(220.0f);
            if (ImGui::Combo("g_sofiaReloadCancel", &val, items, 3)) {
                char buf[16];
                Com_sprintf(buf, sizeof(buf), "%d", val);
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
                   !strcmp(e->name, "g_sofiaSlideStaminaCost") ||
                   !strcmp(e->name, "cg_sofiaZoomFovScale") ||
                   !strcmp(e->name, "cg_sofiaZoomSpeed") ||
                   !strcmp(e->name, "cg_sofiaZoomSensScale") ||
                   !strcmp(e->name, "g_sofiaZoomSpreadMult") ||
                   !strcmp(e->name, "g_sofiaZoomMoveMult")) {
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
            else if (!strcmp(e->name, "cg_sofiaZoomFovScale")) { minV = 0.45f; maxV = 0.95f; fmt = "%.2fx"; }
            else if (!strcmp(e->name, "cg_sofiaZoomSpeed")) { minV = 2.0f; maxV = 30.0f; fmt = "%.1f"; }
            else if (!strcmp(e->name, "cg_sofiaZoomSensScale")) { minV = 0.25f; maxV = 2.0f; fmt = "%.2fx"; }
            else if (!strcmp(e->name, "g_sofiaZoomSpreadMult")) { minV = 0.35f; maxV = 1.0f; fmt = "%.2fx"; }
            else if (!strcmp(e->name, "g_sofiaZoomMoveMult")) { minV = 0.50f; maxV = 1.0f; fmt = "%.2fx"; }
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
        strncmp(mapName, "training", 8) == 0 ||
        strncmp(mapName, "briefing", 8) == 0 ||
        strcmp(mapName, "credits") == 0) {
        return 0; /* Allied Assault */
    }
    if (strncmp(mapName, "t1", 2) == 0 || strncmp(mapName, "t2", 2) == 0 ||
        strncmp(mapName, "t3", 2) == 0 ||
        (strncmp(mapName, "m1l", 3) != 0 &&
         (strncmp(mapName, "ba", 2) == 0 || strncmp(mapName, "ar", 2) == 0 || strncmp(mapName, "be", 2) == 0))) {
        return 1; /* Spearhead */
    }
    if (strncmp(mapName, "e1", 2) == 0 || strncmp(mapName, "e2", 2) == 0 ||
        strncmp(mapName, "e3", 2) == 0 ||
        strncmp(mapName, "tun", 3) == 0 || strncmp(mapName, "sic", 3) == 0 ||
        strncmp(mapName, "ita", 3) == 0 || strncmp(mapName, "anz", 3) == 0 ||
        strncmp(mapName, "mon", 3) == 0) {
        return 2; /* Breakthrough */
    }
    return 3; /* Multiplayer / Other */
}

static void SofiaImgui_FormatMapPath(const char *map, int isMp, char *out, size_t outSize)
{
    if (!map || !out || outSize == 0) {
        return;
    }
    if (!isMp || strchr(map, '/')) {
        snprintf(out, outSize, "%s", map);
        return;
    }
    if (strcmp(map, "mp_kasserline_tow") == 0) {
        snprintf(out, outSize, "obj/mp_kasserine_tow");
    } else if (strstr(map, "_lib")) {
        snprintf(out, outSize, "lib/%s", map);
    } else if (strstr(map, "_obj") || strstr(map, "_tow") || strncmp(map, "obj_", 4) == 0) {
        snprintf(out, outSize, "obj/%s", map);
    } else {
        snprintf(out, outSize, "dm/%s", map);
    }
}

static void SofiaImgui_DrawLevelLoaderTab(void)
{
    static bool expInit    = false;
    static int  expFilter  = 0;
    static char searchBuf[128] = "";
    static bool useDevmap  = false;
    static const char *expNames[] = {"Allied Assault (main)", "Spearhead (mainta)", "Breakthrough (maintt)", "Multiplayer / Other"};
    const char *lastChapter = NULL;
    bool chapterOpen        = true;
    size_t i;

    if (!expInit) {
        cvar_t *tg = ri.Cvar_Get("com_target_game", "0", 0);
        if (tg && tg->integer >= 0 && tg->integer <= 2) {
            expFilter = tg->integer;
        }
        expInit = true;
    }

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
            char mapPath[128];
            char cmd[192];
            const char *verb = (m->flags & MAP_FLAG_MP) ? "map" : (useDevmap ? "devmap" : "spmap");
            SofiaImgui_FormatMapPath(m->map, (m->flags & MAP_FLAG_MP) ? 1 : 0, mapPath, sizeof(mapPath));
            snprintf(cmd, sizeof(cmd), "%s %s\n", verb, mapPath);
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

static void SofiaImgui_BotSliderFloat(const char *label, const char *cvarName, const char *defVal, float minV, float maxV, const char *fmt)
{
    cvar_t *cv = ri.Cvar_Get(cvarName, defVal, 0);
    float   v  = cv ? cv->value : (float)atof(defVal);
    ImGui::SetNextItemWidth(180.0f);
    if (ImGui::SliderFloat(label, &v, minV, maxV, fmt)) {
        char buf[32];
        snprintf(buf, sizeof(buf), "%.3f", v);
        ri.Cvar_Set(cvarName, buf);
    }
}

static void SofiaImgui_BotCheckbox(const char *label, const char *cvarName, const char *defVal)
{
    cvar_t *cv = ri.Cvar_Get(cvarName, defVal, 0);
    bool    b  = cv ? (cv->integer != 0) : (atoi(defVal) != 0);
    if (ImGui::Checkbox(label, &b)) {
        ri.Cvar_Set(cvarName, b ? "1" : "0");
    }
}

static void SofiaImgui_DrawBotMatchTab(void)
{
    static bool s_init = false;
    static int  s_expIdx = 0;
    static int  s_mapIdx = 0;
    static int  s_gametype = 2;
    static int  s_numBots = 8;
    static int  s_maxBots = 8;
    static int  s_maxClients = 4;
    static bool s_sharedBots = false;
    static int  s_fragLimit = 30;
    static int  s_timeLimit = 15;
    static int  s_roundLimit = 0;
    static bool s_teamDamage = false;
    static int  s_allowJoinTime = 30;
    static bool s_devmap = false;
    static char s_customMap[64] = "";

    if (!s_init) {
        cvar_t *fsGame = ri.Cvar_Get("fs_game", "main", 0);
        cvar_t *gt     = ri.Cvar_Get("g_gametype", "0", 0);
        cvar_t *nb     = ri.Cvar_Get("sv_numbots", "0", 0);
        cvar_t *mb     = ri.Cvar_Get("sv_maxbots", "0", 0);
        cvar_t *mc     = ri.Cvar_Get("sv_maxclients", "1", 0);
        cvar_t *sb     = ri.Cvar_Get("sv_sharedbots", "0", 0);
        cvar_t *fl     = ri.Cvar_Get("fraglimit", "0", 0);
        cvar_t *tl     = ri.Cvar_Get("timelimit", "0", 0);
        cvar_t *rl     = ri.Cvar_Get("roundlimit", "0", 0);
        cvar_t *td     = ri.Cvar_Get("g_teamdamage", "0", 0);
        cvar_t *jt     = ri.Cvar_Get("g_allowjointime", "30", 0);

        if (fsGame && fsGame->string) {
            if (!Q_stricmp(fsGame->string, "mainta")) s_expIdx = 1;
            else if (!Q_stricmp(fsGame->string, "maintt")) s_expIdx = 2;
            else s_expIdx = 0;
        }
        s_gametype   = (gt && gt->integer >= 1 && gt->integer <= 6) ? gt->integer : 2;
        s_numBots    = (nb && nb->integer > 0) ? nb->integer : 8;
        s_maxBots    = (mb && mb->integer >= s_numBots) ? mb->integer : s_numBots;
        s_maxClients = (mc && mc->integer >= 2) ? mc->integer : 4;
        if (s_maxClients + s_maxBots > 32) {
            s_maxClients = 32 - s_maxBots;
            if (s_maxClients < 1) {
                s_maxClients = 1;
                s_maxBots    = 31;
            }
        }
        s_sharedBots    = (sb && sb->integer != 0);
        s_fragLimit     = (fl && fl->integer > 0) ? fl->integer : 30;
        s_timeLimit     = (tl && tl->integer > 0) ? tl->integer : 15;
        s_roundLimit    = (rl && rl->integer >= 0) ? rl->integer : 0;
        s_teamDamage    = (td && td->integer != 0);
        s_allowJoinTime = (jt && jt->integer >= 0) ? jt->integer : 30;
        s_init = true;
    }

    static const char *s_expNames[] = { "Allied Assault (main)", "Spearhead (mainta)", "Breakthrough (maintt)", "All MP Maps" };
    static const char *s_expGames[] = { "mohaa", "mohsh", "mohbt", NULL };
    if (ImGui::Combo("Expansion", &s_expIdx, s_expNames, 4)) {
        s_mapIdx = 0;
    }

    const sofiaMohaaMapEntry_t *mpMaps[64];
    int mpCount = 0;
    size_t i;
    for (i = 0; i < sizeof(s_sofiaMohaaMapTable) / sizeof(s_sofiaMohaaMapTable[0]) && mpCount < 64; i++) {
        const sofiaMohaaMapEntry_t *m = &s_sofiaMohaaMapTable[i];
        if (!(m->flags & MAP_FLAG_MP)) continue;
        if (s_expGames[s_expIdx] && (!m->theater_asset_key || strcmp(m->theater_asset_key, s_expGames[s_expIdx]) != 0)) continue;
        mpMaps[mpCount++] = m;
    }
    if (s_mapIdx >= mpCount) s_mapIdx = 0;

    if (mpCount > 0) {
        char preview[128];
        char pathBuf[64];
        SofiaImgui_FormatMapPath(mpMaps[s_mapIdx]->map, 1, pathBuf, sizeof(pathBuf));
        snprintf(preview, sizeof(preview), "%s [%s]", mpMaps[s_mapIdx]->level_name, pathBuf);
        if (ImGui::BeginCombo("MP Map", preview)) {
            int k;
            for (k = 0; k < mpCount; k++) {
                char itemPath[64];
                char itemLabel[128];
                bool selected = (k == s_mapIdx);
                SofiaImgui_FormatMapPath(mpMaps[k]->map, 1, itemPath, sizeof(itemPath));
                snprintf(itemLabel, sizeof(itemLabel), "%s [%s]", mpMaps[k]->level_name, itemPath);
                if (ImGui::Selectable(itemLabel, selected)) {
                    s_mapIdx = k;
                }
                if (selected) ImGui::SetItemDefaultFocus();
            }
            ImGui::EndCombo();
        }
    }
    ImGui::InputTextWithHint("Custom Map", "Optional override (e.g. dm/mohdm1)", s_customMap, sizeof(s_customMap));

    static const char *s_gtNames[] = {
        "1: Free-For-All",
        "2: Team Deathmatch",
        "3: Round-Based",
        "4: Objective",
        "5: Tug-of-War",
        "6: Liberation"
    };
    int gtIdx = s_gametype - 1;
    if (gtIdx < 0) gtIdx = 0;
    if (gtIdx > 5) gtIdx = 5;
    if (ImGui::Combo("Game Mode (g_gametype)", &gtIdx, s_gtNames, 6)) {
        s_gametype = gtIdx + 1;
    }

    if (ImGui::SliderInt("Bot Count (sv_numbots)", &s_numBots, 0, 31)) {
        if (s_maxBots < s_numBots) s_maxBots = s_numBots;
        if (s_maxClients + s_maxBots > 32) s_maxClients = 32 - s_maxBots;
    }
    if (ImGui::SliderInt("Max Bot Slots (sv_maxbots)", &s_maxBots, 0, 31)) {
        if (s_maxBots < s_numBots) s_numBots = s_maxBots;
        if (s_maxClients + s_maxBots > 32) s_maxClients = 32 - s_maxBots;
    }
    if (ImGui::SliderInt("Max Players (sv_maxclients)", &s_maxClients, 1, 32)) {
        if (s_maxClients + s_maxBots > 32) s_maxBots = 32 - s_maxClients;
        if (s_numBots > s_maxBots) s_numBots = s_maxBots;
    }
    ImGui::Checkbox("Shared Bot Slots (sv_sharedbots)", &s_sharedBots);
    ImGui::SameLine();
    ImGui::Checkbox("Friendly Fire (g_teamdamage)", &s_teamDamage);
    ImGui::SameLine();
    ImGui::Checkbox("devmap (cheats)", &s_devmap);

    ImGui::SliderInt("Frag Limit (fraglimit)", &s_fragLimit, 0, 100);
    ImGui::SliderInt("Time Limit (timelimit)", &s_timeLimit, 0, 60);
    ImGui::SliderInt("Round Limit (roundlimit)", &s_roundLimit, 0, 30);
    ImGui::SliderInt("Allow Join Time (g_allowjointime)", &s_allowJoinTime, 0, 120);

    if (ImGui::Button("Start Bot Match")) {
        char buf[32];
        char mapPath[128];
        char cmd[192];
        if (s_maxClients + s_maxBots > 32) s_maxClients = 32 - s_maxBots;
        if (s_maxClients < 1) s_maxClients = 1;

        snprintf(buf, sizeof(buf), "%d", s_gametype);      ri.Cvar_Set("g_gametype", buf);
        snprintf(buf, sizeof(buf), "%d", s_maxClients);    ri.Cvar_Set("sv_maxclients", buf);
        snprintf(buf, sizeof(buf), "%d", s_maxBots);       ri.Cvar_Set("sv_maxbots", buf);
        snprintf(buf, sizeof(buf), "%d", s_numBots);       ri.Cvar_Set("sv_numbots", buf);
        ri.Cvar_Set("sv_sharedbots", s_sharedBots ? "1" : "0");
        snprintf(buf, sizeof(buf), "%d", s_fragLimit);     ri.Cvar_Set("fraglimit", buf);
        snprintf(buf, sizeof(buf), "%d", s_timeLimit);     ri.Cvar_Set("timelimit", buf);
        snprintf(buf, sizeof(buf), "%d", s_roundLimit);    ri.Cvar_Set("roundlimit", buf);
        ri.Cvar_Set("g_teamdamage", s_teamDamage ? "1" : "0");
        snprintf(buf, sizeof(buf), "%d", s_allowJoinTime); ri.Cvar_Set("g_allowjointime", buf);

        if (s_customMap[0]) {
            snprintf(mapPath, sizeof(mapPath), "%s", s_customMap);
        } else if (mpCount > 0) {
            SofiaImgui_FormatMapPath(mpMaps[s_mapIdx]->map, 1, mapPath, sizeof(mapPath));
        } else {
            snprintf(mapPath, sizeof(mapPath), "dm/mohdm1");
        }
        snprintf(cmd, sizeof(cmd), "%s %s\n", s_devmap ? "devmap" : "map", mapPath);
        ri.Cmd_ExecuteText(EXEC_APPEND, cmd);
        SofiaImgui_ToggleOpen();
    }
    ImGui::SameLine();
    if (ImGui::Button("Apply Bots Live")) {
        char buf[32];
        snprintf(buf, sizeof(buf), "%d", s_numBots);       ri.Cvar_Set("sv_numbots", buf);
        snprintf(buf, sizeof(buf), "%d", s_fragLimit);     ri.Cvar_Set("fraglimit", buf);
        snprintf(buf, sizeof(buf), "%d", s_timeLimit);     ri.Cvar_Set("timelimit", buf);
        snprintf(buf, sizeof(buf), "%d", s_roundLimit);    ri.Cvar_Set("roundlimit", buf);
        ri.Cvar_Set("g_teamdamage", s_teamDamage ? "1" : "0");
    }
    ImGui::SameLine();
    if (ImGui::Button("Reset Bot Defaults")) {
        ri.Cvar_Set("g_bot_attack_burst_min_time", "0.1");
        ri.Cvar_Set("g_bot_attack_burst_random_delay", "0.5");
        ri.Cvar_Set("g_bot_attack_continuousfire_min_firetime", "0.5");
        ri.Cvar_Set("g_bot_attack_continuousfire_random_firetime", "1.5");
        ri.Cvar_Set("g_bot_attack_react_min_delay", "0.2");
        ri.Cvar_Set("g_bot_attack_react_random_delay", "1.2");
        ri.Cvar_Set("g_bot_attack_spreadmult", "1.0");
        ri.Cvar_Set("g_bot_turn_speed", "15");
        ri.Cvar_Set("g_bot_instamsg_chance", "5");
        ri.Cvar_Set("g_bot_instamsg_delay", "5.0");
        ri.Cvar_Set("g_bot_initial_spawn_delay", "");
        ri.Cvar_Set("g_bot_manualmove", "0");
    }
    ImGui::Separator();

    ImGui::BeginChild("BotScroll", ImVec2(0, 0), false);

    if (ImGui::CollapsingHeader("Bot Skill & Combat Tuning", ImGuiTreeNodeFlags_DefaultOpen)) {
        if (ImGui::Button("Recruit")) {
            ri.Cvar_Set("g_bot_attack_spreadmult", "1.6");
            ri.Cvar_Set("g_bot_turn_speed", "9");
            ri.Cvar_Set("g_bot_attack_react_min_delay", "0.45");
            ri.Cvar_Set("g_bot_attack_react_random_delay", "1.6");
            ri.Cvar_Set("g_sofiaAiHardcore", "0");
        }
        ImGui::SameLine();
        if (ImGui::Button("Standard")) {
            ri.Cvar_Set("g_bot_attack_spreadmult", "1.0");
            ri.Cvar_Set("g_bot_turn_speed", "15");
            ri.Cvar_Set("g_bot_attack_react_min_delay", "0.2");
            ri.Cvar_Set("g_bot_attack_react_random_delay", "1.2");
            ri.Cvar_Set("g_sofiaAiHardcore", "1");
        }
        ImGui::SameLine();
        if (ImGui::Button("Veteran")) {
            ri.Cvar_Set("g_bot_attack_spreadmult", "0.65");
            ri.Cvar_Set("g_bot_turn_speed", "24");
            ri.Cvar_Set("g_bot_attack_react_min_delay", "0.10");
            ri.Cvar_Set("g_bot_attack_react_random_delay", "0.55");
            ri.Cvar_Set("g_sofiaAiHardcore", "2");
        }
        ImGui::SameLine();
        if (ImGui::Button("Elite")) {
            ri.Cvar_Set("g_bot_attack_spreadmult", "0.35");
            ri.Cvar_Set("g_bot_turn_speed", "36");
            ri.Cvar_Set("g_bot_attack_react_min_delay", "0.04");
            ri.Cvar_Set("g_bot_attack_react_random_delay", "0.20");
            ri.Cvar_Set("g_sofiaAiHardcore", "4");
        }

        SofiaImgui_BotSliderFloat("Spread Mult (g_bot_attack_spreadmult)", "g_bot_attack_spreadmult", "1.0", 0.1f, 3.0f, "%.2f");
        SofiaImgui_BotSliderFloat("Turn Speed (g_bot_turn_speed)", "g_bot_turn_speed", "15", 1.0f, 45.0f, "%.1f deg/s");
        SofiaImgui_BotSliderFloat("React Min Delay", "g_bot_attack_react_min_delay", "0.2", 0.0f, 2.0f, "%.2f s");
        SofiaImgui_BotSliderFloat("React Random Delay", "g_bot_attack_react_random_delay", "1.2", 0.0f, 3.0f, "%.2f s");
        SofiaImgui_BotSliderFloat("Burst Min Time", "g_bot_attack_burst_min_time", "0.1", 0.05f, 2.0f, "%.2f s");
        SofiaImgui_BotSliderFloat("Burst Random Delay", "g_bot_attack_burst_random_delay", "0.5", 0.0f, 2.0f, "%.2f s");
        SofiaImgui_BotSliderFloat("Auto-Fire Min Time", "g_bot_attack_continuousfire_min_firetime", "0.5", 0.1f, 3.0f, "%.2f s");
        SofiaImgui_BotSliderFloat("Auto-Fire Random", "g_bot_attack_continuousfire_random_firetime", "1.5", 0.0f, 3.0f, "%.2f s");
        {
            cvar_t *ic = ri.Cvar_Get("g_bot_instamsg_chance", "5", 0);
            int     v  = ic ? ic->integer : 5;
            ImGui::SetNextItemWidth(180.0f);
            if (ImGui::SliderInt("InstaMsg Chance (%)", &v, 0, 100)) {
                char buf[16];
                snprintf(buf, sizeof(buf), "%d", v);
                ri.Cvar_Set("g_bot_instamsg_chance", buf);
            }
        }
        SofiaImgui_BotSliderFloat("InstaMsg Delay", "g_bot_instamsg_delay", "5.0", 0.0f, 30.0f, "%.1f s");
        SofiaImgui_BotSliderFloat("Initial Spawn Delay", "g_bot_initial_spawn_delay", "0", 0.0f, 15.0f, "%.1f s");
        SofiaImgui_BotCheckbox("Manual Move Only (g_bot_manualmove)", "g_bot_manualmove", "0");
    }

    if (ImGui::CollapsingHeader("Sofia AI (MP Bots)", ImGuiTreeNodeFlags_DefaultOpen)) {
        SofiaImgui_BotCheckbox("Enable Sofia AI for MP Bots (g_sofiaAiMP)", "g_sofiaAiMP", "1");
        {
            cvar_t *hc = ri.Cvar_Get("g_sofiaAiHardcore", "0", 0);
            int     v  = hc ? hc->integer : 0;
            ImGui::SetNextItemWidth(180.0f);
            if (ImGui::SliderInt("Hardcore Level (g_sofiaAiHardcore)", &v, 0, 4)) {
                char buf[16];
                snprintf(buf, sizeof(buf), "%d", v);
                ri.Cvar_Set("g_sofiaAiHardcore", buf);
            }
        }
        if (ImGui::BeginTable("SofiaAiBotFlags", 2, ImGuiTableFlags_SizingStretchSame)) {
            static const char *s_aiFlags[] = {
                "g_sofiaAiAim", "g_sofiaAiPerception", "g_sofiaAiTactics", "g_sofiaAiStuck",
                "g_sofiaAiSquad", "g_sofiaAiSuppression", "g_sofiaAiGrenadeFlush", "g_sofiaAiUtility",
                "g_sofiaAiBelief", "g_sofiaAiMorale", "g_sofiaAiDirector", "g_sofiaAiPlanner",
                "g_sofiaAiPersonas"
            };
            size_t f;
            for (f = 0; f < sizeof(s_aiFlags) / sizeof(s_aiFlags[0]); f++) {
                ImGui::TableNextColumn();
                SofiaImgui_BotCheckbox(s_aiFlags[f], s_aiFlags[f], "1");
            }
            ImGui::EndTable();
        }
    }

    ImGui::EndChild();
}

static ImVec4 SofiaImgui_CostColor(float ms, float budgetMs)
{
    if (ms <= 0.001f) {
        return ImVec4(0.55f, 0.55f, 0.58f, 1.0f);
    }
    if (ms >= budgetMs) {
        return ImVec4(0.95f, 0.35f, 0.30f, 1.0f);
    }
    if (ms >= budgetMs * 0.45f) {
        return ImVec4(0.95f, 0.78f, 0.28f, 1.0f);
    }
    return ImVec4(0.45f, 0.88f, 0.50f, 1.0f);
}

static void SofiaImgui_DrawDiagnosticsTab(void)
{
    sofiaProfSnapshot_t prof;
    vkGpuDiag_t         gpu;
    qboolean            hasProf = qfalse;
    cvar_t             *profCv  = ri.Cvar_Get("sofia_profiler", "1", 0);
    float               totalRefMs;
    int                 i;

    memset(&prof, 0, sizeof(prof));
    if (ri.SofiaProfiler_GetSnapshot) {
        hasProf = ri.SofiaProfiler_GetSnapshot(&prof, (int)sizeof(prof));
    }
    VK_GetGpuDiagnostics(&gpu);

    if (profCv) {
        bool en = (profCv->integer != 0);
        if (ImGui::Checkbox("sofia_profiler", &en)) {
            ri.Cvar_Set("sofia_profiler", en ? "1" : "0");
        }
        ImGui::SameLine();
    }
    {
        bool ov = (s_imgui.showOverlay != qfalse);
        if (ImGui::Checkbox("Mini HUD Overlay", &ov)) {
            s_imgui.showOverlay = ov ? qtrue : qfalse;
        }
    }
    ImGui::SameLine();
    if (ImGui::Button("Reset Stats")) {
        ri.Cmd_ExecuteText(EXEC_APPEND, "sofia_prof_reset\n");
        VK_ResetGpuDiagnostics();
    }
    ImGui::SameLine();
    if (ImGui::Button("Dump Log")) {
        ri.Cmd_ExecuteText(EXEC_APPEND, "sofia_prof_dump\n");
    }
    ImGui::Separator();

    if (hasProf && prof.historyCount > 0) {
        ImGui::Text("FPS: %.1f avg  |  1%% low: %.1f  |  0.1%% low: %.1f  |  Stalls (>%.1fms): %llu",
                    prof.avgFps, prof.low1Fps, prof.low01Fps, prof.stallThresholdMs,
                    (unsigned long long)prof.totalStalls);
        ImGui::Text("CPU Frame: %.2f ms avg  |  p99: %.2f ms  |  max: %.2f ms",
                    prof.wallAvgMs, prof.wallP99Ms, prof.wallMaxMs);
    } else {
        ImGui::TextDisabled("CPU Profiler: %s (waiting for frames...)",
                            (profCv && profCv->integer) ? "enabled" : "disabled");
    }

    if (gpu.timestampsSupported) {
        float gpuAvg = (hasProf && prof.gpuAvgMs > 0.0f) ? prof.gpuAvgMs : gpu.passes[VK_GPU_PASS_TOTAL].avgMs;
        float gpuP99 = hasProf ? prof.gpuP99Ms : 0.0f;
        float gpuMax = (hasProf && prof.gpuMaxMs > 0.0f) ? prof.gpuMaxMs : gpu.passes[VK_GPU_PASS_TOTAL].maxMs;
        ImGui::Text("GPU Total: %.2f ms avg  |  p99: %.2f ms  |  max: %.2f ms  |  Post-Process: %.2f ms",
                    gpuAvg, gpuP99, gpuMax, gpu.postTotalMs);
    } else {
        ImGui::TextDisabled("GPU Timestamps: unsupported on this Vulkan device");
    }

    ImGui::Text("Resolution: %ux%u -> %ux%u  |  Shadow Draws: %u (%u entities)",
                gpu.sceneWidth, gpu.sceneHeight, gpu.swapWidth, gpu.swapHeight,
                gpu.numShadowDraws, gpu.numShadowEntities);

    if (hasProf && prof.historyCount > 0) {
        ImGui::Text("Memory: RSS %.1f MB  |  Hunk Free %.1f MB  |  I/O %.2f KB/f (slow: %llu)  |  Audio Drops: %llu",
                    prof.latestRssMb, prof.latestHunkFreeMb, prof.ioAvgKb,
                    (unsigned long long)prof.totalFileEvents, (unsigned long long)prof.audioDrops);
    }

    ImGui::BeginChild("DiagScroll", ImVec2(0, 0), false);

    if ((hasProf && prof.frameHistCount > 1) || gpu.histCount > 1) {
        float availW = ImGui::GetContentRegionAvail().x;
        float plotW  = (availW - 12.0f) * 0.5f;
        if (plotW < 120.0f) plotW = 120.0f;
        if (hasProf && prof.frameHistCount > 1) {
            ImGui::PlotLines("##cpu_hist", prof.frameHistMs, prof.frameHistCount, 0,
                             "CPU Frame (ms)", 0.0f, 33.3f, ImVec2(plotW, 56.0f));
            if (gpu.histCount > 1) ImGui::SameLine();
        }
        if (gpu.histCount > 1) {
            ImGui::PlotLines("##gpu_hist", gpu.histMs, gpu.histCount, 0,
                             "GPU Frame (ms)", 0.0f, 33.3f, ImVec2(plotW, 56.0f));
        }
    }

    totalRefMs = gpu.passes[VK_GPU_PASS_TOTAL].avgMs;
    if (totalRefMs <= 0.001f) totalRefMs = gpu.gpuTotalMs;
    if (totalRefMs <= 0.001f) totalRefMs = 1.0f;

    if (ImGui::CollapsingHeader("Per-Shader / Per-Pass GPU Cost (Vulkan Timestamps)", ImGuiTreeNodeFlags_DefaultOpen)) {
        if (ImGui::BeginTable("GpuPassTable", 7, ImGuiTableFlags_BordersInnerH | ImGuiTableFlags_RowBg | ImGuiTableFlags_SizingStretchProp)) {
            ImGui::TableSetupColumn("Shader / Pass", ImGuiTableColumnFlags_WidthStretch, 1.8f);
            ImGui::TableSetupColumn("State", ImGuiTableColumnFlags_WidthFixed, 54.0f);
            ImGui::TableSetupColumn("Last", ImGuiTableColumnFlags_WidthFixed, 64.0f);
            ImGui::TableSetupColumn("Avg", ImGuiTableColumnFlags_WidthFixed, 64.0f);
            ImGui::TableSetupColumn("Peak", ImGuiTableColumnFlags_WidthFixed, 64.0f);
            ImGui::TableSetupColumn("% GPU", ImGuiTableColumnFlags_WidthFixed, 56.0f);
            ImGui::TableSetupColumn("Cost", ImGuiTableColumnFlags_WidthStretch, 1.1f);
            ImGui::TableHeadersRow();

            for (i = 0; i < VK_GPU_PASS_COUNT; i++) {
                const vkGpuPassTiming_t *p = &gpu.passes[i];
                float pct = (p->avgMs / totalRefMs);
                if (pct < 0.0f) pct = 0.0f;
                if (pct > 1.0f) pct = 1.0f;
                ImVec4 col = p->active ? SofiaImgui_CostColor(p->avgMs, 2.5f) : ImVec4(0.5f, 0.5f, 0.54f, 1.0f);

                ImGui::TableNextRow();
                ImGui::TableNextColumn();
                ImGui::TextColored(col, "%s", p->name ? p->name : "Pass");
                ImGui::TableNextColumn();
                ImGui::TextColored(col, "%s", p->active ? "ON" : "OFF");
                ImGui::TableNextColumn();
                ImGui::Text("%.3f", p->lastMs);
                ImGui::TableNextColumn();
                ImGui::Text("%.3f", p->avgMs);
                ImGui::TableNextColumn();
                ImGui::Text("%.3f", p->maxMs);
                ImGui::TableNextColumn();
                ImGui::Text("%.1f%%", (p->avgMs / totalRefMs) * 100.0f);
                ImGui::TableNextColumn();
                ImGui::ProgressBar(pct, ImVec2(-1.0f, 12.0f), "");
            }

            ImGui::TableNextRow();
            ImGui::TableNextColumn();
            ImGui::TextColored(ImVec4(0.70f, 0.88f, 1.0f, 1.0f), "Post-Process Subtotal");
            ImGui::TableNextColumn();
            ImGui::Text("-");
            ImGui::TableNextColumn();
            ImGui::Text("-");
            ImGui::TableNextColumn();
            ImGui::Text("%.3f", gpu.postTotalMs);
            ImGui::TableNextColumn();
            ImGui::Text("-");
            ImGui::TableNextColumn();
            ImGui::Text("%.1f%%", (gpu.postTotalMs / totalRefMs) * 100.0f);
            ImGui::TableNextColumn();
            ImGui::ProgressBar(gpu.postTotalMs / totalRefMs, ImVec2(-1.0f, 12.0f), "");

            ImGui::EndTable();
        }
    }

    if (hasProf && prof.historyCount > 0 &&
        ImGui::CollapsingHeader("CPU Profiler Zones (sofia_prof)", ImGuiTreeNodeFlags_DefaultOpen)) {
        if (ImGui::BeginTable("CpuZoneTable", 7, ImGuiTableFlags_BordersInnerH | ImGuiTableFlags_RowBg | ImGuiTableFlags_SizingStretchProp)) {
            ImGui::TableSetupColumn("Zone", ImGuiTableColumnFlags_WidthStretch, 1.5f);
            ImGui::TableSetupColumn("Avg (ms)", ImGuiTableColumnFlags_WidthFixed, 68.0f);
            ImGui::TableSetupColumn("p95 (ms)", ImGuiTableColumnFlags_WidthFixed, 68.0f);
            ImGui::TableSetupColumn("p99 (ms)", ImGuiTableColumnFlags_WidthFixed, 68.0f);
            ImGui::TableSetupColumn("Max (ms)", ImGuiTableColumnFlags_WidthFixed, 68.0f);
            ImGui::TableSetupColumn("Calls/f", ImGuiTableColumnFlags_WidthFixed, 60.0f);
            ImGui::TableSetupColumn("% Frame", ImGuiTableColumnFlags_WidthFixed, 64.0f);
            ImGui::TableHeadersRow();

            for (i = 0; i < prof.zoneCount; i++) {
                ImGui::TableNextRow();
                ImGui::TableNextColumn();
                ImGui::Text("%s", prof.zones[i].name ? prof.zones[i].name : "zone");
                ImGui::TableNextColumn();
                ImGui::Text("%.3f", prof.zones[i].avgMs);
                ImGui::TableNextColumn();
                ImGui::Text("%.3f", prof.zones[i].p95Ms);
                ImGui::TableNextColumn();
                ImGui::Text("%.3f", prof.zones[i].p99Ms);
                ImGui::TableNextColumn();
                ImGui::Text("%.3f", prof.zones[i].maxMs);
                ImGui::TableNextColumn();
                ImGui::Text("%.2f", prof.zones[i].avgCalls);
                ImGui::TableNextColumn();
                ImGui::Text("%.1f%%", prof.zones[i].pctFrame);
            }
            ImGui::EndTable();
        }
    }

    if (hasProf && prof.historyCount > 0 &&
        ImGui::CollapsingHeader("Memory & Storage I/O", ImGuiTreeNodeFlags_DefaultOpen)) {
        if (ImGui::BeginTable("MemIoTable", 2, ImGuiTableFlags_BordersInnerH | ImGuiTableFlags_RowBg | ImGuiTableFlags_SizingStretchSame)) {
            ImGui::TableNextRow();
            ImGui::TableNextColumn(); ImGui::Text("Live RSS: %.1f MB", prof.latestRssMb);
            ImGui::TableNextColumn(); ImGui::Text("Peak RSS: %.1f MB", prof.latestHunkFreeMb);

            ImGui::TableNextRow();
            ImGui::TableNextColumn(); ImGui::Text("Minor Faults: %.2f / frame", prof.minFltAvg);
            ImGui::TableNextColumn(); ImGui::Text("Major Faults: %llu total", (unsigned long long)prof.majFltTotal);

            ImGui::TableNextRow();
            ImGui::TableNextColumn(); ImGui::Text("Storage I/O Avg: %.2f KB/f (%.2f calls/f)", prof.ioAvgKb, prof.ioAvgCalls);
            ImGui::TableNextColumn(); ImGui::Text("Storage I/O Peak: %.2f KB/f", prof.ioMaxKb);

            ImGui::TableNextRow();
            ImGui::TableNextColumn(); ImGui::Text("Slow File Loads: %llu total", (unsigned long long)prof.totalFileEvents);
            ImGui::TableNextColumn(); ImGui::Text("Audio Worker Drops: %llu", (unsigned long long)prof.audioDrops);
            ImGui::EndTable();
        }
    }

    if (hasProf && prof.stallCount > 0 &&
        ImGui::CollapsingHeader("Recent Frame Stalls (sofia_stalls)")) {
        if (ImGui::BeginTable("StallTable", 7, ImGuiTableFlags_BordersInnerH | ImGuiTableFlags_RowBg | ImGuiTableFlags_SizingStretchProp)) {
            ImGui::TableSetupColumn("Frame", ImGuiTableColumnFlags_WidthFixed, 64.0f);
            ImGui::TableSetupColumn("Total", ImGuiTableColumnFlags_WidthFixed, 64.0f);
            ImGui::TableSetupColumn("Cause", ImGuiTableColumnFlags_WidthFixed, 90.0f);
            ImGui::TableSetupColumn("GPU", ImGuiTableColumnFlags_WidthFixed, 58.0f);
            ImGui::TableSetupColumn("I/O KB", ImGuiTableColumnFlags_WidthFixed, 64.0f);
            ImGui::TableSetupColumn("MajFlt", ImGuiTableColumnFlags_WidthFixed, 54.0f);
            ImGui::TableSetupColumn("Slow File", ImGuiTableColumnFlags_WidthStretch, 1.5f);
            ImGui::TableHeadersRow();

            for (i = 0; i < prof.stallCount; i++) {
                ImGui::TableNextRow();
                ImGui::TableNextColumn(); ImGui::Text("%d", prof.stalls[i].frameNumber);
                ImGui::TableNextColumn(); ImGui::Text("%.2f ms", prof.stalls[i].totalMs);
                ImGui::TableNextColumn(); ImGui::Text("%s", prof.stalls[i].cause ? prof.stalls[i].cause : "-");
                ImGui::TableNextColumn(); ImGui::Text("%.2f", prof.stalls[i].gpuMs);
                ImGui::TableNextColumn(); ImGui::Text("%.1f", prof.stalls[i].ioKb);
                ImGui::TableNextColumn(); ImGui::Text("%u", prof.stalls[i].majFlt);
                ImGui::TableNextColumn();
                if (prof.stalls[i].slowestFile[0]) {
                    ImGui::Text("%s (%.2f ms)", prof.stalls[i].slowestFile, prof.stalls[i].slowestFileMs);
                } else {
                    ImGui::TextDisabled("-");
                }
            }
            ImGui::EndTable();
        }
    }

    if (hasProf && prof.fileEventCount > 0 &&
        ImGui::CollapsingHeader("Recent Slow / Large File Loads (sofia_prof_files)")) {
        if (ImGui::BeginTable("FileIoTable", 5, ImGuiTableFlags_BordersInnerH | ImGuiTableFlags_RowBg | ImGuiTableFlags_SizingStretchProp)) {
            ImGui::TableSetupColumn("Frame", ImGuiTableColumnFlags_WidthFixed, 64.0f);
            ImGui::TableSetupColumn("Time", ImGuiTableColumnFlags_WidthFixed, 68.0f);
            ImGui::TableSetupColumn("Size", ImGuiTableColumnFlags_WidthFixed, 68.0f);
            ImGui::TableSetupColumn("Src", ImGuiTableColumnFlags_WidthFixed, 48.0f);
            ImGui::TableSetupColumn("File", ImGuiTableColumnFlags_WidthStretch, 1.8f);
            ImGui::TableHeadersRow();

            for (i = 0; i < prof.fileEventCount; i++) {
                ImGui::TableNextRow();
                ImGui::TableNextColumn(); ImGui::Text("%d", prof.fileEvents[i].frameNumber);
                ImGui::TableNextColumn(); ImGui::Text("%.2f ms", prof.fileEvents[i].durationMs);
                ImGui::TableNextColumn(); ImGui::Text("%.1f KB", prof.fileEvents[i].sizeKb);
                ImGui::TableNextColumn(); ImGui::Text("%s", prof.fileEvents[i].fromPk3 ? "pk3" : "disk");
                ImGui::TableNextColumn(); ImGui::Text("%s", prof.fileEvents[i].filename[0] ? prof.fileEvents[i].filename : "<unknown>");
            }
            ImGui::EndTable();
        }
    }

    ImGui::EndChild();
}

static void SofiaImgui_DrawMiniOverlay(void)
{
    sofiaProfSnapshot_t prof;
    vkGpuDiag_t         gpu;
    qboolean            hasProf = qfalse;
    ImGuiIO            &io      = ImGui::GetIO();
    int                 topIdx[3] = { -1, -1, -1 };
    int                 i, k;

    memset(&prof, 0, sizeof(prof));
    if (ri.SofiaProfiler_GetSnapshot) {
        hasProf = ri.SofiaProfiler_GetSnapshot(&prof, (int)sizeof(prof));
    }
    VK_GetGpuDiagnostics(&gpu);

    for (i = VK_GPU_PASS_AUTO_EXPOSURE; i <= VK_GPU_PASS_FINAL_CAS; i++) {
        if (!gpu.passes[i].active) continue;
        for (k = 0; k < 3; k++) {
            if (topIdx[k] < 0 || gpu.passes[i].avgMs > gpu.passes[topIdx[k]].avgMs) {
                int s;
                for (s = 2; s > k; s--) topIdx[s] = topIdx[s - 1];
                topIdx[k] = i;
                break;
            }
        }
    }

    ImGui::SetNextWindowPos(ImVec2(io.DisplaySize.x - 14.0f, 14.0f), ImGuiCond_Always, ImVec2(1.0f, 0.0f));
    ImGui::SetNextWindowBgAlpha(0.72f);
    if (ImGui::Begin("##SofiaDiagOverlay", NULL,
                     ImGuiWindowFlags_NoInputs | ImGuiWindowFlags_NoDecoration |
                     ImGuiWindowFlags_AlwaysAutoResize | ImGuiWindowFlags_NoSavedSettings)) {
        if (hasProf && prof.historyCount > 0) {
            ImGui::Text("FPS: %.1f (1%%: %.1f | 0.1%%: %.1f)  |  CPU: %.2f ms (p99: %.2f)",
                        prof.avgFps, prof.low1Fps, prof.low01Fps, prof.wallAvgMs, prof.wallP99Ms);
        }
        ImGui::Text("GPU: %.2f ms  |  Post: %.2f ms  (%ux%u)",
                    gpu.passes[VK_GPU_PASS_TOTAL].avgMs, gpu.postTotalMs, gpu.sceneWidth, gpu.sceneHeight);
        for (k = 0; k < 3; k++) {
            if (topIdx[k] >= 0) {
                ImGui::TextDisabled("  %s: %.3f ms", gpu.passes[topIdx[k]].name, gpu.passes[topIdx[k]].avgMs);
            }
        }
        if (hasProf && prof.historyCount > 0) {
            ImGui::Separator();
            ImGui::Text("Mem: RSS %.1f MB | Peak %.1f MB | MinFlt %.1f/f | MajFlt %llu",
                        prof.latestRssMb, prof.latestHunkFreeMb, prof.minFltAvg,
                        (unsigned long long)prof.majFltTotal);
            ImGui::Text("I/O: %.2f KB/f (max %.1f) | %.1f calls/f | Slow %llu | Stalls %llu | AudDrop %llu",
                        prof.ioAvgKb, prof.ioMaxKb, prof.ioAvgCalls,
                        (unsigned long long)prof.totalFileEvents,
                        (unsigned long long)prof.totalStalls,
                        (unsigned long long)prof.audioDrops);
        }
    }
    ImGui::End();
}

void VK_SofiaImgui_Render(VkCommandBuffer cmd)
{
    if (!s_imgui.initialized || (!s_imgui.open && !s_imgui.showOverlay)) {
        return;
    }

    ImGui_ImplVulkan_NewFrame();
    ImGui_ImplSDL3_NewFrame();
    ImGui::NewFrame();

    if (s_imgui.open) {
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
                if (ImGui::BeginTabItem("Bot Match")) {
                    SofiaImgui_DrawBotMatchTab();
                    ImGui::EndTabItem();
                }
                if (ImGui::BeginTabItem("Shader & Graphics")) {
                    VK_SofiaTonemap_DrawImGuiTab();
                    ImGui::EndTabItem();
                }
                if (ImGui::BeginTabItem("Diagnostics & Profiler")) {
                    SofiaImgui_DrawDiagnosticsTab();
                    ImGui::EndTabItem();
                }
                ImGui::EndTabBar();
            }
        }
        ImGui::End();

        if (!open) {
            SofiaImgui_ToggleOpen();
        }
    }

    if (s_imgui.showOverlay) {
        SofiaImgui_DrawMiniOverlay();
    }

    ImGui::Render();
    ImGui_ImplVulkan_RenderDrawData(ImGui::GetDrawData(), cmd);
}

#endif /* USE_SOFIA_IMGUI */
