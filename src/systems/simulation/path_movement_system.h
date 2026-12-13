// PathMovementSystem (docs/architecture.md §5.2 #8).
#pragma once

namespace bloons {

// Advances every bloon along the level path by its speed and derives its Position from the
// travelled distance. Adds ReachedExit when a bloon passes the end of the path.
// Bloons are moved by game rules, not by physics (docs/decisions.md D17).
//   Entities: Bloons (Position, PathFollower)
//   Writes:   PathFollower, Position, ReachedExit (tag)
struct PathMovementSystem {
    static void update(float stepSeconds);
};

} // namespace bloons
