#include "ui/settings_modal.hpp"

#include "core/hex_palette.hpp"
#include "render/icon_renderer.hpp"

#include <string>

namespace nb {

namespace {
constexpr ColorRGBA kCloseIconColor{0.78f, 0.82f, 0.88f, 0.92f};
} // namespace

SettingsModal::SettingsModal(AppState& state, std::function<void()> on_background_changed)
    : state_(state), on_background_changed_(std::move(on_background_changed)) {
    // Fullscreen subtle dim backdrop
    backdrop_ = gtk_box_new(GTK_ORIENTATION_VERTICAL, 0);
    gtk_widget_add_css_class(backdrop_, "nb-modal-backdrop");
    gtk_widget_set_hexpand(backdrop_, TRUE);
    gtk_widget_set_vexpand(backdrop_, TRUE);
    gtk_widget_set_visible(backdrop_, FALSE);

    GtkGesture* backdrop_click = gtk_gesture_click_new();
    g_signal_connect(backdrop_click, "pressed", G_CALLBACK(&SettingsModal::on_backdrop_pressed), this);
    gtk_widget_add_controller(backdrop_, GTK_EVENT_CONTROLLER(backdrop_click));

    // Centered floating matte dark card
    card_ = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 0);
    gtk_widget_add_css_class(card_, "nb-settings-card");
    gtk_widget_set_halign(card_, GTK_ALIGN_CENTER);
    gtk_widget_set_valign(card_, GTK_ALIGN_CENTER);
    gtk_widget_set_hexpand(card_, TRUE);
    gtk_widget_set_vexpand(card_, TRUE);
    gtk_widget_set_size_request(card_, 610, -1);

    // -------------------------------------------------------------------------
    // Left Navigation Rail
    // -------------------------------------------------------------------------
    GtkWidget* nav_rail = gtk_box_new(GTK_ORIENTATION_VERTICAL, 6);
    gtk_widget_add_css_class(nav_rail, "nb-settings-nav");
    gtk_widget_set_size_request(nav_rail, 146, -1);

    GtkWidget* nav_title = gtk_label_new("SETTINGS");
    gtk_widget_add_css_class(nav_title, "nb-settings-nav-title");
    gtk_widget_set_halign(nav_title, GTK_ALIGN_START);
    gtk_box_append(GTK_BOX(nav_rail), nav_title);

    GtkWidget* bg_nav_item = gtk_label_new("Background");
    gtk_widget_add_css_class(bg_nav_item, "nb-settings-nav-item");
    gtk_widget_add_css_class(bg_nav_item, "active");
    gtk_widget_set_halign(bg_nav_item, GTK_ALIGN_FILL);
    gtk_label_set_xalign(GTK_LABEL(bg_nav_item), 0.0f);
    gtk_box_append(GTK_BOX(nav_rail), bg_nav_item);

    gtk_box_append(GTK_BOX(card_), nav_rail);

    GtkWidget* nav_sep = gtk_separator_new(GTK_ORIENTATION_VERTICAL);
    gtk_widget_add_css_class(nav_sep, "nb-settings-divider");
    gtk_box_append(GTK_BOX(card_), nav_sep);

    // -------------------------------------------------------------------------
    // Right Content Pane (Background Category)
    // -------------------------------------------------------------------------
    GtkWidget* content = gtk_box_new(GTK_ORIENTATION_VERTICAL, 18);
    gtk_widget_add_css_class(content, "nb-settings-content");
    gtk_widget_set_hexpand(content, TRUE);

