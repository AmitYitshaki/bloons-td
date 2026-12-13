#include "systems/render/render_system.h"

#include "core/ecs.h"
#include "core/sdl_context.h"
#include "data/ui.h"

#include <iterator>
#include <numbers>

namespace bloons {
namespace {

constexpr DrawLayer DRAW_ORDER[] = {
    DrawLayer::Background,  DrawLayer::Towers,          DrawLayer::Bloons,       DrawLayer::Projectiles,
    DrawLayer::Effects,     DrawLayer::Preview,         DrawLayer::PanelBackground, DrawLayer::PanelWidgets,
    DrawLayer::PanelIcons,  DrawLayer::PanelCards,      DrawLayer::Overlay,      DrawLayer::DialogDim,
    DrawLayer::DialogBox,   DrawLayer::DialogButtons,
};

void drawPreviewRange(const SdlContext& sdl)
{
    static const bagel::Mask previewMask = maskOf<Position, Sprite, Preview>();
    forEachEntity(previewMask, [&sdl](bagel::Entity entity) {
        if (!component<Sprite>(entity).visible) {
            return;
        }
        const Preview& preview = component<Preview>(entity);
        const Position& position = component<Position>(entity);
        const float diameter = 2.0f * towerDefinition(preview.towerKind).rangePixels;
        drawTextureFrame(sdl, static_cast<int>(TextureId::RangeRing), 0, position.x, position.y, diameter, diameter,
                         0.0f, preview.valid ? TINT_RANGE_VALID : TINT_RANGE_INVALID);
    });
}

} // namespace

void drawTextureFrame(const SdlContext& sdl, int textureIndex, int frame, float centerX, float centerY,
                      float width, float height, float rotationRadians, unsigned int tintRgba)
{
    SDL_Texture* texture = sdl.texture(static_cast<TextureId>(textureIndex));
    if (texture == nullptr) {
        return;   // missing file: already reported when loading
    }
    const TextureDefinition& definition = TEXTURES[textureIndex];
    const SDL_FRect source{static_cast<float>(frame * definition.frameWidth), 0.0f,
                           static_cast<float>(definition.frameWidth), static_cast<float>(definition.frameHeight)};
    const SDL_FRect destination{centerX - width / 2.0f, centerY - height / 2.0f, width, height};
    SDL_SetTextureColorMod(texture, (tintRgba >> 24) & 0xFF, (tintRgba >> 16) & 0xFF, (tintRgba >> 8) & 0xFF);
    SDL_SetTextureAlphaMod(texture, tintRgba & 0xFF);
    const double degrees = rotationRadians * 180.0 / std::numbers::pi;
    SDL_RenderTextureRotated(sdl.renderer(), texture, &source, &destination, degrees, nullptr, SDL_FLIP_NONE);
}

void RenderSystem::update(const SdlContext& sdl)
{
    static const bagel::Mask spriteMask = maskOf<Position, Sprite>();

    SDL_SetRenderDrawColor(sdl.renderer(), 0, 0, 0, 255);
    SDL_RenderClear(sdl.renderer());

    for (const DrawLayer layer : DRAW_ORDER) {
        forEachEntity(spriteMask, [&sdl, layer](bagel::Entity entity) {
            const Sprite& sprite = component<Sprite>(entity);
            if (sprite.layer != layer || !sprite.visible) {
                return;
            }
            const Position& position = component<Position>(entity);
            drawTextureFrame(sdl, static_cast<int>(sprite.texture), sprite.frame, position.x, position.y,
                             sprite.width, sprite.height, sprite.rotationRadians, sprite.tintRgba);
        });
        // The range ring goes above the map and the towers, below bloons.
        if (layer == DrawLayer::Towers) {
            drawPreviewRange(sdl);
        }
    }
}

} // namespace bloons
