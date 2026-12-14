#include "ui/toolbar.hpp"

#include "core/hex_palette.hpp"

#include <cmath>
#include <cstdio>
#include <string>

namespace nb {

namespace {

constexpr ColorRGBA kIconActive{0.96f, 0.97f, 0.99f, 1.0f};
constexpr ColorRGBA kIconInactive{0.72f, 0.76f, 0.82f, 0.90f};
constexpr ColorRGBA kSwipeArmedAccent{0.933f, 0.424f, 0.302f, 0.96f};

struct ToolDrawData {
    AppState* state = nullptr;
    ToolType tool = ToolType::Pen;
    IconKind icon = IconKind::Pen;
};

struct ToolClickData {
    Toolbar* toolbar = nullptr;
    ToolType tool = ToolType::Pen;
};

template <typename T>
void destroy_ptr_cb(gpointer p) {
    delete static_cast<T*>(p);
}

template <typename T>
void destroy_closure_ptr_cb(gpointer p, GClosure* /*closure*/) {
    delete static_cast<T*>(p);
}

void draw_tool_icon_cb(GtkDrawingArea* /*area*/, cairo_t* cr, int w, int h, gpointer user_data) {
    auto* d = static_cast<ToolDrawData*>(user_data);
    const bool active = (d->state->active_tool() == d->tool);
    ColorRGBA color = active ? kIconActive : kIconInactive;
    if (d->tool == ToolType::Eraser && active && d->state->swipe_to_clear_armed()) {
        color = kSwipeArmedAccent;
    }
    draw_geometric_icon(cr, d->icon, static_cast<double>(w), static_cast<double>(h), color);
}

void draw_indicator_cb(GtkDrawingArea* /*area*/, cairo_t* cr, int w, int h, gpointer user_data) {
    auto* state = static_cast<AppState*>(user_data);
    const ToolType t = state->active_tool();
    if (t == ToolType::Pen) {
        draw_color_swatch(cr, static_cast<double>(w), static_cast<double>(h), state->pen_color(), false);
    } else if (t == ToolType::Highlighter) {
        draw_color_swatch(cr, static_cast<double>(w), static_cast<double>(h), state->highlighter_color(), false);
    } else if (t == ToolType::Eraser) {
        const double norm = static_cast<double>(state->eraser_radius() - AppState::kEraserRadiusMin) /
                            static_cast<double>(AppState::kEraserRadiusMax - AppState::kEraserRadiusMin);
        const double r = 3.0 + norm * 6.5;
        draw_size_dot(cr, static_cast<double>(w), static_cast<double>(h), r,
                      state->swipe_to_clear_armed() ? kSwipeArmedAccent : kIconActive, true);
    } else {
        draw_size_dot(cr, static_cast<double>(w), static_cast<double>(h), 3.0, kIconInactive, false);
    }
}

void draw_palm_icon_cb(GtkDrawingArea* /*area*/, cairo_t* cr, int w, int h, gpointer user_data) {
    auto* state = static_cast<AppState*>(user_data);
    IconKind kind = IconKind::PalmSmart;
    ColorRGBA color = kIconActive;
    switch (state->input_mode()) {
        case InputMode::SmartStylusTouch:
            kind = IconKind::PalmSmart;
            color = {0.357f, 0.753f, 0.922f, 0.95f};
            break;
        case InputMode::StylusOnlyDraw:
            kind = IconKind::PalmStrict;
            color = {0.957f, 0.827f, 0.369f, 0.95f};
            break;
        case InputMode::TouchAndPenDraw:
            kind = IconKind::PalmTouch;
            color = kIconInactive;
            break;
    }
    draw_geometric_icon(cr, kind, static_cast<double>(w), static_cast<double>(h), color);
}

std::string format_px(float value, bool show_decimal) {
    char buf[32];
    if (show_decimal) {
        std::snprintf(buf, sizeof(buf), "%.1f px", static_cast<double>(value));
    } else {
        std::snprintf(buf, sizeof(buf), "%.0f px", static_cast<double>(std::round(value)));
    }
    return buf;
}

} // namespace

void Toolbar::on_popover_show_cb(GtkWidget* /*popover*/, gpointer user_data) {
    static_cast<Toolbar*>(user_data)->rebuild_popover_contents();
}

void Toolbar::on_palm_btn_clicked_cb(GtkButton* /*button*/, gpointer user_data) {
    static_cast<Toolbar*>(user_data)->on_palm_mode_clicked();
}

void Toolbar::on_settings_btn_clicked_cb(GtkButton* /*button*/, gpointer user_data) {
    auto* self = static_cast<Toolbar*>(user_data);
    if (self->popover_) {
        gtk_popover_popdown(GTK_POPOVER(self->popover_));
    }
    if (self->on_settings_clicked_) {
        self->on_settings_clicked_();
    }
}

void Toolbar::on_tool_btn_clicked_cb(GtkButton* /*button*/, gpointer user_data) {
    auto* d = static_cast<ToolClickData*>(user_data);
    d->toolbar->on_tool_clicked(d->tool);
}

void Toolbar::on_size_slider_changed_cb(GtkRange* range, gpointer user_data) {
    auto* self = static_cast<Toolbar*>(user_data);
    if (self->updating_ui_) {
        return;
    }
    const float val = static_cast<float>(gtk_range_get_value(range));
    const ToolType tool = self->state_.active_tool();
    if (tool == ToolType::Pen) {
        self->state_.set_pen_width(val);
    } else if (tool == ToolType::Highlighter) {
        self->state_.set_highlighter_width(val);
    } else if (tool == ToolType::Eraser) {
        self->state_.set_eraser_radius(val);
    }
    self->update_size_readout_label();
    if (self->size_preview_area_) {
        gtk_widget_queue_draw(self->size_preview_area_);
    }
    gtk_widget_queue_draw(self->swatch_indicator_area_);
    if (self->on_state_changed_) {
        self->on_state_changed_();
    }
}

gboolean Toolbar::on_swipe_switch_state_cb(GtkSwitch* sw, gboolean state, gpointer user_data) {
    auto* self = static_cast<Toolbar*>(user_data);
    gtk_switch_set_state(sw, state);
    if (self->updating_ui_) {
        return TRUE;
    }
    self->state_.set_swipe_to_clear_armed(state != FALSE);
    self->refresh();
    if (self->on_state_changed_) {
        self->on_state_changed_();
    }
    if (state != FALSE && self->popover_) {
        gtk_popover_popdown(GTK_POPOVER(self->popover_));
    }
    return TRUE;
}

void Toolbar::draw_size_preview_cb(GtkDrawingArea* /*area*/, cairo_t* cr, int w, int h, gpointer user_data) {
    auto* self = static_cast<Toolbar*>(user_data);
    const ToolType tool = self->state_.active_tool();
    double radius = 4.0;
    ColorRGBA color = kIconActive;

    if (tool == ToolType::Pen) {
        const double norm = static_cast<double>(self->state_.pen_width() - AppState::kPenWidthMin) /
                            static_cast<double>(AppState::kPenWidthMax - AppState::kPenWidthMin);
        radius = 2.0 + norm * 8.5;
        color = self->state_.pen_color();
    } else if (tool == ToolType::Highlighter) {
        const double norm = static_cast<double>(self->state_.highlighter_width() - AppState::kHighlighterWidthMin) /
                            static_cast<double>(AppState::kHighlighterWidthMax - AppState::kHighlighterWidthMin);
        radius = 3.5 + norm * 7.5;
        color = self->state_.highlighter_color();
        color.a = 0.85f;
    } else {
        const double norm = static_cast<double>(self->state_.eraser_radius() - AppState::kEraserRadiusMin) /
                            static_cast<double>(AppState::kEraserRadiusMax - AppState::kEraserRadiusMin);
        radius = 3.0 + norm * 8.0;
        color = kIconActive;
    }
    draw_size_dot(cr, static_cast<double>(w), static_cast<double>(h), radius, color, true);
}

void Toolbar::draw_settings_icon_cb(GtkDrawingArea* /*area*/, cairo_t* cr, int w, int h, gpointer /*user_data*/) {
    draw_geometric_icon(cr, IconKind::Settings, static_cast<double>(w), static_cast<double>(h), kIconInactive);
}

void Toolbar::draw_swipe_icon_cb(GtkDrawingArea* /*area*/, cairo_t* cr, int w, int h, gpointer user_data) {
    auto* state = static_cast<AppState*>(user_data);
    draw_geometric_icon(cr, IconKind::SwipeClear, static_cast<double>(w), static_cast<double>(h),
                        state->swipe_to_clear_armed() ? kSwipeArmedAccent : kIconInactive);
}

Toolbar::Toolbar(AppState& state,
                 std::function<void()> on_state_changed,
                 std::function<void()> on_settings_clicked)
    : state_(state),
      on_state_changed_(std::move(on_state_changed)),
      on_settings_clicked_(std::move(on_settings_clicked)) {
    container_ = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 4);
    gtk_widget_add_css_class(container_, "nb-toolbar");
    gtk_widget_set_halign(container_, GTK_ALIGN_CENTER);
    gtk_widget_set_valign(container_, GTK_ALIGN_END);
    gtk_widget_set_margin_bottom(container_, 18);

