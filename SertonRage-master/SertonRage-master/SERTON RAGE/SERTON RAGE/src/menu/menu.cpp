#include "menu.hpp"
#include "../settings.hpp"
#include "../cache/cache.hpp"
#include <imgui.h>
#include <cmath>
#include <cstdio>

// Serton Emerald Hologram Theme Tokens
// Base black:    #030607
// Panel:         #070D0E
// Raised panel:  #0B1616
// Emerald:       #2EFF91
// Deep emerald:  #006C48
// Border:        #12332D
// Text:          #E2F6EB
// Muted text:    #6E9082

namespace menu {

    static void apply_serton_theme() {
        ImGuiStyle& s = ImGui::GetStyle();
        s.WindowPadding     = ImVec2(12, 12);
        s.FramePadding      = ImVec2(8, 5);
        s.ItemSpacing       = ImVec2(8, 6);
        s.ItemInnerSpacing  = ImVec2(6, 4);
        s.WindowRounding    = 4.0f;
        s.FrameRounding     = 3.0f;
        s.TabRounding       = 2.0f;
        s.GrabRounding      = 2.0f;
        s.ScrollbarRounding = 3.0f;
        s.WindowBorderSize  = 1.0f;
        s.FrameBorderSize   = 0.0f;
        s.TabBorderSize     = 1.0f;
        s.ScrollbarSize     = 10.0f;
        s.GrabMinSize       = 8.0f;

        ImVec4* c = s.Colors;

        // Window
        c[ImGuiCol_WindowBg]          = ImVec4(0.027f, 0.051f, 0.055f, 0.97f);  // Panel
        c[ImGuiCol_Border]            = ImVec4(0.071f, 0.200f, 0.176f, 1.00f);  // Border
        c[ImGuiCol_BorderShadow]      = ImVec4(0.0f, 0.0f, 0.0f, 0.0f);

        // Title
        c[ImGuiCol_TitleBg]           = ImVec4(0.012f, 0.024f, 0.027f, 1.00f);  // Base black
        c[ImGuiCol_TitleBgActive]     = ImVec4(0.012f, 0.024f, 0.027f, 1.00f);
        c[ImGuiCol_TitleBgCollapsed]  = ImVec4(0.012f, 0.024f, 0.027f, 0.70f);

        // Text
        c[ImGuiCol_Text]              = ImVec4(0.886f, 0.965f, 0.922f, 1.00f);  // Text
        c[ImGuiCol_TextDisabled]      = ImVec4(0.431f, 0.565f, 0.510f, 1.00f);  // Muted

        // Frame (checkboxes, sliders, inputs)
        c[ImGuiCol_FrameBg]           = ImVec4(0.043f, 0.086f, 0.086f, 1.00f);  // Raised panel
        c[ImGuiCol_FrameBgHovered]    = ImVec4(0.060f, 0.120f, 0.110f, 1.00f);
        c[ImGuiCol_FrameBgActive]     = ImVec4(0.000f, 0.424f, 0.282f, 0.40f);  // Deep emerald

        // Tabs
        c[ImGuiCol_Tab]               = ImVec4(0.043f, 0.086f, 0.086f, 1.00f);
        c[ImGuiCol_TabHovered]        = ImVec4(0.000f, 0.424f, 0.282f, 0.60f);
        c[ImGuiCol_TabActive]         = ImVec4(0.000f, 0.424f, 0.282f, 1.00f);
        c[ImGuiCol_TabUnfocused]      = ImVec4(0.027f, 0.051f, 0.055f, 1.00f);
        c[ImGuiCol_TabUnfocusedActive]= ImVec4(0.000f, 0.300f, 0.200f, 1.00f);

        // Buttons
        c[ImGuiCol_Button]            = ImVec4(0.043f, 0.086f, 0.086f, 1.00f);
        c[ImGuiCol_ButtonHovered]     = ImVec4(0.000f, 0.424f, 0.282f, 0.70f);
        c[ImGuiCol_ButtonActive]      = ImVec4(0.180f, 1.000f, 0.569f, 0.30f);

        // Checkmark / Slider grab
        c[ImGuiCol_CheckMark]         = ImVec4(0.180f, 1.000f, 0.569f, 1.00f);  // Emerald
        c[ImGuiCol_SliderGrab]        = ImVec4(0.000f, 0.424f, 0.282f, 1.00f);
        c[ImGuiCol_SliderGrabActive]  = ImVec4(0.180f, 1.000f, 0.569f, 1.00f);

        // Header (collapsing, selectable)
        c[ImGuiCol_Header]            = ImVec4(0.043f, 0.086f, 0.086f, 1.00f);
        c[ImGuiCol_HeaderHovered]     = ImVec4(0.000f, 0.424f, 0.282f, 0.40f);
        c[ImGuiCol_HeaderActive]      = ImVec4(0.000f, 0.424f, 0.282f, 0.60f);

        // Separator
        c[ImGuiCol_Separator]         = ImVec4(0.071f, 0.200f, 0.176f, 1.00f);
        c[ImGuiCol_SeparatorHovered]  = ImVec4(0.180f, 1.000f, 0.569f, 0.40f);
        c[ImGuiCol_SeparatorActive]   = ImVec4(0.180f, 1.000f, 0.569f, 0.70f);

        // Scrollbar
        c[ImGuiCol_ScrollbarBg]       = ImVec4(0.012f, 0.024f, 0.027f, 0.50f);
        c[ImGuiCol_ScrollbarGrab]     = ImVec4(0.071f, 0.200f, 0.176f, 1.00f);
        c[ImGuiCol_ScrollbarGrabHovered] = ImVec4(0.000f, 0.424f, 0.282f, 0.70f);
        c[ImGuiCol_ScrollbarGrabActive]  = ImVec4(0.180f, 1.000f, 0.569f, 0.70f);

        // Popup
        c[ImGuiCol_PopupBg]           = ImVec4(0.027f, 0.051f, 0.055f, 0.98f);

        // Resize grip
        c[ImGuiCol_ResizeGrip]        = ImVec4(0.071f, 0.200f, 0.176f, 0.50f);
        c[ImGuiCol_ResizeGripHovered] = ImVec4(0.180f, 1.000f, 0.569f, 0.40f);
        c[ImGuiCol_ResizeGripActive]  = ImVec4(0.180f, 1.000f, 0.569f, 0.70f);
    }

