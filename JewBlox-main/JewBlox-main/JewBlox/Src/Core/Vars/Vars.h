#pragma once

namespace Config {
    constexpr bool AIMBOT_ENABLED = true;
    constexpr bool SHOW_FOV_CIRCLE = true;
    constexpr float FOV_RADIUS = 120.0f;
    constexpr float AIMBOT_SMOOTHING = 1.0f;
    constexpr int AIM_TARGET = 1;
    constexpr int AIMBOT_KEY = 6;
    constexpr bool TEAM_CHECK_ENABLED = false;
    constexpr bool ALWAYS_AIM_ENABLED = false;
    constexpr bool STICKY_AIM_ENABLED = true;
    
    constexpr bool ESP_ENABLED = true;
    constexpr bool ESP_BOXES = true;
    constexpr bool ESP_NAMES = true;
    constexpr bool ESP_DISTANCE = true;
    constexpr bool ESP_HEALTH_BAR = false;
    constexpr float ESP_RENDER_DISTANCE = 200.0f;
}

namespace Vars {
    inline bool menuOpen = false;
    inline int selectedTab = 0;

    namespace Aimbot {
        inline bool enabled = Config::AIMBOT_ENABLED;
        inline bool showFOV = Config::SHOW_FOV_CIRCLE;
        inline float fovRadius = Config::FOV_RADIUS;
        inline float smoothing = Config::AIMBOT_SMOOTHING;
        inline int aimTarget = Config::AIM_TARGET;
        inline int aimMethod = 0;
        inline int aimbotKey = Config::AIMBOT_KEY;
        inline bool alwaysAim = Config::ALWAYS_AIM_ENABLED;
        inline bool stickyAim = Config::STICKY_AIM_ENABLED;
    }

    namespace ESP {
        inline bool enabled = Config::ESP_ENABLED;
        inline bool boxes = Config::ESP_BOXES;
        inline bool names = Config::ESP_NAMES;
        inline bool distance = Config::ESP_DISTANCE;
        inline bool healthBar = Config::ESP_HEALTH_BAR;
        inline float renderDistance = Config::ESP_RENDER_DISTANCE;
    }
}

