#include "entities/projectile.h"

#include "core/ecs.h"
#include "core/physics.h"

namespace bloons {

bagel::Entity createProjectile(b2WorldId world, ProjectileKind kind, Vec2 origin, Vec2 direction)
{
    const ProjectileDefinition& definition = projectileDefinition(kind);
    const bagel::Entity projectile = createEntityChecked();

    b2BodyDef bodyDefinition = b2DefaultBodyDef();
    bodyDefinition.type = b2_dynamicBody;
    bodyDefinition.position = toBox2D(origin);
    bodyDefinition.linearVelocity = toBox2D(direction * definition.speedPixelsPerSecond);
    bodyDefinition.gravityScale = 0.0f;
    bodyDefinition.enableSleep = false;   // a sleeping body would stop reporting sensor overlaps
    bodyDefinition.userData = userDataFromEntity(projectile);
    const b2BodyId body = b2CreateBody(world, &bodyDefinition);

    // A sensor never pushes anything; it only reports overlaps with shapes of the mask (bloons).
    b2ShapeDef shapeDefinition = b2DefaultShapeDef();
    shapeDefinition.isSensor = true;
    shapeDefinition.enableSensorEvents = true;
    shapeDefinition.filter.categoryBits = PhysicsCategory::Projectile;
    shapeDefinition.material.customColor = PhysicsDebugColor::Projectile;
    shapeDefinition.filter.maskBits = PhysicsCategory::Bloon;
    const b2Circle circle{{0.0f, 0.0f}, definition.radiusPixels};
    b2CreateCircleShape(body, &shapeDefinition, &circle);

    addComponent(projectile, Position{origin.x, origin.y});
    Sprite sprite;
    sprite.texture = definition.texture;
    sprite.width = definition.spriteWidth;
    sprite.height = definition.spriteHeight;
    sprite.rotationRadians = rotationFacing(direction);
    sprite.layer = DrawLayer::Projectiles;
    addComponent(projectile, sprite);
    addComponent(projectile, Body{body});
    addComponent(projectile, Projectile{kind});
    addComponent(projectile, Lifetime{definition.lifetimeSeconds});
    return projectile;
}

} // namespace bloons
