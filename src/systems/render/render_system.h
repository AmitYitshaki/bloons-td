// RenderSystem (docs/architecture.md §5.2 #19).
#pragma once

namespace bloons {

class SdlContext;

// Clears the screen and draws every visible sprite, layer by layer (DrawLayer order), plus the
// range ring of the tower preview (green when placeable, red when not). To avoid sorting or
// allocating, it makes one pass over the entities per draw layer.
//   Entities: Position + Sprite; the preview (Position, Preview)
//   Reads:    TEXTURES (frame layout), TOWERS (range)
struct RenderSystem {
    static void update(const SdlContext& sdl);
};

// Draws `frame` of `texture` centered at (centerX, centerY), scaled to width x height, rotated
// clockwise by `rotationRadians` and tinted. Shared with HudSystem.
void drawTextureFrame(const SdlContext& sdl, int textureIndex, int frame, float centerX, float centerY,
                      float width, float height, float rotationRadians, unsigned int tintRgba);

} // namespace bloons
