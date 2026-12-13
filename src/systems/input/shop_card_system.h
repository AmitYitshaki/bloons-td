// ShopCardSystem (docs/architecture.md §5.2 #3).
#pragma once

namespace bloons {

// Shows the explanation card of the shop button under the pointer and hides all the others
// (D43). No card is shown while a dialog is open, since the shop is inactive then.
//   Entities: Cursor (Pointer), shop Buttons (Position, Button), cards (Sprite, ShopCard),
//             dialog parts (DialogElement)
//   Writes:   Sprite.visible of the cards
struct ShopCardSystem {
    static void update();
};

} // namespace bloons
