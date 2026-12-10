// Creates the entities of a new game. Used when the game starts and by RestartSystem.
#pragma once

namespace bloons {

// Creates the Level (with its physics world), the Player, the Cursor, the side panel with its
// HUD icons, the 8 shop buttons, the Start button and the (hidden) Restart button.
void createNewGame();

} // namespace bloons
