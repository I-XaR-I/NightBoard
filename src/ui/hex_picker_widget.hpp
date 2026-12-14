#pragma once

#include "core/hex_palette.hpp"
#include "core/types.hpp"

#include <gtk/gtk.h>
#include <cstddef>
#include <functional>
#include <optional>

namespace nb {

// Interactive Cairo hexagonal honeycomb color picker widget (GTK 4.6 compatible).
class HexPickerWidget {
public:
    HexPickerWidget(const HexLayout& layout,
                    int width,
                    int height,
                    std::function<ColorRGBA()> get_selected_color,
                    std::function<void(ColorRGBA)> on_color_selected);
    ~HexPickerWidget() = default;

    HexPickerWidget(const HexPickerWidget&) = delete;
    HexPickerWidget& operator=(const HexPickerWidget&) = delete;

    [[nodiscard]] GtkWidget* widget() const { return drawing_area_; }
    void queue_draw();

private:
    static void on_draw(GtkDrawingArea* area, cairo_t* cr, int w, int h, gpointer user_data);
    static void on_motion(GtkEventControllerMotion* ctrl, double x, double y, gpointer user_data);
    static void on_leave(GtkEventControllerMotion* ctrl, gpointer user_data);
    static void on_pressed(GtkGestureClick* gesture, int n_press, double x, double y, gpointer user_data);

    const HexLayout& layout_;
    std::function<ColorRGBA()> get_selected_color_;
    std::function<void(ColorRGBA)> on_color_selected_;

    GtkWidget* drawing_area_ = nullptr;
    std::optional<std::size_t> hover_index_;
};

} // namespace nb
