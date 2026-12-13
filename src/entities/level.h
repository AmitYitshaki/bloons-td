// Level entity factory (docs/architecture.md §3).
#pragma once

#include <bagel.h>

namespace bloons {

// Creates the Level: the map background, round state, spawner and the Box2D world, plus a
// static body holding the path band (capsules along PATH_POINTS), the lakes and the forests
// (polygons) and the bushes and rocks (capsules, D41), so placement can be validated with
// overlap queries.
// Components: Position, Sprite, RoundState, Spawner, PhysicsWorld.
bagel::Entity createLevel();

} // namespace bloons
