// ButtonSystem (docs/architecture.md §5.2 #2).
#pragma once

namespace bloons {

// Turns a click on a button into a request, and keeps the buttons' look in sync with what they
// can do right now:
//   BuyTower    -> Player's BuildMode (if the player can afford the tower); grey when not.
//   StartRound  -> StartRoundRequest on the Level (only while Preparing); grey otherwise.
//   Restart     -> RestartRequest on the Level. The end-screen button is shown only after
//                  Won / Lost; the restart dialog's confirm button whenever the dialog is open.
//   AskRestart  -> opens the restart dialog (and leaves build mode); after Won / Lost it restarts
//                  at once, since there is no progress to lose (D39).
//   CloseDialog -> destroys the dialog (DestroyRequest on every DialogElement); so does Escape.
//   ShowHowToPlay / ShowBloonInfo -> opens page 1 / page 2 of the instructions window (the "?"
//                  button; Next / Back replace the open page) and leaves build mode (D44).
// While a dialog is open it is modal: every button outside it is grey and ignores clicks.
//   Entities: Buttons (Position, Sprite, Button), Cursor (Pointer), Player (Wallet, BuildMode),
//             Level (RoundState), dialog parts (DialogElement)
//   Writes:   Sprite (tint, visible, frame), BuildMode, StartRoundRequest, RestartRequest,
//             DestroyRequest on dialog parts; creates the restart dialog and the
//             instructions window
struct ButtonSystem {
    static void update();
};

} // namespace bloons
