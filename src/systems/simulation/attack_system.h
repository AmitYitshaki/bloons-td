// AttackSystem (docs/architecture.md §5.2 #10).
#pragma once

namespace bloons {

// Counts each tower's cooldown down; when it is ready and has a target, fires its projectile
// from the tower toward the point where it will meet the target, predicted from the target's
// speed along the path, and restarts the cooldown. The projectile then flies straight and does
// not follow the target (D15, D38).
//   Entities: Towers (Position, Tower, Cooldown, Target), Level (PhysicsWorld)
//   Reads:    PathFollower of the target; TOWERS (cooldown, projectile); PROJECTILES (speed)
//   Writes:   Cooldown; creates Projectile entities
struct AttackSystem {
    static void update(float stepSeconds);
};

} // namespace bloons
