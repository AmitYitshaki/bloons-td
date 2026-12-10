#include "systems/simulation/lifetime_system.h"

#include "core/ecs.h"

namespace bloons {

void LifetimeSystem::update(float stepSeconds)
{
    static const bagel::Mask lifetimeMask = maskOf<Lifetime>();
    forEachEntity(lifetimeMask, [stepSeconds](bagel::Entity entity) {
        Lifetime& lifetime = component<Lifetime>(entity);
        lifetime.remainingSeconds -= stepSeconds;
        if (lifetime.remainingSeconds <= 0.0f) {
            addTag<DestroyRequest>(entity);
        }
    });
}

} // namespace bloons
