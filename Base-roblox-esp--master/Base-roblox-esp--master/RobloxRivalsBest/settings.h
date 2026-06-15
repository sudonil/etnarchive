#pragma once

namespace settings {
    namespace visuals {
        inline bool enabled = true;
        inline bool box = false;
        inline bool name = false;
        inline bool health = false;
        inline bool distance = false;
        inline bool tracers = false;
        inline bool skeleton = false;
        inline bool chams = false; // Note: Simulated chams via box fill

        inline float box_color[4] = { 0.0f, 1.0f, 0.5f, 1.0f }; // Toxic Emerald
        inline float name_color[4] = { 1.0f, 1.0f, 1.0f, 1.0f };
        inline float distance_color[4] = { 0.8f, 0.8f, 0.8f, 1.0f };
        inline float tracers_color[4] = { 0.58f, 0.0f, 1.0f, 1.0f }; // Obsidian Violet
        inline float skeleton_color[4] = { 1.0f, 1.0f, 1.0f, 1.0f };
        inline float chams_color[4] = { 0.0f, 1.0f, 0.5f, 0.3f };
    }

    namespace menu {
        inline bool open = true;
        inline int keybind = 0x2D; // VK_INSERT
    }
}
