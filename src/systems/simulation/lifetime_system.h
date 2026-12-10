// LifetimeSystem (docs/architecture.md §5.2 #14).
#pragma once

namespace bloons {

// Counts Lifetime down and marks the entity for destruction when it runs out (projectiles that
// missed, finished visual effects).
//   Entities: anything with Lifetime
//   Writes:   Lifetime, DestroyRequest
struct LifetimeSystem {
    static void update(float stepSeconds);
};

} // namespace bloons
