#include "core/document.hpp"
#include "core/viewport.hpp"
#include "test_framework.hpp"

using namespace nb;

namespace {

Stroke make_horizontal_stroke(float y, float x0, float x1, int steps, float width = 4.0f) {
    Stroke s;
    s.kind = StrokeKind::Pen;
    s.base_width = width;
    for (int i = 0; i <= steps; ++i) {
        const float t = static_cast<float>(i) / static_cast<float>(steps);
        s.append_point({x0 + (x1 - x0) * t, y, 0.5f});
    }
    return s;
}

} // namespace

NB_TEST(viewport_transforms_and_panning) {
    Viewport vp;
    vp.offset = {100.0f, -50.0f};
    vp.zoom = 1.0f;

    const Vec2 screen{250.0f, 120.0f};
    const Vec2 world = vp.screen_to_world(screen);
    NB_EXPECT_NEAR(world.x, 350.0f, 1e-4f);
    NB_EXPECT_NEAR(world.y, 70.0f, 1e-4f);

    const Vec2 back = vp.world_to_screen(world);
    NB_EXPECT_NEAR(back.x, screen.x, 1e-4f);
    NB_EXPECT_NEAR(back.y, screen.y, 1e-4f);

    // Dragging right by +40 px shifts world offset left by -40
    vp.pan_by_screen_delta({40.0f, -20.0f});
    NB_EXPECT_NEAR(vp.offset.x, 60.0f, 1e-4f);
    NB_EXPECT_NEAR(vp.offset.y, -30.0f, 1e-4f);
}

NB_TEST(document_aabb_culling_queries_visible_only) {
    Document doc;
    doc.add_stroke(make_horizontal_stroke(50.0f, 0.0f, 100.0f, 10));
    doc.add_stroke(make_horizontal_stroke(500.0f, 800.0f, 900.0f, 10));

    const auto visible = doc.query_visible(Rect::from_xywh(0.0f, 0.0f, 300.0f, 300.0f));
    NB_EXPECT(visible.size() == 1);
    NB_EXPECT_NEAR(visible[0]->points[0].y, 50.0f, 1e-4f);
}

NB_TEST(document_eraser_splits_multipoint_stroke_and_reports_dirty_bounds) {
    Document doc;
    doc.add_stroke(make_horizontal_stroke(100.0f, 0.0f, 200.0f, 20, 4.0f));
    NB_EXPECT(doc.stroke_count() == 1);

    // Sweep vertically across x = 100
    const EraseResult res = doc.erase_along_segment({100.0f, 70.0f}, {100.0f, 130.0f}, 12.0f);
    NB_EXPECT(res.modified);
    NB_EXPECT(res.split_strokes == 1);
    NB_EXPECT(doc.stroke_count() == 2);
    NB_EXPECT(!res.dirty_world_bounds.empty());

    // Left fragment stays below ~90, right fragment starts above ~110
    NB_EXPECT(doc.strokes()[0].bounds.max_x < 100.0f);
    NB_EXPECT(doc.strokes()[1].bounds.min_x > 100.0f);
}

NB_TEST(document_eraser_splits_long_two_point_segment) {
    Document doc;
    Stroke long_line;
    long_line.kind = StrokeKind::Highlighter;
    long_line.base_width = 16.0f;
    long_line.append_point({0.0f, 50.0f, 0.5f});
    long_line.append_point({300.0f, 50.0f, 0.5f});
    doc.add_stroke(std::move(long_line));

    // Cut straight across the middle without touching either endpoint
    const EraseResult res = doc.erase_along_segment({150.0f, 20.0f}, {150.0f, 80.0f}, 15.0f);
    NB_EXPECT(res.modified);
    NB_EXPECT(doc.stroke_count() == 2);
    NB_EXPECT(doc.strokes()[0].kind == StrokeKind::Highlighter);
    NB_EXPECT(doc.strokes()[1].kind == StrokeKind::Highlighter);
    NB_EXPECT(doc.strokes()[0].points.back().x < 140.0f);
    NB_EXPECT(doc.strokes()[1].points.front().x > 160.0f);
}

NB_TEST(document_eraser_removes_dot_and_ignores_misses) {
    Document doc;
    Stroke dot;
    dot.base_width = 4.0f;
    dot.append_point({40.0f, 40.0f, 0.5f});
    const uint64_t dot_id = doc.add_stroke(std::move(dot));

    const uint64_t far_id = doc.add_stroke(make_horizontal_stroke(400.0f, 400.0f, 500.0f, 5));
    NB_EXPECT(doc.find_stroke(dot_id) != nullptr);

    // Miss completely
    const EraseResult miss = doc.erase_along_segment({200.0f, 200.0f}, {220.0f, 220.0f}, 10.0f);
    NB_EXPECT(!miss.modified);
    NB_EXPECT(doc.stroke_count() == 2);

    // Hit the dot
    const EraseResult hit = doc.erase_along_segment({35.0f, 40.0f}, {45.0f, 40.0f}, 8.0f);
    NB_EXPECT(hit.modified);
    NB_EXPECT(hit.removed_strokes == 1);
    NB_EXPECT(doc.stroke_count() == 1);
    NB_EXPECT(doc.find_stroke(dot_id) == nullptr);
    NB_EXPECT(doc.find_stroke(far_id) != nullptr);

    // Direct removal by ID (used by stray-touch rollback)
    NB_EXPECT(doc.remove_stroke_by_id(far_id));
    NB_EXPECT(doc.stroke_count() == 0);
}

