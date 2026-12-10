// UI components (docs/game-design.md §5, §7).
#pragma once

#include "data/towers.h"

#include <cstdint>

namespace bloons {

enum class ButtonAction : std::uint8_t { BuyTower, StartRound, Restart };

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

} // namespace bloons
