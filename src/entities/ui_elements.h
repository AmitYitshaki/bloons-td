// UI entity factories: buttons and static images (docs/architecture.md §3).
#pragma once

#include "components/components.h"
#include "core/vec2.h"

#include <bagel.h>

namespace bloons {

// Button: Position, Sprite, Button. `texture` is drawn at the button's size.
bagel::Entity createButton(ButtonAction action, TowerKind towerKind, Vec2 center, float width, float height,
                           TextureId texture, DrawLayer layer);

// Decoration: a static image with Position and Sprite only (panel background, HUD icons, shop
// icons). It has no behavior, so no other component.
bagel::Entity createDecoration(TextureId texture, Vec2 center, float width, float height, DrawLayer layer,
                               int frame = 0);

} // namespace bloons
