#include "ui/main_window.hpp"

#include <gdk/gdkkeysyms.h>
#include <filesystem>
#include <string>

namespace nb {

namespace {

constexpr const char* kFallbackCss = R"CSS(
window.nightboard-window { background-color: #161A1E; }
.nb-toolbar {
    background-color: rgba(26, 31, 38, 0.94);
    border: 1px solid rgba(255, 255, 255, 0.10);
    border-radius: 14px;
    padding: 6px 8px;
}
.nb-tool-btn, .nb-icon-btn {
    background-color: transparent;
    background-image: none;
    border: 1px solid transparent;
    border-radius: 10px;
    min-width: 40px;
    min-height: 40px;
    padding: 4px;
    box-shadow: none;
}
.nb-tool-btn:hover, .nb-icon-btn:hover { background-color: rgba(255, 255, 255, 0.08); }
.nb-tool-btn.active {
    background-color: rgba(255, 255, 255, 0.15);
    border-color: rgba(255, 255, 255, 0.22);
}
.nb-toolbar-sep {
    background-color: rgba(255, 255, 255, 0.12);
    min-width: 1px;
    margin: 7px 4px;
}
popover.nb-popover > contents {
    background-color: #1E242C;
    border: 1px solid rgba(255, 255, 255, 0.12);
    border-radius: 12px;
    padding: 10px 12px;
    box-shadow: none;
}
.nb-popover-section-label {
    color: rgba(235, 240, 246, 0.62);
    font-size: 11px;
    font-weight: 600;
}
.nb-swatch-btn, .nb-size-btn {
    background-color: transparent;
    background-image: none;
    border: 1px solid transparent;
    border-radius: 8px;
    min-width: 34px;
    min-height: 34px;
    padding: 2px;
    box-shadow: none;
}
.nb-size-btn.selected {
    background-color: rgba(255, 255, 255, 0.14);
    border-color: rgba(255, 255, 255, 0.22);
}
)CSS";

std::string find_css_path() {
    namespace fs = std::filesystem;
    const std::string candidates[] = {
        "style.css",
        "src/ui/style.css",
#ifdef NIGHTBOARD_INSTALL_DATA_DIR
        std::string(NIGHTBOARD_INSTALL_DATA_DIR) + "/style.css",
#endif
        "/usr/share/nightboard/style.css",
#ifdef NIGHTBOARD_SOURCE_DIR
        std::string(NIGHTBOARD_SOURCE_DIR) + "/src/ui/style.css",
#endif
    };
    for (const auto& path : candidates) {
        std::error_code ec;
        if (fs::is_regular_file(path, ec)) {
            return path;
        }
    }
    return {};
}

} // namespace

MainWindow::MainWindow(GtkApplication* app) {
    load_css();
    gtk_window_set_default_icon_name("nightboard");

    window_ = gtk_application_window_new(app);
    gtk_window_set_title(GTK_WINDOW(window_), "NightBoard");
    gtk_window_set_default_size(GTK_WINDOW(window_), 1280, 800);
    gtk_widget_add_css_class(window_, "nightboard-window");

    GtkWidget* overlay = gtk_overlay_new();
    canvas_ = std::make_unique<CanvasWidget>(state_);
    toolbar_ = std::make_unique<Toolbar>(state_, [this]() {
        canvas_->sync_state_from_app();
    });

    gtk_overlay_set_child(GTK_OVERLAY(overlay), canvas_->widget());
    gtk_overlay_add_overlay(GTK_OVERLAY(overlay), toolbar_->widget());
    gtk_window_set_child(GTK_WINDOW(window_), overlay);

    GtkEventController* key_ctrl = gtk_event_controller_key_new();
    g_signal_connect(key_ctrl, "key-pressed", G_CALLBACK(&MainWindow::on_key_pressed), this);
    g_signal_connect(key_ctrl, "key-released", G_CALLBACK(&MainWindow::on_key_released), this);
    gtk_widget_add_controller(window_, key_ctrl);
}

void MainWindow::present() {
    gtk_window_present(GTK_WINDOW(window_));
}

void MainWindow::load_css() {
    GtkCssProvider* provider = gtk_css_provider_new();
    const std::string css_path = find_css_path();
    if (!css_path.empty()) {
        gtk_css_provider_load_from_path(provider, css_path.c_str());
    } else {
#if GTK_CHECK_VERSION(4, 12, 0)
        gtk_css_provider_load_from_string(provider, kFallbackCss);
#else
        gtk_css_provider_load_from_data(provider, kFallbackCss, -1);
#endif
    }

    GdkDisplay* display = gdk_display_get_default();
    if (display != nullptr) {
        gtk_style_context_add_provider_for_display(
            display,
            GTK_STYLE_PROVIDER(provider),
            GTK_STYLE_PROVIDER_PRIORITY_APPLICATION);
    }
    g_object_unref(provider);
}

void MainWindow::select_tool(ToolType tool) {
    state_.set_active_tool(tool);
    toolbar_->refresh();
    canvas_->sync_state_from_app();
}

gboolean MainWindow::on_key_pressed(GtkEventControllerKey* /*controller*/,
                                    guint keyval, guint /*keycode*/,
                                    GdkModifierType state, gpointer user_data) {
    auto* self = static_cast<MainWindow*>(user_data);

    if ((state & GDK_CONTROL_MASK) && (keyval == GDK_KEY_q || keyval == GDK_KEY_Q)) {
        gtk_window_close(GTK_WINDOW(self->window_));
        return TRUE;
    }

    switch (keyval) {
        case GDK_KEY_1:
            self->select_tool(ToolType::Pen);
            return TRUE;
        case GDK_KEY_2:
            self->select_tool(ToolType::Highlighter);
            return TRUE;
        case GDK_KEY_3:
            self->select_tool(ToolType::Eraser);
            return TRUE;
        case GDK_KEY_4:
            self->select_tool(ToolType::Hand);
            return TRUE;
        case GDK_KEY_space:
            self->canvas_->set_space_pan_held(true);
            return TRUE;
        case GDK_KEY_F11:
            if (gtk_window_is_fullscreen(GTK_WINDOW(self->window_))) {
                gtk_window_unfullscreen(GTK_WINDOW(self->window_));
            } else {
                gtk_window_fullscreen(GTK_WINDOW(self->window_));
            }
            return TRUE;
        default:
            return FALSE;
    }
}

void MainWindow::on_key_released(GtkEventControllerKey* /*controller*/,
                                 guint keyval, guint /*keycode*/,
                                 GdkModifierType /*state*/, gpointer user_data) {
    auto* self = static_cast<MainWindow*>(user_data);
    if (keyval == GDK_KEY_space) {
        self->canvas_->set_space_pan_held(false);
    }
}

} // namespace nb
