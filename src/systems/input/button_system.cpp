#include "systems/input/button_system.h"

#include "core/ecs.h"
#include "data/ui.h"

#include <cmath>

namespace bloons {
namespace {

bool contains(const Position& center, const Button& button, const Pointer& pointer)
{
    return std::fabs(pointer.x - center.x) <= button.width / 2.0f &&
           std::fabs(pointer.y - center.y) <= button.height / 2.0f;
}

} // namespace

void ButtonSystem::update()
{
    static const bagel::Mask buttonMask = maskOf<Position, Sprite, Button>();
    static const bagel::Mask cursorMask = maskOf<Pointer>();
    static const bagel::Mask playerMask = maskOf<Wallet, BuildMode>();
    static const bagel::Mask levelMask = maskOf<RoundState>();

    const std::optional<bagel::Entity> cursor = findFirstEntity(cursorMask);
    const std::optional<bagel::Entity> player = findFirstEntity(playerMask);
    const std::optional<bagel::Entity> level = findFirstEntity(levelMask);
    if (!cursor || !player || !level) {
        return;
    }
    const Pointer& pointer = component<Pointer>(*cursor);
    const int money = component<Wallet>(*player).money;
    const Phase phase = component<RoundState>(*level).phase;
    const bool gameOver = phase == Phase::Won || phase == Phase::Lost;

    forEachEntity(buttonMask, [&](bagel::Entity entity) {
        const Button& button = component<Button>(entity);
        Sprite& sprite = component<Sprite>(entity);

        bool enabled = false;
        switch (button.action) {
        case ButtonAction::BuyTower:
            enabled = !gameOver && money >= towerDefinition(button.towerKind).price;
            break;
        case ButtonAction::StartRound:
            enabled = phase == Phase::Preparing;
            sprite.frame = enabled ? 0 : 1;
            break;
        case ButtonAction::Restart:
            enabled = gameOver;
            sprite.visible = gameOver;
            break;
        }
        sprite.tintRgba = enabled ? TINT_NONE : TINT_DISABLED;

        if (!enabled || !pointer.leftPressed || !contains(component<Position>(entity), button, pointer)) {
            return;
        }
        switch (button.action) {
        case ButtonAction::BuyTower:
            component<BuildMode>(*player) = BuildMode{true, button.towerKind};
            break;
        case ButtonAction::StartRound:
            addTag<StartRoundRequest>(*level);
            break;
        case ButtonAction::Restart:
            addTag<RestartRequest>(*level);
            break;
        }
    });
}

} // namespace bloons