    pen_btn_ = create_tool_button(ToolType::Pen, IconKind::Pen, "Pen (1) — click again for color & size");
    highlighter_btn_ = create_tool_button(
        ToolType::Highlighter, IconKind::Highlighter, "Highlighter (2) — click again for color & size");
    eraser_btn_ = create_tool_button(
        ToolType::Eraser, IconKind::Eraser, "Eraser (3) — click again for size & Swipe-to-Clear");
    hand_btn_ = create_tool_button(ToolType::Hand, IconKind::Hand, "Hand / Pan (4, or hold Space)");

    gtk_box_append(GTK_BOX(container_), pen_btn_);
    gtk_box_append(GTK_BOX(container_), highlighter_btn_);
    gtk_box_append(GTK_BOX(container_), eraser_btn_);
    gtk_box_append(GTK_BOX(container_), hand_btn_);

    GtkWidget* sep1 = gtk_separator_new(GTK_ORIENTATION_VERTICAL);
    gtk_widget_add_css_class(sep1, "nb-toolbar-sep");
    gtk_box_append(GTK_BOX(container_), sep1);

    // Quick color / size options menu button hosting the GtkPopover cleanly
    options_menu_btn_ = gtk_menu_button_new();
    gtk_menu_button_set_has_frame(GTK_MENU_BUTTON(options_menu_btn_), FALSE);
    gtk_menu_button_set_direction(GTK_MENU_BUTTON(options_menu_btn_), GTK_ARROW_UP);
    gtk_widget_add_css_class(options_menu_btn_, "nb-icon-btn");
    gtk_widget_set_tooltip_text(options_menu_btn_, "Tool Options");

