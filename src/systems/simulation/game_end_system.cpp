#include "systems/simulation/game_end_system.h"

#include "core/ecs.h"
#include "data/rounds.h"

namespace bloons {

void GameEndSystem::update()
{
    static const bagel::Mask levelMask = maskOf<RoundState>();
    static const bagel::Mask playerMask = maskOf<Lives>();
    const std::optional<bagel::Entity> level = findFirstEntity(levelMask);
    const std::optional<bagel::Entity> player = findFirstEntity(playerMask);
    if (!level || !player) {
        return;
    }
    RoundState& roundState = component<RoundState>(*level);
    if (roundState.phase == Phase::Won || roundState.phase == Phase::Lost) {
        return;
    }
    if (component<Lives>(*player).lives <= 0) {
        roundState.phase = Phase::Lost;
        BLOONS_LOG_INFO("Game lost in round %d", roundState.round + 1);
    } else if (roundState.round >= ROUND_COUNT) {
        roundState.phase = Phase::Won;
        BLOONS_LOG_INFO("Game won");
    }
}

} // namespace bloons
