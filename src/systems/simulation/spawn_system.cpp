#include "systems/simulation/spawn_system.h"

#include "core/ecs.h"
#include "data/rounds.h"
#include "entities/bloon.h"

namespace bloons {

void SpawnSystem::update(float stepSeconds)
{
    static const bagel::Mask levelMask = maskOf<RoundState, Spawner, PhysicsWorld>();
    forEachEntity(levelMask, [stepSeconds](bagel::Entity level) {
        const RoundState& roundState = component<RoundState>(level);
        Spawner& spawner = component<Spawner>(level);
        if (roundState.phase != Phase::Active || spawner.finished || roundState.round >= ROUND_COUNT) {
            return;
        }
        const RoundDefinition& round = ROUNDS[roundState.round];
        const b2WorldId world = component<PhysicsWorld>(level).id;

        spawner.secondsToNext -= stepSeconds;
        // A loop, not an if: with short intervals more than one bloon can be due in one step.
        while (!spawner.finished && spawner.secondsToNext <= 0.0f) {
            const SpawnGroup& group = round.groups[spawner.groupIndex];
            createBloon(world, group.layer, 0.0f);
            ++spawner.spawnedInGroup;
            if (spawner.spawnedInGroup == group.count) {
                ++spawner.groupIndex;
                spawner.spawnedInGroup = 0;
                spawner.finished = spawner.groupIndex == round.groupCount;
            }
            if (!spawner.finished) {
                spawner.secondsToNext += round.groups[spawner.groupIndex].intervalSeconds;
            }
        }
    });
}

} // namespace bloons
