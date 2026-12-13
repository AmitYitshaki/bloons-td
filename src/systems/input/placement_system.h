// PlacementSystem (docs/architecture.md §5.2 #4, docs/game-design.md §5).
#pragma once

#include "core/vec2.h"
#include "data/towers.h"

#include <box2d/id.h>

namespace bloons {

// Runs the player's build mode: keeps the tower preview under the cursor and colors it by
// whether the spot is valid; a left click on a valid spot creates the tower and pays for it; a
// right click or Escape leaves build mode. Validity is checked with Box2D overlap queries.
//   Entities: Player (Wallet, BuildMode), Cursor (Pointer), Preview (Position, Sprite, Preview),
//             Level (RoundState, PhysicsWorld)
//   Writes:   BuildMode, Wallet, Position/Sprite/Preview of the preview; creates Tower and
//             preview entities; DestroyRequest on the preview
struct PlacementSystem {
    static void update();

    // Whether a tower of `kind` may stand at `center`, ignoring money (docs/game-design.md §5):
    // inside the play area, off the path, not overlapping another tower, a forest, a bush or a rock
    // (D41), and on land or with its center in a lake depending on the tower's terrain.
    static bool isSpotValid(b2WorldId world, TowerKind kind, Vec2 center);
};

} // namespace bloons
