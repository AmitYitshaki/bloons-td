// Box2D helpers shared by entity factories and systems (docs/architecture.md §2): the shape
// categories, the entity <-> Box2D user-data conversion, and finding the level's world.
// Only this module, src/entities/ and the systems marked with a brick in architecture.md call
// Box2D directly.
#pragma once

#include "core/vec2.h"

#include <bagel.h>
#include <box2d/box2d.h>

#include <cstdint>
#include <optional>
#include <type_traits>

namespace bloons {

// Collision categories (b2Filter / b2QueryFilter bits).
namespace PhysicsCategory {
constexpr std::uint64_t Bloon = 1u << 0;
constexpr std::uint64_t Projectile = 1u << 1;
constexpr std::uint64_t Tower = 1u << 2;
constexpr std::uint64_t Path = 1u << 3;
constexpr std::uint64_t Water = 1u << 4;
constexpr std::uint64_t Forest = 1u << 5;
constexpr std::uint64_t Obstacle = 1u << 6;   // bushes and rocks (D41)
} // namespace PhysicsCategory

// Color of each category in the physics debug view (PhysicsDebugSystem, D40). Factories store it
// in the shape's material (customColor), so Box2D's own debug draw tells the categories apart.
// The colors contrast with the map art on purpose: the view exists to show where the drawn map
// and the shapes disagree. 0 means "no custom color" to Box2D, so none of these may be black.
namespace PhysicsDebugColor {
constexpr std::uint32_t Bloon = b2_colorRed;
constexpr std::uint32_t Projectile = b2_colorWhite;
constexpr std::uint32_t Tower = b2_colorLime;
constexpr std::uint32_t Path = b2_colorMagenta;
constexpr std::uint32_t Water = b2_colorCyan;
constexpr std::uint32_t Forest = b2_colorOrange;
constexpr std::uint32_t Obstacle = b2_colorYellow;
} // namespace PhysicsDebugColor

// Pixels per Box2D "meter". The game works in pixels, so Box2D's internal tolerances are scaled
// with b2SetLengthUnitsPerMeter (about the size of a bloon).
constexpr float PHYSICS_PIXELS_PER_METER = 48.0f;
constexpr int PHYSICS_SUBSTEPS = 4;   // recommended by the Box2D documentation

// Must run once at start-up, before any Box2D world is created.
void configurePhysicsUnits();

// The entity id is stored as the body's user data.
void* userDataFromEntity(bagel::Entity entity);
bagel::Entity entityFromShape(b2ShapeId shape);

inline b2Vec2 toBox2D(Vec2 point) { return {point.x, point.y}; }
inline Vec2 fromBox2D(b2Vec2 point) { return {point.x, point.y}; }

// The world of the current level (stored in the Level entity's PhysicsWorld component).
std::optional<b2WorldId> findPhysicsWorld();

// Calls `visit(entity)` for every shape of `categoryMask` overlapping the circle; the visitor
// returns false to stop the query. Uses the Box2D broadphase, so its cost depends on the shapes
// near the circle, not on the number of entities.
template <class Visitor>
void queryCircle(b2WorldId world, Vec2 center, float radius, std::uint64_t categoryMask, Visitor&& visit)
{
    const b2Vec2 point = toBox2D(center);
    const b2ShapeProxy proxy = b2MakeProxy(&point, 1, radius);
    b2QueryFilter filter = b2DefaultQueryFilter();
    filter.maskBits = categoryMask;
    using VisitorType = std::remove_reference_t<Visitor>;
    auto callback = [](b2ShapeId shape, void* context) -> bool {
        return (*static_cast<VisitorType*>(context))(entityFromShape(shape));
    };
    b2World_OverlapShape(world, b2Pos_zero, &proxy, filter, callback, &visit);
}

} // namespace bloons
