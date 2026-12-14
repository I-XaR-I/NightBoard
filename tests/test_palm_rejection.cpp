#include "core/input_router.hpp"
#include "test_framework.hpp"

using namespace nb;

namespace {

InputEvent make_stylus(EventPhase phase, Vec2 pos, double ts_ms,
                       DeviceKind kind = DeviceKind::StylusPen, float pressure = 0.6f) {
    InputEvent ev;
    ev.device = kind;
    ev.phase = phase;
    ev.pointer_id = 1;
    ev.pos = pos;
    ev.pressure = pressure;
    ev.has_pressure = true;
    ev.timestamp_ms = ts_ms;
    return ev;
}

InputEvent make_touch(EventPhase phase, uint64_t id, Vec2 pos, double ts_ms,
                      float contact_major = 10.0f) {
    InputEvent ev;
    ev.device = DeviceKind::Touch;
    ev.phase = phase;
    ev.pointer_id = id;
    ev.pos = pos;
    ev.timestamp_ms = ts_ms;
    ev.contact_major = contact_major;
    return ev;
}

InputEvent make_mouse(EventPhase phase, Vec2 pos, double ts_ms) {
    InputEvent ev;
    ev.device = DeviceKind::Mouse;
    ev.phase = phase;
    ev.pointer_id = 0;
    ev.pos = pos;
    ev.timestamp_ms = ts_ms;
    return ev;
}

} // namespace

NB_TEST(palm_rejection_stylus_proximity_blocks_touch) {
    InputRouter router;
    router.set_active_tool(ToolType::Pen);
    router.set_input_mode(InputMode::TouchAndPenDraw);

    auto a1 = router.process_event(make_stylus(EventPhase::ProximityIn, {100, 100}, 1000.0));
    NB_EXPECT(router.stylus_in_proximity());
    NB_EXPECT(a1.size() == 1 && a1[0].type == RouterActionType::CursorHover);

    // Palm touches down while stylus is hovering in proximity
    auto a2 = router.process_event(make_touch(EventPhase::Down, 42, {180, 220}, 1010.0));
    NB_EXPECT(a2.empty());

    auto a3 = router.process_event(make_touch(EventPhase::Move, 42, {185, 225}, 1020.0));
    NB_EXPECT(a3.empty());

    // Stylus draws normally
    auto a4 = router.process_event(make_stylus(EventPhase::Down, {100, 100}, 1030.0));
    NB_EXPECT(a4.size() == 1 && a4[0].type == RouterActionType::BeginStroke);
    NB_EXPECT(a4[0].pressure_sensitive);
}

NB_TEST(palm_rejection_post_lift_cooldown_and_persistent_palm) {
    InputRouter router;
    router.set_active_tool(ToolType::Pen);
    router.set_input_mode(InputMode::TouchAndPenDraw);

    // Stylus draws and lifts + exits proximity at t = 1000 ms
    (void)router.process_event(make_stylus(EventPhase::Down, {10, 10}, 900.0));
    (void)router.process_event(make_stylus(EventPhase::Up, {20, 20}, 990.0));
    (void)router.process_event(make_stylus(EventPhase::ProximityOut, {20, 20}, 1000.0));
    NB_EXPECT(!router.stylus_in_proximity());

    // Touch within 400 ms cooldown (at 1250 ms) is blocked
    auto blocked_down = router.process_event(make_touch(EventPhase::Down, 7, {50, 50}, 1250.0));
    NB_EXPECT(blocked_down.empty());

    // That same resting palm continues moving AFTER cooldown expires (at 1600 ms) — must remain blocked!
    auto still_blocked = router.process_event(make_touch(EventPhase::Move, 7, {55, 55}, 1600.0));
    NB_EXPECT(still_blocked.empty());

    // Release suppressed palm
    auto release = router.process_event(make_touch(EventPhase::Up, 7, {55, 55}, 1610.0));
    NB_EXPECT(release.empty());

    // Fresh finger touch after cooldown (1650 ms) succeeds
    auto fresh = router.process_event(make_touch(EventPhase::Down, 8, {60, 60}, 1650.0));
    NB_EXPECT(fresh.size() == 1 && fresh[0].type == RouterActionType::BeginStroke);
}

