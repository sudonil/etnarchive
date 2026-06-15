#pragma once
#include "imgui.h"
#include "sdk.h"
#include "settings.h"
#include <mutex>
#include <thread>
#include <chrono>

namespace features {
    inline std::mutex cache_mtx;
    inline Player local_player;
    inline std::vector<Player> cached_players;

    inline void CacheThread() {
        bool first_log = true;
        while (true) {
            if (SDK::playersService.IsValid() && SDK::visualEngine.IsValid()) {
                std::vector<Player> snapshot;
                std::vector<Instance> children = SDK::playersService.GetChildren();
                
                for (auto& child : children) {
                    Player player(child.GetAddress());
                    if (player.GetAddress() != SDK::localPlayer.GetAddress()) {
                        snapshot.push_back(player);
                    }
                }

                {
                    std::lock_guard<std::mutex> lock(cache_mtx);
                    local_player = SDK::localPlayer;
                    cached_players = snapshot;
                }

                if (first_log) {
                    std::cout << "[Cache] First update: " << children.size() << " total players, "
                              << snapshot.size() << " enemies cached\n";
                    for (size_t i = 0; i < snapshot.size() && i < 3; i++) {
                        Model ch = snapshot[i].GetCharacter();
                        std::cout << "  Enemy " << i << ": char=0x" << std::hex << ch.GetAddress() << std::dec;
                        if (ch.IsValid()) {
                            BasePart rp = ch.GetRootPart();
                            if (rp.IsValid()) {
                                Vector3 p = rp.GetPosition();
                                std::cout << " pos=(" << p.x << "," << p.y << "," << p.z << ")";
                            } else {
                                std::cout << " rootpart=INVALID";
                            }
                        } else {
                            std::cout << " char=INVALID";
                        }
                        std::cout << "\n";
                    }
                    first_log = false;
                }
            }
            std::this_thread::sleep_for(std::chrono::milliseconds(5));
        }
    }

    inline void DrawOutlinedText(ImDrawList* draw, const ImVec2& pos, ImU32 col, const char* text) {
        ImU32 shadow = IM_COL32(0, 0, 0, 200);
        draw->AddText(ImVec2(pos.x + 1, pos.y + 1), shadow, text);
        draw->AddText(ImVec2(pos.x - 1, pos.y - 1), shadow, text);
        draw->AddText(ImVec2(pos.x + 1, pos.y - 1), shadow, text);
        draw->AddText(ImVec2(pos.x - 1, pos.y + 1), shadow, text);
        draw->AddText(pos, col, text);
    }

    inline void RenderVisuals() {
        if (!settings::visuals::enabled) return;

        ImDrawList* draw = ImGui::GetBackgroundDrawList();
        ImVec2 screen_center = ImVec2(ImGui::GetIO().DisplaySize.x / 2, ImGui::GetIO().DisplaySize.y);

        std::vector<Player> players;
        {
            std::lock_guard<std::mutex> lock(cache_mtx);
            players = cached_players;
        }

        for (auto& player : players) {
            Model character = player.GetCharacter();
            if (!character.IsValid()) continue;

            BasePart root = character.GetRootPart();
            BasePart head = character.GetHead();
            Humanoid humanoid = character.GetHumanoid();

            if (!root.IsValid() || !head.IsValid()) continue;
            
            // Check health if humanoid is valid
            if (humanoid.IsValid() && humanoid.GetHealth() <= 0) continue;

            Vector2 head_screen, root_screen;
            Vector3 head_pos = head.GetPosition();
            Vector3 root_pos = root.GetPosition();

            // Offset head top and root bottom to frame the box
            head_pos.y += 1.5f;
            root_pos.y -= 2.5f;

            if (SDK::WorldToScreen(head_pos, head_screen) && SDK::WorldToScreen(root_pos, root_screen)) {
                float h = root_screen.y - head_screen.y;
                float w = h / 2.0f;
                ImVec2 topleft(head_screen.x - w / 2, head_screen.y);
                ImVec2 bottomright(root_screen.x + w / 2, root_screen.y);

                // Simulated Chams (Filled Box)
                if (settings::visuals::chams) {
                    ImU32 fill_col = ImGui::ColorConvertFloat4ToU32(*(ImVec4*)settings::visuals::chams_color);
                    draw->AddRectFilled(topleft, bottomright, fill_col);
                }

                // Box ESP
                if (settings::visuals::box) {
                    ImU32 box_col = ImGui::ColorConvertFloat4ToU32(*(ImVec4*)settings::visuals::box_color);
                    draw->AddRect(topleft, bottomright, box_col, 0.0f, 0, 1.5f);
                    draw->AddRect(ImVec2(topleft.x - 1, topleft.y - 1), ImVec2(bottomright.x + 1, bottomright.y + 1), IM_COL32(0, 0, 0, 255), 0.0f, 0, 1.0f);
                    draw->AddRect(ImVec2(topleft.x + 1, topleft.y + 1), ImVec2(bottomright.x - 1, bottomright.y - 1), IM_COL32(0, 0, 0, 255), 0.0f, 0, 1.0f);
                }

                // Health Bar
                if (settings::visuals::health && humanoid.IsValid()) {
                    float health_pct = humanoid.GetHealth() / humanoid.GetMaxHealth();
                    ImVec2 bar_top(topleft.x - 6, topleft.y + h * (1.0f - health_pct));
                    ImVec2 bar_bottom(topleft.x - 4, bottomright.y);
                    ImVec2 bar_bg_top(topleft.x - 6, topleft.y);

                    draw->AddRectFilled(bar_bg_top, ImVec2(bar_bottom.x + 1, bar_bottom.y), IM_COL32(0, 0, 0, 255));
                    draw->AddRectFilled(bar_top, bar_bottom, IM_COL32(0, 255, 0, 255));
                }

                // Name ESP
                if (settings::visuals::name) {
                    std::string name = player.GetName();
                    ImVec2 size = ImGui::CalcTextSize(name.c_str());
                    ImU32 name_col = ImGui::ColorConvertFloat4ToU32(*(ImVec4*)settings::visuals::name_color);
                    DrawOutlinedText(draw, ImVec2(head_screen.x - size.x / 2, head_screen.y - size.y - 2), name_col, name.c_str());
                }

                // Distance ESP
                if (settings::visuals::distance) {
                    float dist = SDK::localPlayer.GetCharacter().GetRootPart().GetPosition().Distance(root_pos);
                    std::string dist_str = "[" + std::to_string((int)dist) + "m]";
                    ImVec2 size = ImGui::CalcTextSize(dist_str.c_str());
                    ImU32 dist_col = ImGui::ColorConvertFloat4ToU32(*(ImVec4*)settings::visuals::distance_color);
                    DrawOutlinedText(draw, ImVec2(root_screen.x - size.x / 2, root_screen.y + 2), dist_col, dist_str.c_str());
                }

                // Tracers
                if (settings::visuals::tracers) {
                    ImU32 tracer_col = ImGui::ColorConvertFloat4ToU32(*(ImVec4*)settings::visuals::tracers_color);
                    draw->AddLine(screen_center, ImVec2(root_screen.x, root_screen.y), tracer_col, 1.0f);
                }
            }
        }
    }
}
