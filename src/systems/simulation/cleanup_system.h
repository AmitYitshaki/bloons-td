// CleanupSystem (docs/architecture.md §5.2 #18).
#pragma once

namespace bloons {

// Destroys every entity marked with DestroyRequest, in three passes so Box2D handles are
// released in a valid order: first the bodies of marked entities, then the worlds of marked
// levels (which also frees the level's static terrain), then the entities themselves. The only
// place that calls World::destroyEntity (D09). Runs after the input phase (for restarts) and at
// the end of every simulation step. Afterwards it discards the engine's change log (D57).
//   Entities: anything with DestroyRequest
struct CleanupSystem {
    static void update();
};

} // namespace bloons