    // Header row
    GtkWidget* header = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 12);
    GtkWidget* title_box = gtk_box_new(GTK_ORIENTATION_VERTICAL, 3);
    gtk_widget_set_hexpand(title_box, TRUE);

    GtkWidget* heading = gtk_label_new("Background");
    gtk_widget_add_css_class(heading, "nb-settings-heading");
    gtk_widget_set_halign(heading, GTK_ALIGN_START);
    gtk_box_append(GTK_BOX(title_box), heading);

    GtkWidget* subtitle = gtk_label_new("World-anchored infinite surface with custom two-color themes per style");
    gtk_widget_add_css_class(subtitle, "nb-settings-subtitle");
    gtk_widget_set_halign(subtitle, GTK_ALIGN_START);
    gtk_box_append(GTK_BOX(title_box), subtitle);
    gtk_box_append(GTK_BOX(header), title_box);

    GtkWidget* close_btn = gtk_button_new();
    gtk_widget_add_css_class(close_btn, "nb-modal-close-btn");
    gtk_widget_set_valign(close_btn, GTK_ALIGN_START);
    gtk_widget_set_tooltip_text(close_btn, "Close Settings (Esc)");

    GtkWidget* close_icon = gtk_drawing_area_new();
    gtk_drawing_area_set_content_width(GTK_DRAWING_AREA(close_icon), 18);
    gtk_drawing_area_set_content_height(GTK_DRAWING_AREA(close_icon), 18);
    gtk_drawing_area_set_draw_func(
        GTK_DRAWING_AREA(close_icon), &SettingsModal::draw_close_icon_cb, nullptr, nullptr);
    gtk_button_set_child(GTK_BUTTON(close_btn), close_icon);
    g_signal_connect(close_btn, "clicked", G_CALLBACK(&SettingsModal::on_close_clicked), this);
    gtk_box_append(GTK_BOX(header), close_btn);

    gtk_box_append(GTK_BOX(content), header);

    // Style Selector Section
    GtkWidget* style_section = gtk_box_new(GTK_ORIENTATION_VERTICAL, 10);
    GtkWidget* style_lbl = gtk_label_new("STYLE");
    gtk_widget_add_css_class(style_lbl, "nb-popover-section-label");
    gtk_widget_set_halign(style_lbl, GTK_ALIGN_START);
    gtk_box_append(GTK_BOX(style_section), style_lbl);

    GtkWidget* style_row = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 10);
    gtk_box_set_homogeneous(GTK_BOX(style_row), TRUE);
    gtk_box_append(GTK_BOX(style_row), create_style_card(BackgroundStyle::Plain, 0));
    gtk_box_append(GTK_BOX(style_row), create_style_card(BackgroundStyle::DotMatrix, 1));
    gtk_box_append(GTK_BOX(style_row), create_style_card(BackgroundStyle::InfiniteRuled, 2));
    gtk_box_append(GTK_BOX(style_section), style_row);
    gtk_box_append(GTK_BOX(content), style_section);

    // Custom 2-Color Theme Section
    GtkWidget* color_section = gtk_box_new(GTK_ORIENTATION_VERTICAL, 10);
    GtkWidget* color_lbl = gtk_label_new("CUSTOM TWO-COLOR THEME");
    gtk_widget_add_css_class(color_lbl, "nb-popover-section-label");
    gtk_widget_set_halign(color_lbl, GTK_ALIGN_START);
    gtk_box_append(GTK_BOX(color_section), color_lbl);

    GtkWidget* color_row = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 10);
    gtk_box_set_homogeneous(GTK_BOX(color_row), TRUE);
    gtk_box_append(GTK_BOX(color_row), create_color_button(true));
    gtk_box_append(GTK_BOX(color_row), create_color_button(false));
    gtk_box_append(GTK_BOX(color_section), color_row);
    gtk_box_append(GTK_BOX(content), color_section);

    // Footer row (Reset active style defaults)
    GtkWidget* footer = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 8);
    gtk_widget_set_halign(footer, GTK_ALIGN_END);
    GtkWidget* reset_btn = gtk_button_new_with_label("Reset Style Defaults");
    gtk_widget_add_css_class(reset_btn, "nb-subtle-text-btn");
    g_signal_connect(reset_btn, "clicked", G_CALLBACK(&SettingsModal::on_reset_clicked), this);
    gtk_box_append(GTK_BOX(footer), reset_btn);
    gtk_box_append(GTK_BOX(content), footer);

    gtk_box_append(GTK_BOX(card_), content);
    gtk_box_append(GTK_BOX(backdrop_), card_);

    refresh();
}

