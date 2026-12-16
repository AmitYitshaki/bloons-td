// Creates the entities of a new game. Used when the game starts and by RestartSystem.
#pragma once

namespace bloons {

// Creates the Level (with its physics world), the Player, the Cursor, the side panel with its
// HUD icons, the shop (8 buttons, each with its tower icon and hidden explanation card), the
// Start button, the panel's restart and "?" buttons, and the end screen's (hidden) Restart button.
void createNewGame();

} // namespace bloons