    swatch_indicator_area_ = gtk_drawing_area_new();
    gtk_drawing_area_set_content_width(GTK_DRAWING_AREA(swatch_indicator_area_), 24);
    gtk_drawing_area_set_content_height(GTK_DRAWING_AREA(swatch_indicator_area_), 24);
    gtk_drawing_area_set_draw_func(
        GTK_DRAWING_AREA(swatch_indicator_area_), draw_indicator_cb, &state_, nullptr);
    gtk_menu_button_set_child(GTK_MENU_BUTTON(options_menu_btn_), swatch_indicator_area_);

    popover_ = gtk_popover_new();
    gtk_widget_add_css_class(popover_, "nb-popover");
    gtk_popover_set_position(GTK_POPOVER(popover_), GTK_POS_TOP);
    gtk_popover_set_has_arrow(GTK_POPOVER(popover_), FALSE);

    popover_box_ = gtk_box_new(GTK_ORIENTATION_VERTICAL, 12);
    gtk_popover_set_child(GTK_POPOVER(popover_), popover_box_);
    gtk_menu_button_set_popover(GTK_MENU_BUTTON(options_menu_btn_), popover_);

    g_signal_connect(popover_, "show", G_CALLBACK(&Toolbar::on_popover_show_cb), this);
    gtk_box_append(GTK_BOX(container_), options_menu_btn_);

