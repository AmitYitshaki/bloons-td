// Tower components (docs/game-design.md §4, docs/architecture.md §4).
#pragma once

#include "data/towers.h"

#include <bagel.h>

namespace bloons {

// "No entity" value for entity references stored in components.
constexpr bagel::EntityId NO_ENTITY = static_cast<bagel::EntityId>(-1);

// Which of the 8 towers this is; price, range, cooldown and projectile come from TOWERS.
// Sparse: tens of towers against hundreds of bloons.
struct Tower {
    TowerKind kind = TowerKind::DartMonkey;
};

// Time until the tower may fire again. 0 = ready.
// Sparse: only towers have it.
struct Cooldown {
    float remainingSeconds = 0.0f;
};

// The bloon this tower aims at, chosen every step by TargetingSystem; NO_ENTITY when no bloon
// is in range. The engine has no generation counter, so a reader re-validates the id.
// Sparse: only towers have it.
struct Target {
    bagel::EntityId bloon = NO_ENTITY;
};

} // namespace bloons
