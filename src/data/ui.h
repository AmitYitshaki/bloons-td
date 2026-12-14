// Screen layout and UI colors (docs/game-design.md §2 and §7). The game draws in a fixed
// logical resolution; SDL scales it to the window with letterboxing (D25).
#pragma once

#include "core/vec2.h"
#include "data/towers.h"

#include <cstddef>
#include <cstdint>
#include <iterator>

namespace bloons {

constexpr int LOGICAL_WIDTH = 1920;
constexpr int LOGICAL_HEIGHT = 1080;

constexpr float PANEL_LEFT = 1440.0f;
constexpr float PANEL_WIDTH = 480.0f;
constexpr float PANEL_CENTER_X = PANEL_LEFT + PANEL_WIDTH / 2.0f;
constexpr float PLAY_AREA_CENTER_X = PANEL_LEFT / 2.0f;

// HUD rows: an icon followed by a number.
constexpr float HUD_ICON_X = 1490.0f;
constexpr float HUD_TEXT_X = 1530.0f;
constexpr float HUD_MONEY_Y = 60.0f;
constexpr float HUD_LIVES_Y = 130.0f;
constexpr float HUD_ROUND_Y = 200.0f;
constexpr float HUD_ICON_SIZE = 48.0f;
constexpr float HUD_DIGIT_HEIGHT = 48.0f;

// Panel layout (D42): the HUD rows on the left of the top area, the restart and start buttons on
// its right, and the shop below, down to the bottom of the screen.
// Shop: 2 columns x 4 rows; button (column, row) sells SHOP_LAYOUT[row][column].
constexpr float SHOP_COLUMN_X[2] = {1570.0f, 1796.0f};
constexpr float SHOP_ROW_Y[4] = {350.0f, 555.0f, 760.0f, 965.0f};
constexpr TowerKind SHOP_LAYOUT[4][2] = {
    {TowerKind::DartMonkey, TowerKind::DartMonkeyFast},
    {TowerKind::BombCannon, TowerKind::BombCannonFast},
    {TowerKind::MonkeyBoat, TowerKind::MonkeyBoatFast},
    {TowerKind::CannonBoat, TowerKind::CannonBoatFast},
};
static_assert(std::size(SHOP_ROW_Y) == std::size(SHOP_LAYOUT), "one row position per shop row");
static_assert(std::size(SHOP_COLUMN_X) == std::size(SHOP_LAYOUT[0]), "one column position per shop column");
constexpr float SHOP_BUTTON_WIDTH = 210.0f;
constexpr float SHOP_BUTTON_HEIGHT = 185.0f;
constexpr float SHOP_ICON_SIZE = 104.0f;
constexpr float SHOP_ICON_OFFSET_Y = -22.0f;   // icon center relative to the button center
constexpr float SHOP_PRICE_OFFSET_Y = 62.0f;   // price center relative to the button center
constexpr float SHOP_PRICE_DIGIT_HEIGHT = 32.0f;
// The explanation card shown over a hovered shop button (D43): centered on the icon, it covers the
// icon and leaves the price below it visible.
constexpr float SHOP_CARD_WIDTH = 198.0f;
constexpr float SHOP_CARD_HEIGHT = 128.0f;

// Top-right of the panel, right of the HUD numbers: the "?" button (D44) and the restart button
// (D39) side by side, above the start button and exactly as wide together. Restart asks for
// confirmation, so sitting near Start is safe (D42).
constexpr Vec2 HELP_BUTTON_POSITION{1760.0f, 70.0f};
constexpr Vec2 PANEL_RESTART_BUTTON_POSITION{1860.0f, 70.0f};
constexpr float PANEL_RESTART_BUTTON_SIZE = 80.0f;   // also the "?" button's size
constexpr Vec2 START_BUTTON_POSITION{1810.0f, 178.0f};
constexpr float START_BUTTON_WIDTH = 180.0f;
constexpr float START_BUTTON_HEIGHT = 76.0f;

constexpr Vec2 RESTART_BUTTON_POSITION{720.0f, 680.0f};   // end screen, under the banner

// Restart dialog, centered on the play area, which it dims; the side panel stays visible.
constexpr Vec2 DIALOG_DIM_POSITION{PLAY_AREA_CENTER_X, LOGICAL_HEIGHT / 2.0f};
constexpr Vec2 DIALOG_POSITION{PLAY_AREA_CENTER_X, 500.0f};
constexpr float DIALOG_WIDTH = 760.0f;
constexpr float DIALOG_HEIGHT = 380.0f;
constexpr Vec2 DIALOG_CONFIRM_POSITION{PLAY_AREA_CENTER_X - 150.0f, 610.0f};
constexpr Vec2 DIALOG_CANCEL_POSITION{PLAY_AREA_CENTER_X + 150.0f, 610.0f};
constexpr float DIALOG_BUTTON_WIDTH = 240.0f;
constexpr float DIALOG_BUTTON_HEIGHT = 90.0f;
// Instructions window (D44): two pages of the same size, on the play area like the restart dialog.
// Play closes it; Next (page 1) and Back (page 2) switch pages.
constexpr Vec2 INSTRUCTIONS_POSITION{PLAY_AREA_CENTER_X, 500.0f};
constexpr float INSTRUCTIONS_WIDTH = 900.0f;
constexpr float INSTRUCTIONS_HEIGHT = 780.0f;
constexpr Vec2 INSTRUCTIONS_PLAY_POSITION{PLAY_AREA_CENTER_X, 800.0f};
constexpr Vec2 INSTRUCTIONS_NEXT_POSITION{PLAY_AREA_CENTER_X + 290.0f, 800.0f};
constexpr Vec2 INSTRUCTIONS_BACK_POSITION{PLAY_AREA_CENTER_X - 290.0f, 800.0f};
constexpr float INSTRUCTIONS_PAGE_BUTTON_WIDTH = 200.0f;
constexpr float INSTRUCTIONS_PAGE_BUTTON_HEIGHT = 80.0f;
constexpr float WIDE_BUTTON_WIDTH = 300.0f;    // the end-screen restart button
constexpr float WIDE_BUTTON_HEIGHT = 96.0f;

constexpr Vec2 BANNER_POSITION{720.0f, 460.0f};
constexpr float BANNER_WIDTH = 900.0f;
constexpr float BANNER_HEIGHT = 300.0f;

// Colors, as 0xRRGGBBAA.
constexpr std::uint32_t TINT_NONE = 0xFFFFFFFF;
constexpr std::uint32_t TINT_DISABLED = 0x707070FF;
constexpr std::uint32_t TINT_PREVIEW = 0xFFFFFFB4;
constexpr std::uint32_t TINT_RANGE_VALID = 0x50FF50FF;
constexpr std::uint32_t TINT_RANGE_INVALID = 0xFF5050FF;
constexpr std::uint32_t TINT_TEXT = 0xFFFFFFFF;
constexpr std::uint32_t TINT_TEXT_UNAFFORDABLE = 0xFF7070FF;

} // namespace bloons
