// Bloon entity factory (docs/game-design.md §3).
#pragma once

#include "data/bloons.h"

#include <bagel.h>
#include <box2d/id.h>

namespace bloons {

// Bloon of `layer`, placed `pathDistance` pixels along the path (0 = the entrance; a split
// child is created where its parent popped). Speed, radius and color come from LAYERS.
// Components: Position, Sprite, Body (kinematic circle), Bloon, PathFollower.
bagel::Entity createBloon(b2WorldId world, LayerKind layer, float pathDistance);

} // namespace bloons
