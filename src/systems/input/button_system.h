// ButtonSystem (docs/architecture.md §5.2 #2).
#pragma once

namespace bloons {

// Turns a click on a button into a request, and keeps the buttons' look in sync with what they
// can do right now:
//   BuyTower   -> Player's BuildMode (if the player can afford the tower); grey when not.
//   StartRound -> StartRoundRequest on the Level (only while Preparing); grey otherwise.
//   Restart    -> RestartRequest on the Level (only after Won / Lost); hidden otherwise.
//   Entities: Buttons (Position, Sprite, Button), Cursor (Pointer), Player (Wallet, BuildMode),
//             Level (RoundState)
//   Writes:   Sprite (tint, visible), BuildMode, StartRoundRequest, RestartRequest
struct ButtonSystem {
    static void update();
};

} // namespace bloons
