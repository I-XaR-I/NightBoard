#pragma once

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <limits>

namespace nb {

struct Vec2 {
    float x = 0.0f;
    float y = 0.0f;

    constexpr Vec2 operator+(Vec2 rhs) const { return {x + rhs.x, y + rhs.y}; }
    constexpr Vec2 operator-(Vec2 rhs) const { return {x - rhs.x, y - rhs.y}; }
    constexpr Vec2 operator*(float s) const { return {x * s, y * s}; }
    constexpr Vec2 operator/(float s) const { return {x / s, y / s}; }

    Vec2& operator+=(Vec2 rhs) {
        x += rhs.x;
        y += rhs.y;
        return *this;
    }

    Vec2& operator-=(Vec2 rhs) {
        x -= rhs.x;
        y -= rhs.y;
        return *this;
    }

    [[nodiscard]] float length_sq() const { return x * x + y * y; }
    [[nodiscard]] float length() const { return std::sqrt(length_sq()); }
    [[nodiscard]] float distance_to(Vec2 other) const { return (*this - other).length(); }
    [[nodiscard]] float distance_sq_to(Vec2 other) const { return (*this - other).length_sq(); }
};

struct Rect {
    float min_x = std::numeric_limits<float>::infinity();
    float min_y = std::numeric_limits<float>::infinity();
    float max_x = -std::numeric_limits<float>::infinity();
    float max_y = -std::numeric_limits<float>::infinity();

    static Rect from_xywh(float x, float y, float w, float h) {
        if (w <= 0.0f || h <= 0.0f) {
            return {};
        }
        return {x, y, x + w, y + h};
    }

    [[nodiscard]] bool empty() const {
        return min_x > max_x || min_y > max_y;
    }

    [[nodiscard]] float width() const { return empty() ? 0.0f : (max_x - min_x); }
    [[nodiscard]] float height() const { return empty() ? 0.0f : (max_y - min_y); }

    void expand(Vec2 p, float radius = 0.0f) {
        min_x = std::min(min_x, p.x - radius);
        min_y = std::min(min_y, p.y - radius);
        max_x = std::max(max_x, p.x + radius);
        max_y = std::max(max_y, p.y + radius);
    }

    void union_with(const Rect& other) {
        if (other.empty()) {
            return;
        }
        if (empty()) {
            *this = other;
            return;
        }
        min_x = std::min(min_x, other.min_x);
        min_y = std::min(min_y, other.min_y);
        max_x = std::max(max_x, other.max_x);
        max_y = std::max(max_y, other.max_y);
    }

    [[nodiscard]] Rect inflated(float margin) const {
        if (empty()) {
            return {};
        }
        return {min_x - margin, min_y - margin, max_x + margin, max_y + margin};
    }

    [[nodiscard]] bool intersects(const Rect& other) const {
        if (empty() || other.empty()) {
            return false;
        }
        return !(max_x < other.min_x || min_x > other.max_x ||
                 max_y < other.min_y || min_y > other.max_y);
    }
};

struct ColorRGBA {
    float r = 1.0f;
    float g = 1.0f;
    float b = 1.0f;
    float a = 1.0f;
};

enum class ToolType : uint8_t {
    Pen = 0,
    Highlighter,
    Eraser,
    Hand
};

enum class InputMode : uint8_t {
    SmartStylusTouch = 0,
    StylusOnlyDraw,
    TouchAndPenDraw
};

enum class DeviceKind : uint8_t {
    Mouse = 0,
    Touch,
    StylusPen,
    StylusEraser
};

enum class EventPhase : uint8_t {
    ProximityIn = 0,
    ProximityOut,
    Down,
    Move,
    Up,
    Cancel
};

struct InputEvent {
    DeviceKind device = DeviceKind::Mouse;
    EventPhase phase = EventPhase::Move;
    uint64_t pointer_id = 0;
    Vec2 pos{};
    float pressure = 0.5f;
    bool has_pressure = false;
    float tilt_x = 0.0f;
    float tilt_y = 0.0f;
    double timestamp_ms = 0.0;
    float contact_major = 0.0f; // Touch major axis in pixels if reported (0 = unknown)
    float contact_minor = 0.0f;
};

} // namespace nb
