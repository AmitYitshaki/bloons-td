// GameEndSystem (docs/architecture.md §5.2 #16).
#pragma once

namespace bloons {

// Decides the end of the game: no lives left -> Lost; the last round completed -> Won.
// Losing is checked first, so running out of lives on the last bloon of round 10 is a loss.
//   Entities: Player (Lives), Level (RoundState)
//   Writes:   RoundState.phase
struct GameEndSystem {
    static void update();
};

} // namespace bloons
