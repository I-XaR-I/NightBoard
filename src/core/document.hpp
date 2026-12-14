#pragma once

#include "core/stroke.hpp"
#include "core/types.hpp"

#include <cstddef>
#include <cstdint>
#include <vector>

namespace nb {

struct EraseResult {
    bool modified = false;
    Rect dirty_world_bounds;
    std::size_t removed_strokes = 0;
    std::size_t split_strokes = 0;
};

class Document {
public:
    uint64_t add_stroke(Stroke stroke);
    bool remove_stroke_by_id(uint64_t id);
    void clear();

    [[nodiscard]] const std::vector<Stroke>& strokes() const { return strokes_; }
    [[nodiscard]] std::size_t stroke_count() const { return strokes_.size(); }
    [[nodiscard]] const Stroke* find_stroke(uint64_t id) const;

    // Fast AABB-culled query of strokes overlapping world_rect (preserves z-order).
    [[nodiscard]] std::vector<const Stroke*> query_visible(const Rect& world_rect) const;

    // Segment-splitting vector eraser along capsule (world_a -> world_b) with eraser_radius.
    EraseResult erase_along_segment(Vec2 world_a, Vec2 world_b, float eraser_radius);

private:
    uint64_t next_id_ = 1;
    std::vector<Stroke> strokes_;
};

} // namespace nb
