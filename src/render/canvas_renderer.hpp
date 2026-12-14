#pragma once

#include "core/app_state.hpp"
#include "core/document.hpp"
#include "core/stroke.hpp"
#include "core/types.hpp"
#include "core/viewport.hpp"

#include <cairo.h>
#include <cstddef>

namespace nb {

struct BackgroundConfig {
    BackgroundStyle style = BackgroundStyle::Plain;
    BackgroundTheme theme = AppState::kDefaultPlainTheme;
};

struct SwipeClearOverlay {
    bool armed = false;
    bool dragging = false;
    Vec2 start_screen{};
    Vec2 current_screen{};
    float progress = 0.0f; // 0.0 .. 1.0
};

struct CursorOverlay {
    bool visible = false;
    Vec2 screen_pos{};
    ToolType tool = ToolType::Pen;
    float eraser_radius = 24.0f;
    ColorRGBA pen_color{};
    SwipeClearOverlay swipe_clear{};
};

// Low-latency Cairo 2D renderer with an offscreen backing surface, world-anchored
// infinite background patterns, incremental active-stroke overlay, dirty-rect
// partial repaints, and drift-free shift-blit panning.
class CanvasRenderer {
public:
    CanvasRenderer() = default;
    ~CanvasRenderer();

    CanvasRenderer(const CanvasRenderer&) = delete;
    CanvasRenderer& operator=(const CanvasRenderer&) = delete;

    // Ensures offscreen surfaces match widget dimensions and DPI scale factor.
    // Returns true if surfaces were reallocated (full redraw performed).
    bool ensure_size(int logical_width, int logical_height, int scale_factor,
                     const Document& doc, const Viewport& vp, const BackgroundConfig& bg);

    // Full redraw of the backing surface from document strokes and background config.
    void redraw_full(const Document& doc, const Viewport& vp, const BackgroundConfig& bg);

    // Partial redraw of only the specified world bounding rectangle on the backing surface.
    void redraw_world_rect(const Rect& world_rect, const Document& doc,
                           const Viewport& vp, const BackgroundConfig& bg);

    // Drift-free fast pan: shifts backing surface by exact integer pixel delta from
    // rendered_offset_ to vp.offset and repaints only newly exposed edge strips.
    void pan_to(const Document& doc, const Viewport& vp, const BackgroundConfig& bg);

    // Active stroke incremental drawing (O(1) per sample into active_surface_).
    void begin_active_stroke(const Stroke& stroke, const Viewport& vp);
    Rect append_active_stroke_segment(const Stroke& stroke, const Viewport& vp);
    void commit_active_stroke(const Stroke& stroke, const Viewport& vp);
    void clear_active_stroke();

    // Composites backing surface, active stroke overlay, swipe cue, and tool cursor onto target cr.
    void composite_to(cairo_t* cr, const CursorOverlay& cursor) const;

    [[nodiscard]] int logical_width() const { return width_; }
    [[nodiscard]] int logical_height() const { return height_; }

private:
    void destroy_surfaces();
    void render_background_region(cairo_t* cr, const Rect& screen_clip,
                                  const Viewport& vp, const BackgroundConfig& bg) const;
    void render_region_to_backing(const Rect& screen_clip, const Document& doc,
                                  const Viewport& vp, const BackgroundConfig& bg);
    static void draw_stroke_full(cairo_t* cr, const Stroke& stroke, const Viewport& vp, bool force_opaque);
    static void draw_quadratic_segment(cairo_t* cr, const QuadraticSegment& seg,
                                       const Viewport& vp, bool variable_width);
    static void draw_dot(cairo_t* cr, Vec2 world_pos, float width, const Viewport& vp);
    static void set_stroke_color(cairo_t* cr, const ColorRGBA& c, bool force_opaque);

    cairo_surface_t* backing_ = nullptr;
    cairo_surface_t* active_surface_ = nullptr;
    cairo_surface_t* scratch_surface_ = nullptr;

    int width_ = 0;
    int height_ = 0;
    int scale_ = 1;

    // Exact viewport offset currently rasterized into backing_ (prevents fractional pan drift).
    Vec2 rendered_offset_{0.0f, 0.0f};

    bool has_active_stroke_ = false;
    StrokeKind active_kind_ = StrokeKind::Pen;
    float active_alpha_ = 1.0f;
    std::size_t active_rendered_points_ = 0;
};

} // namespace nb
