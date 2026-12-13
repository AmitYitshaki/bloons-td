// HudSystem (docs/architecture.md §5.2 #21).
#pragma once

namespace bloons {

class SdlContext;

// Draws the numbers of the side panel with the digits sprite sheet: money, lives, round "X/10"
// and the price of every shop button (red when the player cannot afford it), plus the victory
// or defeat banner when the game is over. The icons and buttons themselves are entities drawn by
// RenderSystem.
//   Entities: Player (Wallet, Lives), Level (RoundState), Buttons (Position, Button)
struct HudSystem {
    static void update(const SdlContext& sdl);
};

} // namespace bloons
