#include "core/viewport.hpp"

#include <algorithm>

namespace nb {

Vec2 Viewport::screen_to_world(Vec2 screen) const {
    const float z = std::max(zoom, 0.01f);
    return {screen.x / z + offset.x, screen.y / z + offset.y};
}

Vec2 Viewport::world_to_screen(Vec2 world) const {
    const float z = std::max(zoom, 0.01f);
    return {(world.x - offset.x) * z, (world.y - offset.y) * z};
}

Rect Viewport::screen_to_world(const Rect& screen_rect) const {
    if (screen_rect.empty()) {
        return {};
    }
    const Vec2 tl = screen_to_world(Vec2{screen_rect.min_x, screen_rect.min_y});
    const Vec2 br = screen_to_world(Vec2{screen_rect.max_x, screen_rect.max_y});
    return {tl.x, tl.y, br.x, br.y};
}

Rect Viewport::world_to_screen(const Rect& world_rect) const {
    if (world_rect.empty()) {
        return {};
    }
    const Vec2 tl = world_to_screen(Vec2{world_rect.min_x, world_rect.min_y});
    const Vec2 br = world_to_screen(Vec2{world_rect.max_x, world_rect.max_y});
    return {tl.x, tl.y, br.x, br.y};
}

void Viewport::pan_by_screen_delta(Vec2 screen_delta) {
    const float z = std::max(zoom, 0.01f);
    offset.x -= screen_delta.x / z;
    offset.y -= screen_delta.y / z;
}

void Viewport::reset() {
    offset = {0.0f, 0.0f};
    zoom = 1.0f;
}

} // namespace nb
