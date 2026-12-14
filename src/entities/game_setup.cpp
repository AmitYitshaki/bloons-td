#include "entities/game_setup.h"

#include "data/ui.h"
#include "entities/level.h"
#include "entities/player.h"
#include "entities/ui_elements.h"

#include "core/ecs.h"

#include <cstddef>
#include <iterator>

namespace bloons {
namespace {

void createShop()
{
    for (std::size_t row = 0; row < std::size(SHOP_LAYOUT); ++row) {
        for (std::size_t column = 0; column < std::size(SHOP_LAYOUT[row]); ++column) {
            const TowerKind kind = SHOP_LAYOUT[row][column];
            const Vec2 center{SHOP_COLUMN_X[column], SHOP_ROW_Y[row]};
            createButton(ButtonAction::BuyTower, kind, center, SHOP_BUTTON_WIDTH, SHOP_BUTTON_HEIGHT,
                         TextureId::ShopButton, DrawLayer::PanelWidgets);
            createDecoration(towerDefinition(kind).texture, center + Vec2{0.0f, SHOP_ICON_OFFSET_Y}, SHOP_ICON_SIZE,
                             SHOP_ICON_SIZE, DrawLayer::PanelIcons);
            createShopCard(kind, center);
        }
    }
}

void createHud()
{
    createDecoration(TextureId::Panel, {PANEL_CENTER_X, LOGICAL_HEIGHT / 2.0f}, PANEL_WIDTH,
                     static_cast<float>(LOGICAL_HEIGHT), DrawLayer::PanelBackground);
    createDecoration(TextureId::IconCoin, {HUD_ICON_X, HUD_MONEY_Y}, HUD_ICON_SIZE, HUD_ICON_SIZE,
                     DrawLayer::PanelIcons);
    createDecoration(TextureId::IconHeart, {HUD_ICON_X, HUD_LIVES_Y}, HUD_ICON_SIZE, HUD_ICON_SIZE,
                     DrawLayer::PanelIcons);
    createDecoration(TextureId::IconRound, {HUD_ICON_X, HUD_ROUND_Y}, HUD_ICON_SIZE, HUD_ICON_SIZE,
                     DrawLayer::PanelIcons);
}

} // namespace

void createNewGame()
{
    createLevel();
    createPlayer();
    createCursor();
    createHud();
    createShop();
    createButton(ButtonAction::StartRound, TowerKind::DartMonkey, START_BUTTON_POSITION, START_BUTTON_WIDTH,
                 START_BUTTON_HEIGHT, TextureId::StartButton, DrawLayer::PanelWidgets);
    const bagel::Entity restart =
        createButton(ButtonAction::Restart, TowerKind::DartMonkey, RESTART_BUTTON_POSITION, WIDE_BUTTON_WIDTH,
                     WIDE_BUTTON_HEIGHT, TextureId::RestartButton, DrawLayer::Overlay);
    component<Sprite>(restart).visible = false;   // shown by ButtonSystem when the game ends
    createButton(ButtonAction::AskRestart, TowerKind::DartMonkey, PANEL_RESTART_BUTTON_POSITION,
                 PANEL_RESTART_BUTTON_SIZE, PANEL_RESTART_BUTTON_SIZE, TextureId::RestartIcon,
                 DrawLayer::PanelWidgets);
    createButton(ButtonAction::ShowHowToPlay, TowerKind::DartMonkey, HELP_BUTTON_POSITION, PANEL_RESTART_BUTTON_SIZE,
                 PANEL_RESTART_BUTTON_SIZE, TextureId::HelpIcon, DrawLayer::PanelWidgets);
}

} // namespace bloons