    GtkWidget* sep2 = gtk_separator_new(GTK_ORIENTATION_VERTICAL);
    gtk_widget_add_css_class(sep2, "nb-toolbar-sep");
    gtk_box_append(GTK_BOX(container_), sep2);

    // Palm-rejection mode toggle button
    palm_btn_ = gtk_button_new();
    gtk_widget_add_css_class(palm_btn_, "nb-icon-btn");
    palm_icon_area_ = gtk_drawing_area_new();
    gtk_drawing_area_set_content_width(GTK_DRAWING_AREA(palm_icon_area_), 24);
    gtk_drawing_area_set_content_height(GTK_DRAWING_AREA(palm_icon_area_), 24);
    gtk_drawing_area_set_draw_func(
        GTK_DRAWING_AREA(palm_icon_area_), draw_palm_icon_cb, &state_, nullptr);
    gtk_button_set_child(GTK_BUTTON(palm_btn_), palm_icon_area_);

    g_signal_connect(palm_btn_, "clicked", G_CALLBACK(&Toolbar::on_palm_btn_clicked_cb), this);
    gtk_box_append(GTK_BOX(container_), palm_btn_);

    // Floating Settings modal button
    settings_btn_ = gtk_button_new();
    gtk_widget_add_css_class(settings_btn_, "nb-icon-btn");
    gtk_widget_set_tooltip_text(settings_btn_, "Settings");
    settings_icon_area_ = gtk_drawing_area_new();
    gtk_drawing_area_set_content_width(GTK_DRAWING_AREA(settings_icon_area_), 24);
    gtk_drawing_area_set_content_height(GTK_DRAWING_AREA(settings_icon_area_), 24);
    gtk_drawing_area_set_draw_func(
        GTK_DRAWING_AREA(settings_icon_area_), &Toolbar::draw_settings_icon_cb, nullptr, nullptr);
    gtk_button_set_child(GTK_BUTTON(settings_btn_), settings_icon_area_);

    g_signal_connect(settings_btn_, "clicked", G_CALLBACK(&Toolbar::on_settings_btn_clicked_cb), this);
    gtk_box_append(GTK_BOX(container_), settings_btn_);

    rebuild_popover_contents();
    refresh();
}

GtkWidget* Toolbar::create_tool_button(ToolType tool, IconKind icon, const char* tooltip) {
    GtkWidget* btn = gtk_button_new();
    gtk_widget_add_css_class(btn, "nb-tool-btn");
    gtk_widget_set_tooltip_text(btn, tooltip);

    GtkWidget* area = gtk_drawing_area_new();
    gtk_drawing_area_set_content_width(GTK_DRAWING_AREA(area), 24);
    gtk_drawing_area_set_content_height(GTK_DRAWING_AREA(area), 24);

    auto* draw_data = new ToolDrawData{&state_, tool, icon};
    gtk_drawing_area_set_draw_func(
        GTK_DRAWING_AREA(area),
        draw_tool_icon_cb,
        draw_data,
        &destroy_ptr_cb<ToolDrawData>);
    gtk_button_set_child(GTK_BUTTON(btn), area);

    auto* click_data = new ToolClickData{this, tool};
    g_signal_connect_data(
        btn, "clicked",
        G_CALLBACK(&Toolbar::on_tool_btn_clicked_cb),
        click_data,
        &destroy_closure_ptr_cb<ToolClickData>,
        static_cast<GConnectFlags>(0));

    return btn;
}

