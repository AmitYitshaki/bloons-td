// Player and cursor components (docs/architecture.md §4). The player is an entity, so money,
// lives and the build mode are not global variables.
#pragma once

#include "data/towers.h"

namespace bloons {

// The player's money. Written by PopSystem, PlacementSystem and RoundEndSystem (D18).
// Sparse: one entity.
struct Wallet {
    int money = 0;
};

// The player's remaining lives. Written only by LeakSystem.
// Sparse: one entity.
struct Lives {
    int lives = 0;
};

// Whether the player is placing a tower, and which one.
// Sparse: one entity.
struct BuildMode {
    bool active = false;
    TowerKind towerKind = TowerKind::DartMonkey;
};

// Mouse and keyboard state of the current frame, in logical coordinates. Written only by
// InputSystem; "pressed" flags are true only in the frame the button went down.
// Sparse: one entity (the cursor).
struct Pointer {
    float x = 0.0f;
    float y = 0.0f;
    bool leftPressed = false;
    bool rightPressed = false;
    bool cancelPressed = false;        // Escape key
    bool debugTogglePressed = false;   // F1: physics debug view on / off (D40)
};

} // namespace bloons
