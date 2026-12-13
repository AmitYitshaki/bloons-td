// PhysicsSystem (docs/architecture.md §5.2 #11).
#pragma once

namespace bloons {

// Synchronizes ECS and Box2D around one world step (D17): copies bloon positions (moved by the
// game rules) into their kinematic bodies, steps the world, then copies projectile positions
// (moved by Box2D) back into Position.
//   Entities: Bloons (Position, Body, PathFollower), Projectiles (Position, Body, Projectile),
//             Level (PhysicsWorld)
//   Writes:   Box2D body transforms; Position of projectiles
struct PhysicsSystem {
    static void update(float stepSeconds);
};

} // namespace bloons
