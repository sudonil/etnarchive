#pragma once
#include <vector>
#include <string>
#include <mutex>
#include <cstdint>

struct Vector2 { float x, y; };
struct Vector3 { float x, y, z; };
struct Vector4 { float x, y, z, w; };

struct Matrix4 {
    float data[16];
    Vector4 multiply(const Vector4& v) const {
        return {
            v.x * data[0] + v.y * data[1] + v.z * data[2]  + v.w * data[3],
            v.x * data[4] + v.y * data[5] + v.z * data[6]  + v.w * data[7],
            v.x * data[8] + v.y * data[9] + v.z * data[10] + v.w * data[11],
            v.x * data[12] + v.y * data[13] + v.z * data[14] + v.w * data[15]
        };
    }
};

namespace cache {
    struct Entity {
        uint64_t instance_ptr = 0;
        uint64_t model_ptr = 0;
        uint64_t humanoid_root = 0;
        uint64_t head = 0;
        uint64_t humanoid_ptr = 0;
        float health = 0.f;
        float max_health = 0.f;
        std::string name;
        Vector3 root_pos = {};
        Vector3 head_pos = {};
    };

    struct GameState {
        uint64_t datamodel = 0;
        uint64_t visual_engine = 0;
        uint64_t players_service = 0;
        Vector2 screen_dims = {};
        Matrix4 view_matrix = {};
    };

    inline std::mutex mtx;
    inline Entity local_player;
    inline std::vector<Entity> players;
    inline GameState game_state;

    // Debug info exposed for the menu
    extern int debug_dm_children_count;
    extern int debug_players_children_count;
    extern int debug_valid_entities;
    extern int debug_tick_count;
    extern std::string debug_last_error;

    void update_loop();
    std::vector<uint64_t> get_children(uint64_t instance_addr);
}
