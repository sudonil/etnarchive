#pragma once

namespace settings {
    namespace menu {
        inline bool open = true;
        inline int active_tab = 0; // 0=Aimbot, 1=Visuals, 2=Misc, 3=Debug
    }
    namespace aimbot {
        inline bool enabled = false;
        inline float fov = 150.0f;
        inline float smoothness = 3.0f;
    }
    namespace esp {
        inline bool enabled = true;
        inline bool boxes = true;
        inline bool health = true;
        inline bool tracers = false;
        inline bool names = true;
        inline bool distance = true;
    }
    namespace misc {
        inline bool speedhack = false;
        inline float speed_multiplier = 2.0f;
    }
}
