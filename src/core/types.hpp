#pragma once

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <limits>
#include <string>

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

    static constexpr ColorRGBA from_hex(uint32_t rgb, float alpha = 1.0f) {
        return {
            static_cast<float>((rgb >> 16) & 0xFFu) / 255.0f,
            static_cast<float>((rgb >> 8) & 0xFFu) / 255.0f,
            static_cast<float>(rgb & 0xFFu) / 255.0f,
            alpha
        };
    }

    [[nodiscard]] bool rgb_near(const ColorRGBA& other, float eps = 0.015f) const {
        return std::fabs(r - other.r) <= eps &&
               std::fabs(g - other.g) <= eps &&
               std::fabs(b - other.b) <= eps;
    }

    [[nodiscard]] std::string to_hex_string() const {
        auto to_u8 = [](float v) -> unsigned {
            return static_cast<unsigned>(std::lround(std::clamp(v, 0.0f, 1.0f) * 255.0f));
        };
        static constexpr char kHex[] = "0123456789ABCDEF";
        const unsigned rr = to_u8(r);
        const unsigned gg = to_u8(g);
        const unsigned bb = to_u8(b);
        std::string out(7, '#');
        out[1] = kHex[(rr >> 4) & 0xFu];
        out[2] = kHex[rr & 0xFu];
        out[3] = kHex[(gg >> 4) & 0xFu];
        out[4] = kHex[gg & 0xFu];
        out[5] = kHex[(bb >> 4) & 0xFu];
        out[6] = kHex[bb & 0xFu];
        return out;
    }
};

enum class ToolType : uint8_t {
    Pen = 0,
    Highlighter,
    Eraser,
    Hand
};

enum class BackgroundStyle : uint8_t {
    Plain = 0,
    DotMatrix,
    InfiniteRuled
};

struct BackgroundTheme {
    ColorRGBA primary;
    ColorRGBA secondary;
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
