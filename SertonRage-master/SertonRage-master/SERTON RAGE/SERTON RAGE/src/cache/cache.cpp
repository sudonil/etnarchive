#include "cache.hpp"
#include "../memory/memory.hpp"
#include "../../Latest Offsets/offsets.hpp"
#include <thread>
#include <chrono>
#include <iostream>

namespace cache {
    int debug_dm_children_count = 0;
    int debug_players_children_count = 0;
    int debug_valid_entities = 0;
    int debug_tick_count = 0;
    std::string debug_last_error = "None";

    static Vector3 read_part_position(uint64_t part_ptr) {
        Vector3 zero = {0,0,0};
        if (!part_ptr) return zero;
        uint64_t primitive = memory::read<uint64_t>(part_ptr + Offsets::BasePart::Primitive);
        if (!primitive) return zero;
        return memory::read<Vector3>(primitive + Offsets::Primitive::Position);
    }

    // Try reading instance name - try both pointer-to-string and direct-string
    static std::string read_instance_name(uint64_t instance) {
        if (!instance) return "";
        // Method 1: Name offset is a pointer to std::string
        uint64_t name_ptr = memory::read<uint64_t>(instance + Offsets::Instance::Name);
        if (name_ptr > 0x10000 && name_ptr < 0x7FFFFFFFFFFF) {
            std::string result = memory::read_string(name_ptr);
            if (result != "Unknown" && !result.empty()) return result;
        }
        // Method 2: Name offset IS the std::string (inline)
        std::string result2 = memory::read_string(instance + Offsets::Instance::Name);
        if (result2 != "Unknown" && !result2.empty()) return result2;
        return "";
    }

    std::vector<uint64_t> get_children(uint64_t instance_addr) {
        std::vector<uint64_t> children;
        if (!instance_addr) return children;

        uint64_t children_struct = memory::read<uint64_t>(instance_addr + Offsets::Instance::ChildrenStart);
        if (!children_struct) return children;

        uint64_t start = memory::read<uint64_t>(children_struct);
        uint64_t end   = memory::read<uint64_t>(children_struct + Offsets::Instance::ChildrenEnd);

        if (!start || !end || start > end || (end - start) > 0x100000) return children;

        // Try stride 16 first (shared_ptr), fall back to stride 8 (raw ptr)
        int stride = 16;
        int count16 = (int)((end - start) / 16);
        int count8  = (int)((end - start) / 8);

        // If stride 16 gives unreasonably few or many, try 8
        if (count16 < 2 && count8 >= 2) stride = 8;

        for (uint64_t ptr = start; ptr < end; ptr += stride) {
            uint64_t child = memory::read<uint64_t>(ptr);
            if (child > 0x10000 && child < 0x7FFFFFFFFFFF) {
                children.emplace_back(child);
            }
        }
        return children;
    }

    void update_loop() {
        while (true) {
            std::vector<Entity> temp_players;
            Entity temp_local{};
            GameState temp_state = game_state;
            debug_tick_count++;

            if (temp_state.datamodel && !temp_state.players_service) {
                auto dm_children = get_children(temp_state.datamodel);
                debug_dm_children_count = (int)dm_children.size();
                for (uint64_t child : dm_children) {
                    std::string name = read_instance_name(child);
                    if (name == "Players") {
                        temp_state.players_service = child;
                        std::cout << "[CACHE] Found Players: 0x" << std::hex << child << std::dec << "\n";
                        break;
                    }
                }
                if (!temp_state.players_service) debug_last_error = "Players not found";
            }

            if (temp_state.visual_engine) {
                temp_state.screen_dims = memory::read<Vector2>(temp_state.visual_engine + Offsets::VisualEngine::Dimensions);
                // Try direct ViewMatrix first
                Matrix4 vm = memory::read<Matrix4>(temp_state.visual_engine + Offsets::VisualEngine::ViewMatrix);
                if (vm.data[15] == 0.0f && vm.data[0] == 0.0f) {
                    uint64_t rv = memory::read<uint64_t>(temp_state.visual_engine + Offsets::VisualEngine::RenderView);
                    if (rv) vm = memory::read<Matrix4>(rv + Offsets::VisualEngine::ViewMatrix);
                }
                temp_state.view_matrix = vm;
            }

            if (temp_state.players_service) {
                uint64_t lp_ptr = memory::read<uint64_t>(temp_state.players_service + Offsets::Player::LocalPlayer);
                temp_local.instance_ptr = lp_ptr;

                auto children = get_children(temp_state.players_service);
                debug_players_children_count = (int)children.size();
                debug_valid_entities = 0;

                for (uint64_t child : children) {
                    Entity ent{};
                    ent.instance_ptr = child;
                    ent.name = read_instance_name(child);
                    ent.model_ptr = memory::read<uint64_t>(child + Offsets::Player::ModelInstance);

                    if (ent.model_ptr) {
                        ent.humanoid_root = 0; // Will be resolved by name below

                        uint64_t humanoid = 0;
                        auto cc = get_children(ent.model_ptr);
                        for (uint64_t c : cc) {
                            std::string n = read_instance_name(c);
                            if (n == "Head") {
                                ent.head = c;
                                ent.head_pos = read_part_position(c);
                            } else if (n == "HumanoidRootPart") {
                                ent.humanoid_root = c;
                                ent.root_pos = read_part_position(c);
                            } else if (n == "Humanoid") {
                                humanoid = c;
                                ent.humanoid_ptr = c;
                            }
                        }
                        if (humanoid) {
                            ent.health = memory::read<float>(humanoid + Offsets::Humanoid::Health);
                            ent.max_health = memory::read<float>(humanoid + Offsets::Humanoid::MaxHealth);
                        }
                        if (ent.humanoid_root && ent.head && ent.health > 0.f) debug_valid_entities++;
                    }

                    if (child == lp_ptr) temp_local = ent;
                    else temp_players.push_back(ent);
                }
            }

            {
                std::lock_guard<std::mutex> lock(mtx);
                local_player = temp_local;
                players = temp_players;
                game_state = temp_state;
            }
            std::this_thread::sleep_for(std::chrono::milliseconds(10));
        }
    }
}
