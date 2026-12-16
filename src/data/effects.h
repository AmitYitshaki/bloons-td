// Visual effects (docs/game-design.md §3-4): short animations that do not affect the game rules.
// One row per effect kind; createEffect reads its texture and drawn size from here.
#pragma once

#include "data/sprites.h"

#include <cstddef>
#include <cstdint>
#include <iterator>

namespace bloons {

enum class EffectKind : std::uint8_t { Pop, Explosion, Count };

struct EffectDefinition {
    TextureId texture;
    float sizePixels;   // drawn width and height (the sheets' frames are square)
};

constexpr EffectDefinition EFFECTS[] = {
    // Smaller than its sheet: the burst should hug the bloon.
    /* Pop       */ {TextureId::EffectPop, 96.0f},
    // Drawn at the sheet's own size, which matches the bomb's splash diameter.
    /* Explosion */ {TextureId::EffectExplosion,
                     static_cast<float>(textureDefinition(TextureId::EffectExplosion).frameWidth)},
};
static_assert(std::size(EFFECTS) == static_cast<std::size_t>(EffectKind::Count), "one row per EffectKind");

constexpr const EffectDefinition& effectDefinition(EffectKind kind)
{
    return EFFECTS[static_cast<int>(kind)];
}

constexpr float EFFECT_SECONDS_PER_FRAME = 0.05f;

} // namespace bloons