NB_TEST(document_eraser_multipass_continuous_same_and_multiple_strokes) {
    Document doc;
    // Stroke 1: long horizontal pen stroke (0..400, y = 100)
    doc.add_stroke(make_horizontal_stroke(100.0f, 0.0f, 400.0f, 40, 4.0f));
    // Stroke 2: overlapping highlighter stroke (50..350, y = 110)
    Stroke hl;
    hl.kind = StrokeKind::Highlighter;
    hl.base_width = 20.0f;
    hl.append_point({50.0f, 110.0f, 0.5f});
    hl.append_point({350.0f, 110.0f, 0.5f});
    doc.add_stroke(std::move(hl));
    NB_EXPECT(doc.stroke_count() == 2);

    // Pass 1: Cut cleanly through the middle of BOTH strokes at x = 200
    const EraseResult p1 = doc.erase_along_segment({200.0f, 70.0f}, {200.0f, 150.0f}, 16.0f);
    NB_EXPECT(p1.modified);
    NB_EXPECT(doc.stroke_count() == 4); // Both strokes split into 2 fragments each

    // Pass 2: Continuous pixel-style nibbling along the right Pen fragment (230 -> 320)
    const EraseResult p2 = doc.erase_along_segment({230.0f, 100.0f}, {320.0f, 100.0f}, 14.0f);
    NB_EXPECT(p2.modified);

    // Pass 3: Erase the remaining right tail (320 -> 410)
    const EraseResult p3 = doc.erase_along_segment({320.0f, 100.0f}, {410.0f, 100.0f}, 16.0f);
    NB_EXPECT(p3.modified);

    // Pass 4: Erase the left side completely (0 -> 200) across both y = 100 and y = 110
    const EraseResult p4 = doc.erase_along_segment({-10.0f, 105.0f}, {210.0f, 105.0f}, 24.0f);
    NB_EXPECT(p4.modified);

    // All ink should be cleanly gone after repeated passes
    NB_EXPECT(doc.stroke_count() == 0);
}

NB_TEST(infinite_canvas_persistence_and_aabb_culling_across_extreme_pans) {
    Document doc;
    const uint64_t origin_id = doc.add_stroke(make_horizontal_stroke(150.0f, 100.0f, 300.0f, 10));
    const uint64_t far_neg_id = doc.add_stroke(make_horizontal_stroke(-45000.0f, -60000.0f, -59500.0f, 10));
    const uint64_t far_pos_id = doc.add_stroke(make_horizontal_stroke(52000.0f, 75000.0f, 75500.0f, 10));

    Viewport vp;
    const Rect screen_rect = Rect::from_xywh(0.0f, 0.0f, 1280.0f, 800.0f);

    // Initially only origin stroke is visible
    {
        const auto vis = doc.query_visible(vp.screen_to_world(screen_rect));
        NB_EXPECT(vis.size() == 1);
        NB_EXPECT(vis[0]->id == origin_id);
    }

    // Pan far into negative coordinates (simulating dragging canvas down/right by +60200, +45300)
    vp.pan_by_screen_delta({60200.0f, 45300.0f});
    {
        const auto vis = doc.query_visible(vp.screen_to_world(screen_rect));
        NB_EXPECT(vis.size() == 1);
        NB_EXPECT(vis[0]->id == far_neg_id);
    }

    // Pan far into positive coordinates
    vp.pan_by_screen_delta({-135000.0f, -97000.0f});
    {
        const auto vis = doc.query_visible(vp.screen_to_world(screen_rect));
        NB_EXPECT(vis.size() == 1);
        NB_EXPECT(vis[0]->id == far_pos_id);
    }

    // Pan all the way back to origin (net delta = 0)
    vp.pan_by_screen_delta({74800.0f, 51700.0f});
    NB_EXPECT_NEAR(vp.offset.x, 0.0f, 1e-2f);
    NB_EXPECT_NEAR(vp.offset.y, 0.0f, 1e-2f);
    {
        const auto vis = doc.query_visible(vp.screen_to_world(screen_rect));
        NB_EXPECT(vis.size() == 1);
        NB_EXPECT(vis[0]->id == origin_id);
    }

    // All 3 strokes remain persisted untouched in Document
    NB_EXPECT(doc.stroke_count() == 3);
    NB_EXPECT(doc.find_stroke(origin_id) != nullptr);
    NB_EXPECT(doc.find_stroke(far_neg_id) != nullptr);
    NB_EXPECT(doc.find_stroke(far_pos_id) != nullptr);
}
