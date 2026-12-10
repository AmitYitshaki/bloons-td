// RoundEndSystem (docs/architecture.md §5.2 #15).
#pragma once

namespace bloons {

// Ends an Active round once the spawner is finished and no bloon is left: pays the round bonus,
// advances the round counter and returns to Preparing.
//   Entities: Level (RoundState, Spawner), Bloons (Bloon), Player (Wallet)
//   Writes:   RoundState, Wallet
struct RoundEndSystem {
    static void update();
};

} // namespace bloons
