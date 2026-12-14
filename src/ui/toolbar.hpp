#pragma once

#include "core/app_state.hpp"
#include "render/icon_renderer.hpp"

#include <gtk/gtk.h>
#include <functional>

namespace nb {

// Minimal floating dark pill toolbar with strictly geometric Cairo vector icons,
// inline color/size popover, and a palm-rejection mode cycle button.
class Toolbar {
public:
    Toolbar(AppState& state, std::function<void()> on_state_changed);
    ~Toolbar() = default;

    Toolbar(const Toolbar&) = delete;
    Toolbar& operator=(const Toolbar&) = delete;

    [[nodiscard]] GtkWidget* widget() const { return container_; }

    // Synchronizes visual highlights when state changes externally (e.g. keyboard shortcuts).
    void refresh();

private:
    static void on_popover_show_cb(GtkWidget* popover, gpointer user_data);
    static void on_palm_btn_clicked_cb(GtkButton* button, gpointer user_data);
    static void on_tool_btn_clicked_cb(GtkButton* button, gpointer user_data);
    static void on_swatch_btn_clicked_cb(GtkButton* button, gpointer user_data);
    static void on_size_btn_clicked_cb(GtkButton* button, gpointer user_data);

    GtkWidget* create_tool_button(ToolType tool, IconKind icon, const char* tooltip);
    void rebuild_popover_contents();
    void on_tool_clicked(ToolType tool);
    void on_palm_mode_clicked();

    AppState& state_;
    std::function<void()> on_state_changed_;

    GtkWidget* container_ = nullptr;
    GtkWidget* pen_btn_ = nullptr;
    GtkWidget* highlighter_btn_ = nullptr;
    GtkWidget* eraser_btn_ = nullptr;
    GtkWidget* hand_btn_ = nullptr;

    GtkWidget* options_menu_btn_ = nullptr;
    GtkWidget* swatch_indicator_area_ = nullptr;
    GtkWidget* popover_ = nullptr;
    GtkWidget* popover_box_ = nullptr;

    GtkWidget* palm_btn_ = nullptr;
    GtkWidget* palm_icon_area_ = nullptr;

    bool updating_ui_ = false;
};

} // namespace nb
