#include "entities/bloon.h"

#include "core/ecs.h"
#include "core/path.h"
#include "core/physics.h"

namespace bloons {

bagel::Entity createBloon(b2WorldId world, LayerKind layer, float pathDistance)
{
    const LayerDefinition& definition = layerDefinition(layer);
    const bagel::Entity bloon = createEntityChecked();

    const PathFollower follower = makePathFollower(pathDistance, definition.speedPixelsPerSecond);
    const Vec2 position = pathPosition(follower);

    // Kinematic: the game rules move the bloon along the path and PhysicsSystem copies its
    // position into Box2D; Box2D only uses the body for hits and range queries (D17).
    b2BodyDef bodyDefinition = b2DefaultBodyDef();
    bodyDefinition.type = b2_kinematicBody;
    bodyDefinition.position = toBox2D(position);
    bodyDefinition.userData = userDataFromEntity(bloon);
    const b2BodyId body = b2CreateBody(world, &bodyDefinition);

    b2ShapeDef shapeDefinition = b2DefaultShapeDef();
    shapeDefinition.filter.categoryBits = PhysicsCategory::Bloon;
    shapeDefinition.material.customColor = PhysicsDebugColor::Bloon;
    shapeDefinition.enableSensorEvents = true;   // lets projectile sensors detect the bloon
    const b2Circle circle{{0.0f, 0.0f}, definition.radiusPixels};
    b2CreateCircleShape(body, &shapeDefinition, &circle);

    addComponent(bloon, Position{position.x, position.y});
    Sprite sprite;
    sprite.texture = TextureId::Bloon;
    sprite.width = definition.radiusPixels * BLOON_SPRITE_SCALE;
    sprite.height = definition.radiusPixels * BLOON_SPRITE_SCALE;
    sprite.tintRgba = definition.tintRgba;
    sprite.layer = DrawLayer::Bloons;
    addComponent(bloon, sprite);
    addComponent(bloon, Body{body});
    addComponent(bloon, Bloon{layer});
    addComponent(bloon, follower);
    return bloon;
}

} // namespace bloons
