#pragma once

#include "core/types.hpp"

#include <array>
#include <cstddef>

namespace nb {

struct ColorPreset {
    const char* name;
    ColorRGBA color;
};

class AppState {
public:
    static constexpr ColorRGBA kBoardBackground{0.086f, 0.102f, 0.118f, 1.0f}; // #161A1E
    static constexpr float kHighlighterAlpha = 0.36f;

    static constexpr std::array<ColorPreset, 5> kPenColors{{
        {"Chalk White", {0.949f, 0.957f, 0.973f, 1.0f}}, // #F2F4F8
        {"Warm Yellow", {0.957f, 0.827f, 0.369f, 1.0f}}, // #F4D35E
        {"Sky Cyan",    {0.357f, 0.753f, 0.922f, 1.0f}}, // #5BC0EB
        {"Coral Red",   {0.933f, 0.424f, 0.302f, 1.0f}}, // #EE6C4D
        {"Soft Mint",   {0.482f, 0.827f, 0.537f, 1.0f}}, // #7BD389
    }};

    static constexpr std::array<ColorPreset, 4> kHighlighterColors{{
        {"Yellow Glow", {0.976f, 0.878f, 0.294f, kHighlighterAlpha}}, // #F9E04B
        {"Cyan Glow",   {0.298f, 0.788f, 0.941f, kHighlighterAlpha}}, // #4CC9F0
        {"Rose Glow",   {0.969f, 0.498f, 0.620f, kHighlighterAlpha}}, // #F77F9E
        {"Mint Glow",   {0.502f, 0.929f, 0.600f, kHighlighterAlpha}}, // #80ED99
    }};

    static constexpr std::array<float, 4> kPenWidths{2.0f, 3.5f, 6.0f, 10.0f};
    static constexpr std::array<float, 3> kHighlighterWidths{16.0f, 24.0f, 36.0f};
    static constexpr std::array<float, 3> kEraserRadii{12.0f, 24.0f, 42.0f};

    [[nodiscard]] ToolType active_tool() const { return active_tool_; }
    void set_active_tool(ToolType tool) { active_tool_ = tool; }

    [[nodiscard]] InputMode input_mode() const { return input_mode_; }
    void set_input_mode(InputMode mode) { input_mode_ = mode; }
    void cycle_input_mode();

    [[nodiscard]] std::size_t pen_color_index() const { return pen_color_idx_; }
    void set_pen_color_index(std::size_t idx);
    [[nodiscard]] ColorRGBA pen_color() const { return kPenColors[pen_color_idx_].color; }

    [[nodiscard]] std::size_t pen_width_index() const { return pen_width_idx_; }
    void set_pen_width_index(std::size_t idx);
    [[nodiscard]] float pen_width() const { return kPenWidths[pen_width_idx_]; }

    [[nodiscard]] std::size_t highlighter_color_index() const { return highlighter_color_idx_; }
    void set_highlighter_color_index(std::size_t idx);
    [[nodiscard]] ColorRGBA highlighter_color() const { return kHighlighterColors[highlighter_color_idx_].color; }

    [[nodiscard]] std::size_t highlighter_width_index() const { return highlighter_width_idx_; }
    void set_highlighter_width_index(std::size_t idx);
    [[nodiscard]] float highlighter_width() const { return kHighlighterWidths[highlighter_width_idx_]; }

    [[nodiscard]] std::size_t eraser_size_index() const { return eraser_size_idx_; }
    void set_eraser_size_index(std::size_t idx);
    [[nodiscard]] float eraser_radius() const { return kEraserRadii[eraser_size_idx_]; }

    [[nodiscard]] const char* input_mode_label() const;

private:
    ToolType active_tool_ = ToolType::Pen;
    InputMode input_mode_ = InputMode::SmartStylusTouch;

    std::size_t pen_color_idx_ = 0;
    std::size_t pen_width_idx_ = 1;         // 3.5 px default
    std::size_t highlighter_color_idx_ = 0;
    std::size_t highlighter_width_idx_ = 1; // 24 px default
    std::size_t eraser_size_idx_ = 1;       // 24 px radius default
};

} // namespace nb
