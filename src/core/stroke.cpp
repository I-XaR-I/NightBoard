#include "core/stroke.hpp"

#include <algorithm>
#include <cmath>

namespace nb {

namespace {

constexpr float kMinPressureScale = 0.55f;
constexpr float kMaxPressureScale = 1.35f;

float clamp01(float v) {
    return std::clamp(v, 0.0f, 1.0f);
}

} // namespace

float Stroke::width_for_pressure(float pressure) const {
    if (!pressure_sensitive || kind == StrokeKind::Highlighter) {
        return base_width;
    }
    const float p = clamp01(pressure);
    const float scale = kMinPressureScale + (kMaxPressureScale - kMinPressureScale) * p;
    return base_width * scale;
}

float Stroke::width_at(std::size_t index) const {
    if (index >= points.size()) {
        return base_width;
    }
    return width_for_pressure(points[index].pressure);
}

float Stroke::max_radius() const {
    const float max_scale = (pressure_sensitive && kind == StrokeKind::Pen) ? kMaxPressureScale : 1.0f;
    return 0.5f * base_width * max_scale + 1.0f;
}

void Stroke::append_point(StrokePoint pt) {
    pt.pressure = clamp01(pt.pressure);
    points.push_back(pt);
    const float r = 0.5f * width_for_pressure(pt.pressure) + 1.0f;
    bounds.expand(pt.position(), r);
}

void Stroke::recompute_bounds() {
    bounds = Rect{};
    for (const auto& pt : points) {
        const float r = 0.5f * width_for_pressure(pt.pressure) + 1.0f;
        bounds.expand(pt.position(), r);
    }
}

StrokeSmoother::StrokeSmoother(float pos_alpha, float pressure_alpha, float min_distance)
    : pos_alpha_(std::clamp(pos_alpha, 0.05f, 1.0f)),
      pressure_alpha_(std::clamp(pressure_alpha, 0.05f, 1.0f)),
      min_distance_sq_(std::max(0.0f, min_distance) * std::max(0.0f, min_distance)) {}

void StrokeSmoother::reset() {
    initialized_ = false;
    filtered_ = {};
    last_emitted_ = {};
}

std::optional<StrokePoint> StrokeSmoother::add_sample(StrokePoint raw) {
    raw.pressure = clamp01(raw.pressure);
    if (!initialized_) {
        initialized_ = true;
        filtered_ = raw;
        last_emitted_ = raw;
        return raw;
    }

    filtered_.x += pos_alpha_ * (raw.x - filtered_.x);
    filtered_.y += pos_alpha_ * (raw.y - filtered_.y);
    filtered_.pressure += pressure_alpha_ * (raw.pressure - filtered_.pressure);

    const float dx = filtered_.x - last_emitted_.x;
    const float dy = filtered_.y - last_emitted_.y;
    if (dx * dx + dy * dy < min_distance_sq_) {
        return std::nullopt;
    }

    last_emitted_ = filtered_;
    return filtered_;
}

std::optional<StrokePoint> StrokeSmoother::finish(StrokePoint raw) {
    raw.pressure = clamp01(raw.pressure);
    if (!initialized_) {
        initialized_ = true;
        filtered_ = raw;
        last_emitted_ = raw;
        return raw;
    }

    // Gently blend toward final lifted coordinate so strokes terminate accurately.
    StrokePoint final_pt{
        filtered_.x + 0.75f * (raw.x - filtered_.x),
        filtered_.y + 0.75f * (raw.y - filtered_.y),
        filtered_.pressure + 0.5f * (raw.pressure - filtered_.pressure)
    };

    const float dx = final_pt.x - last_emitted_.x;
    const float dy = final_pt.y - last_emitted_.y;
    if (dx * dx + dy * dy < 0.04f) {
        return std::nullopt;
    }

    last_emitted_ = final_pt;
    return final_pt;
}

std::vector<QuadraticSegment> build_quadratic_segments(const Stroke& stroke) {
    std::vector<QuadraticSegment> segs;
    const std::size_t n = stroke.points.size();
    if (n < 2) {
        return segs;
    }

    if (n == 2) {
        const Vec2 p0 = stroke.points[0].position();
        const Vec2 p1 = stroke.points[1].position();
        segs.push_back({
            p0,
            (p0 + p1) * 0.5f,
            p1,
            stroke.width_at(0),
            stroke.width_at(1)
        });
        return segs;
    }

    segs.reserve(n);
    const Vec2 p0 = stroke.points[0].position();
    const Vec2 p1 = stroke.points[1].position();
    Vec2 prev_mid = (p0 + p1) * 0.5f;
    float prev_mid_w = 0.5f * (stroke.width_at(0) + stroke.width_at(1));

    // Initial half-segment from p0 to first midpoint
    segs.push_back({
        p0,
        (p0 + prev_mid) * 0.5f,
        prev_mid,
        stroke.width_at(0),
        prev_mid_w
    });

    // Smooth C1 quadratic segments between consecutive midpoints
    for (std::size_t i = 1; i + 1 < n; ++i) {
        const Vec2 ctrl = stroke.points[i].position();
        const Vec2 next = stroke.points[i + 1].position();
        const Vec2 next_mid = (ctrl + next) * 0.5f;
        const float next_mid_w = 0.5f * (stroke.width_at(i) + stroke.width_at(i + 1));

        segs.push_back({
            prev_mid,
            ctrl,
            next_mid,
            prev_mid_w,
            next_mid_w
        });

        prev_mid = next_mid;
        prev_mid_w = next_mid_w;
    }

    // Final half-segment from last midpoint to p_{n-1}
    const Vec2 plast = stroke.points[n - 1].position();
    segs.push_back({
        prev_mid,
        (prev_mid + plast) * 0.5f,
        plast,
        prev_mid_w,
        stroke.width_at(n - 1)
    });

    return segs;
}

Rect incremental_segment_bounds(const Stroke& stroke, std::size_t new_point_index) {
    Rect dirty;
    if (stroke.points.empty() || new_point_index >= stroke.points.size()) {
        return dirty;
    }

    const float pad = stroke.max_radius() + 2.0f;
    const std::size_t start_idx = (new_point_index >= 2) ? (new_point_index - 2) : 0;
    for (std::size_t i = start_idx; i <= new_point_index; ++i) {
        dirty.expand(stroke.points[i].position(), pad);
    }
    return dirty;
}

} // namespace nb
