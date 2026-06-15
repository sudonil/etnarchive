#include "aimbot.hpp"
#include "../cache/cache.hpp"
#include "../settings.hpp"
#include "esp.hpp" // For world_to_screen
#include <windows.h>
#include <thread>
#include <chrono>
#include <cmath>

namespace aimbot {
    void run_loop() {
        while (true) {
            if (settings::aimbot::enabled && GetAsyncKeyState(VK_XBUTTON2)) {
                std::vector<cache::Entity> current_players;
                cache::GameState state;
                {
                    std::lock_guard<std::mutex> lock(cache::mtx);
                    current_players = cache::players;
                    state = cache::game_state;
                }

                float center_x = state.screen_dims.x / 2.0f;
                float center_y = state.screen_dims.y / 2.0f;
                float best_dist = settings::aimbot::fov;
                Vector2 best_target_screen = {0, 0};

                for (const auto& player : current_players) {
                    if (player.health <= 0.0f || !player.head) continue;

                    Vector2 screen_pos;
                    if (esp::world_to_screen(player.head_pos, screen_pos, state.screen_dims, state.view_matrix)) {
                        float dist = std::sqrt(std::pow(screen_pos.x - center_x, 2.0f) + std::pow(screen_pos.y - center_y, 2.0f));
                        if (dist < best_dist) {
                            best_dist = dist;
                            best_target_screen = screen_pos;
                        }
                    }
                }

                if (best_dist < settings::aimbot::fov) {
                    float dx = best_target_screen.x - center_x;
                    float dy = best_target_screen.y - center_y;

                    dx /= settings::aimbot::smoothness;
                    dy /= settings::aimbot::smoothness;

                    mouse_event(MOUSEEVENTF_MOVE, static_cast<DWORD>(dx), static_cast<DWORD>(dy), 0, 0);
                }
            }
            std::this_thread::sleep_for(std::chrono::milliseconds(5));
        }
    }
}
