#pragma once

#include "core/types.hpp"

#include <cstddef>
#include <cstdint>
#include <optional>
#include <vector>

namespace nb {

struct StrokePoint {
    float x = 0.0f;
    float y = 0.0f;
    float pressure = 0.5f;

    [[nodiscard]] Vec2 position() const { return {x, y}; }
};

enum class StrokeKind : uint8_t {
    Pen = 0,
    Highlighter
};

struct QuadraticSegment {
    Vec2 start;
    Vec2 control;
    Vec2 end;
    float width_start = 1.0f;
    float width_end = 1.0f;
};

struct Stroke {
    uint64_t id = 0;
    StrokeKind kind = StrokeKind::Pen;
    ColorRGBA color{0.95f, 0.96f, 0.97f, 1.0f};
    float base_width = 3.5f;
    bool pressure_sensitive = false;
    std::vector<StrokePoint> points;
    Rect bounds;

    void append_point(StrokePoint pt);
    void recompute_bounds();

    [[nodiscard]] float width_for_pressure(float pressure) const;
    [[nodiscard]] float width_at(std::size_t index) const;
    [[nodiscard]] float max_radius() const;
};

// Lightweight exponential filter + distance decimator for smooth, low-latency ink.
class StrokeSmoother {
public:
    explicit StrokeSmoother(float pos_alpha = 0.65f, float pressure_alpha = 0.50f, float min_distance = 1.25f);

    void reset();
    [[nodiscard]] std::optional<StrokePoint> add_sample(StrokePoint raw);
    [[nodiscard]] std::optional<StrokePoint> finish(StrokePoint raw);

private:
    float pos_alpha_;
    float pressure_alpha_;
    float min_distance_sq_;
    bool initialized_ = false;
    StrokePoint filtered_{};
    StrokePoint last_emitted_{};
};

// Generates quadratic midpoint Bezier segments for smooth stroke rendering.
// For a stroke with N >= 2 points:
// - N == 2: straight quadratic segment from p0 to p1
// - N >= 3: midpoint-joined C1 quadratic Beziers starting at p0 and ending at p_{N-1}
[[nodiscard]] std::vector<QuadraticSegment> build_quadratic_segments(const Stroke& stroke);

// Evaluates the exact midpoint segment corresponding to the newly added point index (i >= 1).
// Returns the dirty world bounding box covering the newly drawn segment(s).
[[nodiscard]] Rect incremental_segment_bounds(const Stroke& stroke, std::size_t new_point_index);

} // namespace nb
