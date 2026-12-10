// TargetingSystem (docs/architecture.md §5.2 #8).
#pragma once

namespace bloons {

// Chooses each tower's target: of the bloons within the tower's range, the one furthest along
// the path ("first"). The range test is a Box2D circle query, so a tower only looks at bloons
// the broadphase reports near it. Also turns the tower's sprite toward the target.
//   Entities: Towers (Position, Sprite, Tower, Target), Level (PhysicsWorld)
//   Reads:    PathFollower of bloons; TOWERS (range)
//   Writes:   Target, Sprite.rotationRadians
struct TargetingSystem {
    static void update();
};

} // namespace bloons
