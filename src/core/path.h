// Geometry of the level path (data/map.h): segment lengths, and converting a travelled
// distance into a point on the path. Used by PathMovementSystem and by createBloon.
#pragma once

#include "components/components.h"
#include "core/vec2.h"

namespace bloons {

// Length of path segment `segment` (from PATH_POINTS[segment] to PATH_POINTS[segment + 1]).
float pathSegmentLength(int segment);

// Total length of the path, from the first point to the last.
float pathTotalLength();

// A PathFollower placed `distance` pixels along the path (clamped to the path), with its
// segment cache filled in. Searches the path from the start: use only when creating a bloon.
PathFollower makePathFollower(float distance, float speedPixelsPerSecond);

// Moves the segment cache of `follower` forward until it holds the segment that contains
// follower.distance. Returns false when the distance is past the end of the path.
bool updatePathSegment(PathFollower& follower);

// The point at follower.distance; the segment cache must be up to date.
Vec2 pathPosition(const PathFollower& follower);

// Where a projectile fired now from `origin` meets the bloon `target`, assuming the bloon keeps
// its speed along the path. The meeting point is followed along the path, so it is right also
// when the bloon turns a corner before the projectile arrives (docs/decisions.md D38).
Vec2 predictInterceptPoint(const PathFollower& target, Vec2 origin, float projectileSpeedPixelsPerSecond);

} // namespace bloons
