// Bloon components (docs/game-design.md §3, docs/architecture.md §4).
#pragma once

#include "data/bloons.h"

namespace bloons {

// The layer this bloon is; everything else about the layer is read from LAYERS.
// Dense: bloons are the most numerous entities.
struct Bloon {
    LayerKind layer = LayerKind::Red;
};

// Progress along the level path. `distance` is the travelled distance from the path start;
// `segment` and `segmentStartDistance` cache which path segment the bloon is on, so moving a
// bloon does not search the path from the start every step.
// Dense: every bloon has it.
struct PathFollower {
    int segment = 0;
    float segmentStartDistance = 0.0f;
    float distance = 0.0f;
    float speedPixelsPerSecond = 0.0f;
};

// Tag (event): a projectile hit the bloon during this step. Consumed by PopSystem.
struct Popped {};

// Tag (event): the bloon passed the end of the path. Consumed by LeakSystem.
struct ReachedExit {};

} // namespace bloons
