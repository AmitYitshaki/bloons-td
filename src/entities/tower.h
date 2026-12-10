// Tower and tower-preview entity factories (docs/game-design.md §4-5).
#pragma once

#include "core/vec2.h"
#include "data/towers.h"

#include <bagel.h>
#include <box2d/id.h>

namespace bloons {

// Tower of `kind` at `center`. Its footprint is a static circle in Box2D, so later placements
// can test for overlap. Components: Position, Sprite, Body, Tower, Cooldown (ready), Target (none).
bagel::Entity createTower(b2WorldId world, TowerKind kind, Vec2 center);

// The translucent tower that follows the cursor in build mode. It has no Tower component, so
// targeting and attacking ignore it. Components: Position, Sprite, Preview.
bagel::Entity createPlacementPreview(TowerKind kind, Vec2 center);

} // namespace bloons
