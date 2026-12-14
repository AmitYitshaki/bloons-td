// Visual effect entity factory: short animations that do not affect the game rules.
#pragma once

#include "core/vec2.h"
#include "data/effects.h"

#include <bagel.h>

#include <cstdint>

namespace bloons {

// Plays the effect's sprite sheet once at `center`, then disappears. Texture and size come from
// EFFECTS (data/effects.h).
// Components: Position, Sprite, Animation, Lifetime.
bagel::Entity createEffect(EffectKind kind, Vec2 center, std::uint32_t tintRgba = 0xFFFFFFFF);

} // namespace bloons
