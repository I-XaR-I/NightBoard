#include "render/icon_renderer.hpp"

#include <algorithm>
#include <cmath>

namespace nb {

namespace {
constexpr double kPi = 3.14159265358979323846;
} // namespace

void draw_geometric_icon(cairo_t* cr, IconKind kind, double width, double height,
                         const ColorRGBA& c) {
    const double s = std::min(width, height);
    if (s <= 0.0) {
        return;
    }

    cairo_save(cr);
    // Center a normalized 24x24 vector canvas inside (width, height)
    const double scale = s / 24.0;
    cairo_translate(cr, (width - s) * 0.5, (height - s) * 0.5);
    cairo_scale(cr, scale, scale);

    cairo_set_source_rgba(cr,
                          static_cast<double>(c.r),
                          static_cast<double>(c.g),
                          static_cast<double>(c.b),
                          static_cast<double>(c.a));
    cairo_set_line_width(cr, 1.75);
    cairo_set_line_cap(cr, CAIRO_LINE_CAP_ROUND);
    cairo_set_line_join(cr, CAIRO_LINE_JOIN_ROUND);

    switch (kind) {
        case IconKind::Pen: {
            // Minimal geometric angled nib/pen
            cairo_move_to(cr, 4.5, 19.5);
            cairo_line_to(cr, 6.2, 13.8);
            cairo_line_to(cr, 15.8, 4.2);
            cairo_line_to(cr, 19.8, 8.2);
            cairo_line_to(cr, 10.2, 17.8);
            cairo_close_path(cr);
            cairo_stroke(cr);

            // Collar line
            cairo_move_to(cr, 13.5, 6.5);
            cairo_line_to(cr, 17.5, 10.5);
            cairo_stroke(cr);
            break;
        }
        case IconKind::Highlighter: {
            // Geometric angled chisel marker
            cairo_move_to(cr, 9.5, 16.5);
            cairo_line_to(cr, 16.5, 4.5);
            cairo_line_to(cr, 20.5, 8.5);
            cairo_line_to(cr, 13.5, 19.0);
            cairo_close_path(cr);
            cairo_stroke(cr);

            // Flat chisel tip
            cairo_move_to(cr, 5.5, 19.5);
            cairo_line_to(cr, 9.5, 16.5);
            cairo_line_to(cr, 13.5, 19.0);
            cairo_line_to(cr, 10.0, 20.5);
            cairo_close_path(cr);
            cairo_stroke(cr);

            // Baseline highlight bar
            cairo_move_to(cr, 4.0, 21.5);
            cairo_line_to(cr, 17.0, 21.5);
            cairo_stroke(cr);
            break;
        }
        case IconKind::Eraser: {
            // Geometric beveled parallelogram eraser block
            cairo_move_to(cr, 14.5, 4.5);
            cairo_line_to(cr, 20.5, 10.5);
            cairo_line_to(cr, 12.0, 19.0);
            cairo_line_to(cr, 7.0, 19.0);
            cairo_line_to(cr, 4.0, 16.0);
            cairo_close_path(cr);
            cairo_stroke(cr);

            // Split face diagonal
            cairo_move_to(cr, 9.5, 9.5);
            cairo_line_to(cr, 15.5, 15.5);
            cairo_stroke(cr);

            // Baseline
            cairo_move_to(cr, 6.5, 19.0);
            cairo_line_to(cr, 20.0, 19.0);
            cairo_stroke(cr);
            break;
        }
        case IconKind::Hand: {
            // Crisp geometric four-way pan cross with open chevrons
            cairo_move_to(cr, 12.0, 4.0);
            cairo_line_to(cr, 12.0, 20.0);
            cairo_move_to(cr, 4.0, 12.0);
            cairo_line_to(cr, 20.0, 12.0);
            cairo_stroke(cr);

            // North chevron
            cairo_move_to(cr, 9.3, 6.7);
            cairo_line_to(cr, 12.0, 4.0);
            cairo_line_to(cr, 14.7, 6.7);
            // South chevron
            cairo_move_to(cr, 9.3, 17.3);
            cairo_line_to(cr, 12.0, 20.0);
            cairo_line_to(cr, 14.7, 17.3);
            // West chevron
            cairo_move_to(cr, 6.7, 9.3);
            cairo_line_to(cr, 4.0, 12.0);
            cairo_line_to(cr, 6.7, 14.7);
            // East chevron
            cairo_move_to(cr, 17.3, 9.3);
            cairo_line_to(cr, 20.0, 12.0);
            cairo_line_to(cr, 17.3, 14.7);
            cairo_stroke(cr);
            break;
        }
        case IconKind::PalmSmart: {
            // Minimal geometric shield + stylus diagonal (Smart Stylus + Touch)
            cairo_move_to(cr, 12.0, 3.5);
            cairo_line_to(cr, 19.0, 6.5);
            cairo_line_to(cr, 19.0, 12.0);
            cairo_curve_to(cr, 19.0, 16.5, 15.8, 19.3, 12.0, 20.8);
            cairo_curve_to(cr, 8.2, 19.3, 5.0, 16.5, 5.0, 12.0);
            cairo_line_to(cr, 5.0, 6.5);
            cairo_close_path(cr);
            cairo_stroke(cr);

            // Diagonal stylus line inside shield
            cairo_move_to(cr, 9.0, 15.0);
            cairo_line_to(cr, 15.0, 9.0);
            cairo_stroke(cr);
            break;
        }
        case IconKind::PalmStrict: {
            // Strict Stylus-Only lock: geometric circle with diagonal strike + pen dot
            cairo_arc(cr, 12.0, 12.0, 7.5, 0.0, 2.0 * kPi);
            cairo_stroke(cr);
            cairo_move_to(cr, 6.8, 17.2);
            cairo_line_to(cr, 17.2, 6.8);
            cairo_stroke(cr);
            break;
        }
        case IconKind::PalmTouch: {
            // Touch + Pen: concentric geometric ripple circles
            cairo_arc(cr, 12.0, 12.0, 3.0, 0.0, 2.0 * kPi);
            cairo_stroke(cr);
            cairo_arc(cr, 12.0, 12.0, 7.5, 0.0, 2.0 * kPi);
            cairo_stroke(cr);
            break;
        }
    }

    cairo_restore(cr);
}

void draw_color_swatch(cairo_t* cr, double width, double height,
                       const ColorRGBA& fill_color, bool selected) {
    const double cx = width * 0.5;
    const double cy = height * 0.5;
    const double r = std::min(width, height) * 0.34;

    cairo_save(cr);
    // Swatch body (rendered at high visibility even for translucent highlighter colors)
    cairo_set_source_rgba(cr,
                          static_cast<double>(fill_color.r),
                          static_cast<double>(fill_color.g),
                          static_cast<double>(fill_color.b),
                          1.0);
    cairo_arc(cr, cx, cy, r, 0.0, 2.0 * kPi);
    cairo_fill(cr);

    if (selected) {
        cairo_set_source_rgba(cr, 0.95, 0.97, 1.0, 0.95);
        cairo_set_line_width(cr, 1.8);
        cairo_arc(cr, cx, cy, r + 3.2, 0.0, 2.0 * kPi);
        cairo_stroke(cr);
    } else {
        cairo_set_source_rgba(cr, 1.0, 1.0, 1.0, 0.18);
        cairo_set_line_width(cr, 1.0);
        cairo_arc(cr, cx, cy, r, 0.0, 2.0 * kPi);
        cairo_stroke(cr);
    }
    cairo_restore(cr);
}

void draw_size_dot(cairo_t* cr, double width, double height,
                   double radius_px, const ColorRGBA& color, bool selected) {
    const double cx = width * 0.5;
    const double cy = height * 0.5;
    const double max_r = std::min(width, height) * 0.36;
    const double r = std::clamp(radius_px, 2.0, max_r);

    cairo_save(cr);
    cairo_set_source_rgba(cr,
                          static_cast<double>(color.r),
                          static_cast<double>(color.g),
                          static_cast<double>(color.b),
                          selected ? 1.0 : 0.72);
    cairo_arc(cr, cx, cy, r, 0.0, 2.0 * kPi);
    cairo_fill(cr);
    cairo_restore(cr);
}

} // namespace nb
