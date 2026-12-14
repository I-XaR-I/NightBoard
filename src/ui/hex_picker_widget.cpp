#include "ui/hex_picker_widget.hpp"

#include "render/icon_renderer.hpp"

namespace nb {

namespace {
constexpr float kHexPadding = 6.0f;
} // namespace

HexPickerWidget::HexPickerWidget(const HexLayout& layout,
                                 int width,
                                 int height,
                                 std::function<ColorRGBA()> get_selected_color,
                                 std::function<void(ColorRGBA)> on_color_selected)
    : layout_(layout),
      get_selected_color_(std::move(get_selected_color)),
      on_color_selected_(std::move(on_color_selected)) {
    drawing_area_ = gtk_drawing_area_new();
    gtk_drawing_area_set_content_width(GTK_DRAWING_AREA(drawing_area_), width);
    gtk_drawing_area_set_content_height(GTK_DRAWING_AREA(drawing_area_), height);
    gtk_widget_set_cursor_from_name(drawing_area_, "pointer");

    gtk_drawing_area_set_draw_func(
        GTK_DRAWING_AREA(drawing_area_), &HexPickerWidget::on_draw, this, nullptr);

    GtkEventController* motion = gtk_event_controller_motion_new();
    g_signal_connect(motion, "motion", G_CALLBACK(&HexPickerWidget::on_motion), this);
    g_signal_connect(motion, "leave", G_CALLBACK(&HexPickerWidget::on_leave), this);
    gtk_widget_add_controller(drawing_area_, motion);

    GtkGesture* click = gtk_gesture_click_new();
    g_signal_connect(click, "pressed", G_CALLBACK(&HexPickerWidget::on_pressed), this);
    gtk_widget_add_controller(drawing_area_, GTK_EVENT_CONTROLLER(click));
}

void HexPickerWidget::queue_draw() {
    if (drawing_area_) {
        gtk_widget_queue_draw(drawing_area_);
    }
}

void HexPickerWidget::on_draw(GtkDrawingArea* /*area*/, cairo_t* cr, int w, int h, gpointer user_data) {
    auto* self = static_cast<HexPickerWidget*>(user_data);
    const ColorRGBA selected = self->get_selected_color_ ? self->get_selected_color_() : ColorRGBA{};
    draw_hex_color_picker(
        cr, self->layout_, static_cast<double>(w), static_cast<double>(h),
        selected, self->hover_index_, static_cast<double>(kHexPadding));
}

void HexPickerWidget::on_motion(GtkEventControllerMotion* /*ctrl*/, double x, double y, gpointer user_data) {
    auto* self = static_cast<HexPickerWidget*>(user_data);
    const float w = static_cast<float>(gtk_widget_get_width(self->drawing_area_));
    const float h = static_cast<float>(gtk_widget_get_height(self->drawing_area_));
    const auto hit = hit_test_hex_layout(
        self->layout_, w, h, {static_cast<float>(x), static_cast<float>(y)}, kHexPadding);
    if (hit != self->hover_index_) {
        self->hover_index_ = hit;
        gtk_widget_queue_draw(self->drawing_area_);
    }
}

void HexPickerWidget::on_leave(GtkEventControllerMotion* /*ctrl*/, gpointer user_data) {
    auto* self = static_cast<HexPickerWidget*>(user_data);
    if (self->hover_index_.has_value()) {
        self->hover_index_.reset();
        gtk_widget_queue_draw(self->drawing_area_);
    }
}

void HexPickerWidget::on_pressed(GtkGestureClick* /*gesture*/, int /*n_press*/,
                                 double x, double y, gpointer user_data) {
    auto* self = static_cast<HexPickerWidget*>(user_data);
    const float w = static_cast<float>(gtk_widget_get_width(self->drawing_area_));
    const float h = static_cast<float>(gtk_widget_get_height(self->drawing_area_));
    const auto hit = hit_test_hex_layout(
        self->layout_, w, h, {static_cast<float>(x), static_cast<float>(y)}, kHexPadding);
    if (hit.has_value() && *hit < self->layout_.tiles.size()) {
        if (self->on_color_selected_) {
            self->on_color_selected_(self->layout_.tiles[*hit].color);
        }
        gtk_widget_queue_draw(self->drawing_area_);
    }
}

} // namespace nb
