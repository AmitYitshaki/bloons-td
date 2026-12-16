#include "entities/effect.h"

#include "core/ecs.h"

namespace bloons {

bagel::Entity createEffect(EffectKind kind, Vec2 center, std::uint32_t tintRgba)
{
    const EffectDefinition& effectRow = effectDefinition(kind);
    const TextureDefinition& sheet = textureDefinition(effectRow.texture);
    const bagel::Entity effect = createEntityChecked();

    addComponent(effect, Position{center.x, center.y});
    Sprite sprite;
    sprite.texture = effectRow.texture;
    sprite.width = effectRow.sizePixels;
    sprite.height = effectRow.sizePixels;
    sprite.tintRgba = tintRgba;
    sprite.layer = DrawLayer::Effects;
    addComponent(effect, sprite);
    addComponent(effect, Animation{sheet.frameCount, EFFECT_SECONDS_PER_FRAME, 0.0f});
    addComponent(effect, Lifetime{sheet.frameCount * EFFECT_SECONDS_PER_FRAME});
    return effect;
}

} // namespace bloons
