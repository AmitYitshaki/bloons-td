#include "entities/effect.h"

#include "core/ecs.h"

namespace bloons {
namespace {

constexpr float EFFECT_SECONDS_PER_FRAME = 0.05f;
constexpr float POP_EFFECT_SIZE = 96.0f;   // smaller than the sheet: the burst should hug the bloon

} // namespace

bagel::Entity createEffect(EffectKind kind, Vec2 center, std::uint32_t tintRgba)
{
    const TextureId texture = kind == EffectKind::Pop ? TextureId::EffectPop : TextureId::EffectExplosion;
    const TextureDefinition& definition = textureDefinition(texture);
    const bagel::Entity effect = createEntityChecked();

    addComponent(effect, Position{center.x, center.y});
    Sprite sprite;
    sprite.texture = texture;
    // The explosion sheet is drawn at its own size, which matches the bomb's splash diameter.
    sprite.width = kind == EffectKind::Pop ? POP_EFFECT_SIZE : static_cast<float>(definition.frameWidth);
    sprite.height = kind == EffectKind::Pop ? POP_EFFECT_SIZE : static_cast<float>(definition.frameHeight);
    sprite.tintRgba = tintRgba;
    sprite.layer = DrawLayer::Effects;
    addComponent(effect, sprite);
    addComponent(effect, Animation{definition.frameCount, EFFECT_SECONDS_PER_FRAME, 0.0f});
    addComponent(effect, Lifetime{definition.frameCount * EFFECT_SECONDS_PER_FRAME});
    return effect;
}

} // namespace bloons
