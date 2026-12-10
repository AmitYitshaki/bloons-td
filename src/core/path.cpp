#include "core/path.h"

#include "data/map.h"

#include <algorithm>

namespace bloons {

float pathSegmentLength(int segment)
{
    return length(PATH_POINTS[segment + 1] - PATH_POINTS[segment]);
}

float pathTotalLength()
{
    float total = 0.0f;
    for (int segment = 0; segment + 1 < PATH_POINT_COUNT; ++segment) {
        total += pathSegmentLength(segment);
    }
    return total;
}

PathFollower makePathFollower(float distance, float speedPixelsPerSecond)
{
    PathFollower follower;
    follower.distance = std::clamp(distance, 0.0f, pathTotalLength());
    follower.speedPixelsPerSecond = speedPixelsPerSecond;
    updatePathSegment(follower);
    return follower;
}

bool updatePathSegment(PathFollower& follower)
{
    const int lastSegment = PATH_POINT_COUNT - 2;
    while (follower.segment < lastSegment &&
           follower.distance > follower.segmentStartDistance + pathSegmentLength(follower.segment)) {
        follower.segmentStartDistance += pathSegmentLength(follower.segment);
        ++follower.segment;
    }
    return follower.distance <= follower.segmentStartDistance + pathSegmentLength(follower.segment);
}

Vec2 pathPosition(const PathFollower& follower)
{
    const Vec2 start = PATH_POINTS[follower.segment];
    const Vec2 end = PATH_POINTS[follower.segment + 1];
    const float segmentLength = pathSegmentLength(follower.segment);
    const float along = std::clamp((follower.distance - follower.segmentStartDistance) / segmentLength, 0.0f, 1.0f);
    return start + (end - start) * along;
}

} // namespace bloons
