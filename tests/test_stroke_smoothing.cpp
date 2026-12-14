#include "core/stroke.hpp"
#include "test_framework.hpp"

using namespace nb;

NB_TEST(stroke_smoother_decimates_jitter_and_finishes_cleanly) {
    StrokeSmoother smoother(0.65f, 0.5f, 2.0f);

    auto p0 = smoother.add_sample({10.0f, 10.0f, 0.5f});
    NB_EXPECT(p0.has_value());
    NB_EXPECT_NEAR(p0->x, 10.0f, 1e-4f);
    NB_EXPECT_NEAR(p0->y, 10.0f, 1e-4f);

    // Sub-threshold micro-jitter should be decimated
    auto tiny = smoother.add_sample({10.5f, 10.4f, 0.5f});
    NB_EXPECT(!tiny.has_value());

    // Sufficient movement emits smoothed point
    auto p1 = smoother.add_sample({20.0f, 10.0f, 0.8f});
    NB_EXPECT(p1.has_value());
    NB_EXPECT(p1->x > 12.0f && p1->x < 20.0f);

    // Finish snaps cleanly toward lifted coordinate
    auto end = smoother.finish({24.0f, 10.0f, 0.6f});
    NB_EXPECT(end.has_value());
    NB_EXPECT(end->x > p1->x);
}

NB_TEST(quadratic_midpoint_segments_are_continuous) {
    Stroke s;
    s.base_width = 4.0f;
    s.pressure_sensitive = true;
    s.append_point({0.0f, 0.0f, 0.2f});
    s.append_point({20.0f, 10.0f, 0.6f});
    s.append_point({40.0f, 0.0f, 0.9f});
    s.append_point({60.0f, 15.0f, 0.5f});

    const auto segs = build_quadratic_segments(s);
    NB_EXPECT(segs.size() == 4);

    // Starts at p0 and ends at p_{n-1}
    NB_EXPECT_NEAR(segs.front().start.x, 0.0f, 1e-4f);
    NB_EXPECT_NEAR(segs.front().start.y, 0.0f, 1e-4f);
    NB_EXPECT_NEAR(segs.back().end.x, 60.0f, 1e-4f);
    NB_EXPECT_NEAR(segs.back().end.y, 15.0f, 1e-4f);

    // Consecutive segments join seamlessly
    for (std::size_t i = 0; i + 1 < segs.size(); ++i) {
        NB_EXPECT_NEAR(segs[i].end.x, segs[i + 1].start.x, 1e-4f);
        NB_EXPECT_NEAR(segs[i].end.y, segs[i + 1].start.y, 1e-4f);
    }

    // Incremental bounds cover the newly added point
    const Rect inc = incremental_segment_bounds(s, 3);
    NB_EXPECT(!inc.empty());
    NB_EXPECT(inc.min_x <= 20.0f && inc.max_x >= 60.0f);
}

NB_TEST(stroke_pressure_width_modulation_rules) {
    Stroke pen;
    pen.kind = StrokeKind::Pen;
    pen.base_width = 4.0f;
    pen.pressure_sensitive = true;
    NB_EXPECT(pen.width_for_pressure(0.0f) < pen.base_width);
    NB_EXPECT(pen.width_for_pressure(1.0f) > pen.base_width);

    // Highlighter ignores pressure modulation to maintain uniform chisel/marker width
    Stroke hl;
    hl.kind = StrokeKind::Highlighter;
    hl.base_width = 24.0f;
    hl.pressure_sensitive = true;
    NB_EXPECT_NEAR(hl.width_for_pressure(0.1f), 24.0f, 1e-4f);
    NB_EXPECT_NEAR(hl.width_for_pressure(1.0f), 24.0f, 1e-4f);
}