    static void section_header(const char* label) {
        ImGui::Dummy(ImVec2(0, 2));
        ImGui::TextColored(ImVec4(0.180f, 1.000f, 0.569f, 1.00f), "%s", label);
        ImGui::Separator();
        ImGui::Dummy(ImVec2(0, 2));
    }

    static void render_aimbot_tab() {
        section_header("AIMBOT CONFIGURATION");
        ImGui::Checkbox("Enable Aimbot", &settings::aimbot::enabled);
        ImGui::Dummy(ImVec2(0, 4));
        
        if (settings::aimbot::enabled) {
            ImGui::SliderFloat("Smoothness", &settings::aimbot::smoothness, 1.0f, 15.0f, "%.1f");
            ImGui::SliderFloat("FOV Radius", &settings::aimbot::fov, 10.0f, 500.0f, "%.0f px");
            ImGui::Dummy(ImVec2(0, 4));
            ImGui::TextColored(ImVec4(0.431f, 0.565f, 0.510f, 1.0f), "Hold Mouse5 to aim");
        } else {
            ImGui::TextColored(ImVec4(0.431f, 0.565f, 0.510f, 1.0f), "Aimbot is disabled");
        }
    }

    static void render_visuals_tab() {
        section_header("ESP SETTINGS");
        ImGui::Checkbox("Enable ESP", &settings::esp::enabled);
        ImGui::Dummy(ImVec2(0, 4));

        if (settings::esp::enabled) {
            ImGui::Checkbox("Bounding Boxes", &settings::esp::boxes);
            ImGui::Checkbox("Health Bars", &settings::esp::health);
            ImGui::Checkbox("Player Names", &settings::esp::names);
            ImGui::Checkbox("Tracers", &settings::esp::tracers);
            ImGui::Checkbox("Distance", &settings::esp::distance);
        } else {
            ImGui::TextColored(ImVec4(0.431f, 0.565f, 0.510f, 1.0f), "ESP is disabled");
        }
    }