void Toolbar::on_tool_clicked(ToolType tool) {
    if (updating_ui_) {
        return;
    }

    const bool was_already_active = (state_.active_tool() == tool);
    state_.set_active_tool(tool);
    refresh();
    if (on_state_changed_) {
        on_state_changed_();
    }

    // Second click on active Pen, Highlighter, or Eraser opens its sleek options popover
    if (was_already_active && tool != ToolType::Hand) {
        rebuild_popover_contents();
        gtk_menu_button_popup(GTK_MENU_BUTTON(options_menu_btn_));
    }
}

void Toolbar::on_palm_mode_clicked() {
    state_.cycle_input_mode();
    refresh();
    if (on_state_changed_) {
        on_state_changed_();
    }
}

void Toolbar::update_size_readout_label() {
    if (!size_readout_label_) {
        return;
    }
    const ToolType tool = state_.active_tool();
    if (tool == ToolType::Pen) {
        gtk_label_set_text(GTK_LABEL(size_readout_label_), format_px(state_.pen_width(), true).c_str());
    } else if (tool == ToolType::Highlighter) {
        gtk_label_set_text(GTK_LABEL(size_readout_label_), format_px(state_.highlighter_width(), false).c_str());
    } else if (tool == ToolType::Eraser) {
        gtk_label_set_text(GTK_LABEL(size_readout_label_), format_px(state_.eraser_radius(), false).c_str());
    }
}

