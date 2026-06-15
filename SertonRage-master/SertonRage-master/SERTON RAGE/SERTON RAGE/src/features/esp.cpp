#include "esp.hpp"
#include "../cache/cache.hpp"
#include "../settings.hpp"
#include <string>
#include <cstdio>
#include <cmath>

namespace esp {
    bool world_to_screen(const Vector3& world, Vector2& out, const Vector2& dims, const Matrix4& view) {
        Vector4 clip = view.multiply({world.x, world.y, world.z, 1.f});
        if (clip.w < 0.1f) return false;
        clip.x /= clip.w;
        clip.y /= clip.w;
        out.x = (dims.x * 0.5f * clip.x) + (dims.x * 0.5f);
        out.y = -(dims.y * 0.5f * clip.y) + (dims.y * 0.5f);
        return (out.x > -500 && out.x < dims.x + 500 && out.y > -500 && out.y < dims.y + 500);
    }

    void render(ImDrawList* dl) {
        if (!settings::esp::enabled) return;

        std::vector<cache::Entity> players;
        cache::GameState state;
        cache::Entity local;
        {
            std::lock_guard<std::mutex> lock(cache::mtx);
            players = cache::players;
            state   = cache::game_state;
            local   = cache::local_player;
        }

        if (state.screen_dims.x < 100.f || state.screen_dims.y < 100.f) return;

        for (const auto& p : players) {
            if (!p.humanoid_root || !p.head) continue;
            if (p.max_health > 0.f && p.health <= 0.f) continue;

            Vector2 root_s;
            if (!world_to_screen(p.root_pos, root_s, state.screen_dims, state.view_matrix)) continue;

            // Offset the head position slightly to prevent box clipping
            Vector3 head_w = p.head_pos;
            head_w.y += 0.5f;

            Vector2 head_s;
            if (!world_to_screen(head_w, head_s, state.screen_dims, state.view_matrix)) continue;

            // Box dimensions exactly like reference cheat
            float box_h = root_s.y - head_s.y;
            float box_w = box_h * 0.6f;

            // Center using head_s.x for better vertical alignment when moving sideways
            ImVec2 tl = ImVec2(head_s.x - box_w / 2.f, head_s.y);
            ImVec2 br = ImVec2(head_s.x + box_w / 2.f, root_s.y);

            // BOXES - thick and bright
            if (settings::esp::boxes) {
                dl->AddRect(tl, br, IM_COL32(0, 0, 0, 255), 0, 0, 4.f);      // black outline
                dl->AddRect(tl, br, IM_COL32(46, 255, 145, 255), 0, 0, 2.f);  // emerald
            }

            // HEALTH BAR
            if (settings::esp::health && p.max_health > 0.f) {
                float pct = p.health / p.max_health;
                if (pct > 1.f) pct = 1.f; if (pct < 0.f) pct = 0.f;
                float bh = br.y - tl.y;
                ImU32 hc = IM_COL32((int)(255*(1.f-pct)), (int)(255*pct), 0, 255);
                dl->AddRectFilled(ImVec2(tl.x-8, tl.y), ImVec2(tl.x-3, br.y), IM_COL32(0,0,0,180));
                dl->AddRectFilled(ImVec2(tl.x-7, br.y - bh*pct), ImVec2(tl.x-4, br.y), hc);
            }

            // NAMES
            if (settings::esp::names && !p.name.empty() && p.name != "Unknown") {
                ImVec2 ts = ImGui::CalcTextSize(p.name.c_str());
                float nx = head_s.x - ts.x/2.f, ny = tl.y - 18.f;
                dl->AddText(ImVec2(nx+1, ny+1), IM_COL32(0,0,0,220), p.name.c_str());
                dl->AddText(ImVec2(nx, ny), IM_COL32(255,255,255,255), p.name.c_str());
            }

            // TRACERS
            if (settings::esp::tracers) {
                dl->AddLine(
                    ImVec2(state.screen_dims.x/2.f, state.screen_dims.y),
                    ImVec2(root_s.x, root_s.y),
                    IM_COL32(46, 255, 145, 150), 1.5f);
            }

            // DISTANCE
            if (settings::esp::distance && local.humanoid_root) {
                float dx = p.root_pos.x - local.root_pos.x;
                float dy = p.root_pos.y - local.root_pos.y;
                float dz = p.root_pos.z - local.root_pos.z;
                float dist = std::sqrt(dx*dx + dy*dy + dz*dz);
                char db[32]; snprintf(db, 32, "%.0fm", dist);
                ImVec2 ds = ImGui::CalcTextSize(db);
                dl->AddText(ImVec2(head_s.x-ds.x/2.f+1, br.y+3), IM_COL32(0,0,0,200), db);
                dl->AddText(ImVec2(head_s.x-ds.x/2.f, br.y+2), IM_COL32(200,200,200,255), db);
            }
        }
    }
}
