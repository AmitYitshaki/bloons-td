#include "systems/input/shop_card_system.h"

#include "core/ecs.h"

#include <cmath>
#include <optional>

namespace bloons {

void ShopCardSystem::update()
{
    static const bagel::Mask cursorMask = maskOf<Pointer>();
    static const bagel::Mask buttonMask = maskOf<Position, Button>();
    static const bagel::Mask cardMask = maskOf<Sprite, ShopCard>();
    static const bagel::Mask dialogMask = maskOf<DialogElement>();
    static const bagel::Mask levelMask = maskOf<RoundState>();

    const std::optional<bagel::Entity> cursor = findFirstEntity(cursorMask);
    if (!cursor) {
        return;
    }
    const Pointer pointer = component<Pointer>(*cursor);
    const std::optional<bagel::Entity> level = findFirstEntity(levelMask);
    const Phase phase = level ? component<RoundState>(*level).phase : Phase::Preparing;
    const bool gameOver = phase == Phase::Won || phase == Phase::Lost;

    // No cards over a dialog or on the end screen, where the shop is greyed out (D47).
    std::optional<TowerKind> hoveredKind;
    if (!findFirstEntity(dialogMask) && !gameOver) {
        forEachEntity(buttonMask, [&](bagel::Entity entity) {
            const Button& button = component<Button>(entity);
            const Position& center = component<Position>(entity);
            if (button.action == ButtonAction::BuyTower && std::fabs(pointer.x - center.x) <= button.width / 2.0f &&
                std::fabs(pointer.y - center.y) <= button.height / 2.0f) {
                hoveredKind = button.towerKind;
            }
        });
    }
    forEachEntity(cardMask, [&](bagel::Entity entity) {
        component<Sprite>(entity).visible = hoveredKind == component<ShopCard>(entity).towerKind;
    });
}

} // namespace bloons
