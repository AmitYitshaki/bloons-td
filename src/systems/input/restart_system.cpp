#include "systems/input/restart_system.h"

#include "core/ecs.h"
#include "entities/game_setup.h"

namespace bloons {

void RestartSystem::update()
{
    static const bagel::Mask requestMask = maskOf<RestartRequest>();
    if (!findFirstEntity(requestMask)) {
        return;
    }

    // Every live entity has at least one component; destroyed ids have an empty mask.
    const int count = issuedEntityCount();
    for (int id = 0; id < count; ++id) {
        const bagel::Entity entity{static_cast<bagel::EntityId>(id)};
        if (bagel::World::mask(entity).ctz() != -1) {
            addTag<DestroyRequest>(entity);
        }
    }
    createNewGame();
    BLOONS_LOG_INFO("New game started");
}

} // namespace bloons
