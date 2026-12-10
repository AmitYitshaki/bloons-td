// AttackSystem (docs/architecture.md §5.2 #9).
#pragma once

namespace bloons {

// Counts each tower's cooldown down; when it is ready and has a target, fires its projectile
// from the tower toward where the target is now (it does not follow the target, D15) and
// restarts the cooldown.
//   Entities: Towers (Position, Tower, Cooldown, Target), Level (PhysicsWorld)
//   Reads:    Position of the target; TOWERS (cooldown, projectile)
//   Writes:   Cooldown; creates Projectile entities
struct AttackSystem {
    static void update(float stepSeconds);
};

} // namespace bloons
