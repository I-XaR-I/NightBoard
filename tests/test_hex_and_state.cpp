#include "core/app_state.hpp"
#include "core/hex_palette.hpp"
#include "test_framework.hpp"

using namespace nb;

NB_TEST(hex_palettes_have_44_tiles_and_accurate_hit_testing) {
    const HexLayout& ink = ink_hex_palette();
    const HexLayout& board = board_hex_palette();
    NB_EXPECT(ink.tiles.size() == 44);
    NB_EXPECT(board.tiles.size() == 44);

    const float w = 240.0f;
    const float h = 230.0f;
    const HexRenderTransform xf = compute_hex_transform(ink, w, h, 8.0f);

    // Every tile's exact center must hit-test back to its own index
    for (std::size_t i = 0; i < ink.tiles.size(); ++i) {
        const Vec2 center = xf.to_screen(ink.tiles[i].cx, ink.tiles[i].cy);
        const auto hit = hit_test_hex_layout(ink, w, h, center, 8.0f);
        NB_EXPECT(hit.has_value());
        NB_EXPECT(*hit == i);
    }

    // Outside the grid returns std::nullopt
    const auto miss = hit_test_hex_layout(ink, w, h, {1.0f, 1.0f}, 8.0f);
    NB_EXPECT(!miss.has_value());
}

NB_TEST(app_state_sliders_swipe_clear_and_independent_background_themes) {
    AppState state;

    // Continuous size clamping
    state.set_pen_width(0.1f);
    NB_EXPECT_NEAR(state.pen_width(), AppState::kPenWidthMin, 1e-4f);
    state.set_pen_width(99.0f);
    NB_EXPECT_NEAR(state.pen_width(), AppState::kPenWidthMax, 1e-4f);
    state.set_eraser_radius(32.5f);
    NB_EXPECT_NEAR(state.eraser_radius(), 32.5f, 1e-4f);

    // Swipe-to-clear auto-disarms when leaving Eraser
    state.set_active_tool(ToolType::Eraser);
    state.set_swipe_to_clear_armed(true);
    NB_EXPECT(state.swipe_to_clear_armed());
    state.set_active_tool(ToolType::Pen);
    NB_EXPECT(!state.swipe_to_clear_armed());

    // Independent 2-color background themes per style
    const ColorRGBA custom_navy = ColorRGBA::from_hex(0x101828);
    const ColorRGBA custom_cyan = ColorRGBA::from_hex(0x5BC0EB);
    const ColorRGBA custom_forest = ColorRGBA::from_hex(0x15221E);
    const ColorRGBA custom_mint = ColorRGBA::from_hex(0x7BD389);

    state.set_background_primary(BackgroundStyle::DotMatrix, custom_navy);
    state.set_background_secondary(BackgroundStyle::DotMatrix, custom_cyan);
    state.set_background_primary(BackgroundStyle::InfiniteRuled, custom_forest);
    state.set_background_secondary(BackgroundStyle::InfiniteRuled, custom_mint);

    // Plain remains untouched at defaults
    NB_EXPECT(state.background_theme(BackgroundStyle::Plain).primary.rgb_near(
        AppState::kDefaultPlainTheme.primary));
    // DotMatrix and InfiniteRuled retain their own independent 2-color themes
    NB_EXPECT(state.background_theme(BackgroundStyle::DotMatrix).primary.rgb_near(custom_navy));
    NB_EXPECT(state.background_theme(BackgroundStyle::DotMatrix).secondary.rgb_near(custom_cyan));
    NB_EXPECT(state.background_theme(BackgroundStyle::InfiniteRuled).primary.rgb_near(custom_forest));
    NB_EXPECT(state.background_theme(BackgroundStyle::InfiniteRuled).secondary.rgb_near(custom_mint));

    // Resetting DotMatrix does not affect InfiniteRuled
    state.reset_background_theme(BackgroundStyle::DotMatrix);
    NB_EXPECT(state.background_theme(BackgroundStyle::DotMatrix).secondary.rgb_near(
        AppState::kDefaultDotMatrixTheme.secondary));
    NB_EXPECT(state.background_theme(BackgroundStyle::InfiniteRuled).secondary.rgb_near(custom_mint));

    // Color hex formatting
    NB_EXPECT(ColorRGBA::from_hex(0x161A1E).to_hex_string() == "#161A1E");
}
