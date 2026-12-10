// InputSystem (docs/architecture.md §5.2 #1).
#pragma once

namespace bloons {

class SdlContext;

// Reads this frame's SDL events into the Cursor's Pointer and Position, in logical 1920x1080
// coordinates. The only writer of input; it does not interpret it.
//   Entities: Cursor (Position, Pointer)
//   Writes:   Position, Pointer
// Returns false when the player closed the window.
struct InputSystem {
    static bool update(const SdlContext& sdl);
};

} // namespace bloons
