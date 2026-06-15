#include "misc.hpp"
#include "../cache/cache.hpp"
#include "../settings.hpp"
#include "../memory/memory.hpp"
#include "../../Latest Offsets/offsets.hpp"
#include <thread>
#include <chrono>

namespace misc {
    void run_loop() {
        while (true) {
            if (settings::misc::speedhack) {
                cache::Entity local;
                cache::GameState state;
                {
                    std::lock_guard<std::mutex> lock(cache::mtx);
                    local = cache::local_player;
                    state = cache::game_state;
                }

                if (local.humanoid_ptr && local.humanoid_root) {
                    // Try to get rotation from ViewMatrix
                    Matrix4& vm = state.view_matrix;
                    
                    Vector3 move_direction = {0.0f, 0.0f, 0.0f};
                    if (GetAsyncKeyState('W') & 0x8000) move_direction.z -= 1.0f;
                    if (GetAsyncKeyState('S') & 0x8000) move_direction.z += 1.0f;
                    if (GetAsyncKeyState('A') & 0x8000) move_direction.x -= 1.0f;
                    if (GetAsyncKeyState('D') & 0x8000) move_direction.x += 1.0f;

                    float len = std::sqrt(move_direction.x*move_direction.x + move_direction.z*move_direction.z);
                    if (len > 0.0f) {
                        move_direction.x /= len;
                        move_direction.z /= len;

                        // Rotate based on camera (inverse ViewMatrix rotation)
                        Vector3 rotated;
                        rotated.x = move_direction.x * vm.data[0] + move_direction.z * vm.data[2];
                        rotated.z = move_direction.x * vm.data[8] + move_direction.z * vm.data[10];

                        float r_len = std::sqrt(rotated.x*rotated.x + rotated.z*rotated.z);
                        if (r_len > 0.0f) {
                            rotated.x /= r_len;
                            rotated.z /= r_len;
                        }

                        uint64_t primitive = memory::read<uint64_t>(local.humanoid_root + Offsets::BasePart::Primitive);
                        if (primitive) {
                            Vector3 current_velocity = memory::read<Vector3>(primitive + Offsets::Primitive::AssemblyLinearVelocity);
                            
                            Vector3 new_velocity;
                            float speed = 16.0f * settings::misc::speed_multiplier;
                            new_velocity.x = rotated.x * speed;
                            new_velocity.y = current_velocity.y; // Keep vertical velocity (gravity/jump)
                            new_velocity.z = rotated.z * speed;
                            
                            for (int i = 0; i < 1000; i++) {
                                memory::write<Vector3>(primitive + Offsets::Primitive::AssemblyLinearVelocity, new_velocity);
                            }
                        }
                    }
                }
            }
            std::this_thread::sleep_for(std::chrono::milliseconds(1));
        }
    }
}
