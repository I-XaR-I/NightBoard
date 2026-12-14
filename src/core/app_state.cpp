#include "core/app_state.hpp"

#include <algorithm>

namespace nb {

AppState::AppState()
    : background_themes_{{
          kDefaultPlainTheme,
          kDefaultDotMatrixTheme,
          kDefaultInfiniteRuledTheme,
      }} {}

void AppState::set_active_tool(ToolType tool) {
    active_tool_ = tool;
    if (tool != ToolType::Eraser) {
        swipe_to_clear_armed_ = false;
    }
}

void AppState::cycle_input_mode() {
    switch (input_mode_) {
        case InputMode::SmartStylusTouch:
            input_mode_ = InputMode::StylusOnlyDraw;
            break;
        case InputMode::StylusOnlyDraw:
            input_mode_ = InputMode::TouchAndPenDraw;
            break;
        case InputMode::TouchAndPenDraw:
            input_mode_ = InputMode::SmartStylusTouch;
            break;
    }
}

void AppState::set_pen_color(ColorRGBA c) {
    c.a = 1.0f;
    pen_color_ = c;
}

void AppState::set_pen_width(float w) {
    pen_width_ = std::clamp(w, kPenWidthMin, kPenWidthMax);
}

void AppState::set_highlighter_color(ColorRGBA c) {
    c.a = kHighlighterAlpha;
    highlighter_color_ = c;
}

void AppState::set_highlighter_width(float w) {
    highlighter_width_ = std::clamp(w, kHighlighterWidthMin, kHighlighterWidthMax);
}

void AppState::set_eraser_radius(float r) {
    eraser_radius_ = std::clamp(r, kEraserRadiusMin, kEraserRadiusMax);
}

std::size_t AppState::style_index(BackgroundStyle style) {
    switch (style) {
        case BackgroundStyle::Plain:
            return 0;
        case BackgroundStyle::DotMatrix:
            return 1;
        case BackgroundStyle::InfiniteRuled:
            return 2;
    }
    return 0;
}

BackgroundTheme AppState::background_theme(BackgroundStyle style) const {
    return background_themes_[style_index(style)];
}

BackgroundTheme AppState::active_background_theme() const {
    return background_themes_[style_index(background_style_)];
}

void AppState::set_background_primary(BackgroundStyle style, ColorRGBA c) {
    c.a = 1.0f;
    background_themes_[style_index(style)].primary = c;
}

void AppState::set_background_secondary(BackgroundStyle style, ColorRGBA c) {
    c.a = 1.0f;
    background_themes_[style_index(style)].secondary = c;
}

void AppState::reset_background_theme(BackgroundStyle style) {
    switch (style) {
        case BackgroundStyle::Plain:
            background_themes_[0] = kDefaultPlainTheme;
            break;
        case BackgroundStyle::DotMatrix:
            background_themes_[1] = kDefaultDotMatrixTheme;
            break;
        case BackgroundStyle::InfiniteRuled:
            background_themes_[2] = kDefaultInfiniteRuledTheme;
            break;
    }
}

const char* AppState::input_mode_label() const {
    switch (input_mode_) {
        case InputMode::SmartStylusTouch:
            return "Palm Rejection: Smart (Stylus Draws, Touch Pans)";
        case InputMode::StylusOnlyDraw:
            return "Palm Rejection: Strict (Stylus-Only Draw)";
        case InputMode::TouchAndPenDraw:
            return "Palm Rejection: Touch + Stylus Draw";
    }
    return "Palm Rejection";
}

const char* AppState::background_style_label(BackgroundStyle style) {
    switch (style) {
        case BackgroundStyle::Plain:
            return "Plain";
        case BackgroundStyle::DotMatrix:
            return "Dot Matrix";
        case BackgroundStyle::InfiniteRuled:
            return "Infinite Ruled";
    }
    return "Plain";
}

const char* AppState::background_secondary_color_label(BackgroundStyle style) {
    switch (style) {
        case BackgroundStyle::Plain:
            return "Secondary Tone";
        case BackgroundStyle::DotMatrix:
            return "Dot Color";
        case BackgroundStyle::InfiniteRuled:
            return "Line Color";
    }
    return "Secondary Color";
}

} // namespace nb
