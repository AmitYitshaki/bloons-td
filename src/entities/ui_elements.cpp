#include "entities/ui_elements.h"

#include "core/ecs.h"

namespace bloons {

bagel::Entity createButton(ButtonAction action, TowerKind towerKind, Vec2 center, float width, float height,
                           TextureId texture, DrawLayer layer)
{
    const bagel::Entity button = createDecoration(texture, center, width, height, layer);
    addComponent(button, Button{action, towerKind, width, height});
    return button;
}

bagel::Entity createDecoration(TextureId texture, Vec2 center, float width, float height, DrawLayer layer, int frame)
{
    const bagel::Entity decoration = createEntityChecked();
    addComponent(decoration, Position{center.x, center.y});
    Sprite sprite;
    sprite.texture = texture;
    sprite.frame = frame;
    sprite.width = width;
    sprite.height = height;
    sprite.layer = layer;
    addComponent(decoration, sprite);
    return decoration;
}

} // namespace bloons
