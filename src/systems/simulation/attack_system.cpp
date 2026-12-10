#include "systems/simulation/attack_system.h"

#include "core/ecs.h"
#include "core/physics.h"
#include "entities/projectile.h"

#include <algorithm>

namespace bloons {

void AttackSystem::update(float stepSeconds)
{
    static const bagel::Mask towerMask = maskOf<Position, Tower, Cooldown, Target>();
    static const bagel::Mask bloonMask = maskOf<Position, Bloon>();
    const std::optional<b2WorldId> world = findPhysicsWorld();
    if (!world) {
        return;
    }

    forEachEntity(towerMask, [&](bagel::Entity tower) {
        Cooldown& cooldown = component<Cooldown>(tower);
        cooldown.remainingSeconds = std::max(0.0f, cooldown.remainingSeconds - stepSeconds);

        const bagel::EntityId targetId = component<Target>(tower).bloon;
        // The engine reuses ids: re-validate that the target is still a bloon.
        if (cooldown.remainingSeconds > 0.0f || targetId == NO_ENTITY ||
            !hasComponents(bagel::Entity{targetId}, bloonMask)) {
            return;
        }
        const TowerDefinition& definition = towerDefinition(component<Tower>(tower).kind);
        const Position& from = component<Position>(tower);
        const Position& to = component<Position>(bagel::Entity{targetId});
        const Vec2 direction = normalized({to.x - from.x, to.y - from.y});
        createProjectile(*world, definition.projectile, {from.x, from.y}, direction);
        cooldown.remainingSeconds = definition.cooldownSeconds;
    });
}

} // namespace bloons
