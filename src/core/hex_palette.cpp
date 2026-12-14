#include "core/hex_palette.hpp"

#include <algorithm>
#include <array>
#include <cmath>

namespace nb {

namespace {

constexpr float kSqrt3 = 1.73205080757f;

// Builds a symmetrical 7-row honeycomb (row lengths 4, 5, 6, 7, 6, 5, 4 = 37 tiles)
// plus a detached 7-tile bottom row (44 tiles total) in unit hex-radius coordinates.
HexLayout build_layout(const std::array<uint32_t, 44>& hex_colors) {
    HexLayout layout;
    layout.tiles.reserve(44);

    static constexpr int kRowLengths[7] = {4, 5, 6, 7, 6, 5, 4};
    const float col_step = kSqrt3;      // Distance between adjacent hex centers in same row
    const float row_step = 1.5f;        // Vertical distance between pointy-top hex rows

    std::size_t idx = 0;
    for (int r = 0; r < 7; ++r) {
        const int count = kRowLengths[r];
        const float row_start_x = -0.5f * static_cast<float>(count - 1) * col_step;
        const float cy = static_cast<float>(r) * row_step;
        for (int c = 0; c < count; ++c) {
            const float cx = row_start_x + static_cast<float>(c) * col_step;
            layout.tiles.push_back({cx, cy, ColorRGBA::from_hex(hex_colors[idx++]), ""});
        }
    }

    // Detached bottom row of 7 neutral/accent hex tiles
    const float gray_cy = 7.0f * row_step + 0.55f;
    const float gray_start_x = -3.0f * col_step;
    for (int c = 0; c < 7; ++c) {
        const float cx = gray_start_x + static_cast<float>(c) * col_step;
        layout.tiles.push_back({cx, gray_cy, ColorRGBA::from_hex(hex_colors[idx++]), ""});
    }

    float min_x = 1e9f;
    float max_x = -1e9f;
    float min_y = 1e9f;
    float max_y = -1e9f;
    const float half_w = 0.5f * kSqrt3;
    for (const auto& t : layout.tiles) {
        min_x = std::min(min_x, t.cx - half_w);
        max_x = std::max(max_x, t.cx + half_w);
        min_y = std::min(min_y, t.cy - 1.0f);
        max_y = std::max(max_y, t.cy + 1.0f);
    }
    layout.bounds = {min_x, max_x, min_y, max_y};
    return layout;
}

bool point_in_pointy_hex(Vec2 p, Vec2 center, float radius) {
    const float dx = std::fabs(p.x - center.x);
    const float dy = std::fabs(p.y - center.y);
    const float half_w = 0.5f * kSqrt3 * radius;
    if (dx > half_w || dy > radius) {
        return false;
    }
    // Upper/lower sloped edges: dy + dx / sqrt(3) <= radius
    return (dy + dx / kSqrt3) <= radius;
}

} // namespace

const HexLayout& ink_hex_palette() {
    static const HexLayout kPalette = build_layout({{
        // Row 0 (4): Cool deep blues -> violets
        0x3B82F6, 0x6366F1, 0x8B5CF6, 0xA855F7,
        // Row 1 (5): Bright sky -> periwinkle -> lavender -> orchid
        0x38BDF8, 0x60A5FA, 0x818CF8, 0xC084FC, 0xE879F9,
        // Row 2 (6): Teal -> cyan -> ice -> soft violet -> rose -> magenta
        0x14B8A6, 0x22D3EE, 0x7DD3FC, 0xDDD6FE, 0xF472B6, 0xEC4899,
        // Row 3 (7): Emerald -> mint -> seafoam -> chalk white center -> blush -> coral -> crimson
        0x10B981, 0x34D399, 0xA7F3D0, 0xF2F4F8, 0xFECDD3, 0xFB7185, 0xEF4444,
        // Row 4 (6): Green -> lime -> pale yellow -> peach -> tangerine -> orange-red
        0x22C55E, 0x84CC16, 0xFEF08A, 0xFDBA74, 0xFB923C, 0xF97316,
        // Row 5 (5): Chartreuse -> bright yellow -> warm gold -> amber -> rust
        0xA3E635, 0xFACC15, 0xF4D35E, 0xF59E0B, 0xEA580C,
        // Row 6 (4): Soft yellow -> ochre -> bronze -> terracotta
        0xFDE047, 0xEAB308, 0xD97706, 0xDC2626,
        // Row 7 (7): Neutral grayscale (Chalk White -> Deep Charcoal)
        0xFFFFFF, 0xE2E8F0, 0xCBD5E1, 0x94A3B8, 0x64748B, 0x334155, 0x181C22,
    }});
    return kPalette;
}

const HexLayout& board_hex_palette() {
    static const HexLayout kPalette = build_layout({{
        // Row 0 (4): Deepest matte chalkboard / obsidian tones
        0x0D1117, 0x11161D, 0x161A1E, 0x1B2028,
        // Row 1 (5): Dark slate, navy, pine, charcoal-green, espresso
        0x101828, 0x151E2E, 0x15221E, 0x1C241E, 0x221C18,
        // Row 2 (6): Mid-dark classroom boards & subtle line colors
        0x1E293B, 0x243042, 0x1E332B, 0x26382E, 0x332B24, 0x2C2438,
        // Row 3 (7): Balanced slate/pattern tones & crisp center neutral
        0x27313D, 0x334155, 0x36414F, 0x475569, 0x3B5249, 0x4E4237, 0x463959,
        // Row 4 (6): Muted line/dot accents (cool cyan, steel, sage, sand, rose, lavender)
        0x38586B, 0x4C6B8A, 0x4A6B5D, 0x6B5E4A, 0x6B4A57, 0x5B4F78,
        // Row 5 (5): Brighter subtle dot/line tints
        0x5BC0EB, 0x64748B, 0x7BD389, 0xC2B280, 0x94A3B8,
        // Row 6 (4): Soft light paper / whiteboard surfaces
        0xCBD5E1, 0xE2E8F0, 0xF4F1EA, 0xF8FAFC,
        // Row 7 (7): Full neutral grayscale ramp
        0x0A0C0F, 0x161A1E, 0x27313D, 0x475569, 0x94A3B8, 0xE5E7EB, 0xFFFFFF,
    }});
    return kPalette;
}

HexRenderTransform compute_hex_transform(const HexLayout& layout,
                                         float width,
                                         float height,
                                         float padding) {
    const float avail_w = std::max(1.0f, width - 2.0f * padding);
    const float avail_h = std::max(1.0f, height - 2.0f * padding);
    const float span_x = std::max(1e-3f, layout.bounds.max_x - layout.bounds.min_x);
    const float span_y = std::max(1e-3f, layout.bounds.max_y - layout.bounds.min_y);

    const float scale = std::min(avail_w / span_x, avail_h / span_y);
    const float used_w = span_x * scale;
    const float used_h = span_y * scale;

    HexRenderTransform xform;
    xform.scale = scale;
    xform.offset_x = 0.5f * (width - used_w) - layout.bounds.min_x * scale;
    xform.offset_y = 0.5f * (height - used_h) - layout.bounds.min_y * scale;
    // Slight gap between adjacent tiles so the honeycomb silhouette looks crisp and modern
    xform.hex_radius = std::max(3.0f, scale * 0.92f);
    return xform;
}

std::optional<std::size_t> hit_test_hex_layout(const HexLayout& layout,
                                               float width,
                                               float height,
                                               Vec2 pos,
                                               float padding) {
    const HexRenderTransform xform = compute_hex_transform(layout, width, height, padding);
    for (std::size_t i = 0; i < layout.tiles.size(); ++i) {
        const Vec2 center = xform.to_screen(layout.tiles[i].cx, layout.tiles[i].cy);
        if (point_in_pointy_hex(pos, center, xform.hex_radius)) {
            return i;
        }
    }
    return std::nullopt;
}

} // namespace nb
