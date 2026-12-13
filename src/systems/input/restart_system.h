// RestartSystem (docs/architecture.md §5.2 #5).
#pragma once

namespace bloons {

// On a RestartRequest: marks every entity for destruction (CleanupSystem also destroys the old
// physics world) and creates the entities of a new game.
//   Entities: Level (RestartRequest), then all entities
//   Writes:   DestroyRequest on all entities; creates a new game
struct RestartSystem {
    static void update();
};

} // namespace bloons
