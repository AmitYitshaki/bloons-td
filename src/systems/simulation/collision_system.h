// CollisionSystem (docs/architecture.md §5.2 #11).
#pragma once

namespace bloons {

// Turns this step's Box2D sensor events (a projectile began touching a bloon) into pops:
//   Dart: the touched bloon gets Popped.
//   Bomb: every bloon within the splash radius gets Popped, and an explosion effect appears.
// The projectile is used up (DestroyRequest). A bloon already popped this step is ignored, and
// a dart touching it keeps flying (one hit pops one layer, D07). Must run right after
// PhysicsSystem: sensor events are only valid until the next world step.
//   Entities: Projectiles (Position, Projectile), Bloons (Bloon), Level (PhysicsWorld)
//   Writes:   Popped (tag), DestroyRequest (tag); creates effect entities
struct CollisionSystem {
    static void update();
};

} // namespace bloons