NB_TEST(palm_rejection_stray_touch_active_and_committed_rollback) {
    InputRouter router;
    router.set_active_tool(ToolType::Pen);
    router.set_input_mode(InputMode::TouchAndPenDraw);

    // Case A: Palm touches down slightly before stylus enters proximity
    auto t_down = router.process_event(make_touch(EventPhase::Down, 10, {200, 200}, 1000.0));
    NB_EXPECT(t_down.size() == 1 && t_down[0].type == RouterActionType::BeginStroke);

    auto p_in = router.process_event(make_stylus(EventPhase::ProximityIn, {120, 120}, 1045.0));
    NB_EXPECT(p_in.size() == 2);
    NB_EXPECT(p_in[0].type == RouterActionType::CancelAndRollbackStroke);
    NB_EXPECT(!p_in[0].rollback_last_committed);
    NB_EXPECT(p_in[1].type == RouterActionType::CursorHover);

    // Further moves from that cancelled palm are ignored
    auto t_move = router.process_event(make_touch(EventPhase::Move, 10, {205, 205}, 1055.0));
    NB_EXPECT(t_move.empty());
    (void)router.process_event(make_touch(EventPhase::Up, 10, {205, 205}, 1060.0));
    (void)router.process_event(make_stylus(EventPhase::ProximityOut, {120, 120}, 1100.0));

    // Case B: Brief palm dot commits at t = 2000..2025 ms, then stylus lands at 2060 ms (<= 80 ms)
    auto t2_down = router.process_event(make_touch(EventPhase::Down, 11, {210, 210}, 2000.0));
    NB_EXPECT(t2_down.size() == 1 && t2_down[0].type == RouterActionType::BeginStroke);
    auto t2_up = router.process_event(make_touch(EventPhase::Up, 11, {211, 211}, 2025.0));
    NB_EXPECT(t2_up.size() == 1 && t2_up[0].type == RouterActionType::EndStroke);

    auto s_down = router.process_event(make_stylus(EventPhase::Down, {100, 100}, 2060.0));
    NB_EXPECT(s_down.size() == 2);
    NB_EXPECT(s_down[0].type == RouterActionType::CancelAndRollbackStroke);
    NB_EXPECT(s_down[0].rollback_last_committed);
    NB_EXPECT(s_down[1].type == RouterActionType::BeginStroke);

    // Case C: Legitimate touch stroke older than 80 ms is NOT rolled back
    (void)router.process_event(make_stylus(EventPhase::Up, {110, 110}, 2100.0));
    (void)router.process_event(make_stylus(EventPhase::ProximityOut, {110, 110}, 2100.0));

    (void)router.process_event(make_touch(EventPhase::Down, 12, {300, 300}, 3000.0));
    (void)router.process_event(make_touch(EventPhase::Up, 12, {350, 350}, 3050.0));

    auto s_later = router.process_event(make_stylus(EventPhase::Down, {100, 100}, 3150.0));
    NB_EXPECT(s_later.size() == 1 && s_later[0].type == RouterActionType::BeginStroke);
}

