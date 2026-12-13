// PopSystem (docs/architecture.md §5.2 #13, docs/game-design.md §3.2).
#pragma once

namespace bloons {

// For every bloon popped this step: pays the player POP_REWARD, creates the layer's children at
// the same path distance (spread by CHILD_SPACING_PIXELS), shows a pop effect in the layer's
// color, and destroys the bloon (D08: split = destroy the parent, create the children).
//   Entities: Bloons (Position, Bloon, PathFollower, Popped), Player (Wallet), Level (PhysicsWorld)
//   Reads:    LAYERS
//   Writes:   Wallet, DestroyRequest; creates Bloon and effect entities
struct PopSystem {
    static void update();
};

} // namespace bloons
