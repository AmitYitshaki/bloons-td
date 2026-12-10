#include "systems/simulation/round_end_system.h"

#include "core/ecs.h"
#include "data/rounds.h"

namespace bloons {

void RoundEndSystem::update()
{
    static const bagel::Mask levelMask = maskOf<RoundState, Spawner>();
    static const bagel::Mask bloonMask = maskOf<Bloon>();
    static const bagel::Mask playerMask = maskOf<Wallet>();

    const std::optional<bagel::Entity> level = findFirstEntity(levelMask);
    const std::optional<bagel::Entity> player = findFirstEntity(playerMask);
    if (!level || !player) {
        return;
    }
    RoundState& roundState = component<RoundState>(*level);
    if (roundState.phase != Phase::Active || !component<Spawner>(*level).finished ||
        findFirstEntity(bloonMask)) {
        return;
    }

    const int completedRound = roundState.round + 1;
    component<Wallet>(*player).money += roundBonus(completedRound);
    roundState.round = completedRound;
    roundState.phase = Phase::Preparing;
    BLOONS_LOG_INFO("Round %d complete, bonus %d", completedRound, roundBonus(completedRound));
}

} // namespace bloons
