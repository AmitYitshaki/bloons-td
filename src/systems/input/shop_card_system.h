// ShopCardSystem (docs/architecture.md §5.2 #3).
#pragma once

namespace bloons {

// Shows the explanation card of the shop button under the pointer and hides all the others
// (D43). No card is shown while a dialog is open or after Won / Lost, since the shop is
// inactive then (D47).
//   Entities: Cursor (Pointer), shop Buttons (Position, Button), cards (Sprite, ShopCard),
//             dialog parts (DialogElement), Level (RoundState)
//   Writes:   Sprite.visible of the cards
struct ShopCardSystem {
    static void update();
};

} // namespace bloons
