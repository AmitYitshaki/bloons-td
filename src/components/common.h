// Components shared by several entity kinds: position, drawing, timing and destruction.
// See docs/architecture.md §4. Components are plain data (docs/conventions.md §4).
#pragma once

#include "data/sprites.h"

#include <cstdint>

namespace bloons {

// Center of the entity in logical screen pixels (1920x1080).
// Dense: almost every entity has one.
struct Position {
    float x = 0.0f;
    float y = 0.0f;
};

// Draw order: lower layers are drawn first. Gaps leave room for new layers.
enum class DrawLayer : std::uint8_t {
    Background = 0,
    Towers = 20,
    Bloons = 30,
    Projectiles = 40,
    Effects = 50,
    Preview = 60,
    PanelBackground = 70,
    PanelWidgets = 80,
    PanelIcons = 90,
    PanelCards = 95,       // a shop button's explanation card, over its icon (D43)
    Overlay = 100,
    DialogDim = 110,       // the open dialog darkens everything below it (D39)
    DialogBox = 120,
    DialogButtons = 130,
};

// What to draw for the entity: one frame of a texture, centered on Position, scaled to
// width x height, rotated and tinted. The texture itself is owned by SdlContext.
// Dense: almost every entity is drawn.
struct Sprite {
    TextureId texture = TextureId::Bloon;
    int frame = 0;
    float width = 0.0f;
    float height = 0.0f;
    float rotationRadians = 0.0f;   // clockwise; 0 = the art's own orientation (facing up)
    std::uint32_t tintRgba = 0xFFFFFFFF;
    DrawLayer layer = DrawLayer::Background;
    bool visible = true;
};

// Plays the frames of the sprite's sheet once, from frame 0 to the last one.
// Dense: carried by visual effects, which are numerous in late rounds.
struct Animation {
    int frameCount = 1;
    float secondsPerFrame = 0.05f;
    float elapsedSeconds = 0.0f;
};

// Time left until the entity is destroyed (projectiles, visual effects).
// Dense: carried by projectiles and effects, which are numerous in late rounds.
struct Lifetime {
    float remainingSeconds = 0.0f;
};

// Tag: CleanupSystem destroys the entity at the end of the step (D09).
struct DestroyRequest {};

} // namespace bloons
