// Level components: round flow, spawning and the physics world (docs/architecture.md §4).
#pragma once

#include <box2d/id.h>

#include <cstdint>

namespace bloons {

enum class Phase : std::uint8_t { Preparing, Active, Won, Lost };

// Current round (0-based: the round being played, or the next one while Preparing) and the
// phase of the game. Sparse: one entity.
struct RoundState {
    int round = 0;
    Phase phase = Phase::Preparing;
};

// Progress of spawning the current round's groups. Sparse: one entity.
struct Spawner {
    int groupIndex = 0;
    int spawnedInGroup = 0;
    float secondsToNext = 0.0f;
    bool finished = true;
};

// The Box2D world of the level. Keeping it in a component means there is no global world.
// Sparse: one entity.
struct PhysicsWorld {
    b2WorldId id = b2_nullWorldId;
};

// Tag (request): the player pressed Start. Consumed by RoundStartSystem.
struct StartRoundRequest {};

// Tag (request): the player pressed "play again". Consumed by RestartSystem.
struct RestartRequest {};

// Tag: the physics debug view is on (F1, PhysicsDebugSystem, D40). It lives on the Level, so a
// restart turns the view off along with everything else.
struct PhysicsDebugView {};

} // namespace bloons