void Toolbar::rebuild_popover_contents() {
    // Clear existing children & release previous picker handle cleanly
    hex_picker_.reset();
    size_readout_label_ = nullptr;
    size_preview_area_ = nullptr;
    swipe_switch_ = nullptr;

    GtkWidget* child = gtk_widget_get_first_child(popover_box_);
    while (child != nullptr) {
        GtkWidget* next = gtk_widget_get_next_sibling(child);
        gtk_box_remove(GTK_BOX(popover_box_), child);
        child = next;
    }

    const ToolType tool = state_.active_tool();
    if (tool == ToolType::Hand) {
        GtkWidget* lbl = gtk_label_new("Drag canvas to pan (or hold Space)");
        gtk_widget_add_css_class(lbl, "nb-popover-section-label");
        gtk_box_append(GTK_BOX(popover_box_), lbl);
        return;
    }

    // 1. Hexagonal Tile Color Picker for Pen & Highlighter
    if (tool == ToolType::Pen || tool == ToolType::Highlighter) {
        const bool is_hl = (tool == ToolType::Highlighter);

        GtkWidget* header = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 8);
        GtkWidget* lbl = gtk_label_new("COLOR");
        gtk_widget_add_css_class(lbl, "nb-popover-section-label");
        gtk_widget_set_hexpand(lbl, TRUE);
        gtk_widget_set_halign(lbl, GTK_ALIGN_START);
        gtk_box_append(GTK_BOX(header), lbl);

        const ColorRGBA cur = is_hl ? state_.highlighter_color() : state_.pen_color();
        GtkWidget* hex_lbl = gtk_label_new(cur.to_hex_string().c_str());
        gtk_widget_add_css_class(hex_lbl, "nb-popover-value-label");
        gtk_box_append(GTK_BOX(header), hex_lbl);
        gtk_box_append(GTK_BOX(popover_box_), header);

        hex_picker_ = std::make_unique<HexPickerWidget>(
            ink_hex_palette(),
            234,
            212,
            [this, is_hl]() -> ColorRGBA {
                return is_hl ? state_.highlighter_color() : state_.pen_color();
            },
            [this, is_hl, hex_lbl](ColorRGBA chosen) {
                if (is_hl) {
                    state_.set_highlighter_color(chosen);
                } else {
                    state_.set_pen_color(chosen);
                }
                gtk_label_set_text(GTK_LABEL(hex_lbl), chosen.to_hex_string().c_str());
                if (size_preview_area_) {
                    gtk_widget_queue_draw(size_preview_area_);
                }
                gtk_widget_queue_draw(swatch_indicator_area_);
                if (on_state_changed_) {
                    on_state_changed_();
                }
            });
        gtk_box_append(GTK_BOX(popover_box_), hex_picker_->widget());

        GtkWidget* sep = gtk_separator_new(GTK_ORIENTATION_HORIZONTAL);
        gtk_widget_add_css_class(sep, "nb-popover-sep");
        gtk_box_append(GTK_BOX(popover_box_), sep);
    }

    // 2. Smooth Size Slider (GtkScale) + Live Readout + Geometric Dot Preview
    {
        GtkWidget* header = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 8);
        GtkWidget* lbl = gtk_label_new(tool == ToolType::Eraser ? "ERASER SIZE" : "STROKE SIZE");
        gtk_widget_add_css_class(lbl, "nb-popover-section-label");
        gtk_widget_set_hexpand(lbl, TRUE);
        gtk_widget_set_halign(lbl, GTK_ALIGN_START);
        gtk_box_append(GTK_BOX(header), lbl);

        size_readout_label_ = gtk_label_new("");
        gtk_widget_add_css_class(size_readout_label_, "nb-popover-value-label");
        gtk_box_append(GTK_BOX(header), size_readout_label_);
        gtk_box_append(GTK_BOX(popover_box_), header);

        GtkWidget* slider_row = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 10);

        size_preview_area_ = gtk_drawing_area_new();
        gtk_drawing_area_set_content_width(GTK_DRAWING_AREA(size_preview_area_), 24);
        gtk_drawing_area_set_content_height(GTK_DRAWING_AREA(size_preview_area_), 24);
        gtk_drawing_area_set_draw_func(
            GTK_DRAWING_AREA(size_preview_area_), &Toolbar::draw_size_preview_cb, this, nullptr);
        gtk_box_append(GTK_BOX(slider_row), size_preview_area_);

        double min_v = static_cast<double>(AppState::kPenWidthMin);
        double max_v = static_cast<double>(AppState::kPenWidthMax);
        double step_v = 0.5;
        double cur_v = static_cast<double>(state_.pen_width());
        if (tool == ToolType::Highlighter) {
            min_v = static_cast<double>(AppState::kHighlighterWidthMin);
            max_v = static_cast<double>(AppState::kHighlighterWidthMax);
            step_v = 1.0;
            cur_v = static_cast<double>(state_.highlighter_width());
        } else if (tool == ToolType::Eraser) {
            min_v = static_cast<double>(AppState::kEraserRadiusMin);
            max_v = static_cast<double>(AppState::kEraserRadiusMax);
            step_v = 1.0;
            cur_v = static_cast<double>(state_.eraser_radius());
        }

        GtkWidget* scale = gtk_scale_new_with_range(GTK_ORIENTATION_HORIZONTAL, min_v, max_v, step_v);
        gtk_widget_add_css_class(scale, "nb-size-scale");
        gtk_scale_set_draw_value(GTK_SCALE(scale), FALSE);
        gtk_widget_set_hexpand(scale, TRUE);
        gtk_widget_set_size_request(scale, 185, -1);

        updating_ui_ = true;
        gtk_range_set_value(GTK_RANGE(scale), cur_v);
        updating_ui_ = false;

        g_signal_connect(scale, "value-changed", G_CALLBACK(&Toolbar::on_size_slider_changed_cb), this);
        gtk_box_append(GTK_BOX(slider_row), scale);
        gtk_box_append(GTK_BOX(popover_box_), slider_row);

        update_size_readout_label();
    }

    // 3. Eraser-specific Swipe-to-Clear Mode toggle
    if (tool == ToolType::Eraser) {
        GtkWidget* sep = gtk_separator_new(GTK_ORIENTATION_HORIZONTAL);
        gtk_widget_add_css_class(sep, "nb-popover-sep");
        gtk_box_append(GTK_BOX(popover_box_), sep);

        GtkWidget* swipe_row = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 10);
        gtk_widget_add_css_class(swipe_row, "nb-swipe-clear-row");

        GtkWidget* icon_area = gtk_drawing_area_new();
        gtk_drawing_area_set_content_width(GTK_DRAWING_AREA(icon_area), 20);
        gtk_drawing_area_set_content_height(GTK_DRAWING_AREA(icon_area), 20);
        gtk_widget_set_valign(icon_area, GTK_ALIGN_CENTER);
        gtk_drawing_area_set_draw_func(
            GTK_DRAWING_AREA(icon_area), &Toolbar::draw_swipe_icon_cb, &state_, nullptr);
        gtk_box_append(GTK_BOX(swipe_row), icon_area);

        GtkWidget* text_col = gtk_box_new(GTK_ORIENTATION_VERTICAL, 2);
        gtk_widget_set_hexpand(text_col, TRUE);
        GtkWidget* title = gtk_label_new("Swipe to Clear Board");
        gtk_widget_add_css_class(title, "nb-toggle-title");
        gtk_widget_set_halign(title, GTK_ALIGN_START);
        GtkWidget* hint = gtk_label_new("Swipe across canvas to erase all ink");
        gtk_widget_add_css_class(hint, "nb-toggle-hint");
        gtk_widget_set_halign(hint, GTK_ALIGN_START);
        gtk_box_append(GTK_BOX(text_col), title);
        gtk_box_append(GTK_BOX(text_col), hint);
        gtk_box_append(GTK_BOX(swipe_row), text_col);

        swipe_switch_ = gtk_switch_new();
        gtk_widget_add_css_class(swipe_switch_, "nb-switch");
        gtk_widget_set_valign(swipe_switch_, GTK_ALIGN_CENTER);
        updating_ui_ = true;
        gtk_switch_set_active(GTK_SWITCH(swipe_switch_), state_.swipe_to_clear_armed() ? TRUE : FALSE);
        updating_ui_ = false;
        g_signal_connect(swipe_switch_, "state-set", G_CALLBACK(&Toolbar::on_swipe_switch_state_cb), this);
        gtk_box_append(GTK_BOX(swipe_row), swipe_switch_);

        gtk_box_append(GTK_BOX(popover_box_), swipe_row);
    }
}

