#include "ui/toolbar.hpp"

#include <cstddef>
#include <utility>

namespace nb {

namespace {

constexpr ColorRGBA kIconActive{0.96f, 0.97f, 0.99f, 1.0f};
constexpr ColorRGBA kIconInactive{0.72f, 0.76f, 0.82f, 0.90f};

struct SwatchData {
    Toolbar* toolbar = nullptr;
    AppState* state = nullptr;
    bool is_highlighter = false;
    std::size_t index = 0;
};

struct SizeData {
    Toolbar* toolbar = nullptr;
    AppState* state = nullptr;
    ToolType tool = ToolType::Pen;
    std::size_t index = 0;
};

void draw_tool_icon_cb(GtkDrawingArea* /*area*/, cairo_t* cr, int w, int h, gpointer user_data) {
    auto* binding = static_cast<std::pair<AppState*, std::pair<ToolType, IconKind>>*>(user_data);
    const bool active = (binding->first->active_tool() == binding->second.first);
    draw_geometric_icon(cr, binding->second.second, static_cast<double>(w), static_cast<double>(h),
                        active ? kIconActive : kIconInactive);
}

void draw_indicator_cb(GtkDrawingArea* /*area*/, cairo_t* cr, int w, int h, gpointer user_data) {
    auto* state = static_cast<AppState*>(user_data);
    const ToolType t = state->active_tool();
    if (t == ToolType::Pen) {
        draw_color_swatch(cr, static_cast<double>(w), static_cast<double>(h), state->pen_color(), false);
    } else if (t == ToolType::Highlighter) {
        draw_color_swatch(cr, static_cast<double>(w), static_cast<double>(h), state->highlighter_color(), false);
    } else if (t == ToolType::Eraser) {
        const double r = 4.0 + static_cast<double>(state->eraser_size_index()) * 3.0;
        draw_size_dot(cr, static_cast<double>(w), static_cast<double>(h), r, kIconActive, true);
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
            color = {0.357f, 0.753f, 0.922f, 0.95f}; // Subtle cyan accent
            break;
        case InputMode::StylusOnlyDraw:
            kind = IconKind::PalmStrict;
            color = {0.957f, 0.827f, 0.369f, 0.95f}; // Subtle amber accent
            break;
        case InputMode::TouchAndPenDraw:
            kind = IconKind::PalmTouch;
            color = kIconInactive;
            break;
    }
    draw_geometric_icon(cr, kind, static_cast<double>(w), static_cast<double>(h), color);
}

void draw_swatch_btn_cb(GtkDrawingArea* /*area*/, cairo_t* cr, int w, int h, gpointer user_data) {
    auto* d = static_cast<SwatchData*>(user_data);
    if (d->is_highlighter) {
        const bool sel = (d->state->highlighter_color_index() == d->index);
        draw_color_swatch(cr, static_cast<double>(w), static_cast<double>(h),
                          AppState::kHighlighterColors[d->index].color, sel);
    } else {
        const bool sel = (d->state->pen_color_index() == d->index);
        draw_color_swatch(cr, static_cast<double>(w), static_cast<double>(h),
                          AppState::kPenColors[d->index].color, sel);
    }
}

void draw_size_btn_cb(GtkDrawingArea* /*area*/, cairo_t* cr, int w, int h, gpointer user_data) {
    auto* d = static_cast<SizeData*>(user_data);
    double r = 4.0;
    bool sel = false;
    if (d->tool == ToolType::Pen) {
        r = 2.5 + static_cast<double>(d->index) * 2.4;
        sel = (d->state->pen_width_index() == d->index);
    } else if (d->tool == ToolType::Highlighter) {
        r = 5.0 + static_cast<double>(d->index) * 3.0;
        sel = (d->state->highlighter_width_index() == d->index);
    } else {
        r = 4.5 + static_cast<double>(d->index) * 3.2;
        sel = (d->state->eraser_size_index() == d->index);
    }
    draw_size_dot(cr, static_cast<double>(w), static_cast<double>(h), r, kIconActive, sel);
}

} // namespace

Toolbar::Toolbar(AppState& state, std::function<void()> on_state_changed)
    : state_(state), on_state_changed_(std::move(on_state_changed)) {
    container_ = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 4);
    gtk_widget_add_css_class(container_, "nb-toolbar");
    gtk_widget_set_halign(container_, GTK_ALIGN_CENTER);
    gtk_widget_set_valign(container_, GTK_ALIGN_END);
    gtk_widget_set_margin_bottom(container_, 18);

