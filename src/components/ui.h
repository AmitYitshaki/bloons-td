// UI components (docs/game-design.md §5, §7).
#pragma once

#include "data/towers.h"

#include <cstdint>

namespace bloons {

// BuyTower: enter build mode. StartRound: start the next round. Restart: start a new game now
// (end-screen button, and the confirm button of the restart dialog). AskRestart: the panel's
// restart button; opens the restart dialog during a game (D39). CloseDialog: closes the dialog.
// ShowHowToPlay / ShowBloonInfo: open page 1 / page 2 of the instructions window (the panel's "?"
// button, and the window's Back / Next buttons, which replace the page shown) (D44).
enum class ButtonAction : std::uint8_t {
    BuyTower,
    StartRound,
    Restart,
    AskRestart,
    CloseDialog,
    ShowHowToPlay,
    ShowBloonInfo,
};

// A clickable rectangle centered on the entity's Position.
// Sparse: about ten entities.
struct Button {
    ButtonAction action = ButtonAction::StartRound;
    TowerKind towerKind = TowerKind::DartMonkey;   // meaningful for BuyTower
    float width = 0.0f;
    float height = 0.0f;
};

// The tower ghost that follows the cursor in build mode; `valid` is whether it may be placed
// where it is now. Sparse: at most one entity.
struct Preview {
    TowerKind towerKind = TowerKind::DartMonkey;
    bool valid = false;
};

// The explanation card of one tower in the shop: a Decoration drawn over the tower's shop button
// (frame = towerKind of the cards sheet). ShopCardSystem shows it only while the pointer is over
// that button (D43). Sparse: eight entities.
struct ShopCard {
    TowerKind towerKind = TowerKind::DartMonkey;
};

// Tag: the entity is part of the open dialog (its dimmed background, its box or one of its
// buttons). A dialog is open exactly while such entities exist, so no other flag records it;
// closing the dialog destroys them all. While it is open, the simulation pauses and only the
// dialog's own buttons respond (D39).
struct DialogElement {};

} // namespace bloons