NB_TEST(palm_rejection_hardware_eraser_override_and_modes) {
    InputRouter router;
    router.set_active_tool(ToolType::Pen);
    router.set_input_mode(InputMode::SmartStylusTouch);

    // Flipped stylus eraser overrides to Eraser without changing active_tool()
    auto e_down = router.process_event(
        make_stylus(EventPhase::Down, {50, 50}, 100.0, DeviceKind::StylusEraser));
    NB_EXPECT(e_down.size() == 1);
    NB_EXPECT(e_down[0].type == RouterActionType::BeginStroke);
    NB_EXPECT(e_down[0].effective_tool == ToolType::Eraser);
    NB_EXPECT(router.active_tool() == ToolType::Pen);

    (void)router.process_event(
        make_stylus(EventPhase::Up, {60, 60}, 150.0, DeviceKind::StylusEraser));
    (void)router.process_event(
        make_stylus(EventPhase::ProximityOut, {60, 60}, 160.0, DeviceKind::StylusEraser));

    // In SmartStylusTouch, once stylus has been seen, touch after cooldown routes to Pan
    auto smart_touch = router.process_event(make_touch(EventPhase::Down, 20, {100, 100}, 700.0));
    NB_EXPECT(smart_touch.size() == 1 && smart_touch[0].type == RouterActionType::BeginPan);
    (void)router.process_event(make_touch(EventPhase::Up, 20, {120, 100}, 720.0));

    // In StylusOnlyDraw, touch is strictly ignored while Pen is active
    router.set_input_mode(InputMode::StylusOnlyDraw);
    auto strict_touch = router.process_event(make_touch(EventPhase::Down, 21, {100, 100}, 800.0));
    NB_EXPECT(strict_touch.empty());
    (void)router.process_event(make_touch(EventPhase::Up, 21, {100, 100}, 820.0));

    // Oversized palm contact (> 38 px) is rejected even in TouchAndPenDraw mode
    router.set_input_mode(InputMode::TouchAndPenDraw);
    auto large_palm = router.process_event(make_touch(EventPhase::Down, 22, {100, 100}, 900.0, 52.0f));
    NB_EXPECT(large_palm.empty());
}

NB_TEST(spacebar_temporary_pan_overrides_mouse_without_changing_tool) {
    InputRouter router;
    router.set_active_tool(ToolType::Highlighter);
    router.set_space_pan_held(true);

    auto down = router.process_event(make_mouse(EventPhase::Down, {100, 100}, 10.0));
    NB_EXPECT(down.size() == 1 && down[0].type == RouterActionType::BeginPan);

    auto move = router.process_event(make_mouse(EventPhase::Move, {130, 115}, 20.0));
    NB_EXPECT(move.size() == 1 && move[0].type == RouterActionType::UpdatePan);
    NB_EXPECT_NEAR(move[0].screen_delta.x, 30.0f, 1e-4f);
    NB_EXPECT_NEAR(move[0].screen_delta.y, 15.0f, 1e-4f);

    auto up = router.process_event(make_mouse(EventPhase::Up, {130, 115}, 30.0));
    NB_EXPECT(up.size() == 1 && up[0].type == RouterActionType::EndPan);
    NB_EXPECT(router.active_tool() == ToolType::Highlighter);
}

NB_TEST(mouse_recovers_from_missing_proximity_out_and_missed_mouse_up) {
    InputRouter router;
    router.set_active_tool(ToolType::Eraser);

    // Stylus lifts WITHOUT sending ProximityOut (common on some drivers)
    (void)router.process_event(make_stylus(EventPhase::Down, {50, 50}, 1000.0));
    (void)router.process_event(make_stylus(EventPhase::Up, {60, 60}, 1050.0));
    NB_EXPECT(router.stylus_in_proximity());

    // Genuine mouse click > 500 ms later recovers cleanly and begins erasing
    auto m1 = router.process_event(make_mouse(EventPhase::Down, {100, 100}, 1700.0));
    NB_EXPECT(!router.stylus_in_proximity());
    NB_EXPECT(m1.size() == 1 && m1[0].type == RouterActionType::BeginStroke);
    NB_EXPECT(m1[0].effective_tool == ToolType::Eraser);

    // Simulate a missed Mouse Up (e.g., released over popover) followed by a new Mouse Down
    auto m2 = router.process_event(make_mouse(EventPhase::Down, {140, 140}, 1800.0));
    NB_EXPECT(m2.size() == 2);
    NB_EXPECT(m2[0].type == RouterActionType::EndStroke);
    NB_EXPECT(m2[1].type == RouterActionType::BeginStroke);
    NB_EXPECT(m2[1].effective_tool == ToolType::Eraser);
}
