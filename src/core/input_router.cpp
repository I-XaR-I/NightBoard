#include "core/input_router.hpp"

namespace nb {

InputRouter::InputRouter(PalmRejectionConfig config) : config_(config) {}

void InputRouter::reset_session() {
    stylus_in_proximity_ = false;
    stylus_down_ = false;
    stylus_seen_in_session_ = false;
    last_stylus_activity_ms_ = -1e9;
    interaction_ = InteractionKind::Idle;
    active_device_ = DeviceKind::Mouse;
    active_pointer_id_ = 0;
    has_rollbackable_touch_stroke_ = false;
    last_touch_stroke_start_ms_ = -1e9;
    suppressed_touch_ids_.clear();
}

void InputRouter::cancel_active_interaction() {
    interaction_ = InteractionKind::Idle;
    stylus_down_ = false;
}

bool InputRouter::is_stylus(DeviceKind kind) const {
    return kind == DeviceKind::StylusPen || kind == DeviceKind::StylusEraser;
}

bool InputRouter::is_touch_blocked(double timestamp_ms) const {
    if (stylus_in_proximity_ || stylus_down_) {
        return true;
    }
    if ((timestamp_ms - last_stylus_activity_ms_) < config_.post_lift_cooldown_ms) {
        return true;
    }
    return false;
}

ToolType InputRouter::resolve_tool(DeviceKind device) const {
    // Hardware stylus eraser tip always overrides to Eraser without changing UI selection.
    if (device == DeviceKind::StylusEraser) {
        return ToolType::Eraser;
    }
    if (space_pan_held_) {
        return ToolType::Hand;
    }
    return active_tool_;
}

void InputRouter::handle_stylus_interrupt(double timestamp_ms, std::vector<RouterAction>& actions) {
    // Case 1: A touch stroke or touch pan is currently in progress when stylus arrives.
    if (interaction_ != InteractionKind::Idle && active_device_ == DeviceKind::Touch) {
        suppressed_touch_ids_.insert(active_pointer_id_);
        if (interaction_ == InteractionKind::Drawing) {
            RouterAction cancel;
            cancel.type = RouterActionType::CancelAndRollbackStroke;
            cancel.rollback_last_committed = false;
            actions.push_back(cancel);
        } else if (interaction_ == InteractionKind::Panning) {
            RouterAction end_pan;
            end_pan.type = RouterActionType::EndPan;
            actions.push_back(end_pan);
        }
        interaction_ = InteractionKind::Idle;
        has_rollbackable_touch_stroke_ = false;
        return;
    }

    // Case 2: A brief palm tap just committed within the stray-touch rollback window.
    if (has_rollbackable_touch_stroke_ &&
        (timestamp_ms - last_touch_stroke_start_ms_) <= config_.stray_touch_rollback_window_ms) {
        RouterAction rollback;
        rollback.type = RouterActionType::CancelAndRollbackStroke;
        rollback.rollback_last_committed = true;
        actions.push_back(rollback);
        has_rollbackable_touch_stroke_ = false;
    }
}

std::vector<RouterAction> InputRouter::process_event(const InputEvent& ev) {
    std::vector<RouterAction> actions;

    if (is_stylus(ev.device)) {
        process_stylus_event(ev, actions);
    } else if (ev.device == DeviceKind::Touch) {
        process_touch_event(ev, actions);
    } else {
        process_mouse_event(ev, actions);
    }

    return actions;
}

void InputRouter::process_stylus_event(const InputEvent& ev, std::vector<RouterAction>& actions) {
    stylus_seen_in_session_ = true;

    switch (ev.phase) {
        case EventPhase::ProximityIn: {
            stylus_in_proximity_ = true;
            last_stylus_activity_ms_ = ev.timestamp_ms;
            handle_stylus_interrupt(ev.timestamp_ms, actions);

            RouterAction hover;
            hover.type = RouterActionType::CursorHover;
            hover.effective_tool = resolve_tool(ev.device);
            hover.screen_pos = ev.pos;
            hover.hover_visible = true;
            actions.push_back(hover);
            break;
        }
        case EventPhase::ProximityOut: {
            stylus_in_proximity_ = false;
            last_stylus_activity_ms_ = ev.timestamp_ms;
            if (stylus_down_ && interaction_ != InteractionKind::Idle && is_stylus(active_device_)) {
                if (interaction_ == InteractionKind::Drawing) {
                    RouterAction end_stroke;
                    end_stroke.type = RouterActionType::EndStroke;
                    end_stroke.effective_tool = active_interaction_tool_;
                    end_stroke.screen_pos = ev.pos;
                    end_stroke.pressure = ev.pressure;
                    actions.push_back(end_stroke);
                } else if (interaction_ == InteractionKind::Panning) {
                    RouterAction end_pan;
                    end_pan.type = RouterActionType::EndPan;
                    actions.push_back(end_pan);
                }
                interaction_ = InteractionKind::Idle;
                stylus_down_ = false;
            }

            RouterAction hover;
            hover.type = RouterActionType::CursorHover;
            hover.effective_tool = resolve_tool(ev.device);
            hover.screen_pos = ev.pos;
            hover.hover_visible = false;
            actions.push_back(hover);
            break;
        }
        case EventPhase::Down: {
            stylus_in_proximity_ = true;
            stylus_down_ = true;
            last_stylus_activity_ms_ = ev.timestamp_ms;
            handle_stylus_interrupt(ev.timestamp_ms, actions);

            const ToolType tool = resolve_tool(ev.device);
            active_device_ = ev.device;
            active_pointer_id_ = ev.pointer_id;
            active_interaction_tool_ = tool;

            if (tool == ToolType::Hand) {
                interaction_ = InteractionKind::Panning;
                last_pan_pos_ = ev.pos;
                RouterAction pan;
                pan.type = RouterActionType::BeginPan;
                pan.effective_tool = ToolType::Hand;
                pan.screen_pos = ev.pos;
                actions.push_back(pan);
            } else {
                interaction_ = InteractionKind::Drawing;
                active_stroke_start_ms_ = ev.timestamp_ms;
                RouterAction begin;
                begin.type = RouterActionType::BeginStroke;
                begin.effective_tool = tool;
                begin.screen_pos = ev.pos;
                begin.pressure = ev.has_pressure ? ev.pressure : 0.5f;
                begin.pressure_sensitive = ev.has_pressure;
                actions.push_back(begin);
            }
            break;
        }
        case EventPhase::Move: {
            stylus_in_proximity_ = true;
            last_stylus_activity_ms_ = ev.timestamp_ms;
            if (!stylus_down_) {
                handle_stylus_interrupt(ev.timestamp_ms, actions);
                RouterAction hover;
                hover.type = RouterActionType::CursorHover;
                hover.effective_tool = resolve_tool(ev.device);
                hover.screen_pos = ev.pos;
                hover.hover_visible = true;
                actions.push_back(hover);
                break;
            }

            if (interaction_ == InteractionKind::Drawing && is_stylus(active_device_)) {
                RouterAction cont;
                cont.type = RouterActionType::ContinueStroke;
                cont.effective_tool = active_interaction_tool_;
                cont.screen_pos = ev.pos;
                cont.pressure = ev.has_pressure ? ev.pressure : 0.5f;
                cont.pressure_sensitive = ev.has_pressure;
                actions.push_back(cont);
            } else if (interaction_ == InteractionKind::Panning && is_stylus(active_device_)) {
                const Vec2 delta = ev.pos - last_pan_pos_;
                last_pan_pos_ = ev.pos;
                RouterAction pan;
                pan.type = RouterActionType::UpdatePan;
                pan.effective_tool = ToolType::Hand;
                pan.screen_pos = ev.pos;
                pan.screen_delta = delta;
                actions.push_back(pan);
            }
            break;
        }
        case EventPhase::Up:
        case EventPhase::Cancel: {
            stylus_down_ = false;
            last_stylus_activity_ms_ = ev.timestamp_ms;

            if (is_stylus(active_device_) && interaction_ != InteractionKind::Idle) {
                if (interaction_ == InteractionKind::Drawing) {
                    RouterAction end_stroke;
                    end_stroke.type = (ev.phase == EventPhase::Cancel)
                                          ? RouterActionType::CancelAndRollbackStroke
                                          : RouterActionType::EndStroke;
                    end_stroke.effective_tool = active_interaction_tool_;
                    end_stroke.screen_pos = ev.pos;
                    end_stroke.pressure = ev.has_pressure ? ev.pressure : 0.5f;
                    actions.push_back(end_stroke);
                } else if (interaction_ == InteractionKind::Panning) {
                    RouterAction end_pan;
                    end_pan.type = RouterActionType::EndPan;
                    actions.push_back(end_pan);
                }
                interaction_ = InteractionKind::Idle;
            }
            break;
        }
    }
}

void InputRouter::process_touch_event(const InputEvent& ev, std::vector<RouterAction>& actions) {
    // Always clean up suppressed touch tracking on release/cancel.
    if (suppressed_touch_ids_.count(ev.pointer_id) > 0) {
        if (ev.phase == EventPhase::Up || ev.phase == EventPhase::Cancel) {
            suppressed_touch_ids_.erase(ev.pointer_id);
        }
        return;
    }

    switch (ev.phase) {
        case EventPhase::Down: {
            // Layer 1: Stylus proximity / active stylus / post-lift cooldown suppression
            if (is_touch_blocked(ev.timestamp_ms)) {
                suppressed_touch_ids_.insert(ev.pointer_id);
                return;
            }

            // Layer 2: Reject oversized palm contact ellipses when reported by hardware
            if (ev.contact_major > 0.0f && ev.contact_major > config_.max_touch_contact_px) {
                suppressed_touch_ids_.insert(ev.pointer_id);
                return;
            }

            // Do not hijack an existing interaction from another pointer
            if (interaction_ != InteractionKind::Idle) {
                suppressed_touch_ids_.insert(ev.pointer_id);
                return;
            }

            // Layer 3: Input mode policy
            ToolType effective_tool = resolve_tool(DeviceKind::Touch);
            if (input_mode_ == InputMode::StylusOnlyDraw) {
                // Strict palm rejection: touch never draws or erases; only pans when Hand tool is active
                if (effective_tool != ToolType::Hand) {
                    suppressed_touch_ids_.insert(ev.pointer_id);
                    return;
                }
            } else if (input_mode_ == InputMode::SmartStylusTouch) {
                // Once a stylus is used in this session, finger touch pans instead of drawing
                if (stylus_seen_in_session_) {
                    effective_tool = ToolType::Hand;
                }
            }
            // InputMode::TouchAndPenDraw allows touch to use active_tool_ (still guarded by Layers 1 & 2)

            active_device_ = DeviceKind::Touch;
            active_pointer_id_ = ev.pointer_id;
            active_interaction_tool_ = effective_tool;

            if (effective_tool == ToolType::Hand) {
                interaction_ = InteractionKind::Panning;
                last_pan_pos_ = ev.pos;
                RouterAction pan;
                pan.type = RouterActionType::BeginPan;
                pan.effective_tool = ToolType::Hand;
                pan.screen_pos = ev.pos;
                actions.push_back(pan);
            } else {
                interaction_ = InteractionKind::Drawing;
                active_stroke_start_ms_ = ev.timestamp_ms;
                has_rollbackable_touch_stroke_ = false;
                RouterAction begin;
                begin.type = RouterActionType::BeginStroke;
                begin.effective_tool = effective_tool;
                begin.screen_pos = ev.pos;
                begin.pressure = 0.5f;
                begin.pressure_sensitive = false;
                actions.push_back(begin);
            }
            break;
        }
        case EventPhase::Move: {
            if (active_device_ != DeviceKind::Touch || active_pointer_id_ != ev.pointer_id) {
                return;
            }
            // If contact suddenly swells into a palm mid-stroke, cancel it cleanly
            if (ev.contact_major > 0.0f && ev.contact_major > config_.max_touch_contact_px) {
                suppressed_touch_ids_.insert(ev.pointer_id);
                if (interaction_ == InteractionKind::Drawing) {
                    RouterAction cancel;
                    cancel.type = RouterActionType::CancelAndRollbackStroke;
                    actions.push_back(cancel);
                } else if (interaction_ == InteractionKind::Panning) {
                    RouterAction end_pan;
                    end_pan.type = RouterActionType::EndPan;
                    actions.push_back(end_pan);
                }
                interaction_ = InteractionKind::Idle;
                return;
            }

            if (interaction_ == InteractionKind::Drawing) {
                RouterAction cont;
                cont.type = RouterActionType::ContinueStroke;
                cont.effective_tool = active_interaction_tool_;
                cont.screen_pos = ev.pos;
                cont.pressure = 0.5f;
                cont.pressure_sensitive = false;
                actions.push_back(cont);
            } else if (interaction_ == InteractionKind::Panning) {
                const Vec2 delta = ev.pos - last_pan_pos_;
                last_pan_pos_ = ev.pos;
                RouterAction pan;
                pan.type = RouterActionType::UpdatePan;
                pan.effective_tool = ToolType::Hand;
                pan.screen_pos = ev.pos;
                pan.screen_delta = delta;
                actions.push_back(pan);
            }
            break;
        }
        case EventPhase::Up:
        case EventPhase::Cancel: {
            if (active_device_ != DeviceKind::Touch || active_pointer_id_ != ev.pointer_id) {
                return;
            }
            if (interaction_ == InteractionKind::Drawing) {
                if (ev.phase == EventPhase::Cancel) {
                    RouterAction cancel;
                    cancel.type = RouterActionType::CancelAndRollbackStroke;
                    actions.push_back(cancel);
                } else {
                    RouterAction end_stroke;
                    end_stroke.type = RouterActionType::EndStroke;
                    end_stroke.effective_tool = active_interaction_tool_;
                    end_stroke.screen_pos = ev.pos;
                    end_stroke.pressure = 0.5f;
                    actions.push_back(end_stroke);

                    // Mark touch stroke as eligible for quick rollback if stylus arrives right after
                    if (active_interaction_tool_ == ToolType::Pen ||
                        active_interaction_tool_ == ToolType::Highlighter) {
                        has_rollbackable_touch_stroke_ = true;
                        last_touch_stroke_start_ms_ = active_stroke_start_ms_;
                    }
                }
            } else if (interaction_ == InteractionKind::Panning) {
                RouterAction end_pan;
                end_pan.type = RouterActionType::EndPan;
                actions.push_back(end_pan);
            }
            interaction_ = InteractionKind::Idle;
            break;
        }
        case EventPhase::ProximityIn:
        case EventPhase::ProximityOut:
            break;
    }
}

void InputRouter::process_mouse_event(const InputEvent& ev, std::vector<RouterAction>& actions) {
    // Recover from drivers that omit GDK_PROXIMITY_OUT after stylus lift
    if (stylus_in_proximity_ && !stylus_down_ &&
        ev.phase == EventPhase::Down &&
        (ev.timestamp_ms - last_stylus_activity_ms_) > 500.0) {
        stylus_in_proximity_ = false;
    }

    // Ignore synthesized mouse events while a real stylus or touch interaction is active
    if (interaction_ != InteractionKind::Idle && active_device_ != DeviceKind::Mouse) {
        return;
    }
    if (stylus_in_proximity_ || stylus_down_) {
        return;
    }

    switch (ev.phase) {
        case EventPhase::Down: {
            // If a prior Mouse Up was missed (e.g. released over a popover/outside window), finish it cleanly
            if (interaction_ == InteractionKind::Drawing) {
                RouterAction end_prev;
                end_prev.type = RouterActionType::EndStroke;
                end_prev.effective_tool = active_interaction_tool_;
                end_prev.screen_pos = ev.pos;
                end_prev.pressure = 0.5f;
                actions.push_back(end_prev);
                interaction_ = InteractionKind::Idle;
            } else if (interaction_ == InteractionKind::Panning) {
                RouterAction end_pan;
                end_pan.type = RouterActionType::EndPan;
                actions.push_back(end_pan);
                interaction_ = InteractionKind::Idle;
            }

            const ToolType tool = resolve_tool(DeviceKind::Mouse);
            active_device_ = DeviceKind::Mouse;
            active_pointer_id_ = ev.pointer_id;
            active_interaction_tool_ = tool;

            if (tool == ToolType::Hand) {
                interaction_ = InteractionKind::Panning;
                last_pan_pos_ = ev.pos;
                RouterAction pan;
                pan.type = RouterActionType::BeginPan;
                pan.effective_tool = ToolType::Hand;
                pan.screen_pos = ev.pos;
                actions.push_back(pan);
            } else {
                interaction_ = InteractionKind::Drawing;
                RouterAction begin;
                begin.type = RouterActionType::BeginStroke;
                begin.effective_tool = tool;
                begin.screen_pos = ev.pos;
                begin.pressure = 0.5f;
                begin.pressure_sensitive = false;
                actions.push_back(begin);
            }
            break;
        }
        case EventPhase::Move: {
            if (interaction_ == InteractionKind::Idle) {
                RouterAction hover;
                hover.type = RouterActionType::CursorHover;
                hover.effective_tool = resolve_tool(DeviceKind::Mouse);
                hover.screen_pos = ev.pos;
                hover.hover_visible = true;
                actions.push_back(hover);
                return;
            }
            if (interaction_ == InteractionKind::Drawing) {
                RouterAction cont;
                cont.type = RouterActionType::ContinueStroke;
                cont.effective_tool = active_interaction_tool_;
                cont.screen_pos = ev.pos;
                cont.pressure = 0.5f;
                cont.pressure_sensitive = false;
                actions.push_back(cont);
            } else if (interaction_ == InteractionKind::Panning) {
                const Vec2 delta = ev.pos - last_pan_pos_;
                last_pan_pos_ = ev.pos;
                RouterAction pan;
                pan.type = RouterActionType::UpdatePan;
                pan.effective_tool = ToolType::Hand;
                pan.screen_pos = ev.pos;
                pan.screen_delta = delta;
                actions.push_back(pan);
            }
            break;
        }
        case EventPhase::Up:
        case EventPhase::Cancel: {
            if (interaction_ == InteractionKind::Drawing) {
                RouterAction end_stroke;
                end_stroke.type = (ev.phase == EventPhase::Cancel)
                                      ? RouterActionType::CancelAndRollbackStroke
                                      : RouterActionType::EndStroke;
                end_stroke.effective_tool = active_interaction_tool_;
                end_stroke.screen_pos = ev.pos;
                end_stroke.pressure = 0.5f;
                actions.push_back(end_stroke);
            } else if (interaction_ == InteractionKind::Panning) {
                RouterAction end_pan;
                end_pan.type = RouterActionType::EndPan;
                actions.push_back(end_pan);
            }
            interaction_ = InteractionKind::Idle;
            break;
        }
        case EventPhase::ProximityOut: {
            RouterAction hover;
            hover.type = RouterActionType::CursorHover;
            hover.hover_visible = false;
            actions.push_back(hover);
            break;
        }
        case EventPhase::ProximityIn:
            break;
    }
}

} // namespace nb
