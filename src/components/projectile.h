// Projectile component (docs/game-design.md §4.3).
#pragma once

#include "data/towers.h"

namespace bloons {

// Which projectile this is; speed, radius and splash come from PROJECTILES.
// A projectile disappears at its first hit, so it needs no pierce counter or hit list (D14).
// Dense: projectiles are numerous in late rounds.
struct Projectile {
    ProjectileKind kind = ProjectileKind::Dart;
};

} // namespace bloons
