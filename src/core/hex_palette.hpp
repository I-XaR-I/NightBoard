#pragma once

#include "core/types.hpp"

#include <cstddef>
#include <optional>
#include <vector>

namespace nb {

struct HexTile {
    float cx = 0.0f; // Normalized center X in layout units (unit hex radius = 1)
    float cy = 0.0f; // Normalized center Y in layout units
    ColorRGBA color{};
    const char* name = "";
};

struct HexGridMetrics {
    float min_x = 0.0f;
    float max_x = 0.0f;
    float min_y = 0.0f;
    float max_y = 0.0f;
};

struct HexLayout {
    std::vector<HexTile> tiles;
    HexGridMetrics bounds;
};

// Curated 44-tile hexagonal palette for Pen & Highlighter (37 vivid chalk/ink + 7 grayscale).
[[nodiscard]] const HexLayout& ink_hex_palette();

// Curated 44-tile hexagonal palette for Background Base & Pattern themes
// (matte dark slate/charcoal/midnight/forest/umber + warm paper/whiteboard + subtle pattern accents).
[[nodiscard]] const HexLayout& board_hex_palette();

// Computes pixel center and tile radius for rendering/hit-testing a HexLayout inside (width x height).
struct HexRenderTransform {
    float scale = 1.0f;
    float offset_x = 0.0f;
    float offset_y = 0.0f;
    float hex_radius = 10.0f;

    [[nodiscard]] Vec2 to_screen(float cx, float cy) const {
        return {offset_x + cx * scale, offset_y + cy * scale};
    }
};

[[nodiscard]] HexRenderTransform compute_hex_transform(
    const HexLayout& layout, float width, float height, float padding = 6.0f);

// Exact point-in-pointy-top-hexagon hit test returning the matching tile index, if any.
[[nodiscard]] std::optional<std::size_t> hit_test_hex_layout(
    const HexLayout& layout, float width, float height, Vec2 pos, float padding = 6.0f);

} // namespace nb
