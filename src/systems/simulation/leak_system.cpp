#include "systems/simulation/leak_system.h"

#include "core/ecs.h"

#include <algorithm>

namespace bloons {

void LeakSystem::update()
{
    static const bagel::Mask leakedMask = maskOf<Bloon, ReachedExit>();
    static const bagel::Mask destroyedMask = maskOf<DestroyRequest>();
    static const bagel::Mask playerMask = maskOf<Lives>();
    const std::optional<bagel::Entity> player = findFirstEntity(playerMask);
    if (!player) {
        return;
    }
    Lives& lives = component<Lives>(*player);

    forEachEntity(leakedMask, [&](bagel::Entity bloon) {
        // A bloon popped in the same step is already destroyed and its children carry on.
        if (hasComponents(bloon, destroyedMask)) {
            return;
        }
        lives.lives = std::max(0, lives.lives - leakCost(component<Bloon>(bloon).layer));
        addTag<DestroyRequest>(bloon);
    });
}

} // namespace bloons
