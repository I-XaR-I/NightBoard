#pragma once

#include "core/app_state.hpp"
#include "ui/hex_picker_widget.hpp"

#include <gtk/gtk.h>
#include <array>
#include <functional>
#include <memory>

namespace nb {

// Distraction-free floating Settings modal hosted inside MainWindow's GtkOverlay.
// Initial category: Background (Plain, Dot Matrix, Infinite Ruled) with independent
// custom 2-color themes per style.
class SettingsModal {
public:
    SettingsModal(AppState& state, std::function<void()> on_background_changed);
    ~SettingsModal() = default;

    SettingsModal(const SettingsModal&) = delete;
    SettingsModal& operator=(const SettingsModal&) = delete;

    [[nodiscard]] GtkWidget* widget() const { return backdrop_; }
    [[nodiscard]] bool is_open() const;

    void open();
    void close();
    void toggle();
    void refresh();

private:
    struct StyleCardBinding {
        SettingsModal* modal = nullptr;
        BackgroundStyle style = BackgroundStyle::Plain;
    };

    static void on_backdrop_pressed(GtkGestureClick* gesture, int n_press,
                                    double x, double y, gpointer user_data);
    static void on_close_clicked(GtkButton* btn, gpointer user_data);
    static void on_style_card_clicked(GtkButton* btn, gpointer user_data);
    static void on_reset_clicked(GtkButton* btn, gpointer user_data);

    static void draw_close_icon_cb(GtkDrawingArea* area, cairo_t* cr, int w, int h, gpointer user_data);
    static void draw_style_preview_cb(GtkDrawingArea* area, cairo_t* cr, int w, int h, gpointer user_data);
    static void draw_primary_swatch_cb(GtkDrawingArea* area, cairo_t* cr, int w, int h, gpointer user_data);
    static void draw_secondary_swatch_cb(GtkDrawingArea* area, cairo_t* cr, int w, int h, gpointer user_data);

    GtkWidget* create_style_card(BackgroundStyle style, int index);
    GtkWidget* create_color_button(bool is_primary);

    AppState& state_;
    std::function<void()> on_background_changed_;

    GtkWidget* backdrop_ = nullptr;
    GtkWidget* card_ = nullptr;

    std::array<StyleCardBinding, 3> style_bindings_{};
    std::array<GtkWidget*, 3> style_buttons_{nullptr, nullptr, nullptr};
    std::array<GtkWidget*, 3> style_previews_{nullptr, nullptr, nullptr};

    GtkWidget* primary_swatch_area_ = nullptr;
    GtkWidget* primary_hex_label_ = nullptr;
    GtkWidget* primary_popover_ = nullptr;
    std::unique_ptr<HexPickerWidget> primary_picker_;

    GtkWidget* secondary_title_label_ = nullptr;
    GtkWidget* secondary_swatch_area_ = nullptr;
    GtkWidget* secondary_hex_label_ = nullptr;
    GtkWidget* secondary_popover_ = nullptr;
    std::unique_ptr<HexPickerWidget> secondary_picker_;
};

} // namespace nb
