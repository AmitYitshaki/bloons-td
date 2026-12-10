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

// The path polyline from entrance to exit. It enters at the left edge, winds through the whole
// play area and leaves at the bottom edge; the first and last points are off-screen so bloons
// slide in and out of view. The layout is designed for strategic placement
// (docs/game-design.md §2.1): a land "pocket" between two parallel segments, a lake inside a
// U-bend, a long lake between two long parallel segments, a small pond near the entrance, and
// forests that block some of the best land spots.
constexpr Vec2 PATH_POINTS[] = {
    {-40.0f, 180.0f},  {300.0f, 180.0f},  {300.0f, 520.0f},  {120.0f, 520.0f},  {120.0f, 880.0f},
    {520.0f, 880.0f},  {520.0f, 330.0f},  {760.0f, 330.0f},  {760.0f, 700.0f},  {1000.0f, 700.0f},
    {1000.0f, 160.0f}, {1260.0f, 160.0f}, {1260.0f, 940.0f}, {900.0f, 940.0f},  {900.0f, 1120.0f},
};
constexpr int PATH_POINT_COUNT = static_cast<int>(std::size(PATH_POINTS));
static_assert(PATH_POINT_COUNT >= 2, "a path needs at least one segment");

constexpr float PATH_WIDTH = 90.0f;   // towers may not overlap a band this wide around the polyline

// Lakes (water towers only) and forests (no towers at all) are convex polygons of up to 8 points
// (the Box2D polygon limit).
constexpr int MAX_AREA_POINTS = 8;

struct PolygonArea {
    Vec2 points[MAX_AREA_POINTS];
    int pointCount;
};

// Octagon around `center` with horizontal radius `radiusX` and vertical radius `radiusY`.
constexpr PolygonArea octagonArea(Vec2 center, float radiusX, float radiusY)
{
    constexpr float diagonal = 0.70710678f;
    return {{{center.x + radiusX, center.y},
             {center.x + radiusX * diagonal, center.y + radiusY * diagonal},
             {center.x, center.y + radiusY},
             {center.x - radiusX * diagonal, center.y + radiusY * diagonal},
             {center.x - radiusX, center.y},
             {center.x - radiusX * diagonal, center.y - radiusY * diagonal},
             {center.x, center.y - radiusY},
             {center.x + radiusX * diagonal, center.y - radiusY * diagonal}},
            8};
}

constexpr PolygonArea rectangleArea(float left, float top, float right, float bottom)
{
    return {{{left, top}, {right, top}, {right, bottom}, {left, bottom}}, 4};
}

constexpr PolygonArea LAKES[] = {
    octagonArea({150.0f, 350.0f}, 60.0f, 60.0f),     // entrance pond: room for one boat
    octagonArea({880.0f, 490.0f}, 70.0f, 70.0f),     // central lake inside the U-bend
    octagonArea({1130.0f, 560.0f}, 70.0f, 230.0f),   // long lake between two long segments
};
constexpr int LAKE_COUNT = static_cast<int>(std::size(LAKES));

constexpr PolygonArea FORESTS[] = {
    rectangleArea(175.0f, 600.0f, 330.0f, 825.0f),   // fills most of the bay inside the first loop
    rectangleArea(700.0f, 40.0f, 950.0f, 250.0f),    // the east half of the north field
};
constexpr int FOREST_COUNT = static_cast<int>(std::size(FORESTS));

} // namespace bloons
