#pragma once

#include "core/types.hpp"

#include <array>
#include <cstddef>

namespace nb {

class AppState {
public:
    static constexpr float kHighlighterAlpha = 0.36f;

    static constexpr float kPenWidthMin = 1.0f;
    static constexpr float kPenWidthMax = 18.0f;
    static constexpr float kHighlighterWidthMin = 8.0f;
    static constexpr float kHighlighterWidthMax = 48.0f;
    static constexpr float kEraserRadiusMin = 6.0f;
    static constexpr float kEraserRadiusMax = 64.0f;

    static constexpr float kSwipeClearMinDistancePx = 220.0f;

    static constexpr BackgroundTheme kDefaultPlainTheme{
        ColorRGBA::from_hex(0x161A1E), // Matte dark charcoal
        ColorRGBA::from_hex(0x161A1E), // Pure flat matte by default (user can add secondary gradient tone)
    };
    static constexpr BackgroundTheme kDefaultDotMatrixTheme{
        ColorRGBA::from_hex(0x161A1E), // Matte dark charcoal
        ColorRGBA::from_hex(0x36414F), // Crisp subtle slate dots
    };
    static constexpr BackgroundTheme kDefaultInfiniteRuledTheme{
        ColorRGBA::from_hex(0x161A1E), // Matte dark charcoal
        ColorRGBA::from_hex(0x27313D), // Crisp subtle horizontal rule lines
    };

    AppState();

    [[nodiscard]] ToolType active_tool() const { return active_tool_; }
    void set_active_tool(ToolType tool);

    [[nodiscard]] InputMode input_mode() const { return input_mode_; }
    void set_input_mode(InputMode mode) { input_mode_ = mode; }
    void cycle_input_mode();

    // Pen properties
    [[nodiscard]] ColorRGBA pen_color() const { return pen_color_; }
    void set_pen_color(ColorRGBA c);
    [[nodiscard]] float pen_width() const { return pen_width_; }
    void set_pen_width(float w);

    // Highlighter properties
    [[nodiscard]] ColorRGBA highlighter_color() const { return highlighter_color_; }
    void set_highlighter_color(ColorRGBA c);
    [[nodiscard]] float highlighter_width() const { return highlighter_width_; }
    void set_highlighter_width(float w);

    // Eraser properties & Swipe-to-Clear mode
    [[nodiscard]] float eraser_radius() const { return eraser_radius_; }
    void set_eraser_radius(float r);

    [[nodiscard]] bool swipe_to_clear_armed() const { return swipe_to_clear_armed_; }
    void set_swipe_to_clear_armed(bool armed) { swipe_to_clear_armed_ = armed; }

    // Background settings (independent 2-color theme per style)
    [[nodiscard]] BackgroundStyle background_style() const { return background_style_; }
    void set_background_style(BackgroundStyle style) { background_style_ = style; }

    [[nodiscard]] BackgroundTheme background_theme(BackgroundStyle style) const;
    [[nodiscard]] BackgroundTheme active_background_theme() const;
    void set_background_primary(BackgroundStyle style, ColorRGBA c);
    void set_background_secondary(BackgroundStyle style, ColorRGBA c);
    void reset_background_theme(BackgroundStyle style);

    [[nodiscard]] const char* input_mode_label() const;
    [[nodiscard]] static const char* background_style_label(BackgroundStyle style);
    [[nodiscard]] static const char* background_secondary_color_label(BackgroundStyle style);

private:
    static std::size_t style_index(BackgroundStyle style);

    ToolType active_tool_ = ToolType::Pen;
    InputMode input_mode_ = InputMode::SmartStylusTouch;

    ColorRGBA pen_color_ = ColorRGBA::from_hex(0xF2F4F8, 1.0f);
    float pen_width_ = 3.5f;

    ColorRGBA highlighter_color_ = ColorRGBA::from_hex(0xFACC15, kHighlighterAlpha);
    float highlighter_width_ = 24.0f;

    float eraser_radius_ = 24.0f;
    bool swipe_to_clear_armed_ = false;

    BackgroundStyle background_style_ = BackgroundStyle::Plain;
    std::array<BackgroundTheme, 3> background_themes_;
};

} // namespace nb
