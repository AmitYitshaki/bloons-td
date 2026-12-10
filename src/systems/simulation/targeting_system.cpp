#include "systems/simulation/targeting_system.h"

#include "core/ecs.h"
#include "core/physics.h"

namespace bloons {

void TargetingSystem::update()
{
    static const bagel::Mask towerMask = maskOf<Position, Sprite, Tower, Target>();
    static const bagel::Mask bloonMask = maskOf<Position, PathFollower, Bloon>();
    const std::optional<b2WorldId> world = findPhysicsWorld();
    if (!world) {
        return;
    }

    forEachEntity(towerMask, [&](bagel::Entity tower) {
        const Position& towerPosition = component<Position>(tower);
        const float range = towerDefinition(component<Tower>(tower).kind).rangePixels;

        bagel::EntityId bestBloon = NO_ENTITY;
        float bestDistance = -1.0f;
        queryCircle(*world, {towerPosition.x, towerPosition.y}, range, PhysicsCategory::Bloon,
                    [&](bagel::Entity bloon) {
                        if (hasComponents(bloon, bloonMask)) {
                            const float travelled = component<PathFollower>(bloon).distance;
                            if (travelled > bestDistance) {
                                bestDistance = travelled;
                                bestBloon = bloon.id;
                            }
                        }
                        return true;   // keep looking: we want the furthest bloon
                    });

        component<Target>(tower).bloon = bestBloon;
        if (bestBloon != NO_ENTITY) {
            const Position& bloonPosition = component<Position>(bagel::Entity{bestBloon});
            component<Sprite>(tower).rotationRadians =
                rotationFacing({bloonPosition.x - towerPosition.x, bloonPosition.y - towerPosition.y});
        }
    });
}

} // namespace bloons
