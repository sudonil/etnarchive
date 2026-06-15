#pragma once
#include <imgui.h>
#include "../cache/cache.hpp"

namespace esp {
    bool world_to_screen(const Vector3& world, Vector2& out, const Vector2& dims, const Matrix4& view);
    void render(ImDrawList* draw_list);
}
