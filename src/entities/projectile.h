// Projectile entity factory (docs/game-design.md §4.3).
#pragma once

#include "core/vec2.h"
#include "data/towers.h"

#include <bagel.h>
#include <box2d/id.h>

namespace bloons {

// Projectile of `kind` leaving `origin` along the unit vector `direction`. Box2D moves it: it is
// a dynamic body with a constant velocity and a sensor shape that reports touching bloons (D17).
// Components: Position, Sprite, Body, Projectile, Lifetime.
bagel::Entity createProjectile(b2WorldId world, ProjectileKind kind, Vec2 origin, Vec2 direction);

} // namespace bloons
