// SpawnSystem (docs/architecture.md §5.2 #7).
#pragma once

namespace bloons {

// While a round is Active, creates its bloons at the path entrance, group after group, at each
// group's interval (ROUNDS in data/rounds.h). Marks the spawner finished after the last bloon.
//   Entities: Level (RoundState, Spawner, PhysicsWorld)
//   Writes:   Spawner; creates Bloon entities
struct SpawnSystem {
    static void update(float stepSeconds);
};

} // namespace bloons
