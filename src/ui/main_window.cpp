#include "ui/main_window.hpp"

#include <gdk/gdkkeysyms.h>
#include <filesystem>
#include <string>

namespace nb {

namespace {

constexpr const char* kFallbackCss = R"CSS(
window.nightboard-window { background-color: #161A1E; }
.nb-toolbar {
    background-color: rgba(24, 29, 36, 0.94);
    border: 1px solid rgba(255, 255, 255, 0.10);
    border-radius: 15px;
    padding: 6px 9px;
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
    background-color: rgba(255, 255, 255, 0.14);
    border-color: rgba(255, 255, 255, 0.20);
}
.nb-toolbar-sep {
    background-color: rgba(255, 255, 255, 0.11);
    min-width: 1px;
    margin: 7px 4px;
}
popover.nb-popover > contents {
    background-color: #1B2129;
    border: 1px solid rgba(255, 255, 255, 0.11);
    border-radius: 14px;
    padding: 14px 16px;
    box-shadow: 0 12px 32px rgba(0, 0, 0, 0.42);
}
.nb-popover-section-label {
    color: rgba(226, 232, 240, 0.56);
    font-size: 10.5px;
    font-weight: 700;
    letter-spacing: 0.9px;
}
.nb-popover-value-label {
    color: rgba(241, 245, 249, 0.88);
    font-size: 11px;
    font-weight: 600;
    font-family: monospace;
}
.nb-popover-sep {
    background-color: rgba(255, 255, 255, 0.09);
    min-height: 1px;
    margin-top: 2px;
    margin-bottom: 2px;
}
scale.nb-size-scale trough {
    background-color: rgba(255, 255, 255, 0.12);
    border-radius: 4px;
    min-height: 4px;
}
scale.nb-size-scale highlight {
    background-color: #5BC0EB;
    border-radius: 4px;
    min-height: 4px;
}
scale.nb-size-scale slider {
    background-color: #F2F4F8;
    border: 2px solid #1B2129;
    border-radius: 999px;
    min-width: 16px;
    min-height: 16px;
    margin: -6px 0;
    box-shadow: none;
}
.nb-toggle-title {
    color: #F1F5F9;
    font-size: 12.5px;
    font-weight: 600;
}
.nb-toggle-hint {
    color: rgba(203, 213, 225, 0.58);
    font-size: 11px;
}
switch.nb-switch {
    background-color: rgba(255, 255, 255, 0.14);
    border: 1px solid rgba(255, 255, 255, 0.10);
    border-radius: 999px;
    min-width: 42px;
    min-height: 24px;
}
switch.nb-switch:checked {
    background-color: #EE6C4D;
    border-color: rgba(238, 108, 77, 0.85);
}
switch.nb-switch slider {
    background-color: #F8FAFC;
    border-radius: 999px;
    min-width: 18px;
    min-height: 18px;
    margin: 2px;
}
.nb-modal-backdrop {
    background-color: rgba(8, 11, 15, 0.58);
}
.nb-settings-card {
    background-color: #191F27;
    border: 1px solid rgba(255, 255, 255, 0.11);
    border-radius: 16px;
    box-shadow: 0 22px 60px rgba(0, 0, 0, 0.55);
}
.nb-settings-nav {
    background-color: rgba(16, 20, 26, 0.62);
    border-top-left-radius: 16px;
    border-bottom-left-radius: 16px;
    padding: 20px 12px;
}
.nb-settings-nav-title {
    color: rgba(203, 213, 225, 0.45);
    font-size: 10.5px;
    font-weight: 700;
    letter-spacing: 1.0px;
    padding-left: 10px;
    margin-bottom: 6px;
}
.nb-settings-nav-item {
    color: rgba(226, 232, 240, 0.72);
    font-size: 13px;
    font-weight: 500;
    padding: 9px 12px;
    border-radius: 9px;
}
.nb-settings-nav-item.active {
    background-color: rgba(255, 255, 255, 0.10);
    color: #F8FAFC;
    font-weight: 600;
}
.nb-settings-divider {
    background-color: rgba(255, 255, 255, 0.08);
    min-width: 1px;
}
.nb-settings-content {
    padding: 22px 24px 20px 24px;
}
.nb-settings-heading {
    color: #F8FAFC;
    font-size: 17px;
    font-weight: 600;
}
.nb-settings-subtitle {
    color: rgba(203, 213, 225, 0.58);
    font-size: 12px;
}
.nb-modal-close-btn {
    background-color: transparent;
    background-image: none;
    border: 1px solid transparent;
    border-radius: 9px;
    min-width: 32px;
    min-height: 32px;
    padding: 4px;
    box-shadow: none;
}
.nb-modal-close-btn:hover {
    background-color: rgba(255, 255, 255, 0.09);
}
.nb-style-card-btn {
    background-color: rgba(255, 255, 255, 0.03);
    background-image: none;
    border: 1px solid rgba(255, 255, 255, 0.08);
    border-radius: 12px;
    padding: 8px 8px 10px 8px;
    box-shadow: none;
}
.nb-style-card-btn:hover {
    background-color: rgba(255, 255, 255, 0.06);
}
.nb-style-card-btn.selected {
    background-color: rgba(91, 192, 235, 0.10);
    border-color: rgba(91, 192, 235, 0.55);
}
.nb-style-card-label {
    color: #E2E8F0;
    font-size: 12px;
    font-weight: 500;
}
.nb-color-theme-btn {
    background-color: rgba(255, 255, 255, 0.04);
    background-image: none;
    border: 1px solid rgba(255, 255, 255, 0.09);
    border-radius: 11px;
    padding: 10px 12px;
    box-shadow: none;
}
.nb-color-theme-btn:hover {
    background-color: rgba(255, 255, 255, 0.08);
}
.nb-color-btn-title {
    color: #F1F5F9;
    font-size: 12px;
    font-weight: 600;
}
.nb-color-btn-hex {
    color: rgba(203, 213, 225, 0.62);
    font-size: 11px;
    font-family: monospace;
}
.nb-subtle-text-btn {
    background-color: transparent;
    background-image: none;
    border: 1px solid rgba(255, 255, 255, 0.10);
    border-radius: 8px;
    color: rgba(226, 232, 240, 0.72);
    font-size: 11.5px;
    font-weight: 500;
    padding: 6px 12px;
    box-shadow: none;
}
.nb-subtle-text-btn:hover {
    background-color: rgba(255, 255, 255, 0.07);
    color: #F8FAFC;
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
    canvas_ = std::make_unique<CanvasWidget>(state_, [this]() {
        if (toolbar_) {
            toolbar_->refresh();
        }
    });
    settings_modal_ = std::make_unique<SettingsModal>(state_, [this]() {
        canvas_->redraw_background();
    });
    toolbar_ = std::make_unique<Toolbar>(
        state_,
        [this]() { canvas_->sync_state_from_app(); },
        [this]() { settings_modal_->toggle(); });

    gtk_overlay_set_child(GTK_OVERLAY(overlay), canvas_->widget());
    gtk_overlay_add_overlay(GTK_OVERLAY(overlay), toolbar_->widget());
    gtk_overlay_add_overlay(GTK_OVERLAY(overlay), settings_modal_->widget());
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

    if (keyval == GDK_KEY_Escape) {
        if (self->settings_modal_ && self->settings_modal_->is_open()) {
            self->settings_modal_->close();
            return TRUE;
        }
        if (self->state_.swipe_to_clear_armed()) {
            self->canvas_->cancel_swipe_clear();
            return TRUE;
        }
    }

    // Do not switch tools while the floating Settings modal is open
    if (self->settings_modal_ && self->settings_modal_->is_open()) {
        return FALSE;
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
