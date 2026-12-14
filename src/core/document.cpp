#include "core/document.hpp"

#include <algorithm>
#include <cmath>

namespace nb {

namespace {

// Closest point parameter t in [0, 1] on segment (a, b) to point p.
float closest_param_point_segment(Vec2 p, Vec2 a, Vec2 b) {
    const Vec2 ab = b - a;
    const float len_sq = ab.length_sq();
    if (len_sq <= 1e-8f) {
        return 0.0f;
    }
    const Vec2 ap = p - a;
    const float t = (ap.x * ab.x + ap.y * ab.y) / len_sq;
    return std::clamp(t, 0.0f, 1.0f);
}

float point_to_segment_dist_sq(Vec2 p, Vec2 a, Vec2 b) {
    const float t = closest_param_point_segment(p, a, b);
    const Vec2 closest = a + (b - a) * t;
    return p.distance_sq_to(closest);
}

struct SegDistResult {
    float dist_sq = 0.0f;
    float s = 0.0f; // parameter along segment (p0, p1)
    float t = 0.0f; // parameter along segment (q0, q1)
};

// Standard closest-points computation between 2D segments (p0, p1) and (q0, q1).
SegDistResult segment_to_segment_dist(Vec2 p0, Vec2 p1, Vec2 q0, Vec2 q1) {
    const Vec2 d1 = p1 - p0;
    const Vec2 d2 = q1 - q0;
    const Vec2 r = p0 - q0;
    const float a = d1.length_sq();
    const float e = d2.length_sq();
    const float f = d2.x * r.x + d2.y * r.y;

    float s = 0.0f;
    float t = 0.0f;

    if (a <= 1e-8f && e <= 1e-8f) {
        return {p0.distance_sq_to(q0), 0.0f, 0.0f};
    }
    if (a <= 1e-8f) {
        t = std::clamp(f / e, 0.0f, 1.0f);
    } else {
        const float c = d1.x * r.x + d1.y * r.y;
        if (e <= 1e-8f) {
            s = std::clamp(-c / a, 0.0f, 1.0f);
        } else {
            const float b = d1.x * d2.x + d1.y * d2.y;
            const float denom = a * e - b * b;

            if (denom > 1e-8f) {
                s = std::clamp((b * f - c * e) / denom, 0.0f, 1.0f);
            } else {
                s = 0.0f;
            }

            t = (b * s + f) / e;
            if (t < 0.0f) {
                t = 0.0f;
                s = std::clamp(-c / a, 0.0f, 1.0f);
            } else if (t > 1.0f) {
                t = 1.0f;
                s = std::clamp((b - c) / a, 0.0f, 1.0f);
            }
        }
    }

    const Vec2 c1 = p0 + d1 * s;
    const Vec2 c2 = q0 + d2 * t;
    return {c1.distance_sq_to(c2), s, t};
}

StrokePoint lerp_point(const StrokePoint& a, const StrokePoint& b, float t) {
    return {
        a.x + (b.x - a.x) * t,
        a.y + (b.y - a.y) * t,
        a.pressure + (b.pressure - a.pressure) * t
    };
}

} // namespace

uint64_t Document::add_stroke(Stroke stroke) {
    if (stroke.id == 0) {
        stroke.id = next_id_++;
    } else {
        next_id_ = std::max(next_id_, stroke.id + 1);
    }
    stroke.recompute_bounds();
    const uint64_t id = stroke.id;
    strokes_.push_back(std::move(stroke));
    return id;
}

bool Document::remove_stroke_by_id(uint64_t id) {
    const auto it = std::find_if(strokes_.begin(), strokes_.end(),
                                 [id](const Stroke& s) { return s.id == id; });
    if (it == strokes_.end()) {
        return false;
    }
    strokes_.erase(it);
    return true;
}

void Document::clear() {
    strokes_.clear();
}

const Stroke* Document::find_stroke(uint64_t id) const {
    const auto it = std::find_if(strokes_.begin(), strokes_.end(),
                                 [id](const Stroke& s) { return s.id == id; });
    return (it != strokes_.end()) ? &(*it) : nullptr;
}

std::vector<const Stroke*> Document::query_visible(const Rect& world_rect) const {
    std::vector<const Stroke*> visible;
    if (world_rect.empty()) {
        return visible;
    }
    visible.reserve(strokes_.size());
    for (const auto& s : strokes_) {
        if (s.bounds.intersects(world_rect)) {
            visible.push_back(&s);
        }
    }
    return visible;
}

EraseResult Document::erase_along_segment(Vec2 world_a, Vec2 world_b, float eraser_radius) {
    EraseResult result;
    if (strokes_.empty() || eraser_radius <= 0.0f) {
        return result;
    }

    Rect eraser_aabb;
    eraser_aabb.expand(world_a, eraser_radius);
    eraser_aabb.expand(world_b, eraser_radius);

    std::vector<Stroke> updated;
    updated.reserve(strokes_.size());

    for (auto& stroke : strokes_) {
        // Fast AABB rejection
        if (!stroke.bounds.intersects(eraser_aabb)) {
            updated.push_back(std::move(stroke));
            continue;
        }

        const std::size_t n = stroke.points.size();
        if (n == 0) {
            result.modified = true;
            ++result.removed_strokes;
            continue;
        }

        if (n == 1) {
            const float thresh = eraser_radius + 0.5f * stroke.width_at(0);
            if (point_to_segment_dist_sq(stroke.points[0].position(), world_a, world_b) <= thresh * thresh) {
                result.modified = true;
                result.dirty_world_bounds.union_with(stroke.bounds);
                ++result.removed_strokes;
            } else {
                updated.push_back(std::move(stroke));
            }
            continue;
        }

        std::vector<bool> pt_erased(n, false);
        bool any_hit = false;
        for (std::size_t i = 0; i < n; ++i) {
            const float thresh = eraser_radius + 0.5f * stroke.width_at(i);
            if (point_to_segment_dist_sq(stroke.points[i].position(), world_a, world_b) <= thresh * thresh) {
                pt_erased[i] = true;
                any_hit = true;
            }
        }

        std::vector<bool> seg_erased(n - 1, false);
        std::vector<SegDistResult> seg_dists(n - 1);
        for (std::size_t i = 0; i + 1 < n; ++i) {
            if (pt_erased[i] || pt_erased[i + 1]) {
                seg_erased[i] = true;
                continue;
            }
            const float seg_r = eraser_radius + 0.5f * std::max(stroke.width_at(i), stroke.width_at(i + 1));
            const SegDistResult sd = segment_to_segment_dist(
                stroke.points[i].position(),
                stroke.points[i + 1].position(),
                world_a,
                world_b);
            seg_dists[i] = sd;
            if (sd.dist_sq <= seg_r * seg_r) {
                seg_erased[i] = true;
                any_hit = true;
            }
        }

        if (!any_hit) {
            updated.push_back(std::move(stroke));
            continue;
        }

        // Stroke was modified — split into surviving fragments
        result.modified = true;
        result.dirty_world_bounds.union_with(stroke.bounds);

        std::vector<std::vector<StrokePoint>> fragments;
        std::vector<StrokePoint> current;

        auto flush_fragment = [&]() {
            if (current.size() >= 2) {
                fragments.push_back(std::move(current));
            }
            current.clear();
        };

        for (std::size_t i = 0; i < n; ++i) {
            if (!pt_erased[i]) {
                current.push_back(stroke.points[i]);

                // Handle eraser cutting cleanly across the middle of a long segment (i -> i+1)
                if (i + 1 < n && seg_erased[i] && !pt_erased[i + 1]) {
                    const float seg_len = stroke.points[i].position().distance_to(stroke.points[i + 1].position());
                    const float seg_r = eraser_radius + 0.5f * std::max(stroke.width_at(i), stroke.width_at(i + 1));
                    const float half_gap = (seg_len > 1e-4f) ? (seg_r / seg_len) : 1.0f;
                    const float t_mid = seg_dists[i].s;
                    const float t_left = std::clamp(t_mid - half_gap, 0.0f, 1.0f);
                    const float t_right = std::clamp(t_mid + half_gap, 0.0f, 1.0f);

                    if (t_left > 0.02f) {
                        current.push_back(lerp_point(stroke.points[i], stroke.points[i + 1], t_left));
                    }
                    flush_fragment();

                    if (t_right < 0.98f) {
                        current.push_back(lerp_point(stroke.points[i], stroke.points[i + 1], t_right));
                    }
                }
            } else {
                flush_fragment();
            }
        }
        flush_fragment();

        if (fragments.empty()) {
            ++result.removed_strokes;
        } else {
            ++result.split_strokes;
            for (auto& pts : fragments) {
                Stroke frag;
                frag.id = next_id_++;
                frag.kind = stroke.kind;
                frag.color = stroke.color;
                frag.base_width = stroke.base_width;
                frag.pressure_sensitive = stroke.pressure_sensitive;
                frag.points = std::move(pts);
                frag.recompute_bounds();
                updated.push_back(std::move(frag));
            }
        }
    }

    if (result.modified) {
        strokes_ = std::move(updated);
    }

    return result;
}

} // namespace nb
