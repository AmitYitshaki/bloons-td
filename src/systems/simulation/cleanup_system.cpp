#include "systems/simulation/cleanup_system.h"

#include "core/ecs.h"

#include <box2d/box2d.h>

namespace bloons {

void CleanupSystem::update()
{
    static const bagel::Mask bodyMask = maskOf<DestroyRequest, Body>();
    static const bagel::Mask worldMask = maskOf<DestroyRequest, PhysicsWorld>();
    static const bagel::Mask destroyMask = maskOf<DestroyRequest>();

    forEachEntity(bodyMask, [](bagel::Entity entity) {
        const b2BodyId body = component<Body>(entity).id;
        if (b2Body_IsValid(body)) {
            b2DestroyBody(body);
        }
    });
    forEachEntity(worldMask, [](bagel::Entity entity) {
        const b2WorldId world = component<PhysicsWorld>(entity).id;
        if (b2World_IsValid(world)) {
            b2DestroyWorld(world);
        }
    });
    forEachEntity(destroyMask, [](bagel::Entity entity) { bagel::World::destroyEntity(entity); });

    // The engine logs every mask change for its queries. The game uses no queries, so the log is
    // only discarded here, or it would grow for the whole game (D57).
    bagel::World::flush();
}

} // namespace bloons