    static void render_misc_tab() {
        section_header("MOVEMENT");
        ImGui::Checkbox("Speedhack (Risky)", &settings::misc::speedhack);
        if (settings::misc::speedhack) {
            ImGui::SliderFloat("Speed Multiplier", &settings::misc::speed_multiplier, 1.0f, 5.0f, "%.1fx");
        }

        ImGui::Dummy(ImVec2(0, 12));
        section_header("INFO");
        ImGui::TextColored(ImVec4(0.431f, 0.565f, 0.510f, 1.0f), "Press INSERT to toggle menu");
        ImGui::TextColored(ImVec4(0.431f, 0.565f, 0.510f, 1.0f), "Press END to exit");
    }

    static void render_debug_tab() {
        section_header("POINTER CHAIN");

        cache::GameState state;
        cache::Entity local;
        int player_count = 0;
        {
            std::lock_guard<std::mutex> lock(cache::mtx);
            state = cache::game_state;
            local = cache::local_player;
            player_count = (int)cache::players.size();
        }

        char buf[128];

        snprintf(buf, sizeof(buf), "DataModel:      0x%llX", (unsigned long long)state.datamodel);
        ImGui::TextColored(state.datamodel ? ImVec4(0.180f, 1.0f, 0.569f, 1.0f) : ImVec4(1.0f, 0.3f, 0.3f, 1.0f), "%s", buf);

        snprintf(buf, sizeof(buf), "VisualEngine:   0x%llX", (unsigned long long)state.visual_engine);
        ImGui::TextColored(state.visual_engine ? ImVec4(0.180f, 1.0f, 0.569f, 1.0f) : ImVec4(1.0f, 0.3f, 0.3f, 1.0f), "%s", buf);

        snprintf(buf, sizeof(buf), "Players Svc:    0x%llX", (unsigned long long)state.players_service);
        ImGui::TextColored(state.players_service ? ImVec4(0.180f, 1.0f, 0.569f, 1.0f) : ImVec4(1.0f, 0.3f, 0.3f, 1.0f), "%s", buf);

        ImGui::Dummy(ImVec2(0, 6));
        section_header("LOCAL PLAYER");

        snprintf(buf, sizeof(buf), "Instance:       0x%llX", (unsigned long long)local.instance_ptr);
        ImGui::Text("%s", buf);
        snprintf(buf, sizeof(buf), "Character:      0x%llX", (unsigned long long)local.model_ptr);
        ImGui::Text("%s", buf);
        snprintf(buf, sizeof(buf), "HumanoidRoot:   0x%llX", (unsigned long long)local.humanoid_root);
        ImGui::Text("%s", buf);
        snprintf(buf, sizeof(buf), "Head:           0x%llX", (unsigned long long)local.head);
        ImGui::Text("%s", buf);
        snprintf(buf, sizeof(buf), "Humanoid:       0x%llX", (unsigned long long)local.humanoid_ptr);
        ImGui::Text("%s", buf);
        snprintf(buf, sizeof(buf), "Health:         %.1f / %.1f", local.health, local.max_health);
        ImGui::Text("%s", buf);
        snprintf(buf, sizeof(buf), "Position:       %.1f, %.1f, %.1f", local.root_pos.x, local.root_pos.y, local.root_pos.z);
        ImGui::Text("%s", buf);
        ImGui::Text("Name:           %s", local.name.c_str());

        ImGui::Dummy(ImVec2(0, 6));
        section_header("CACHE STATS");

        ImGui::Text("Cached players:     %d", player_count);
        ImGui::Text("DM children:        %d", cache::debug_dm_children_count);
        ImGui::Text("Players children:   %d", cache::debug_players_children_count);
        ImGui::Text("Valid entities:     %d", cache::debug_valid_entities);
        ImGui::Text("Cache ticks:        %d", cache::debug_tick_count);
        ImGui::Text("Last error:         %s", cache::debug_last_error.c_str());

        ImGui::Dummy(ImVec2(0, 6));
        section_header("VIEW MATRIX");

        snprintf(buf, sizeof(buf), "Screen: %.0f x %.0f", state.screen_dims.x, state.screen_dims.y);
        ImGui::Text("%s", buf);
        ImGui::Text("VM[0-3]:  %.3f  %.3f  %.3f  %.3f", state.view_matrix.data[0], state.view_matrix.data[1], state.view_matrix.data[2], state.view_matrix.data[3]);
        ImGui::Text("VM[4-7]:  %.3f  %.3f  %.3f  %.3f", state.view_matrix.data[4], state.view_matrix.data[5], state.view_matrix.data[6], state.view_matrix.data[7]);
        ImGui::Text("VM[12-15]:%.3f  %.3f  %.3f  %.3f", state.view_matrix.data[12], state.view_matrix.data[13], state.view_matrix.data[14], state.view_matrix.data[15]);
    }