GtkWidget* SettingsModal::create_style_card(BackgroundStyle style, int index) {
    style_bindings_[static_cast<std::size_t>(index)] = {this, style};

    GtkWidget* btn = gtk_button_new();
    gtk_widget_add_css_class(btn, "nb-style-card-btn");

    GtkWidget* box = gtk_box_new(GTK_ORIENTATION_VERTICAL, 8);
    GtkWidget* preview = gtk_drawing_area_new();
    gtk_drawing_area_set_content_width(GTK_DRAWING_AREA(preview), 118);
    gtk_drawing_area_set_content_height(GTK_DRAWING_AREA(preview), 68);
    gtk_widget_set_hexpand(preview, TRUE);
    gtk_drawing_area_set_draw_func(
        GTK_DRAWING_AREA(preview),
        &SettingsModal::draw_style_preview_cb,
        &style_bindings_[static_cast<std::size_t>(index)],
        nullptr);

    GtkWidget* lbl = gtk_label_new(AppState::background_style_label(style));
    gtk_widget_add_css_class(lbl, "nb-style-card-label");
    gtk_box_append(GTK_BOX(box), preview);
    gtk_box_append(GTK_BOX(box), lbl);
    gtk_button_set_child(GTK_BUTTON(btn), box);

    g_signal_connect(
        btn, "clicked",
        G_CALLBACK(&SettingsModal::on_style_card_clicked),
        &style_bindings_[static_cast<std::size_t>(index)]);

    style_buttons_[static_cast<std::size_t>(index)] = btn;
    style_previews_[static_cast<std::size_t>(index)] = preview;
    return btn;
}

GtkWidget* SettingsModal::create_color_button(bool is_primary) {
    GtkWidget* menu_btn = gtk_menu_button_new();
    gtk_menu_button_set_has_frame(GTK_MENU_BUTTON(menu_btn), FALSE);
    gtk_widget_add_css_class(menu_btn, "nb-color-theme-btn");

    GtkWidget* row = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 10);
    GtkWidget* swatch = gtk_drawing_area_new();
    gtk_drawing_area_set_content_width(GTK_DRAWING_AREA(swatch), 28);
    gtk_drawing_area_set_content_height(GTK_DRAWING_AREA(swatch), 28);
    gtk_drawing_area_set_draw_func(
        GTK_DRAWING_AREA(swatch),
        is_primary ? &SettingsModal::draw_primary_swatch_cb : &SettingsModal::draw_secondary_swatch_cb,
        this,
        nullptr);

    GtkWidget* text_col = gtk_box_new(GTK_ORIENTATION_VERTICAL, 2);
    GtkWidget* title_lbl = gtk_label_new(is_primary ? "Base Color" : "Secondary Tone");
    gtk_widget_add_css_class(title_lbl, "nb-color-btn-title");
    gtk_widget_set_halign(title_lbl, GTK_ALIGN_START);

    GtkWidget* hex_lbl = gtk_label_new("#161A1E");
    gtk_widget_add_css_class(hex_lbl, "nb-color-btn-hex");
    gtk_widget_set_halign(hex_lbl, GTK_ALIGN_START);

    gtk_box_append(GTK_BOX(text_col), title_lbl);
    gtk_box_append(GTK_BOX(text_col), hex_lbl);
    gtk_box_append(GTK_BOX(row), swatch);
    gtk_box_append(GTK_BOX(row), text_col);
    gtk_menu_button_set_child(GTK_MENU_BUTTON(menu_btn), row);

    GtkWidget* pop = gtk_popover_new();
    gtk_widget_add_css_class(pop, "nb-popover");
    gtk_popover_set_position(GTK_POPOVER(pop), GTK_POS_TOP);
    gtk_popover_set_has_arrow(GTK_POPOVER(pop), FALSE);

    auto picker = std::make_unique<HexPickerWidget>(
        board_hex_palette(),
        228,
        206,
        [this, is_primary]() -> ColorRGBA {
            const BackgroundTheme theme = state_.active_background_theme();
            return is_primary ? theme.primary : theme.secondary;
        },
        [this, is_primary](ColorRGBA c) {
            const BackgroundStyle s = state_.background_style();
            if (is_primary) {
                state_.set_background_primary(s, c);
            } else {
                state_.set_background_secondary(s, c);
            }
            refresh();
            if (on_background_changed_) {
                on_background_changed_();
            }
        });

    gtk_popover_set_child(GTK_POPOVER(pop), picker->widget());
    gtk_menu_button_set_popover(GTK_MENU_BUTTON(menu_btn), pop);

    if (is_primary) {
        primary_swatch_area_ = swatch;
        primary_hex_label_ = hex_lbl;
        primary_popover_ = pop;
        primary_picker_ = std::move(picker);
    } else {
        secondary_title_label_ = title_lbl;
        secondary_swatch_area_ = swatch;
        secondary_hex_label_ = hex_lbl;
        secondary_popover_ = pop;
        secondary_picker_ = std::move(picker);
    }

    return menu_btn;
}

bool SettingsModal::is_open() const {
    return backdrop_ && gtk_widget_get_visible(backdrop_) != FALSE;
}

void SettingsModal::open() {
    refresh();
    gtk_widget_set_visible(backdrop_, TRUE);
}

