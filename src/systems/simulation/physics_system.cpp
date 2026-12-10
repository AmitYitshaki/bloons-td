#include "systems/simulation/physics_system.h"

#include "core/ecs.h"
#include "core/physics.h"

namespace bloons {

void PhysicsSystem::update(float stepSeconds)
{
    static const bagel::Mask bloonMask = maskOf<Position, Body, PathFollower>();
    static const bagel::Mask projectileMask = maskOf<Position, Body, Projectile>();
    const std::optional<b2WorldId> world = findPhysicsWorld();
    if (!world) {
        return;
    }

    forEachEntity(bloonMask, [](bagel::Entity bloon) {
        const Position& position = component<Position>(bloon);
        b2Body_SetTransform(component<Body>(bloon).id, {position.x, position.y}, b2Rot_identity);
    });

    b2World_Step(*world, stepSeconds, PHYSICS_SUBSTEPS);

    forEachEntity(projectileMask, [](bagel::Entity projectile) {
        const b2Vec2 position = b2Body_GetPosition(component<Body>(projectile).id);
        component<Position>(projectile) = Position{position.x, position.y};
    });
}

} // namespace bloons