    pen_btn_ = create_tool_button(ToolType::Pen, IconKind::Pen, "Pen (1) — click again for color & size");
    highlighter_btn_ = create_tool_button(
        ToolType::Highlighter, IconKind::Highlighter, "Highlighter (2) — click again for color & size");
    eraser_btn_ = create_tool_button(ToolType::Eraser, IconKind::Eraser, "Eraser (3) — click again for size");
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
    gtk_widget_set_tooltip_text(options_menu_btn_, "Tool Color & Size");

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

    popover_box_ = gtk_box_new(GTK_ORIENTATION_VERTICAL, 8);
    gtk_popover_set_child(GTK_POPOVER(popover_), popover_box_);
    gtk_menu_button_set_popover(GTK_MENU_BUTTON(options_menu_btn_), popover_);

    g_signal_connect(
        popover_, "show",
        G_CALLBACK(+[](GtkWidget* /*pop*/, gpointer data) {
            static_cast<Toolbar*>(data)->rebuild_popover_contents();
        }),
        this);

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

    g_signal_connect(
        palm_btn_, "clicked",
        G_CALLBACK(+[](GtkButton* /*btn*/, gpointer data) {
            static_cast<Toolbar*>(data)->on_palm_mode_clicked();
        }),
        this);
    gtk_box_append(GTK_BOX(container_), palm_btn_);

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

    auto* draw_data = new std::pair<AppState*, std::pair<ToolType, IconKind>>(&state_, {tool, icon});
    gtk_drawing_area_set_draw_func(
        GTK_DRAWING_AREA(area),
        draw_tool_icon_cb,
        draw_data,
        +[](gpointer p) {
            delete static_cast<std::pair<AppState*, std::pair<ToolType, IconKind>>*>(p);
        });
    gtk_button_set_child(GTK_BUTTON(btn), area);

