#include "ui/canvas_widget.hpp"

#include <cmath>
#include <cstdint>

namespace nb {

CanvasWidget::CanvasWidget(AppState& state) : state_(state) {
    drawing_area_ = gtk_drawing_area_new();
    gtk_widget_set_hexpand(drawing_area_, TRUE);
    gtk_widget_set_vexpand(drawing_area_, TRUE);
    gtk_widget_set_focusable(drawing_area_, TRUE);

    gtk_drawing_area_set_draw_func(
        GTK_DRAWING_AREA(drawing_area_),
        &CanvasWidget::on_draw,
        this,
        nullptr);

    // 1. Dedicated GtkGestureStylus for X11 XI2 and Wayland zwp_tablet_v2 styluses
    GtkGesture* stylus = gtk_gesture_stylus_new();
    g_signal_connect(stylus, "proximity", G_CALLBACK(&CanvasWidget::on_stylus_proximity), this);
    g_signal_connect(stylus, "down", G_CALLBACK(&CanvasWidget::on_stylus_down), this);
    g_signal_connect(stylus, "motion", G_CALLBACK(&CanvasWidget::on_stylus_motion), this);
    g_signal_connect(stylus, "up", G_CALLBACK(&CanvasWidget::on_stylus_up), this);
    gtk_widget_add_controller(drawing_area_, GTK_EVENT_CONTROLLER(stylus));

    // 2. Legacy controller for raw GDK touch sequences, mouse events, and GDK_PROXIMITY_OUT
    GtkEventController* legacy = gtk_event_controller_legacy_new();
    g_signal_connect(legacy, "event", G_CALLBACK(&CanvasWidget::on_legacy_event), this);
    gtk_widget_add_controller(drawing_area_, legacy);

    sync_state_from_app();
}

void CanvasWidget::sync_state_from_app() {
    router_.set_active_tool(state_.active_tool());
    router_.set_input_mode(state_.input_mode());
    cursor_overlay_.tool = state_.active_tool();
    cursor_overlay_.eraser_radius = state_.eraser_radius();
    cursor_overlay_.pen_color = state_.pen_color();
    update_cursor_appearance();
    gtk_widget_queue_draw(drawing_area_);
}

void CanvasWidget::set_space_pan_held(bool held) {
    if (router_.space_pan_held() == held) {
        return;
    }
    router_.set_space_pan_held(held);
    update_cursor_appearance();
}

void CanvasWidget::update_cursor_appearance() {
    const ToolType effective = router_.space_pan_held() ? ToolType::Hand : state_.active_tool();
    switch (effective) {
        case ToolType::Hand:
            gtk_widget_set_cursor_from_name(drawing_area_, "grab");
            break;
        case ToolType::Eraser:
            gtk_widget_set_cursor_from_name(drawing_area_, "none");
            break;
        case ToolType::Pen:
        case ToolType::Highlighter:
            gtk_widget_set_cursor_from_name(drawing_area_, "crosshair");
            break;
    }
}

void CanvasWidget::on_draw(GtkDrawingArea* area, cairo_t* cr, int width, int height, gpointer user_data) {
    auto* self = static_cast<CanvasWidget*>(user_data);
    const int scale = gtk_widget_get_scale_factor(GTK_WIDGET(area));
    self->renderer_.ensure_size(width, height, scale, self->document_, self->viewport_);
    self->renderer_.composite_to(cr, self->cursor_overlay_);
}

DeviceKind CanvasWidget::stylus_device_kind(GtkGestureStylus* gesture) const {
    GdkDeviceTool* tool = gtk_gesture_stylus_get_device_tool(gesture);
    if (tool != nullptr && gdk_device_tool_get_tool_type(tool) == GDK_DEVICE_TOOL_TYPE_ERASER) {
        return DeviceKind::StylusEraser;
    }
    return DeviceKind::StylusPen;
}

double CanvasWidget::current_time_ms(guint32 event_time) const {
    if (event_time != GDK_CURRENT_TIME) {
        return static_cast<double>(event_time);
    }
    return static_cast<double>(g_get_monotonic_time()) / 1000.0;
}

bool CanvasWidget::surface_to_widget_coords(double sx, double sy, double& wx, double& wy) const {
    GtkNative* native = gtk_widget_get_native(drawing_area_);
    if (!native) {
        wx = sx;
        wy = sy;
        return true;
    }

    double nx = 0.0;
    double ny = 0.0;
    gtk_native_get_surface_transform(native, &nx, &ny);
    const double local_native_x = sx - nx;
    const double local_native_y = sy - ny;

#if GTK_CHECK_VERSION(4, 12, 0)
    graphene_point_t in_pt = GRAPHENE_POINT_INIT(
        static_cast<float>(local_native_x), static_cast<float>(local_native_y));
    graphene_point_t out_pt{};
    if (!gtk_widget_compute_point(GTK_WIDGET(native), drawing_area_, &in_pt, &out_pt)) {
        return false;
    }
    wx = static_cast<double>(out_pt.x);
    wy = static_cast<double>(out_pt.y);
    return true;
#else
    return gtk_widget_translate_coordinates(
               GTK_WIDGET(native), drawing_area_, local_native_x, local_native_y, &wx, &wy) != FALSE;
#endif
}

void CanvasWidget::on_stylus_proximity(GtkGestureStylus* gesture, double x, double y, gpointer user_data) {
    auto* self = static_cast<CanvasWidget*>(user_data);
    InputEvent ev;
    ev.device = self->stylus_device_kind(gesture);
    ev.phase = EventPhase::ProximityIn;
    ev.pointer_id = 1;
    ev.pos = {static_cast<float>(x), static_cast<float>(y)};
    ev.timestamp_ms = self->current_time_ms(
        gtk_event_controller_get_current_event_time(GTK_EVENT_CONTROLLER(gesture)));
    self->dispatch_input_event(ev);
}

void CanvasWidget::on_stylus_down(GtkGestureStylus* gesture, double x, double y, gpointer user_data) {
    auto* self = static_cast<CanvasWidget*>(user_data);
    InputEvent ev;
    ev.device = self->stylus_device_kind(gesture);
    ev.phase = EventPhase::Down;
    ev.pointer_id = 1;
    ev.pos = {static_cast<float>(x), static_cast<float>(y)};
    ev.timestamp_ms = self->current_time_ms(
        gtk_event_controller_get_current_event_time(GTK_EVENT_CONTROLLER(gesture)));

    double pressure = 0.5;
    if (gtk_gesture_stylus_get_axis(gesture, GDK_AXIS_PRESSURE, &pressure)) {
        ev.pressure = static_cast<float>(pressure);
        ev.has_pressure = true;
    }
    double tx = 0.0;
    double ty = 0.0;
    if (gtk_gesture_stylus_get_axis(gesture, GDK_AXIS_XTILT, &tx)) {
        ev.tilt_x = static_cast<float>(tx);
    }
    if (gtk_gesture_stylus_get_axis(gesture, GDK_AXIS_YTILT, &ty)) {
        ev.tilt_y = static_cast<float>(ty);
    }

    self->dispatch_input_event(ev);
}

void CanvasWidget::on_stylus_motion(GtkGestureStylus* gesture, double x, double y, gpointer user_data) {
    auto* self = static_cast<CanvasWidget*>(user_data);
    const DeviceKind dev = self->stylus_device_kind(gesture);

    // Drain high-frequency sub-frame stylus motion backlog for silky handwriting
    GdkTimeCoord* backlog = nullptr;
    guint n_elems = 0;
    if (gtk_gesture_stylus_get_backlog(gesture, &backlog, &n_elems) && backlog != nullptr) {
        for (guint i = 0; i < n_elems; ++i) {
            if ((backlog[i].flags & GDK_AXIS_FLAG_X) && (backlog[i].flags & GDK_AXIS_FLAG_Y)) {
                InputEvent bev;
                bev.device = dev;
                bev.phase = EventPhase::Move;
                bev.pointer_id = 1;
                bev.pos = {
                    static_cast<float>(backlog[i].axes[GDK_AXIS_X]),
                    static_cast<float>(backlog[i].axes[GDK_AXIS_Y])
                };
                if (backlog[i].flags & GDK_AXIS_FLAG_PRESSURE) {
                    bev.pressure = static_cast<float>(backlog[i].axes[GDK_AXIS_PRESSURE]);
                    bev.has_pressure = true;
                }
                bev.timestamp_ms = self->current_time_ms(backlog[i].time);
                self->dispatch_input_event(bev);
            }
        }
        g_free(backlog);
    }

    InputEvent ev;
    ev.device = dev;
    ev.phase = EventPhase::Move;
    ev.pointer_id = 1;
    ev.pos = {static_cast<float>(x), static_cast<float>(y)};
    ev.timestamp_ms = self->current_time_ms(
        gtk_event_controller_get_current_event_time(GTK_EVENT_CONTROLLER(gesture)));

    double pressure = 0.5;
    if (gtk_gesture_stylus_get_axis(gesture, GDK_AXIS_PRESSURE, &pressure)) {
        ev.pressure = static_cast<float>(pressure);
        ev.has_pressure = true;
    }
    self->dispatch_input_event(ev);
}

void CanvasWidget::on_stylus_up(GtkGestureStylus* gesture, double x, double y, gpointer user_data) {
    auto* self = static_cast<CanvasWidget*>(user_data);
    InputEvent ev;
    ev.device = self->stylus_device_kind(gesture);
    ev.phase = EventPhase::Up;
    ev.pointer_id = 1;
    ev.pos = {static_cast<float>(x), static_cast<float>(y)};
    ev.timestamp_ms = self->current_time_ms(
        gtk_event_controller_get_current_event_time(GTK_EVENT_CONTROLLER(gesture)));

    double pressure = 0.5;
    if (gtk_gesture_stylus_get_axis(gesture, GDK_AXIS_PRESSURE, &pressure)) {
        ev.pressure = static_cast<float>(pressure);
        ev.has_pressure = true;
    }
    self->dispatch_input_event(ev);
}

gboolean CanvasWidget::on_legacy_event(GtkEventControllerLegacy* /*controller*/,
                                       GdkEvent* event,
                                       gpointer user_data) {
    auto* self = static_cast<CanvasWidget*>(user_data);
    const GdkEventType type = gdk_event_get_event_type(event);
    GdkDevice* device = gdk_event_get_device(event);
    GdkDeviceTool* tool = gdk_event_get_device_tool(event);
    const GdkInputSource source = device ? gdk_device_get_source(device) : GDK_SOURCE_MOUSE;
    const bool is_stylus_event = (tool != nullptr) ||
                                 (source == GDK_SOURCE_PEN) ||
                                 (source == GDK_SOURCE_ERASER);

    // Handle explicit stylus proximity-out (GtkGestureStylus does not emit a proximity-out signal)
    if (type == GDK_PROXIMITY_OUT && is_stylus_event) {
        InputEvent ev;
        ev.device = (tool && gdk_device_tool_get_tool_type(tool) == GDK_DEVICE_TOOL_TYPE_ERASER)
                        ? DeviceKind::StylusEraser
                        : DeviceKind::StylusPen;
        ev.phase = EventPhase::ProximityOut;
        ev.pointer_id = 1;
        ev.timestamp_ms = self->current_time_ms(gdk_event_get_time(event));
        self->dispatch_input_event(ev);
        return FALSE;
    }

    // Stylus Down/Move/Up/ProximityIn are handled exclusively by GtkGestureStylus
    if (is_stylus_event) {
        return FALSE;
    }

    double sx = 0.0;
    double sy = 0.0;
    double wx = 0.0;
    double wy = 0.0;
    const bool has_pos = gdk_event_get_position(event, &sx, &sy) != FALSE;
    if (has_pos) {
        if (!self->surface_to_widget_coords(sx, sy, wx, wy)) {
            return FALSE;
        }
    }

    // Touch events (X11 XI2 & Wayland wl_touch)
    if (type == GDK_TOUCH_BEGIN || type == GDK_TOUCH_UPDATE ||
        type == GDK_TOUCH_END || type == GDK_TOUCH_CANCEL) {
        InputEvent ev;
        ev.device = DeviceKind::Touch;
        ev.pointer_id = static_cast<uint64_t>(
            reinterpret_cast<std::uintptr_t>(gdk_event_get_event_sequence(event)));
        ev.pos = {static_cast<float>(wx), static_cast<float>(wy)};
        ev.timestamp_ms = self->current_time_ms(gdk_event_get_time(event));

        if (type == GDK_TOUCH_BEGIN) {
            ev.phase = EventPhase::Down;
        } else if (type == GDK_TOUCH_UPDATE) {
            ev.phase = EventPhase::Move;
        } else if (type == GDK_TOUCH_END) {
            ev.phase = EventPhase::Up;
        } else {
            ev.phase = EventPhase::Cancel;
        }

        self->dispatch_input_event(ev);
        return TRUE;
    }

    // Ignore touch-emulated pointer events so touchscreens never double-fire as mouse strokes
    if (gdk_event_get_pointer_emulated(event)) {
        return FALSE;
    }

    // Mouse / Touchpad events
    if (type == GDK_BUTTON_PRESS) {
        const guint button = gdk_button_event_get_button(event);
        if (button == GDK_BUTTON_MIDDLE) {
            self->middle_mouse_panning_ = true;
            self->middle_pan_last_ = {static_cast<float>(wx), static_cast<float>(wy)};
            gtk_widget_set_cursor_from_name(self->drawing_area_, "grabbing");
            return TRUE;
        }
        if (button == GDK_BUTTON_PRIMARY) {
            self->mouse_primary_down_ = true;
            InputEvent ev;
            ev.device = DeviceKind::Mouse;
            ev.phase = EventPhase::Down;
            ev.pointer_id = 0;
            ev.pos = {static_cast<float>(wx), static_cast<float>(wy)};
            ev.timestamp_ms = self->current_time_ms(gdk_event_get_time(event));
            self->dispatch_input_event(ev);
            return TRUE;
        }
    } else if (type == GDK_BUTTON_RELEASE) {
        const guint button = gdk_button_event_get_button(event);
        if (button == GDK_BUTTON_MIDDLE && self->middle_mouse_panning_) {
            self->middle_mouse_panning_ = false;
            self->update_cursor_appearance();
            return TRUE;
        }
        if (button == GDK_BUTTON_PRIMARY && self->mouse_primary_down_) {
            self->mouse_primary_down_ = false;
            InputEvent ev;
            ev.device = DeviceKind::Mouse;
            ev.phase = EventPhase::Up;
            ev.pointer_id = 0;
            ev.pos = {static_cast<float>(wx), static_cast<float>(wy)};
            ev.timestamp_ms = self->current_time_ms(gdk_event_get_time(event));
            self->dispatch_input_event(ev);
            return TRUE;
        }
    } else if (type == GDK_MOTION_NOTIFY) {
        if (self->middle_mouse_panning_) {
            const Vec2 pos{static_cast<float>(wx), static_cast<float>(wy)};
            const Vec2 delta = pos - self->middle_pan_last_;
            self->middle_pan_last_ = pos;
            self->viewport_.pan_by_screen_delta(delta);
            self->renderer_.pan_shift(delta, self->document_, self->viewport_);
            gtk_widget_queue_draw(self->drawing_area_);
            return TRUE;
        }

        InputEvent ev;
        ev.device = DeviceKind::Mouse;
        ev.phase = EventPhase::Move;
        ev.pointer_id = 0;
        ev.pos = {static_cast<float>(wx), static_cast<float>(wy)};
        ev.timestamp_ms = self->current_time_ms(gdk_event_get_time(event));
        self->dispatch_input_event(ev);
        return self->mouse_primary_down_ ? TRUE : FALSE;
    } else if (type == GDK_LEAVE_NOTIFY) {
        InputEvent ev;
        ev.device = DeviceKind::Mouse;
        ev.phase = EventPhase::ProximityOut;
        ev.pointer_id = 0;
        ev.timestamp_ms = self->current_time_ms(gdk_event_get_time(event));
        self->dispatch_input_event(ev);
    }

    return FALSE;
}

void CanvasWidget::dispatch_input_event(const InputEvent& ev) {
    const auto actions = router_.process_event(ev);
    for (const auto& action : actions) {
        apply_action(action, ev.device);
    }
}

void CanvasWidget::apply_action(const RouterAction& action, DeviceKind source_device) {
    switch (action.type) {
        case RouterActionType::None:
            break;

        case RouterActionType::BeginStroke: {
            const Vec2 world_pos = viewport_.screen_to_world(action.screen_pos);
            cursor_overlay_.visible = (action.effective_tool == ToolType::Eraser);
            cursor_overlay_.screen_pos = action.screen_pos;
            cursor_overlay_.tool = action.effective_tool;
            cursor_overlay_.eraser_radius = state_.eraser_radius();

            if (action.effective_tool == ToolType::Eraser) {
                erasing_ = true;
                active_stroke_.reset();
                last_eraser_world_ = world_pos;
                const EraseResult res = document_.erase_along_segment(
                    world_pos, world_pos, state_.eraser_radius());
                if (res.modified) {
                    renderer_.redraw_world_rect(res.dirty_world_bounds, document_, viewport_);
                }
                gtk_widget_queue_draw(drawing_area_);
                break;
            }

            erasing_ = false;
            Stroke stroke;
            if (action.effective_tool == ToolType::Highlighter) {
                stroke.kind = StrokeKind::Highlighter;
                stroke.color = state_.highlighter_color();
                stroke.base_width = state_.highlighter_width();
                stroke.pressure_sensitive = false;
            } else {
                stroke.kind = StrokeKind::Pen;
                stroke.color = state_.pen_color();
                stroke.base_width = state_.pen_width();
                stroke.pressure_sensitive = action.pressure_sensitive;
            }

            smoother_.reset();
            if (auto pt = smoother_.add_sample({world_pos.x, world_pos.y, action.pressure})) {
                stroke.append_point(*pt);
            }
            active_stroke_ = std::move(stroke);
            renderer_.begin_active_stroke(*active_stroke_, viewport_);
            gtk_widget_queue_draw(drawing_area_);
            break;
        }

        case RouterActionType::ContinueStroke: {
            const Vec2 world_pos = viewport_.screen_to_world(action.screen_pos);
            if (erasing_) {
                cursor_overlay_.visible = true;
                cursor_overlay_.screen_pos = action.screen_pos;
                cursor_overlay_.tool = ToolType::Eraser;
                cursor_overlay_.eraser_radius = state_.eraser_radius();

                const EraseResult res = document_.erase_along_segment(
                    last_eraser_world_, world_pos, state_.eraser_radius());
                last_eraser_world_ = world_pos;
                if (res.modified) {
                    renderer_.redraw_world_rect(res.dirty_world_bounds, document_, viewport_);
                }
                gtk_widget_queue_draw(drawing_area_);
                break;
            }

            if (active_stroke_.has_value()) {
                if (auto pt = smoother_.add_sample({world_pos.x, world_pos.y, action.pressure})) {
                    active_stroke_->append_point(*pt);
                    (void)renderer_.append_active_stroke_segment(*active_stroke_, viewport_);
                    gtk_widget_queue_draw(drawing_area_);
                }
            }
            break;
        }

        case RouterActionType::EndStroke: {
            if (erasing_) {
                erasing_ = false;
                gtk_widget_queue_draw(drawing_area_);
                break;
            }

            if (active_stroke_.has_value()) {
                const Vec2 world_pos = viewport_.screen_to_world(action.screen_pos);
                if (auto pt = smoother_.finish({world_pos.x, world_pos.y, action.pressure})) {
                    active_stroke_->append_point(*pt);
                    (void)renderer_.append_active_stroke_segment(*active_stroke_, viewport_);
                }
                renderer_.commit_active_stroke(*active_stroke_, viewport_);
                const uint64_t committed_id = document_.add_stroke(std::move(*active_stroke_));
                active_stroke_.reset();

                if (source_device == DeviceKind::Touch) {
                    last_committed_touch_stroke_id_ = committed_id;
                } else {
                    last_committed_touch_stroke_id_ = 0;
                }
                gtk_widget_queue_draw(drawing_area_);
            }
            break;
        }

        case RouterActionType::CancelAndRollbackStroke: {
            if (action.rollback_last_committed) {
                if (last_committed_touch_stroke_id_ != 0) {
                    if (const Stroke* s = document_.find_stroke(last_committed_touch_stroke_id_)) {
                        const Rect dirty = s->bounds;
                        document_.remove_stroke_by_id(last_committed_touch_stroke_id_);
                        renderer_.redraw_world_rect(dirty, document_, viewport_);
                    }
                    last_committed_touch_stroke_id_ = 0;
                    gtk_widget_queue_draw(drawing_area_);
                }
            } else {
                erasing_ = false;
                active_stroke_.reset();
                renderer_.clear_active_stroke();
                gtk_widget_queue_draw(drawing_area_);
            }
            break;
        }

        case RouterActionType::BeginPan:
            cursor_overlay_.visible = false;
            gtk_widget_set_cursor_from_name(drawing_area_, "grabbing");
            break;

        case RouterActionType::UpdatePan:
            viewport_.pan_by_screen_delta(action.screen_delta);
            renderer_.pan_shift(action.screen_delta, document_, viewport_);
            gtk_widget_queue_draw(drawing_area_);
            break;

        case RouterActionType::EndPan:
            update_cursor_appearance();
            break;

        case RouterActionType::CursorHover: {
            const bool should_show = action.hover_visible &&
                                     (action.effective_tool == ToolType::Eraser ||
                                      action.effective_tool == ToolType::Pen);
            const bool changed = (cursor_overlay_.visible != should_show) ||
                                 (should_show &&
                                  cursor_overlay_.screen_pos.distance_sq_to(action.screen_pos) > 0.25f);
            cursor_overlay_.visible = should_show;
            cursor_overlay_.screen_pos = action.screen_pos;
            cursor_overlay_.tool = action.effective_tool;
            cursor_overlay_.eraser_radius = state_.eraser_radius();
            cursor_overlay_.pen_color = state_.pen_color();
            if (changed) {
                gtk_widget_queue_draw(drawing_area_);
            }
            break;
        }
    }
}

} // namespace nb
