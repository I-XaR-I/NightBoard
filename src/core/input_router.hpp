#pragma once

#include "core/types.hpp"

#include <cstdint>
#include <unordered_set>
#include <vector>

namespace nb {

struct PalmRejectionConfig {
    double post_lift_cooldown_ms = 400.0;
    double stray_touch_rollback_window_ms = 80.0;
    float max_touch_contact_px = 38.0f;
};

enum class RouterActionType : uint8_t {
    None = 0,
    BeginStroke,
    ContinueStroke,
    EndStroke,
    CancelAndRollbackStroke,
    BeginPan,
    UpdatePan,
    EndPan,
    CursorHover
};

struct RouterAction {
    RouterActionType type = RouterActionType::None;
    ToolType effective_tool = ToolType::Pen;
    Vec2 screen_pos{};
    Vec2 screen_delta{};
    float pressure = 0.5f;
    bool pressure_sensitive = false;
    bool rollback_last_committed = false;
    bool hover_visible = false;
};

// Deterministic input & palm-rejection state machine decoupled from GTK/GDK.
class InputRouter {
public:
    explicit InputRouter(PalmRejectionConfig config = {});

    void set_active_tool(ToolType tool) { active_tool_ = tool; }
    [[nodiscard]] ToolType active_tool() const { return active_tool_; }

    void set_input_mode(InputMode mode) { input_mode_ = mode; }
    [[nodiscard]] InputMode input_mode() const { return input_mode_; }

    void set_space_pan_held(bool held) { space_pan_held_ = held; }
    [[nodiscard]] bool space_pan_held() const { return space_pan_held_; }

    [[nodiscard]] bool stylus_in_proximity() const { return stylus_in_proximity_; }
    [[nodiscard]] bool stylus_seen_in_session() const { return stylus_seen_in_session_; }

    void reset_session();
    void cancel_active_interaction();

    [[nodiscard]] std::vector<RouterAction> process_event(const InputEvent& ev);

private:
    enum class InteractionKind : uint8_t {
        Idle = 0,
        Drawing,
        Panning
    };

    [[nodiscard]] bool is_stylus(DeviceKind kind) const;
    [[nodiscard]] bool is_touch_blocked(double timestamp_ms) const;
    [[nodiscard]] ToolType resolve_tool(DeviceKind device) const;

    void handle_stylus_interrupt(double timestamp_ms, std::vector<RouterAction>& actions);
    void process_stylus_event(const InputEvent& ev, std::vector<RouterAction>& actions);
    void process_touch_event(const InputEvent& ev, std::vector<RouterAction>& actions);
    void process_mouse_event(const InputEvent& ev, std::vector<RouterAction>& actions);

    PalmRejectionConfig config_;
    ToolType active_tool_ = ToolType::Pen;
    InputMode input_mode_ = InputMode::SmartStylusTouch;
    bool space_pan_held_ = false;

    bool stylus_in_proximity_ = false;
    bool stylus_down_ = false;
    bool stylus_seen_in_session_ = false;
    double last_stylus_activity_ms_ = -1e9;

    InteractionKind interaction_ = InteractionKind::Idle;
    DeviceKind active_device_ = DeviceKind::Mouse;
    uint64_t active_pointer_id_ = 0;
    ToolType active_interaction_tool_ = ToolType::Pen;
    Vec2 last_pan_pos_{};
    double active_stroke_start_ms_ = -1e9;

    // Tracks a touch stroke that just finished so an arriving stylus within
    // stray_touch_rollback_window_ms can cleanly roll back a palm dot.
    bool has_rollbackable_touch_stroke_ = false;
    double last_touch_stroke_start_ms_ = -1e9;

    // Any touch sequence rejected on Down remains suppressed until Up/Cancel.
    std::unordered_set<uint64_t> suppressed_touch_ids_;
};

} // namespace nb
