#include "systems/simulation/pop_system.h"

#include "core/ecs.h"
#include "core/physics.h"
#include "entities/bloon.h"
#include "entities/effect.h"

#include <algorithm>

namespace bloons {

void PopSystem::update()
{
    static const bagel::Mask poppedMask = maskOf<Position, Bloon, PathFollower, Popped>();
    static const bagel::Mask playerMask = maskOf<Wallet>();
    const std::optional<b2WorldId> world = findPhysicsWorld();
    const std::optional<bagel::Entity> player = findFirstEntity(playerMask);
    if (!world || !player) {
        return;
    }
    Wallet& wallet = component<Wallet>(*player);

    forEachEntity(poppedMask, [&](bagel::Entity bloon) {
        const LayerKind layer = component<Bloon>(bloon).layer;
        const LayerDefinition& definition = layerDefinition(layer);
        const float distance = component<PathFollower>(bloon).distance;
        const Position position = component<Position>(bloon);

        wallet.money += POP_REWARD;
        // Children are spread around the parent's distance: e.g. 4 children at -27, -9, +9, +27.
        for (int child = 0; child < definition.childCount; ++child) {
            const float offset = (child - (definition.childCount - 1) / 2.0f) * CHILD_SPACING_PIXELS;
            createBloon(*world, definition.child, std::max(0.0f, distance + offset));
        }
        createEffect(EffectKind::Pop, {position.x, position.y}, definition.tintRgba);
        removeComponent<Popped>(bloon);
        addTag<DestroyRequest>(bloon);
    });
}

} // namespace bloons
