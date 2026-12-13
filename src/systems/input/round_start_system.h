// RoundStartSystem (docs/architecture.md §5.2 #6).
#pragma once

namespace bloons {

// Preparing + StartRoundRequest -> Active: resets the spawner for the current round and removes
// the request.
//   Entities: Level (RoundState, Spawner, StartRoundRequest)
//   Writes:   RoundState.phase, Spawner; removes StartRoundRequest
struct RoundStartSystem {
    static void update();
};

} // namespace bloons
