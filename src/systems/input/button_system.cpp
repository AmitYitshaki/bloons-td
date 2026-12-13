#include "systems/input/button_system.h"

#include "core/ecs.h"
#include "data/ui.h"
#include "entities/ui_elements.h"

#include <cmath>

namespace bloons {
namespace {

bool contains(const Position& center, const Button& button, const Pointer& pointer)
{
    return std::fabs(pointer.x - center.x) <= button.width / 2.0f &&
           std::fabs(pointer.y - center.y) <= button.height / 2.0f;
}

void closeDialog()
{
    static const bagel::Mask dialogMask = maskOf<DialogElement>();
    forEachEntity(dialogMask, [](bagel::Entity element) { addTag<DestroyRequest>(element); });
}

} // namespace

void ButtonSystem::update()
{
    static const bagel::Mask buttonMask = maskOf<Position, Sprite, Button>();
    static const bagel::Mask cursorMask = maskOf<Pointer>();
    static const bagel::Mask playerMask = maskOf<Wallet, BuildMode>();
    static const bagel::Mask levelMask = maskOf<RoundState>();
    static const bagel::Mask dialogMask = maskOf<DialogElement>();

    const std::optional<bagel::Entity> cursor = findFirstEntity(cursorMask);
    const std::optional<bagel::Entity> player = findFirstEntity(playerMask);
    const std::optional<bagel::Entity> level = findFirstEntity(levelMask);
    if (!cursor || !player || !level) {
        return;
    }
    const Pointer pointer = component<Pointer>(*cursor);
    const int money = component<Wallet>(*player).money;
    const Phase phase = component<RoundState>(*level).phase;
    const bool gameOver = phase == Phase::Won || phase == Phase::Lost;
    const bool dialogOpen = findFirstEntity(dialogMask).has_value();

    // First pass: every button's look; remember the clicked one. The click is acted on after the
    // loop, because it may create entities (the dialog), and component references must not be
    // held across that (docs/conventions.md §4.13).
    std::optional<ButtonAction> clickedAction;
    std::optional<TowerKind> clickedTowerKind;
    forEachEntity(buttonMask, [&](bagel::Entity entity) {
        const Button& button = component<Button>(entity);
        Sprite& sprite = component<Sprite>(entity);
        const bool isDialogButton = hasComponents(entity, dialogMask);

        bool enabled = false;
        switch (button.action) {
        case ButtonAction::BuyTower:
            enabled = !gameOver && money >= towerDefinition(button.towerKind).price;
            break;
        case ButtonAction::StartRound:
            enabled = phase == Phase::Preparing && !dialogOpen;
            sprite.frame = enabled ? 0 : 1;
            break;
        case ButtonAction::Restart:   // the end-screen button, or the dialog's confirm button
            enabled = gameOver || isDialogButton;
            sprite.visible = enabled;
            break;
        case ButtonAction::AskRestart:
        case ButtonAction::CloseDialog:
        case ButtonAction::ShowHowToPlay:
        case ButtonAction::ShowBloonInfo:
            enabled = true;
            break;
        }
        // An open dialog is modal: everything outside it is greyed out and ignores clicks.
        if (dialogOpen && !isDialogButton) {
            enabled = false;
        }
        sprite.tintRgba = enabled ? TINT_NONE : TINT_DISABLED;

        if (enabled && pointer.leftPressed && contains(component<Position>(entity), button, pointer)) {
            clickedAction = button.action;
            clickedTowerKind = button.towerKind;
        }
    });

    if (!clickedAction) {
        if (dialogOpen && pointer.cancelPressed) {   // Escape answers "Cancel"
            closeDialog();
        }
        return;
    }
    switch (*clickedAction) {
    case ButtonAction::BuyTower:
        component<BuildMode>(*player) = BuildMode{true, *clickedTowerKind};
        break;
    case ButtonAction::StartRound:
        addTag<StartRoundRequest>(*level);
        break;
    case ButtonAction::Restart:
        addTag<RestartRequest>(*level);
        break;
    case ButtonAction::AskRestart:
        // After the game has ended there is no progress to lose: restart without asking.
        if (gameOver) {
            addTag<RestartRequest>(*level);
        } else {
            component<BuildMode>(*player).active = false;   // PlacementSystem removes the preview
            createRestartDialog();
        }
        break;
    case ButtonAction::CloseDialog:
        closeDialog();
        break;
    case ButtonAction::ShowHowToPlay:
    case ButtonAction::ShowBloonInfo:
        // From the panel's "?" no dialog is open; from Next / Back the other page is replaced.
        closeDialog();
        component<BuildMode>(*player).active = false;   // PlacementSystem removes the preview
        createInstructionsDialog(*clickedAction == ButtonAction::ShowHowToPlay ? InstructionsPage::HowToPlay
                                                                               : InstructionsPage::BloonInfo);
        break;
    }
}

} // namespace bloons