    auto* click_data = new std::pair<Toolbar*, ToolType>(this, tool);
    g_signal_connect_data(
        btn, "clicked",
        G_CALLBACK(+[](GtkButton* /*b*/, gpointer data) {
            auto* pair = static_cast<std::pair<Toolbar*, ToolType>*>(data);
            pair->first->on_tool_clicked(pair->second);
        }),
        click_data,
        +[](gpointer p, GClosure* /*closure*/) {
            delete static_cast<std::pair<Toolbar*, ToolType>*>(p);
        },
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

    // Re-clicking active Pen, Highlighter, or Eraser opens its color/size popover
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

void Toolbar::rebuild_popover_contents() {
    // Clear existing popover children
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

    // Color swatches row for Pen & Highlighter
    if (tool == ToolType::Pen || tool == ToolType::Highlighter) {
        const bool is_hl = (tool == ToolType::Highlighter);
        const std::size_t count = is_hl ? AppState::kHighlighterColors.size() : AppState::kPenColors.size();

        GtkWidget* lbl = gtk_label_new("COLOR");
        gtk_widget_add_css_class(lbl, "nb-popover-section-label");
        gtk_widget_set_halign(lbl, GTK_ALIGN_START);
        gtk_box_append(GTK_BOX(popover_box_), lbl);

        GtkWidget* row = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 4);
        for (std::size_t i = 0; i < count; ++i) {
            GtkWidget* btn = gtk_button_new();
            gtk_widget_add_css_class(btn, "nb-swatch-btn");
            gtk_widget_set_tooltip_text(
                btn, is_hl ? AppState::kHighlighterColors[i].name : AppState::kPenColors[i].name);

            GtkWidget* area = gtk_drawing_area_new();
            gtk_drawing_area_set_content_width(GTK_DRAWING_AREA(area), 26);
            gtk_drawing_area_set_content_height(GTK_DRAWING_AREA(area), 26);

            auto* draw_data = new SwatchData{this, &state_, is_hl, i};
            gtk_drawing_area_set_draw_func(
                GTK_DRAWING_AREA(area), draw_swatch_btn_cb, draw_data,
                +[](gpointer p) { delete static_cast<SwatchData*>(p); });
            gtk_button_set_child(GTK_BUTTON(btn), area);

            auto* click_data = new SwatchData{this, &state_, is_hl, i};
            g_signal_connect_data(
                btn, "clicked",
                G_CALLBACK(+[](GtkButton* /*b*/, gpointer data) {
                    auto* d = static_cast<SwatchData*>(data);
                    if (d->is_highlighter) {
                        d->state->set_highlighter_color_index(d->index);
                    } else {
                        d->state->set_pen_color_index(d->index);
                    }
                    d->toolbar->refresh();
                    if (d->toolbar->on_state_changed_) {
                        d->toolbar->on_state_changed_();
                    }
                    gtk_popover_popdown(GTK_POPOVER(d->toolbar->popover_));
                }),
                click_data,
                +[](gpointer p, GClosure* /*c*/) { delete static_cast<SwatchData*>(p); },
                static_cast<GConnectFlags>(0));

            gtk_box_append(GTK_BOX(row), btn);
        }
        gtk_box_append(GTK_BOX(popover_box_), row);
    }

    // Size presets row for Pen, Highlighter, and Eraser
    {
        GtkWidget* lbl = gtk_label_new(tool == ToolType::Eraser ? "ERASER SIZE" : "STROKE SIZE");
        gtk_widget_add_css_class(lbl, "nb-popover-section-label");
        gtk_widget_set_halign(lbl, GTK_ALIGN_START);
        gtk_box_append(GTK_BOX(popover_box_), lbl);

        std::size_t count = AppState::kPenWidths.size();
        std::size_t current_idx = state_.pen_width_index();
        if (tool == ToolType::Highlighter) {
            count = AppState::kHighlighterWidths.size();
            current_idx = state_.highlighter_width_index();
        } else if (tool == ToolType::Eraser) {
            count = AppState::kEraserRadii.size();
            current_idx = state_.eraser_size_index();
        }

        GtkWidget* row = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 4);
        for (std::size_t i = 0; i < count; ++i) {
            GtkWidget* btn = gtk_button_new();
            gtk_widget_add_css_class(btn, "nb-size-btn");
            if (i == current_idx) {
                gtk_widget_add_css_class(btn, "selected");
            }

            GtkWidget* area = gtk_drawing_area_new();
            gtk_drawing_area_set_content_width(GTK_DRAWING_AREA(area), 28);
            gtk_drawing_area_set_content_height(GTK_DRAWING_AREA(area), 28);

            auto* draw_data = new SizeData{this, &state_, tool, i};
            gtk_drawing_area_set_draw_func(
                GTK_DRAWING_AREA(area), draw_size_btn_cb, draw_data,
                +[](gpointer p) { delete static_cast<SizeData*>(p); });
            gtk_button_set_child(GTK_BUTTON(btn), area);

            auto* click_data = new SizeData{this, &state_, tool, i};
            g_signal_connect_data(
                btn, "clicked",
                G_CALLBACK(+[](GtkButton* /*b*/, gpointer data) {
                    auto* d = static_cast<SizeData*>(data);
                    if (d->tool == ToolType::Pen) {
                        d->state->set_pen_width_index(d->index);
                    } else if (d->tool == ToolType::Highlighter) {
                        d->state->set_highlighter_width_index(d->index);
                    } else if (d->tool == ToolType::Eraser) {
                        d->state->set_eraser_size_index(d->index);
                    }
                    d->toolbar->refresh();
                    if (d->toolbar->on_state_changed_) {
                        d->toolbar->on_state_changed_();
                    }
                    gtk_popover_popdown(GTK_POPOVER(d->toolbar->popover_));
                }),
                click_data,
                +[](gpointer p, GClosure* /*c*/) { delete static_cast<SizeData*>(p); },
                static_cast<GConnectFlags>(0));

            gtk_box_append(GTK_BOX(row), btn);
        }
        gtk_box_append(GTK_BOX(popover_box_), row);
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

    updating_ui_ = false;
}

} // namespace nb
