// Link between an entity and its Box2D body (docs/architecture.md §2, D17).
#pragma once

#include <box2d/id.h>

namespace bloons {

// Handle of the entity's Box2D body. b2BodyId is a small plain struct, so the component is
// trivially copyable as the engine requires. The body is destroyed by CleanupSystem.
// Dense: bloons, towers and projectiles all have a body.
struct Body {
    b2BodyId id = b2_nullBodyId;
};

} // namespace bloons
