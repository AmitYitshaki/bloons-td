// Player and cursor entity factories (docs/architecture.md §3).
#pragma once

#include <bagel.h>

namespace bloons {

// Player: Wallet (START_MONEY), Lives (START_LIVES), BuildMode (off). Has nothing to draw.
bagel::Entity createPlayer();

// Cursor: Position, Pointer. Uses the operating system's mouse cursor, so it has no sprite.
bagel::Entity createCursor();

} // namespace bloons