void Toolbar::refresh() {
    updating_ui_ = true;

    const ToolType active = state_.active_tool();
    auto set_active_class = [](GtkWidget* btn, bool is_active) {
        if (is_active) {
            gtk_widget_add_css_class(btn, "active");
        } else {
            gtk_widget_remove_css_class(btn, "active");
        }
        if (GtkWidget* child = gtk_button_get_child(GTK_BUTTON(btn))) {
            gtk_widget_queue_draw(child);
        }
    };

    set_active_class(pen_btn_, active == ToolType::Pen);
    set_active_class(highlighter_btn_, active == ToolType::Highlighter);
    set_active_class(eraser_btn_, active == ToolType::Eraser);
    set_active_class(hand_btn_, active == ToolType::Hand);

    gtk_widget_set_sensitive(options_menu_btn_, active != ToolType::Hand);
    gtk_widget_queue_draw(swatch_indicator_area_);

    gtk_widget_set_tooltip_text(palm_btn_, state_.input_mode_label());
    gtk_widget_queue_draw(palm_icon_area_);

    if (swipe_switch_) {
        const gboolean desired = state_.swipe_to_clear_armed() ? TRUE : FALSE;
        if (gtk_switch_get_active(GTK_SWITCH(swipe_switch_)) != desired) {
            gtk_switch_set_active(GTK_SWITCH(swipe_switch_), desired);
        }
    }

    updating_ui_ = false;
}

} // namespace nb
