#pragma once

#include "core/app_state.hpp"
#include "ui/canvas_widget.hpp"
#include "ui/settings_modal.hpp"
#include "ui/toolbar.hpp"

#include <gtk/gtk.h>
#include <memory>

namespace nb {

class MainWindow {
public:
    explicit MainWindow(GtkApplication* app);
    ~MainWindow() = default;

    MainWindow(const MainWindow&) = delete;
    MainWindow& operator=(const MainWindow&) = delete;

    void present();

private:
    static void load_css();
    static gboolean on_key_pressed(GtkEventControllerKey* controller,
                                   guint keyval, guint keycode,
                                   GdkModifierType state, gpointer user_data);
    static void on_key_released(GtkEventControllerKey* controller,
                                guint keyval, guint keycode,
                                GdkModifierType state, gpointer user_data);

    void select_tool(ToolType tool);

    AppState state_;
    GtkWidget* window_ = nullptr;
    std::unique_ptr<CanvasWidget> canvas_;
    std::unique_ptr<Toolbar> toolbar_;
    std::unique_ptr<SettingsModal> settings_modal_;
};

} // namespace nb
