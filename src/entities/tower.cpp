#include "entities/tower.h"

#include "core/ecs.h"
#include "core/physics.h"
#include "data/ui.h"

namespace bloons {
namespace {

Sprite towerSprite(TowerKind kind)
{
    Sprite sprite;
    sprite.texture = towerDefinition(kind).texture;
    sprite.width = TOWER_SPRITE_SIZE;
    sprite.height = TOWER_SPRITE_SIZE;
    sprite.layer = DrawLayer::Towers;
    return sprite;
}

} // namespace

bagel::Entity createTower(b2WorldId world, TowerKind kind, Vec2 center)
{
    const bagel::Entity tower = createEntityChecked();

    b2BodyDef bodyDefinition = b2DefaultBodyDef();
    bodyDefinition.type = b2_staticBody;
    bodyDefinition.position = toBox2D(center);
    bodyDefinition.userData = userDataFromEntity(tower);
    const b2BodyId body = b2CreateBody(world, &bodyDefinition);

    b2ShapeDef shapeDefinition = b2DefaultShapeDef();
    shapeDefinition.filter.categoryBits = PhysicsCategory::Tower;
    shapeDefinition.material.customColor = PhysicsDebugColor::Tower;
    const b2Circle footprint{{0.0f, 0.0f}, TOWER_FOOTPRINT_RADIUS};
    b2CreateCircleShape(body, &shapeDefinition, &footprint);

    addComponent(tower, Position{center.x, center.y});
    addComponent(tower, towerSprite(kind));
    addComponent(tower, Body{body});
    addComponent(tower, Tower{kind});
    addComponent(tower, Cooldown{0.0f});
    addComponent(tower, Target{NO_ENTITY});
    return tower;
}

bagel::Entity createPlacementPreview(TowerKind kind, Vec2 center)
{
    const bagel::Entity preview = createEntityChecked();
    addComponent(preview, Position{center.x, center.y});
    Sprite sprite = towerSprite(kind);
    sprite.tintRgba = TINT_PREVIEW;
    sprite.layer = DrawLayer::Preview;
    addComponent(preview, sprite);
    addComponent(preview, Preview{kind, false});
    return preview;
}

} // namespace bloons
