// The ten rounds and the economy (docs/game-design.md §6). Inside a round the spawn groups run
// one after another; the bloons of one group appear at the path start at a fixed interval.
#pragma once

#include "data/bloons.h"

#include <cstddef>
#include <iterator>

namespace bloons {

constexpr int START_MONEY = 650;
constexpr int START_LIVES = 200;

// Bonus paid when round `completedRound` (1-based) ends.
constexpr int roundBonus(int completedRound) { return 100 + 20 * completedRound; }

struct SpawnGroup {
    LayerKind layer;
    int count;
    float intervalSeconds;   // time before each bloon of the group, including the first
};

constexpr int MAX_GROUPS_PER_ROUND = 4;

struct RoundDefinition {
    SpawnGroup groups[MAX_GROUPS_PER_ROUND];
    int groupCount;
};

constexpr RoundDefinition ROUNDS[] = {
    /*  1 */ {{{LayerKind::Red, 15, 0.8f}}, 1},
    /*  2 */ {{{LayerKind::Red, 20, 0.6f}, {LayerKind::Blue, 5, 0.8f}}, 2},
    /*  3 */ {{{LayerKind::Blue, 15, 0.6f}, {LayerKind::Red, 10, 0.4f}}, 2},
    /*  4 */ {{{LayerKind::Blue, 20, 0.5f}, {LayerKind::Yellow, 6, 1.0f}}, 2},
    /*  5 */ {{{LayerKind::Yellow, 15, 0.7f}, {LayerKind::Black, 2, 2.0f}}, 2},
    /*  6 */ {{{LayerKind::Yellow, 25, 0.5f}, {LayerKind::Black, 4, 1.5f}}, 2},
    /*  7 */ {{{LayerKind::Black, 8, 1.2f}, {LayerKind::Yellow, 20, 0.4f}}, 2},
    /*  8 */ {{{LayerKind::White, 1, 1.0f}, {LayerKind::Black, 10, 1.0f}}, 2},
    /*  9 */ {{{LayerKind::White, 3, 3.0f}, {LayerKind::Black, 12, 0.8f}}, 2},
    /* 10 */ {{{LayerKind::White, 6, 2.5f}, {LayerKind::Black, 15, 0.7f}, {LayerKind::Yellow, 30, 0.3f}}, 3},
};
constexpr int ROUND_COUNT = static_cast<int>(std::size(ROUNDS));

// Total layers of a round: the most money its pops can pay and the most lives it can take.
constexpr int roundLayerCount(const RoundDefinition& round)
{
    int layers = 0;
    for (int group = 0; group < round.groupCount; ++group) {
        layers += round.groups[group].count * leakCost(round.groups[group].layer);
    }
    return layers;
}

constexpr bool roundsAreValid()
{
    for (const RoundDefinition& round : ROUNDS) {
        if (round.groupCount < 1 || round.groupCount > MAX_GROUPS_PER_ROUND) {
            return false;
        }
        for (int group = 0; group < round.groupCount; ++group) {
            if (round.groups[group].count < 1 || round.groups[group].intervalSeconds <= 0.0f) {
                return false;
            }
        }
    }
    return true;
}
static_assert(roundsAreValid(), "every round needs 1..MAX_GROUPS_PER_ROUND non-empty groups");
static_assert(ROUND_COUNT == 10, "the demo level has ten rounds");
static_assert(roundLayerCount(ROUNDS[9]) == 975, "docs/game-design.md §6.3 lists 975 layers in round 10");

} // namespace bloons
