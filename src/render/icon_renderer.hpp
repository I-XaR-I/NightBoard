#pragma once

#include "core/hex_palette.hpp"
#include "core/types.hpp"

#include <cairo.h>
#include <cstddef>
#include <optional>

namespace nb {

enum class IconKind {
    Pen,
    Highlighter,
    Eraser,
    Hand,
    PalmSmart,
    PalmStrict,
    PalmTouch,
    Settings,
    Close,
    SwipeClear
};

// Draws crisp, strictly geometric vector icons using Cairo paths.
// Zero emojis, zero external icon themes, razor-sharp at any DPI.
void draw_geometric_icon(cairo_t* cr, IconKind kind, double width, double height,
                         const ColorRGBA& stroke_color);

// Draws a clean circular color swatch indicator.
void draw_color_swatch(cairo_t* cr, double width, double height,
                       const ColorRGBA& fill_color, bool selected);

// Draws a minimal geometric dot representing stroke width / eraser size.
void draw_size_dot(cairo_t* cr, double width, double height,
                   double radius_px, const ColorRGBA& color, bool selected);

// Draws a crisp hexagonal honeycomb color tile grid.
void draw_hex_color_picker(cairo_t* cr, const HexLayout& layout,
                           double width, double height,
                           const ColorRGBA& selected_color,
                           std::optional<std::size_t> hover_index,
                           double padding = 6.0);

// Draws a minimal live preview card for Plain, Dot Matrix, or Infinite Ruled background styles.
void draw_background_preview(cairo_t* cr, BackgroundStyle style,
                             const BackgroundTheme& theme,
                             double width, double height, bool selected);

} // namespace nb
