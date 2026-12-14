#include "render/canvas_renderer.hpp"

#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <utility>

namespace nb {

namespace {

constexpr double kPi = 3.14159265358979323846;
constexpr float kDotMatrixSpacing = 28.0f;
constexpr float kRuledLineSpacing = 36.0f;

void cairo_quad_to(cairo_t* cr, Vec2 p0, Vec2 ctrl, Vec2 p1) {
    const double c1x = static_cast<double>(p0.x) + (2.0 / 3.0) * static_cast<double>(ctrl.x - p0.x);
    const double c1y = static_cast<double>(p0.y) + (2.0 / 3.0) * static_cast<double>(ctrl.y - p0.y);
    const double c2x = static_cast<double>(p1.x) + (2.0 / 3.0) * static_cast<double>(ctrl.x - p1.x);
    const double c2y = static_cast<double>(p1.y) + (2.0 / 3.0) * static_cast<double>(ctrl.y - p1.y);
    cairo_curve_to(cr, c1x, c1y, c2x, c2y, static_cast<double>(p1.x), static_cast<double>(p1.y));
}

void draw_rounded_rect(cairo_t* cr, double x, double y, double w, double h, double r) {
    r = std::min(r, 0.5 * std::min(w, h));
    cairo_new_sub_path(cr);
    cairo_arc(cr, x + w - r, y + r, r, -0.5 * kPi, 0.0);
    cairo_arc(cr, x + w - r, y + h - r, r, 0.0, 0.5 * kPi);
    cairo_arc(cr, x + r, y + h - r, r, 0.5 * kPi, kPi);
    cairo_arc(cr, x + r, y + r, r, kPi, 1.5 * kPi);
    cairo_close_path(cr);
}

} // namespace

CanvasRenderer::~CanvasRenderer() {
    destroy_surfaces();
}

void CanvasRenderer::destroy_surfaces() {
    if (backing_) {
        cairo_surface_destroy(backing_);
        backing_ = nullptr;
    }
    if (active_surface_) {
        cairo_surface_destroy(active_surface_);
        active_surface_ = nullptr;
    }
    if (scratch_surface_) {
        cairo_surface_destroy(scratch_surface_);
        scratch_surface_ = nullptr;
    }
}

bool CanvasRenderer::ensure_size(int logical_width, int logical_height, int scale_factor,
                                 const Document& doc, const Viewport& vp, const BackgroundConfig& bg) {
    logical_width = std::max(logical_width, 1);
    logical_height = std::max(logical_height, 1);
    scale_factor = std::max(scale_factor, 1);

    if (backing_ && width_ == logical_width && height_ == logical_height && scale_ == scale_factor) {
        return false;
    }

    destroy_surfaces();
    width_ = logical_width;
    height_ = logical_height;
    scale_ = scale_factor;

    const int px_w = width_ * scale_;
    const int px_h = height_ * scale_;

    backing_ = cairo_image_surface_create(CAIRO_FORMAT_ARGB32, px_w, px_h);
    cairo_surface_set_device_scale(backing_, static_cast<double>(scale_), static_cast<double>(scale_));

    active_surface_ = cairo_image_surface_create(CAIRO_FORMAT_ARGB32, px_w, px_h);
    cairo_surface_set_device_scale(active_surface_, static_cast<double>(scale_), static_cast<double>(scale_));

    scratch_surface_ = cairo_image_surface_create(CAIRO_FORMAT_ARGB32, px_w, px_h);
    cairo_surface_set_device_scale(scratch_surface_, static_cast<double>(scale_), static_cast<double>(scale_));

    clear_active_stroke();
    redraw_full(doc, vp, bg);
    return true;
}

void CanvasRenderer::set_stroke_color(cairo_t* cr, const ColorRGBA& c, bool force_opaque) {
    cairo_set_source_rgba(cr,
                          static_cast<double>(c.r),
                          static_cast<double>(c.g),
                          static_cast<double>(c.b),
                          force_opaque ? 1.0 : static_cast<double>(c.a));
}

void CanvasRenderer::draw_dot(cairo_t* cr, Vec2 world_pos, float width, const Viewport& vp) {
    const Vec2 s = vp.world_to_screen(world_pos);
    const double r = std::max(0.5, 0.5 * static_cast<double>(width) * static_cast<double>(vp.zoom));
    cairo_arc(cr, static_cast<double>(s.x), static_cast<double>(s.y), r, 0.0, 2.0 * kPi);
    cairo_fill(cr);
}

void CanvasRenderer::draw_quadratic_segment(cairo_t* cr, const QuadraticSegment& seg,
                                            const Viewport& vp, bool variable_width) {
    const Vec2 s0 = vp.world_to_screen(seg.start);
    const Vec2 sc = vp.world_to_screen(seg.control);
    const Vec2 s1 = vp.world_to_screen(seg.end);

    const float avg_w = variable_width ? (0.5f * (seg.width_start + seg.width_end)) : seg.width_start;
    cairo_set_line_width(cr, std::max(0.75, static_cast<double>(avg_w * vp.zoom)));
    cairo_new_path(cr);
    cairo_move_to(cr, static_cast<double>(s0.x), static_cast<double>(s0.y));
    cairo_quad_to(cr, s0, sc, s1);
    cairo_stroke(cr);
}

void CanvasRenderer::draw_stroke_full(cairo_t* cr, const Stroke& stroke,
                                      const Viewport& vp, bool force_opaque) {
    if (stroke.points.empty()) {
        return;
    }

    const bool is_highlighter = (stroke.kind == StrokeKind::Highlighter);
    const bool use_group = is_highlighter && !force_opaque;

    cairo_save(cr);
    if (use_group) {
        cairo_push_group(cr);
    }

    cairo_set_line_cap(cr, CAIRO_LINE_CAP_ROUND);
    cairo_set_line_join(cr, CAIRO_LINE_JOIN_ROUND);
    set_stroke_color(cr, stroke.color, use_group || force_opaque);

    if (stroke.points.size() == 1) {
        draw_dot(cr, stroke.points[0].position(), stroke.width_at(0), vp);
    } else if (!stroke.pressure_sensitive || is_highlighter) {
        const auto segs = build_quadratic_segments(stroke);
        cairo_set_line_width(cr, std::max(0.75, static_cast<double>(stroke.base_width * vp.zoom)));
        cairo_new_path(cr);
        const Vec2 first = vp.world_to_screen(segs.front().start);
        cairo_move_to(cr, static_cast<double>(first.x), static_cast<double>(first.y));
        for (const auto& seg : segs) {
            const Vec2 s0 = vp.world_to_screen(seg.start);
            const Vec2 sc = vp.world_to_screen(seg.control);
            const Vec2 s1 = vp.world_to_screen(seg.end);
            cairo_quad_to(cr, s0, sc, s1);
        }
        cairo_stroke(cr);
    } else {
        const auto segs = build_quadratic_segments(stroke);
        for (const auto& seg : segs) {
            draw_quadratic_segment(cr, seg, vp, true);
        }
    }

    if (use_group) {
        cairo_pop_group_to_source(cr);
        cairo_paint_with_alpha(cr, static_cast<double>(stroke.color.a));
    }
    cairo_restore(cr);
}

void CanvasRenderer::render_background_region(cairo_t* cr,
                                              const Rect& screen_clip,
                                              const Viewport& vp,
                                              const BackgroundConfig& bg) const {
    const ColorRGBA& c1 = bg.theme.primary;
    const ColorRGBA& c2 = bg.theme.secondary;

    if (bg.style == BackgroundStyle::Plain && !c1.rgb_near(c2, 0.002f)) {
        // Subtle vertical two-tone gradient when user customizes Plain's secondary tone
        cairo_pattern_t* pat = cairo_pattern_create_linear(
            0.0, 0.0, 0.0, static_cast<double>(std::max(1, height_)));
        cairo_pattern_add_color_stop_rgba(
            pat, 0.0, static_cast<double>(c1.r), static_cast<double>(c1.g), static_cast<double>(c1.b), 1.0);
        cairo_pattern_add_color_stop_rgba(
            pat, 1.0, static_cast<double>(c2.r), static_cast<double>(c2.g), static_cast<double>(c2.b), 1.0);
        cairo_set_source(cr, pat);
        cairo_paint(cr);
        cairo_pattern_destroy(pat);
        return;
    }

    // Solid base color fill
    cairo_set_source_rgba(cr,
                          static_cast<double>(c1.r),
                          static_cast<double>(c1.g),
                          static_cast<double>(c1.b),
                          1.0);
    cairo_paint(cr);

    if (bg.style == BackgroundStyle::Plain) {
        return;
    }

    const Rect world_clip = vp.screen_to_world(screen_clip).inflated(4.0f);

    if (bg.style == BackgroundStyle::DotMatrix) {
        cairo_set_source_rgba(cr,
                              static_cast<double>(c2.r),
                              static_cast<double>(c2.g),
                              static_cast<double>(c2.b),
                              0.92);
        const float start_x = std::floor(world_clip.min_x / kDotMatrixSpacing) * kDotMatrixSpacing;
        const float start_y = std::floor(world_clip.min_y / kDotMatrixSpacing) * kDotMatrixSpacing;
        const double dot_r = 1.45;

        for (float wy = start_y; wy <= world_clip.max_y + kDotMatrixSpacing; wy += kDotMatrixSpacing) {
            const double sy = static_cast<double>(vp.world_to_screen(Vec2{0.0f, wy}).y);
            if (sy < static_cast<double>(screen_clip.min_y) - 3.0 ||
                sy > static_cast<double>(screen_clip.max_y) + 3.0) {
                continue;
            }
            for (float wx = start_x; wx <= world_clip.max_x + kDotMatrixSpacing; wx += kDotMatrixSpacing) {
                const double sx = static_cast<double>(vp.world_to_screen(Vec2{wx, 0.0f}).x);
                if (sx < static_cast<double>(screen_clip.min_x) - 3.0 ||
                    sx > static_cast<double>(screen_clip.max_x) + 3.0) {
                    continue;
                }
                cairo_new_sub_path(cr);
                cairo_arc(cr, sx, sy, dot_r, 0.0, 2.0 * kPi);
            }
        }
        cairo_fill(cr);
    } else if (bg.style == BackgroundStyle::InfiniteRuled) {
        cairo_set_source_rgba(cr,
                              static_cast<double>(c2.r),
                              static_cast<double>(c2.g),
                              static_cast<double>(c2.b),
                              0.85);
        cairo_set_line_width(cr, 1.0);

        const float start_y = std::floor(world_clip.min_y / kRuledLineSpacing) * kRuledLineSpacing;
        const double x0 = static_cast<double>(screen_clip.min_x);
        const double x1 = static_cast<double>(screen_clip.max_x);

        cairo_new_path(cr);
        for (float wy = start_y; wy <= world_clip.max_y + kRuledLineSpacing; wy += kRuledLineSpacing) {
            const double sy = std::floor(static_cast<double>(vp.world_to_screen(Vec2{0.0f, wy}).y)) + 0.5;
            if (sy < static_cast<double>(screen_clip.min_y) - 2.0 ||
                sy > static_cast<double>(screen_clip.max_y) + 2.0) {
                continue;
            }
            cairo_move_to(cr, x0, sy);
            cairo_line_to(cr, x1, sy);
        }
        cairo_stroke(cr);
    }
}

void CanvasRenderer::render_region_to_backing(const Rect& screen_clip,
                                              const Document& doc,
                                              const Viewport& vp,
                                              const BackgroundConfig& bg) {
    if (!backing_ || screen_clip.empty()) {
        return;
    }

    const float x0 = std::floor(std::max(0.0f, screen_clip.min_x));
    const float y0 = std::floor(std::max(0.0f, screen_clip.min_y));
    const float x1 = std::ceil(std::min(static_cast<float>(width_), screen_clip.max_x));
    const float y1 = std::ceil(std::min(static_cast<float>(height_), screen_clip.max_y));
    if (x1 <= x0 || y1 <= y0) {
        return;
    }

    const Rect clamped{x0, y0, x1, y1};

    cairo_t* cr = cairo_create(backing_);
    cairo_rectangle(cr,
                    static_cast<double>(x0),
                    static_cast<double>(y0),
                    static_cast<double>(x1 - x0),
                    static_cast<double>(y1 - y0));
    cairo_clip(cr);

    render_background_region(cr, clamped, vp, bg);

    // Draw all AABB-visible strokes intersecting the clipped world rectangle
    const Rect world_clip = vp.screen_to_world(clamped).inflated(8.0f);
    const auto visible = doc.query_visible(world_clip);
    for (const Stroke* stroke : visible) {
        draw_stroke_full(cr, *stroke, vp, false);
    }

    cairo_destroy(cr);
}

void CanvasRenderer::redraw_full(const Document& doc, const Viewport& vp, const BackgroundConfig& bg) {
    rendered_offset_ = vp.offset;
    render_region_to_backing(
        Rect::from_xywh(0.0f, 0.0f, static_cast<float>(width_), static_cast<float>(height_)),
        doc, vp, bg);
}

void CanvasRenderer::redraw_world_rect(const Rect& world_rect,
                                       const Document& doc,
                                       const Viewport& vp,
                                       const BackgroundConfig& bg) {
    if (world_rect.empty()) {
        return;
    }
    if (rendered_offset_.distance_sq_to(vp.offset) > 0.25f) {
        redraw_full(doc, vp, bg);
        return;
    }
    const Rect screen_rect = vp.world_to_screen(world_rect).inflated(6.0f);
    render_region_to_backing(screen_rect, doc, vp, bg);
}

void CanvasRenderer::pan_to(const Document& doc, const Viewport& vp, const BackgroundConfig& bg) {
    if (!backing_ || !scratch_surface_) {
        return;
    }

    // Two-tone vertical Plain gradient is viewport-relative, so redraw cleanly on pan
    if (bg.style == BackgroundStyle::Plain && !bg.theme.primary.rgb_near(bg.theme.secondary, 0.002f)) {
        redraw_full(doc, vp, bg);
        return;
    }

    const float z = std::max(vp.zoom, 0.01f);
    const float raw_dx = (rendered_offset_.x - vp.offset.x) * z;
    const float raw_dy = (rendered_offset_.y - vp.offset.y) * z;
    const int dx = static_cast<int>(std::lround(raw_dx));
    const int dy = static_cast<int>(std::lround(raw_dy));

    if (dx == 0 && dy == 0) {
        return;
    }

    // Advance rendered_offset_ by the exact integer pixel shift we blit (zero accumulated drift)
    rendered_offset_.x -= static_cast<float>(dx) / z;
    rendered_offset_.y -= static_cast<float>(dy) / z;

    Viewport snapped_vp = vp;
    snapped_vp.offset = rendered_offset_;

    if (std::abs(dx) >= width_ || std::abs(dy) >= height_) {
        redraw_full(doc, snapped_vp, bg);
        return;
    }

    // Blit backing_ into scratch_surface_ shifted by (dx, dy)
    {
        cairo_t* cr = cairo_create(scratch_surface_);
        cairo_set_operator(cr, CAIRO_OPERATOR_SOURCE);
        cairo_set_source_surface(cr, backing_, static_cast<double>(dx), static_cast<double>(dy));
        cairo_paint(cr);
        cairo_destroy(cr);
    }

    std::swap(backing_, scratch_surface_);

    const float w = static_cast<float>(width_);
    const float h = static_cast<float>(height_);
    const float fdx = static_cast<float>(dx);
    const float fdy = static_cast<float>(dy);
    constexpr float kOverlap = 6.0f;

    if (dx > 0) {
        render_region_to_backing(Rect::from_xywh(0.0f, 0.0f, fdx + kOverlap, h), doc, snapped_vp, bg);
    } else if (dx < 0) {
        render_region_to_backing(
            Rect::from_xywh(w + fdx - kOverlap, 0.0f, -fdx + kOverlap, h), doc, snapped_vp, bg);
    }

    if (dy > 0) {
        render_region_to_backing(Rect::from_xywh(0.0f, 0.0f, w, fdy + kOverlap), doc, snapped_vp, bg);
    } else if (dy < 0) {
        render_region_to_backing(
            Rect::from_xywh(0.0f, h + fdy - kOverlap, w, -fdy + kOverlap), doc, snapped_vp, bg);
    }
}

void CanvasRenderer::clear_active_stroke() {
    has_active_stroke_ = false;
    active_rendered_points_ = 0;
    if (!active_surface_) {
        return;
    }
    cairo_t* cr = cairo_create(active_surface_);
    cairo_set_operator(cr, CAIRO_OPERATOR_CLEAR);
    cairo_paint(cr);
    cairo_destroy(cr);
}

void CanvasRenderer::begin_active_stroke(const Stroke& stroke, const Viewport& vp) {
    clear_active_stroke();
    if (!active_surface_ || stroke.points.empty()) {
        return;
    }

    has_active_stroke_ = true;
    active_kind_ = stroke.kind;
    active_alpha_ = (stroke.kind == StrokeKind::Highlighter) ? stroke.color.a : 1.0f;

    cairo_t* cr = cairo_create(active_surface_);
    cairo_set_line_cap(cr, CAIRO_LINE_CAP_ROUND);
    cairo_set_line_join(cr, CAIRO_LINE_JOIN_ROUND);
    set_stroke_color(cr, stroke.color, true);
    draw_dot(cr, stroke.points[0].position(), stroke.width_at(0), vp);
    cairo_destroy(cr);

    active_rendered_points_ = 1;
}

Rect CanvasRenderer::append_active_stroke_segment(const Stroke& stroke, const Viewport& vp) {
    if (!active_surface_ || !has_active_stroke_ || stroke.points.size() <= active_rendered_points_) {
        return {};
    }

    const std::size_t n = stroke.points.size();
    cairo_t* cr = cairo_create(active_surface_);
    cairo_set_line_cap(cr, CAIRO_LINE_CAP_ROUND);
    cairo_set_line_join(cr, CAIRO_LINE_JOIN_ROUND);
    set_stroke_color(cr, stroke.color, true);

    Rect dirty_world;
    const bool variable_w = stroke.pressure_sensitive && (stroke.kind == StrokeKind::Pen);

    for (std::size_t i = active_rendered_points_; i < n; ++i) {
        if (i == 1) {
            const Vec2 p0 = stroke.points[0].position();
            const Vec2 p1 = stroke.points[1].position();
            const Vec2 mid = (p0 + p1) * 0.5f;
            const float w0 = stroke.width_at(0);
            const float wm = 0.5f * (w0 + stroke.width_at(1));
            QuadraticSegment seg{p0, (p0 + mid) * 0.5f, mid, w0, wm};
            draw_quadratic_segment(cr, seg, vp, variable_w);
        } else {
            const Vec2 prev = stroke.points[i - 2].position();
            const Vec2 ctrl = stroke.points[i - 1].position();
            const Vec2 curr = stroke.points[i].position();
            const Vec2 m0 = (prev + ctrl) * 0.5f;
            const Vec2 m1 = (ctrl + curr) * 0.5f;
            const float wm0 = 0.5f * (stroke.width_at(i - 2) + stroke.width_at(i - 1));
            const float wm1 = 0.5f * (stroke.width_at(i - 1) + stroke.width_at(i));
            QuadraticSegment seg{m0, ctrl, m1, wm0, wm1};
            draw_quadratic_segment(cr, seg, vp, variable_w);
        }
        dirty_world.union_with(incremental_segment_bounds(stroke, i));
    }

    cairo_destroy(cr);
    active_rendered_points_ = n;
    return vp.world_to_screen(dirty_world).inflated(4.0f);
}

void CanvasRenderer::commit_active_stroke(const Stroke& stroke, const Viewport& vp) {
    if (!backing_ || !active_surface_ || !has_active_stroke_) {
        clear_active_stroke();
        return;
    }

    if (stroke.points.size() >= 2) {
        cairo_t* cr_act = cairo_create(active_surface_);
        cairo_set_line_cap(cr_act, CAIRO_LINE_CAP_ROUND);
        cairo_set_line_join(cr_act, CAIRO_LINE_JOIN_ROUND);
        set_stroke_color(cr_act, stroke.color, true);

        const std::size_t n = stroke.points.size();
        const Vec2 prev = stroke.points[n - 2].position();
        const Vec2 last = stroke.points[n - 1].position();
        const Vec2 mid = (prev + last) * 0.5f;
        const float wm = 0.5f * (stroke.width_at(n - 2) + stroke.width_at(n - 1));
        const float wl = stroke.width_at(n - 1);
        const bool variable_w = stroke.pressure_sensitive && (stroke.kind == StrokeKind::Pen);
        QuadraticSegment tail{mid, (mid + last) * 0.5f, last, wm, wl};
        draw_quadratic_segment(cr_act, tail, vp, variable_w);
        cairo_destroy(cr_act);
    }

    cairo_t* cr = cairo_create(backing_);
    cairo_set_source_surface(cr, active_surface_, 0.0, 0.0);
    if (active_kind_ == StrokeKind::Highlighter) {
        cairo_paint_with_alpha(cr, static_cast<double>(active_alpha_));
    } else {
        cairo_paint(cr);
    }
    cairo_destroy(cr);

    clear_active_stroke();
}

void CanvasRenderer::composite_to(cairo_t* cr, const CursorOverlay& cursor) const {
    if (!backing_) {
        return;
    }

    cairo_set_source_surface(cr, backing_, 0.0, 0.0);
    cairo_paint(cr);

    if (has_active_stroke_ && active_surface_) {
        cairo_set_source_surface(cr, active_surface_, 0.0, 0.0);
        if (active_kind_ == StrokeKind::Highlighter) {
            cairo_paint_with_alpha(cr, static_cast<double>(active_alpha_));
        } else {
            cairo_paint(cr);
        }
    }

    // Swipe-to-Clear active banner & live swipe gesture trail
    if (cursor.swipe_clear.armed) {
        cairo_save(cr);

        // Refined top-center floating pill cue
        const char* label = "SWIPE ACROSS BOARD TO CLEAR  |  ESC TO CANCEL";
        cairo_select_font_face(cr, "Sans", CAIRO_FONT_SLANT_NORMAL, CAIRO_FONT_WEIGHT_BOLD);
        cairo_set_font_size(cr, 11.5);
        cairo_text_extents_t ext{};
        cairo_text_extents(cr, label, &ext);

        const double pad_x = 18.0;
        const double pill_w = ext.width + 2.0 * pad_x;
        const double pill_h = 32.0;
        const double pill_x = 0.5 * (static_cast<double>(width_) - pill_w);
        const double pill_y = 18.0;

        draw_rounded_rect(cr, pill_x, pill_y, pill_w, pill_h, 16.0);
        cairo_set_source_rgba(cr, 0.12, 0.14, 0.17, 0.92);
        cairo_fill_preserve(cr);
        cairo_set_source_rgba(cr, 0.933, 0.424, 0.302, 0.65);
        cairo_set_line_width(cr, 1.2);
        cairo_stroke(cr);

        cairo_set_source_rgba(cr, 0.96, 0.97, 0.98, 0.92);
        cairo_move_to(cr, pill_x + pad_x - ext.x_bearing, pill_y + 0.5 * (pill_h + ext.height));
        cairo_show_text(cr, label);

        // Live drag swipe trail indicator
        if (cursor.swipe_clear.dragging) {
            const double p = std::clamp(static_cast<double>(cursor.swipe_clear.progress), 0.0, 1.0);
            cairo_set_line_cap(cr, CAIRO_LINE_CAP_ROUND);
            cairo_set_source_rgba(cr, 0.933, 0.424, 0.302, 0.25 + 0.55 * p);
            cairo_set_line_width(cr, 3.0 + 3.0 * p);
            cairo_move_to(cr, static_cast<double>(cursor.swipe_clear.start_screen.x),
                          static_cast<double>(cursor.swipe_clear.start_screen.y));
            cairo_line_to(cr, static_cast<double>(cursor.swipe_clear.current_screen.x),
                          static_cast<double>(cursor.swipe_clear.current_screen.y));
            cairo_stroke(cr);

            cairo_set_source_rgba(cr, 0.933, 0.424, 0.302, 0.85);
            cairo_arc(cr, static_cast<double>(cursor.swipe_clear.current_screen.x),
                      static_cast<double>(cursor.swipe_clear.current_screen.y),
                      6.0 + 6.0 * p, 0.0, 2.0 * kPi);
            cairo_stroke(cr);
        }

        cairo_restore(cr);
    }

    // Subtle geometric cursor ring for Eraser or hovering Pen
    if (cursor.visible && !cursor.swipe_clear.armed) {
        cairo_save(cr);
        const double cx = static_cast<double>(cursor.screen_pos.x);
        const double cy = static_cast<double>(cursor.screen_pos.y);

        if (cursor.tool == ToolType::Eraser) {
            cairo_set_source_rgba(cr, 0.90, 0.93, 0.96, 0.72);
            cairo_set_line_width(cr, 1.25);
            cairo_arc(cr, cx, cy, static_cast<double>(cursor.eraser_radius), 0.0, 2.0 * kPi);
            cairo_stroke(cr);
        } else if (cursor.tool == ToolType::Pen) {
            cairo_set_source_rgba(cr,
                                  static_cast<double>(cursor.pen_color.r),
                                  static_cast<double>(cursor.pen_color.g),
                                  static_cast<double>(cursor.pen_color.b),
                                  0.78);
            cairo_arc(cr, cx, cy, 2.5, 0.0, 2.0 * kPi);
            cairo_fill(cr);
        }
        cairo_restore(cr);
    }
}

} // namespace nb
