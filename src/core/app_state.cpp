#include "core/app_state.hpp"

namespace nb {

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

void AppState::set_pen_color_index(std::size_t idx) {
    if (idx < kPenColors.size()) {
        pen_color_idx_ = idx;
    }
}

void AppState::set_pen_width_index(std::size_t idx) {
    if (idx < kPenWidths.size()) {
        pen_width_idx_ = idx;
    }
}

void AppState::set_highlighter_color_index(std::size_t idx) {
    if (idx < kHighlighterColors.size()) {
        highlighter_color_idx_ = idx;
    }
}

void AppState::set_highlighter_width_index(std::size_t idx) {
    if (idx < kHighlighterWidths.size()) {
        highlighter_width_idx_ = idx;
    }
}

void AppState::set_eraser_size_index(std::size_t idx) {
    if (idx < kEraserRadii.size()) {
        eraser_size_idx_ = idx;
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

} // namespace nb
