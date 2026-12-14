#pragma once

#include "core/types.hpp"

namespace nb {

class Viewport {
public:
    Vec2 offset{0.0f, 0.0f}; // World coordinate corresponding to screen (0, 0)
    float zoom = 1.0f;       // Scale factor (1.0 in Prototype v1; zoom-ready for v2)

    [[nodiscard]] Vec2 screen_to_world(Vec2 screen) const;
    [[nodiscard]] Vec2 world_to_screen(Vec2 world) const;

    [[nodiscard]] Rect screen_to_world(const Rect& screen_rect) const;
    [[nodiscard]] Rect world_to_screen(const Rect& world_rect) const;

    void pan_by_screen_delta(Vec2 screen_delta);
    void reset();
};

} // namespace nb
