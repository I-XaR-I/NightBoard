#pragma once

#include "core/app_state.hpp"
#include "render/icon_renderer.hpp"
#include "ui/hex_picker_widget.hpp"

#include <gtk/gtk.h>
#include <functional>
#include <memory>

namespace nb {

// Minimal floating dark pill tool dock with strictly geometric Cairo vector icons,
// hexagonal tile color picker, sleek GtkScale size sliders, Eraser Swipe-to-Clear
// toggle, palm-rejection mode button, and floating Settings trigger.
class Toolbar {
public:
    Toolbar(AppState& state,
            std::function<void()> on_state_changed,
            std::function<void()> on_settings_clicked);
    ~Toolbar() = default;

    Toolbar(const Toolbar&) = delete;
    Toolbar& operator=(const Toolbar&) = delete;

    [[nodiscard]] GtkWidget* widget() const { return container_; }

    // Synchronizes visual highlights when state changes externally (e.g. shortcuts, auto-disarm).
    void refresh();

private:
    static void on_popover_show_cb(GtkWidget* popover, gpointer user_data);
    static void on_palm_btn_clicked_cb(GtkButton* button, gpointer user_data);
    static void on_settings_btn_clicked_cb(GtkButton* button, gpointer user_data);
    static void on_tool_btn_clicked_cb(GtkButton* button, gpointer user_data);
    static void on_size_slider_changed_cb(GtkRange* range, gpointer user_data);
    static gboolean on_swipe_switch_state_cb(GtkSwitch* sw, gboolean state, gpointer user_data);
    static void draw_size_preview_cb(GtkDrawingArea* area, cairo_t* cr, int w, int h, gpointer user_data);
    static void draw_settings_icon_cb(GtkDrawingArea* area, cairo_t* cr, int w, int h, gpointer user_data);
    static void draw_swipe_icon_cb(GtkDrawingArea* area, cairo_t* cr, int w, int h, gpointer user_data);

    GtkWidget* create_tool_button(ToolType tool, IconKind icon, const char* tooltip);
    void rebuild_popover_contents();
    void update_size_readout_label();
    void on_tool_clicked(ToolType tool);
    void on_palm_mode_clicked();

    AppState& state_;
    std::function<void()> on_state_changed_;
    std::function<void()> on_settings_clicked_;

    GtkWidget* container_ = nullptr;
    GtkWidget* pen_btn_ = nullptr;
    GtkWidget* highlighter_btn_ = nullptr;
    GtkWidget* eraser_btn_ = nullptr;
    GtkWidget* hand_btn_ = nullptr;

    GtkWidget* options_menu_btn_ = nullptr;
    GtkWidget* swatch_indicator_area_ = nullptr;
    GtkWidget* popover_ = nullptr;
    GtkWidget* popover_box_ = nullptr;

    // Active popover live controls (rebuilt per active tool)
    std::unique_ptr<HexPickerWidget> hex_picker_;
    GtkWidget* size_readout_label_ = nullptr;
    GtkWidget* size_preview_area_ = nullptr;
    GtkWidget* swipe_switch_ = nullptr;

    GtkWidget* palm_btn_ = nullptr;
    GtkWidget* palm_icon_area_ = nullptr;

    GtkWidget* settings_btn_ = nullptr;
    GtkWidget* settings_icon_area_ = nullptr;

    bool updating_ui_ = false;
};

} // namespace nb