void SettingsModal::close() {
    if (primary_popover_) {
        gtk_popover_popdown(GTK_POPOVER(primary_popover_));
    }
    if (secondary_popover_) {
        gtk_popover_popdown(GTK_POPOVER(secondary_popover_));
    }
    gtk_widget_set_visible(backdrop_, FALSE);
}

void SettingsModal::toggle() {
    if (is_open()) {
        close();
    } else {
        open();
    }
}

void SettingsModal::refresh() {
    const BackgroundStyle active = state_.background_style();
    const BackgroundTheme theme = state_.active_background_theme();

    for (std::size_t i = 0; i < 3; ++i) {
        const bool selected = (style_bindings_[i].style == active);
        if (selected) {
            gtk_widget_add_css_class(style_buttons_[i], "selected");
        } else {
            gtk_widget_remove_css_class(style_buttons_[i], "selected");
        }
        gtk_widget_queue_draw(style_previews_[i]);
    }

    gtk_label_set_text(GTK_LABEL(primary_hex_label_), theme.primary.to_hex_string().c_str());
    gtk_widget_queue_draw(primary_swatch_area_);
    if (primary_picker_) {
        primary_picker_->queue_draw();
    }

    gtk_label_set_text(GTK_LABEL(secondary_title_label_),
                       AppState::background_secondary_color_label(active));
    gtk_label_set_text(GTK_LABEL(secondary_hex_label_), theme.secondary.to_hex_string().c_str());
    gtk_widget_queue_draw(secondary_swatch_area_);
    if (secondary_picker_) {
        secondary_picker_->queue_draw();
    }
}

void SettingsModal::on_backdrop_pressed(GtkGestureClick* /*gesture*/, int /*n_press*/,
                                        double x, double y, gpointer user_data) {
    auto* self = static_cast<SettingsModal*>(user_data);
    // Close only if the user clicked outside the floating card
    GtkWidget* picked = gtk_widget_pick(self->backdrop_, x, y, GTK_PICK_DEFAULT);
    if (picked == self->backdrop_) {
        self->close();
    }
}

void SettingsModal::on_close_clicked(GtkButton* /*btn*/, gpointer user_data) {
    static_cast<SettingsModal*>(user_data)->close();
}

void SettingsModal::on_style_card_clicked(GtkButton* /*btn*/, gpointer user_data) {
    auto* b = static_cast<StyleCardBinding*>(user_data);
    b->modal->state_.set_background_style(b->style);
    b->modal->refresh();
    if (b->modal->on_background_changed_) {
        b->modal->on_background_changed_();
    }
}

void SettingsModal::on_reset_clicked(GtkButton* /*btn*/, gpointer user_data) {
    auto* self = static_cast<SettingsModal*>(user_data);
    self->state_.reset_background_theme(self->state_.background_style());
    self->refresh();
    if (self->on_background_changed_) {
        self->on_background_changed_();
    }
}

void SettingsModal::draw_close_icon_cb(GtkDrawingArea* /*area*/, cairo_t* cr, int w, int h, gpointer /*user_data*/) {
    draw_geometric_icon(cr, IconKind::Close, static_cast<double>(w), static_cast<double>(h), kCloseIconColor);
}

void SettingsModal::draw_style_preview_cb(GtkDrawingArea* /*area*/, cairo_t* cr, int w, int h, gpointer user_data) {
    auto* b = static_cast<StyleCardBinding*>(user_data);
    const bool selected = (b->modal->state_.background_style() == b->style);
    const BackgroundTheme theme = b->modal->state_.background_theme(b->style);
    draw_background_preview(cr, b->style, theme, static_cast<double>(w), static_cast<double>(h), selected);
}

void SettingsModal::draw_primary_swatch_cb(GtkDrawingArea* /*area*/, cairo_t* cr, int w, int h, gpointer user_data) {
    auto* self = static_cast<SettingsModal*>(user_data);
    draw_color_swatch(cr, static_cast<double>(w), static_cast<double>(h),
                      self->state_.active_background_theme().primary, false);
}

void SettingsModal::draw_secondary_swatch_cb(GtkDrawingArea* /*area*/, cairo_t* cr, int w, int h, gpointer user_data) {
    auto* self = static_cast<SettingsModal*>(user_data);
    draw_color_swatch(cr, static_cast<double>(w), static_cast<double>(h),
                      self->state_.active_background_theme().secondary, false);
}

} // namespace nb
