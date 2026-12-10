#include "core/physics.h"

#include "core/ecs.h"

namespace bloons {

void configurePhysicsUnits()
{
    b2SetLengthUnitsPerMeter(PHYSICS_PIXELS_PER_METER);
}

void* userDataFromEntity(bagel::Entity entity)
{
    return reinterpret_cast<void*>(static_cast<std::uintptr_t>(entity.id));
}

bagel::Entity entityFromShape(b2ShapeId shape)
{
    const void* userData = b2Body_GetUserData(b2Shape_GetBody(shape));
    return bagel::Entity{static_cast<bagel::EntityId>(reinterpret_cast<std::uintptr_t>(userData))};
}

std::optional<b2WorldId> findPhysicsWorld()
{
    static const bagel::Mask levelMask = maskOf<PhysicsWorld>();
    const std::optional<bagel::Entity> level = findFirstEntity(levelMask);
    if (!level) {
        return std::nullopt;
    }
    return component<PhysicsWorld>(*level).id;
}

} // namespace bloons
