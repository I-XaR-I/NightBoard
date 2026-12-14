#pragma once

#include "core/app_state.hpp"
#include "core/document.hpp"
#include "core/input_router.hpp"
#include "core/stroke.hpp"
#include "core/viewport.hpp"
#include "render/canvas_renderer.hpp"

#include <gtk/gtk.h>
#include <cstdint>
#include <functional>
#include <optional>

namespace nb {

// Thin GTK 4 canvas adapter hosting GtkDrawingArea, GtkGestureStylus (with
// get_backlog() high-frequency sampling), and GtkEventControllerLegacy for
// X11/Wayland touch & mouse input.
class CanvasWidget {
public:
    CanvasWidget(AppState& state, std::function<void()> on_state_changed = {});
    ~CanvasWidget() = default;

    CanvasWidget(const CanvasWidget&) = delete;
    CanvasWidget& operator=(const CanvasWidget&) = delete;

    [[nodiscard]] GtkWidget* widget() const { return drawing_area_; }

    void sync_state_from_app();
    void redraw_background();
    void set_space_pan_held(bool held);
    void cancel_swipe_clear();

private:
    static void on_draw(GtkDrawingArea* area, cairo_t* cr, int width, int height, gpointer user_data);

    // GtkGestureStylus callbacks
    static void on_stylus_proximity(GtkGestureStylus* gesture, double x, double y, gpointer user_data);
    static void on_stylus_down(GtkGestureStylus* gesture, double x, double y, gpointer user_data);
    static void on_stylus_motion(GtkGestureStylus* gesture, double x, double y, gpointer user_data);
    static void on_stylus_up(GtkGestureStylus* gesture, double x, double y, gpointer user_data);
    static void on_stylus_cancel(GtkGesture* gesture, GdkEventSequence* sequence, gpointer user_data);

    // GtkEventControllerLegacy callback for Touch, Mouse, and ProximityOut
    static gboolean on_legacy_event(GtkEventControllerLegacy* controller, GdkEvent* event, gpointer user_data);

    void dispatch_input_event(const InputEvent& ev);
    void apply_action(const RouterAction& action, DeviceKind source_device);
    void update_cursor_appearance();

    [[nodiscard]] BackgroundConfig current_background() const;
    [[nodiscard]] DeviceKind stylus_device_kind(GtkGestureStylus* gesture) const;
    [[nodiscard]] bool surface_to_widget_coords(double sx, double sy, double& wx, double& wy) const;
    [[nodiscard]] double current_time_ms(guint32 event_time) const;

    AppState& state_;
    std::function<void()> on_state_changed_;
    Document document_;
    Viewport viewport_;
    InputRouter router_;
    CanvasRenderer renderer_;
    StrokeSmoother smoother_;

    GtkWidget* drawing_area_ = nullptr;

    // Active stroke / eraser state
    std::optional<Stroke> active_stroke_;
    bool erasing_ = false;
    Vec2 last_eraser_world_{};
    uint64_t last_committed_touch_stroke_id_ = 0;

    // Swipe-to-Clear gesture state
    bool swipe_clearing_ = false;
    Vec2 swipe_start_screen_{};

    // Middle-mouse convenience pan
    bool middle_mouse_panning_ = false;
    Vec2 middle_pan_last_{};

    // Mouse button 1 tracking
    bool mouse_primary_down_ = false;

    // Hover & swipe-clear overlay
    CursorOverlay cursor_overlay_{};
};

} // namespace nb