    void render() {
        if (!settings::menu::open) return;

        static bool theme_applied = false;
        if (!theme_applied) {
            apply_serton_theme();
            theme_applied = true;
        }

        ImGui::SetNextWindowSize(ImVec2(520, 440), ImGuiCond_FirstUseEver);

        ImGuiWindowFlags flags = ImGuiWindowFlags_NoCollapse | ImGuiWindowFlags_NoScrollbar;
        if (ImGui::Begin("SERTON COMMAND##main", &settings::menu::open, flags)) {

            // Emerald accent line under header
            ImVec2 wp = ImGui::GetWindowPos();
            ImVec2 ws = ImGui::GetWindowSize();
            float title_h = ImGui::GetFrameHeight() + ImGui::GetStyle().WindowPadding.y;
            ImGui::GetWindowDrawList()->AddLine(
                ImVec2(wp.x + 1, wp.y + title_h),
                ImVec2(wp.x + ws.x - 1, wp.y + title_h),
                IM_COL32(46, 255, 145, 180), 2.0f
            );

            ImGui::Dummy(ImVec2(0, 4));

            // Tab bar
            ImGuiTabBarFlags tab_flags = ImGuiTabBarFlags_None;
            if (ImGui::BeginTabBar("##SertonTabs", tab_flags)) {
                if (ImGui::BeginTabItem("  AIMBOT  ")) {
                    ImGui::Dummy(ImVec2(0, 4));
                    render_aimbot_tab();
                    ImGui::EndTabItem();
                }
                if (ImGui::BeginTabItem("  VISUALS  ")) {
                    ImGui::Dummy(ImVec2(0, 4));
                    render_visuals_tab();
                    ImGui::EndTabItem();
                }
                if (ImGui::BeginTabItem("  MISC  ")) {
                    ImGui::Dummy(ImVec2(0, 4));
                    render_misc_tab();
                    ImGui::EndTabItem();
                }
                if (ImGui::BeginTabItem("  DEBUG  ")) {
                    ImGui::Dummy(ImVec2(0, 4));
                    render_debug_tab();
                    ImGui::EndTabItem();
                }
                ImGui::EndTabBar();
            }

            // Footer
            ImGui::Dummy(ImVec2(0, 4));
            ImGui::Separator();
            ImGui::TextColored(ImVec4(0.431f, 0.565f, 0.510f, 1.0f), "Serton v1.0  |  %s", Offsets::ClientVersion.c_str());
        }
        ImGui::End();
    }
}
