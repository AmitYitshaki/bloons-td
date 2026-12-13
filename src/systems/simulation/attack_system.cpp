#include "systems/simulation/attack_system.h"

#include "core/ecs.h"
#include "core/path.h"
#include "core/physics.h"
#include "entities/projectile.h"

#include <algorithm>

namespace bloons {

void AttackSystem::update(float stepSeconds)
{
    static const bagel::Mask towerMask = maskOf<Position, Tower, Cooldown, Target>();
    static const bagel::Mask bloonMask = maskOf<Bloon, PathFollower>();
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
        const Position& towerPosition = component<Position>(tower);
        const Vec2 origin{towerPosition.x, towerPosition.y};   // a copy: createProjectile adds a Position
        // Aim where the bloon will be when the projectile arrives, not where it is now (D38).
        const Vec2 aimPoint =
            predictInterceptPoint(component<PathFollower>(bagel::Entity{targetId}), origin,
                                  projectileDefinition(definition.projectile).speedPixelsPerSecond);
        createProjectile(*world, definition.projectile, origin, normalized(aimPoint - origin));
        cooldown.remainingSeconds = definition.cooldownSeconds;
    });
}

} // namespace bloons
