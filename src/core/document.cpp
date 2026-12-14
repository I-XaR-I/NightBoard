#include "core/document.hpp"

#include <algorithm>
#include <cmath>

namespace nb {

namespace {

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

// Exact closest-points computation between 2D segments (p0, p1) and (q0, q1).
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

// Binary-searches monotonic crossing of dist_sq(lerp(p0, p1, t), capsule) == r_sq.
// Expects dist_sq(t_out) > r_sq and dist_sq(t_in) <= r_sq.
float find_capsule_boundary(Vec2 p0, Vec2 p1, Vec2 cap_a, Vec2 cap_b,
                            float r_sq, float t_out, float t_in) {
    float lo = t_out;
    float hi = t_in;
    for (int iter = 0; iter < 14; ++iter) {
        const float mid = 0.5f * (lo + hi);
        const Vec2 pm = p0 + (p1 - p0) * mid;
        if (point_to_segment_dist_sq(pm, cap_a, cap_b) <= r_sq) {
            hi = mid;
        } else {
            lo = mid;
        }
    }
    return lo;
}

float polyline_length(const std::vector<StrokePoint>& pts) {
    float total = 0.0f;
    for (std::size_t i = 1; i < pts.size(); ++i) {
        total += pts[i - 1].position().distance_to(pts[i].position());
    }
    return total;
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
        // Ensure bounds are always valid even if stroke was mutated externally
        if (stroke.bounds.empty() && !stroke.points.empty()) {
            stroke.recompute_bounds();
        }

        // Fast AABB rejection (stroke.bounds already includes stroke.max_radius())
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
                result.dirty_world_bounds.union_with(stroke.bounds.inflated(4.0f));
                ++result.removed_strokes;
            } else {
                updated.push_back(std::move(stroke));
            }
            continue;
        }

        // Continuous pixel-style vector erasing:
        // Distance to a convex capsule along any segment P(t) is convex in t in [0, 1],
        // so the erased portion of every segment is a single exact interval [t_enter, t_exit].
        bool stroke_hit = false;
        std::vector<std::vector<StrokePoint>> fragments;
        std::vector<StrokePoint> current;

        auto flush_fragment = [&]() {
            if (current.size() >= 2 && polyline_length(current) > 0.4f) {
                fragments.push_back(std::move(current));
            }
            current.clear();
        };

        auto append_if_distinct = [&](const StrokePoint& pt) {
            if (current.empty() || current.back().position().distance_sq_to(pt.position()) > 1e-4f) {
                current.push_back(pt);
            }
        };

        for (std::size_t i = 0; i + 1 < n; ++i) {
            const StrokePoint& sp0 = stroke.points[i];
            const StrokePoint& sp1 = stroke.points[i + 1];
            const Vec2 p0 = sp0.position();
            const Vec2 p1 = sp1.position();

            const float seg_r = eraser_radius + 0.5f * std::max(stroke.width_at(i), stroke.width_at(i + 1));
            const float r_sq = seg_r * seg_r;

            const SegDistResult sd = segment_to_segment_dist(p0, p1, world_a, world_b);
            if (sd.dist_sq > r_sq) {
                // Entire segment survives untouched
                append_if_distinct(sp0);
                append_if_distinct(sp1);
                continue;
            }

            stroke_hit = true;
            const bool start_in = point_to_segment_dist_sq(p0, world_a, world_b) <= r_sq;
            const bool end_in = point_to_segment_dist_sq(p1, world_a, world_b) <= r_sq;

            if (start_in && end_in) {
                // Entire segment lies inside the eraser capsule
                flush_fragment();
            } else if (!start_in && end_in) {
                // Surviving prefix [0, t_enter]
                const float t_enter = find_capsule_boundary(p0, p1, world_a, world_b, r_sq, 0.0f, sd.s);
                append_if_distinct(sp0);
                if (t_enter > 1e-4f) {
                    append_if_distinct(lerp_point(sp0, sp1, t_enter));
                }
                flush_fragment();
            } else if (start_in && !end_in) {
                // Surviving suffix [t_exit, 1]
                flush_fragment();
                const float t_exit = find_capsule_boundary(p0, p1, world_a, world_b, r_sq, 1.0f, sd.s);
                if (t_exit < 1.0f - 1e-4f) {
                    append_if_distinct(lerp_point(sp0, sp1, t_exit));
                }
                append_if_distinct(sp1);
            } else {
                // Eraser cuts cleanly across the middle of the segment: [0, t_enter] and [t_exit, 1]
                const float t_enter = find_capsule_boundary(p0, p1, world_a, world_b, r_sq, 0.0f, sd.s);
                const float t_exit = find_capsule_boundary(p0, p1, world_a, world_b, r_sq, 1.0f, sd.s);

                append_if_distinct(sp0);
                if (t_enter > 1e-4f) {
                    append_if_distinct(lerp_point(sp0, sp1, t_enter));
                }
                flush_fragment();

                if (t_exit < 1.0f - 1e-4f) {
                    append_if_distinct(lerp_point(sp0, sp1, t_exit));
                }
                append_if_distinct(sp1);
            }
        }
        flush_fragment();

        if (!stroke_hit) {
            updated.push_back(std::move(stroke));
            continue;
        }

        result.modified = true;
        result.dirty_world_bounds.union_with(stroke.bounds.inflated(eraser_radius + 4.0f));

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
