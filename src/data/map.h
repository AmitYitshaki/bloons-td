// The level map (docs/game-design.md §2): play area, the bloon path and the lakes.
// These coordinates must match the map image (assets/maps/map_meadow.png). The current image
// is a placeholder generated from the same numbers by tools/make_placeholder_assets.py; when the
// final map arrives, trace its path and lakes and update this file (docs/assets-guide.md §7).
#pragma once

#include "core/vec2.h"

#include <cstddef>
#include <iterator>

namespace bloons {

constexpr float PLAY_AREA_WIDTH = 1440.0f;
constexpr float PLAY_AREA_HEIGHT = 1080.0f;

// The path polyline from entrance to exit. The first point is left of the screen and the last
// one under the side panel, so bloons slide in and out of view instead of popping into it.
constexpr Vec2 PATH_POINTS[] = {
    {-40.0f, 300.0f},  {260.0f, 300.0f},  {260.0f, 820.0f}, {560.0f, 820.0f},  {560.0f, 180.0f},
    {880.0f, 180.0f},  {880.0f, 760.0f},  {1180.0f, 760.0f}, {1180.0f, 420.0f}, {1500.0f, 420.0f},
};
constexpr int PATH_POINT_COUNT = static_cast<int>(std::size(PATH_POINTS));
static_assert(PATH_POINT_COUNT >= 2, "a path needs at least one segment");

constexpr float PATH_WIDTH = 90.0f;   // towers may not overlap a band this wide around the polyline

// A lake is a convex polygon of up to 8 points (the Box2D polygon limit).
constexpr int MAX_LAKE_POINTS = 8;

struct LakeDefinition {
    Vec2 points[MAX_LAKE_POINTS];
    int pointCount;
};

// Regular octagon around `center`; the placeholder lakes are octagons.
constexpr LakeDefinition octagonLake(Vec2 center, float radius)
{
    constexpr float diagonal = 0.70710678f;
    return {{{center.x + radius, center.y},
             {center.x + radius * diagonal, center.y + radius * diagonal},
             {center.x, center.y + radius},
             {center.x - radius * diagonal, center.y + radius * diagonal},
             {center.x - radius, center.y},
             {center.x - radius * diagonal, center.y - radius * diagonal},
             {center.x, center.y - radius},
             {center.x + radius * diagonal, center.y - radius * diagonal}},
            8};
}

constexpr LakeDefinition LAKES[] = {
    octagonLake({410.0f, 560.0f}, 90.0f),
    octagonLake({1030.0f, 470.0f}, 90.0f),
    octagonLake({1300.0f, 880.0f}, 110.0f),
};
constexpr int LAKE_COUNT = static_cast<int>(std::size(LAKES));

} // namespace bloons
