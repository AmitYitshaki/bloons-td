#include "systems/simulation/collision_system.h"

#include "core/ecs.h"
#include "core/physics.h"
#include "entities/effect.h"

namespace bloons {
namespace {

bool isPoppable(bagel::Entity bloon)
{
    static const bagel::Mask bloonMask = maskOf<Bloon>();
    static const bagel::Mask poppedMask = maskOf<Popped>();
    static const bagel::Mask destroyedMask = maskOf<DestroyRequest>();
    return hasComponents(bloon, bloonMask) && !hasComponents(bloon, poppedMask) &&
           !hasComponents(bloon, destroyedMask);
}

void explode(b2WorldId world, Vec2 center, float radius)
{
    queryCircle(world, center, radius, PhysicsCategory::Bloon, [](bagel::Entity bloon) {
        if (isPoppable(bloon)) {
            addTag<Popped>(bloon);
        }
        return true;
    });
    createEffect(EffectKind::Explosion, center);
}

} // namespace

void CollisionSystem::update()
{
    static const bagel::Mask projectileMask = maskOf<Position, Projectile>();
    static const bagel::Mask destroyedMask = maskOf<DestroyRequest>();
    const std::optional<b2WorldId> world = findPhysicsWorld();
    if (!world) {
        return;
    }

    const b2SensorEvents events = b2World_GetSensorEvents(*world);
    for (int index = 0; index < events.beginCount; ++index) {
        const b2SensorBeginTouchEvent& event = events.beginEvents[index];
        if (!b2Shape_IsValid(event.sensorShapeId) || !b2Shape_IsValid(event.visitorShapeId)) {
            continue;
        }
        const bagel::Entity projectile = entityFromShape(event.sensorShapeId);
        const bagel::Entity bloon = entityFromShape(event.visitorShapeId);
        // A projectile is used up by its first hit; later events of the same step are ignored.
        if (!hasComponents(projectile, projectileMask) || hasComponents(projectile, destroyedMask) ||
            !isPoppable(bloon)) {
            continue;
        }

        const ProjectileDefinition& definition = projectileDefinition(component<Projectile>(projectile).kind);
        if (definition.splashRadiusPixels > 0.0f) {
            const Position& center = component<Position>(projectile);
            explode(*world, {center.x, center.y}, definition.splashRadiusPixels);
        } else {
            addTag<Popped>(bloon);
        }
        addTag<DestroyRequest>(projectile);
    }
}

} // namespace bloons
