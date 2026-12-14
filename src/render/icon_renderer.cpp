#include "render/icon_renderer.hpp"

#include <algorithm>
#include <cmath>

namespace nb {

namespace {

constexpr double kPi = 3.14159265358979323846;

void trace_pointy_hex(cairo_t* cr, double cx, double cy, double r) {
    cairo_new_path(cr);
    for (int i = 0; i < 6; ++i) {
        const double angle = (60.0 * static_cast<double>(i) - 30.0) * (kPi / 180.0);
        const double px = cx + r * std::cos(angle);
        const double py = cy + r * std::sin(angle);
        if (i == 0) {
            cairo_move_to(cr, px, py);
        } else {
            cairo_line_to(cr, px, py);
        }
    }
    cairo_close_path(cr);
}

void trace_rounded_rect(cairo_t* cr, double x, double y, double w, double h, double r) {
    r = std::min(r, 0.5 * std::min(w, h));
    cairo_new_sub_path(cr);
    cairo_arc(cr, x + w - r, y + r, r, -0.5 * kPi, 0.0);
    cairo_arc(cr, x + w - r, y + h - r, r, 0.0, 0.5 * kPi);
    cairo_arc(cr, x + r, y + h - r, r, 0.5 * kPi, kPi);
    cairo_arc(cr, x + r, y + r, r, kPi, 1.5 * kPi);
    cairo_close_path(cr);
}

double relative_luminance(const ColorRGBA& c) {
    return 0.2126 * static_cast<double>(c.r) +
           0.7152 * static_cast<double>(c.g) +
           0.0722 * static_cast<double>(c.b);
}

} // namespace

void draw_geometric_icon(cairo_t* cr, IconKind kind, double width, double height,
                         const ColorRGBA& c) {
    const double s = std::min(width, height);
    if (s <= 0.0) {
        return;
    }

    cairo_save(cr);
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
            cairo_move_to(cr, 4.5, 19.5);
            cairo_line_to(cr, 6.2, 13.8);
            cairo_line_to(cr, 15.8, 4.2);
            cairo_line_to(cr, 19.8, 8.2);
            cairo_line_to(cr, 10.2, 17.8);
            cairo_close_path(cr);
            cairo_stroke(cr);

            cairo_move_to(cr, 13.5, 6.5);
            cairo_line_to(cr, 17.5, 10.5);
            cairo_stroke(cr);
            break;
        }
        case IconKind::Highlighter: {
            cairo_move_to(cr, 9.5, 16.5);
            cairo_line_to(cr, 16.5, 4.5);
            cairo_line_to(cr, 20.5, 8.5);
            cairo_line_to(cr, 13.5, 19.0);
            cairo_close_path(cr);
            cairo_stroke(cr);

            cairo_move_to(cr, 5.5, 19.5);
            cairo_line_to(cr, 9.5, 16.5);
            cairo_line_to(cr, 13.5, 19.0);
            cairo_line_to(cr, 10.0, 20.5);
            cairo_close_path(cr);
            cairo_stroke(cr);

            cairo_move_to(cr, 4.0, 21.5);
            cairo_line_to(cr, 17.0, 21.5);
            cairo_stroke(cr);
            break;
        }
        case IconKind::Eraser: {
            cairo_move_to(cr, 14.5, 4.5);
            cairo_line_to(cr, 20.5, 10.5);
            cairo_line_to(cr, 12.0, 19.0);
            cairo_line_to(cr, 7.0, 19.0);
            cairo_line_to(cr, 4.0, 16.0);
            cairo_close_path(cr);
            cairo_stroke(cr);

            cairo_move_to(cr, 9.5, 9.5);
            cairo_line_to(cr, 15.5, 15.5);
            cairo_stroke(cr);

            cairo_move_to(cr, 6.5, 19.0);
            cairo_line_to(cr, 20.0, 19.0);
            cairo_stroke(cr);
            break;
        }
        case IconKind::Hand: {
            cairo_move_to(cr, 12.0, 4.0);
            cairo_line_to(cr, 12.0, 20.0);
            cairo_move_to(cr, 4.0, 12.0);
            cairo_line_to(cr, 20.0, 12.0);
            cairo_stroke(cr);

            cairo_move_to(cr, 9.3, 6.7);
            cairo_line_to(cr, 12.0, 4.0);
            cairo_line_to(cr, 14.7, 6.7);
            cairo_move_to(cr, 9.3, 17.3);
            cairo_line_to(cr, 12.0, 20.0);
            cairo_line_to(cr, 14.7, 17.3);
            cairo_move_to(cr, 6.7, 9.3);
            cairo_line_to(cr, 4.0, 12.0);
            cairo_line_to(cr, 6.7, 14.7);
            cairo_move_to(cr, 17.3, 9.3);
            cairo_line_to(cr, 20.0, 12.0);
            cairo_line_to(cr, 17.3, 14.7);
            cairo_stroke(cr);
            break;
        }
        case IconKind::PalmSmart: {
            cairo_move_to(cr, 12.0, 3.5);
            cairo_line_to(cr, 19.0, 6.5);
            cairo_line_to(cr, 19.0, 12.0);
            cairo_curve_to(cr, 19.0, 16.5, 15.8, 19.3, 12.0, 20.8);
            cairo_curve_to(cr, 8.2, 19.3, 5.0, 16.5, 5.0, 12.0);
            cairo_line_to(cr, 5.0, 6.5);
            cairo_close_path(cr);
            cairo_stroke(cr);

            cairo_move_to(cr, 9.0, 15.0);
            cairo_line_to(cr, 15.0, 9.0);
            cairo_stroke(cr);
            break;
        }
        case IconKind::PalmStrict: {
            cairo_arc(cr, 12.0, 12.0, 7.5, 0.0, 2.0 * kPi);
            cairo_stroke(cr);
            cairo_move_to(cr, 6.8, 17.2);
            cairo_line_to(cr, 17.2, 6.8);
            cairo_stroke(cr);
            break;
        }
        case IconKind::PalmTouch: {
            cairo_arc(cr, 12.0, 12.0, 3.0, 0.0, 2.0 * kPi);
            cairo_stroke(cr);
            cairo_arc(cr, 12.0, 12.0, 7.5, 0.0, 2.0 * kPi);
            cairo_stroke(cr);
            break;
        }
        case IconKind::Settings: {
            // Minimal architectural 6-spoke precision gear
            cairo_arc(cr, 12.0, 12.0, 3.2, 0.0, 2.0 * kPi);
            cairo_stroke(cr);
            cairo_arc(cr, 12.0, 12.0, 6.6, 0.0, 2.0 * kPi);
            cairo_stroke(cr);
            for (int i = 0; i < 6; ++i) {
                const double a = static_cast<double>(i) * (kPi / 3.0);
                cairo_move_to(cr, 12.0 + 6.6 * std::cos(a), 12.0 + 6.6 * std::sin(a));
                cairo_line_to(cr, 12.0 + 9.2 * std::cos(a), 12.0 + 9.2 * std::sin(a));
            }
            cairo_stroke(cr);
            break;
        }
        case IconKind::Close: {
            cairo_move_to(cr, 6.5, 6.5);
            cairo_line_to(cr, 17.5, 17.5);
            cairo_move_to(cr, 17.5, 6.5);
            cairo_line_to(cr, 6.5, 17.5);
            cairo_stroke(cr);
            break;
        }
        case IconKind::SwipeClear: {
            // Crisp horizontal sweep arrow + clean edge bar
            cairo_move_to(cr, 4.5, 12.0);
            cairo_line_to(cr, 16.5, 12.0);
            cairo_move_to(cr, 12.5, 8.0);
            cairo_line_to(cr, 16.5, 12.0);
            cairo_line_to(cr, 12.5, 16.0);
            cairo_move_to(cr, 19.5, 6.0);
            cairo_line_to(cr, 19.5, 18.0);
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
        cairo_set_source_rgba(cr, 1.0, 1.0, 1.0, 0.22);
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
    const double max_r = std::min(width, height) * 0.42;
    const double r = std::clamp(radius_px, 1.8, max_r);

    cairo_save(cr);
    cairo_set_source_rgba(cr,
                          static_cast<double>(color.r),
                          static_cast<double>(color.g),
                          static_cast<double>(color.b),
                          selected ? 0.98 : 0.72);
    cairo_arc(cr, cx, cy, r, 0.0, 2.0 * kPi);
    cairo_fill(cr);
    cairo_restore(cr);
}

void draw_hex_color_picker(cairo_t* cr, const HexLayout& layout,
                           double width, double height,
                           const ColorRGBA& selected_color,
                           std::optional<std::size_t> hover_index,
                           double padding) {
    const HexRenderTransform xf = compute_hex_transform(
        layout, static_cast<float>(width), static_cast<float>(height), static_cast<float>(padding));

    std::optional<std::size_t> selected_index;
    for (std::size_t i = 0; i < layout.tiles.size(); ++i) {
        if (layout.tiles[i].color.rgb_near(selected_color, 0.016f)) {
            selected_index = i;
            break;
        }
    }

    cairo_save(cr);
    // Draw base hex tiles first
    for (std::size_t i = 0; i < layout.tiles.size(); ++i) {
        const auto& tile = layout.tiles[i];
        const Vec2 c = xf.to_screen(tile.cx, tile.cy);
        trace_pointy_hex(cr, static_cast<double>(c.x), static_cast<double>(c.y),
                         static_cast<double>(xf.hex_radius));
        cairo_set_source_rgba(cr,
                              static_cast<double>(tile.color.r),
                              static_cast<double>(tile.color.g),
                              static_cast<double>(tile.color.b),
                              1.0);
        cairo_fill_preserve(cr);
        cairo_set_source_rgba(cr, 1.0, 1.0, 1.0, 0.08);
        cairo_set_line_width(cr, 0.75);
        cairo_stroke(cr);
    }

    // Draw hover highlight on top
    if (hover_index.has_value() && *hover_index < layout.tiles.size()) {
        const auto& tile = layout.tiles[*hover_index];
        const Vec2 c = xf.to_screen(tile.cx, tile.cy);
        trace_pointy_hex(cr, static_cast<double>(c.x), static_cast<double>(c.y),
                         static_cast<double>(xf.hex_radius) + 0.8);
        cairo_set_source_rgba(cr, 1.0, 1.0, 1.0, 0.72);
        cairo_set_line_width(cr, 1.5);
        cairo_stroke(cr);
    }

    // Draw crisp double-ring selection highlight on top
    if (selected_index.has_value()) {
        const auto& tile = layout.tiles[*selected_index];
        const Vec2 c = xf.to_screen(tile.cx, tile.cy);
        const double lum = relative_luminance(tile.color);

        trace_pointy_hex(cr, static_cast<double>(c.x), static_cast<double>(c.y),
                         static_cast<double>(xf.hex_radius) + 1.0);
        cairo_set_source_rgba(cr, 0.98, 0.99, 1.0, 0.96);
        cairo_set_line_width(cr, 2.0);
        cairo_stroke(cr);

        trace_pointy_hex(cr, static_cast<double>(c.x), static_cast<double>(c.y),
                         static_cast<double>(xf.hex_radius) - 1.2);
        if (lum > 0.65) {
            cairo_set_source_rgba(cr, 0.10, 0.12, 0.15, 0.85);
        } else {
            cairo_set_source_rgba(cr, 0.08, 0.10, 0.13, 0.80);
        }
        cairo_set_line_width(cr, 1.1);
        cairo_stroke(cr);
    }

    cairo_restore(cr);
}

void draw_background_preview(cairo_t* cr, BackgroundStyle style,
                             const BackgroundTheme& theme,
                             double width, double height, bool selected) {
    const double pad = 2.0;
    const double rw = std::max(1.0, width - 2.0 * pad);
    const double rh = std::max(1.0, height - 2.0 * pad);

    cairo_save(cr);
    trace_rounded_rect(cr, pad, pad, rw, rh, 8.0);
    cairo_clip_preserve(cr);

    const ColorRGBA& c1 = theme.primary;
    const ColorRGBA& c2 = theme.secondary;

    if (style == BackgroundStyle::Plain && !c1.rgb_near(c2, 0.002f)) {
        cairo_pattern_t* pat = cairo_pattern_create_linear(0.0, pad, 0.0, pad + rh);
        cairo_pattern_add_color_stop_rgba(
            pat, 0.0, static_cast<double>(c1.r), static_cast<double>(c1.g), static_cast<double>(c1.b), 1.0);
        cairo_pattern_add_color_stop_rgba(
            pat, 1.0, static_cast<double>(c2.r), static_cast<double>(c2.g), static_cast<double>(c2.b), 1.0);
        cairo_set_source(cr, pat);
        cairo_paint(cr);
        cairo_pattern_destroy(pat);
    } else {
        cairo_set_source_rgba(cr, static_cast<double>(c1.r), static_cast<double>(c1.g),
                              static_cast<double>(c1.b), 1.0);
        cairo_paint(cr);
    }

    if (style == BackgroundStyle::DotMatrix) {
        cairo_set_source_rgba(cr, static_cast<double>(c2.r), static_cast<double>(c2.g),
                              static_cast<double>(c2.b), 0.95);
        for (double y = pad + 11.0; y < pad + rh - 6.0; y += 11.0) {
            for (double x = pad + 11.0; x < pad + rw - 6.0; x += 11.0) {
                cairo_new_sub_path(cr);
                cairo_arc(cr, x, y, 1.3, 0.0, 2.0 * kPi);
            }
        }
        cairo_fill(cr);
    } else if (style == BackgroundStyle::InfiniteRuled) {
        cairo_set_source_rgba(cr, static_cast<double>(c2.r), static_cast<double>(c2.g),
                              static_cast<double>(c2.b), 0.92);
        cairo_set_line_width(cr, 1.0);
        for (double y = pad + 13.5; y < pad + rh - 5.0; y += 12.0) {
            cairo_move_to(cr, pad, y);
            cairo_line_to(cr, pad + rw, y);
        }
        cairo_stroke(cr);
    }

    cairo_reset_clip(cr);
    trace_rounded_rect(cr, pad, pad, rw, rh, 8.0);
    if (selected) {
        cairo_set_source_rgba(cr, 0.357, 0.753, 0.922, 0.95);
        cairo_set_line_width(cr, 2.0);
    } else {
        cairo_set_source_rgba(cr, 1.0, 1.0, 1.0, 0.14);
        cairo_set_line_width(cr, 1.0);
    }
    cairo_stroke(cr);
    cairo_restore(cr);
}

} // namespace nb
