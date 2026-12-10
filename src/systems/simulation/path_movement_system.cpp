#include "systems/simulation/path_movement_system.h"

#include "core/ecs.h"
#include "core/path.h"

namespace bloons {

void PathMovementSystem::update(float stepSeconds)
{
    static const bagel::Mask bloonMask = maskOf<Position, PathFollower>();
    forEachEntity(bloonMask, [stepSeconds](bagel::Entity bloon) {
        PathFollower& follower = component<PathFollower>(bloon);
        follower.distance += follower.speedPixelsPerSecond * stepSeconds;
        if (!updatePathSegment(follower)) {
            addTag<ReachedExit>(bloon);
        }
        const Vec2 position = pathPosition(follower);
        component<Position>(bloon) = Position{position.x, position.y};
    });
}

} // namespace bloons
