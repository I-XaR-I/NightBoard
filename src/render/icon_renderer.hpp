#pragma once

#include "core/types.hpp"

#include <cairo.h>

namespace nb {

enum class IconKind {
    Pen,
    Highlighter,
    Eraser,
    Hand,
    PalmSmart,
    PalmStrict,
    PalmTouch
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

} // namespace nb
