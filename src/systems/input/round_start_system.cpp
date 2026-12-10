#include "systems/input/round_start_system.h"

#include "core/ecs.h"

namespace bloons {

void RoundStartSystem::update()
{
    static const bagel::Mask levelMask = maskOf<RoundState, Spawner, StartRoundRequest>();
    forEachEntity(levelMask, [](bagel::Entity level) {
        RoundState& roundState = component<RoundState>(level);
        if (roundState.phase == Phase::Preparing) {
            roundState.phase = Phase::Active;
            component<Spawner>(level) = Spawner{0, 0, 0.0f, false};
            BLOONS_LOG_INFO("Round %d started", roundState.round + 1);
        }
        removeComponent<StartRoundRequest>(level);
    });
}

} // namespace bloons
