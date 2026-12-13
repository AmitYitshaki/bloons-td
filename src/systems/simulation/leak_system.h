// LeakSystem (docs/architecture.md §5.2 #14, docs/game-design.md §3.3).
#pragma once

namespace bloons {

// For every bloon that reached the exit: the player loses leakCost(layer) lives and the bloon is
// destroyed. The only writer of Lives.
//   Entities: Bloons (Bloon, ReachedExit), Player (Lives)
//   Writes:   Lives, DestroyRequest
struct LeakSystem {
    static void update();
};

} // namespace bloons
