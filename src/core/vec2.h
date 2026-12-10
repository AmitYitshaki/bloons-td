// 2D vector in logical screen pixels (1920x1080, y grows downward), shared by the game data
// tables, components and systems. See docs/architecture.md §2.2 for the unit conventions.
#pragma once

#include <cmath>

namespace bloons {

struct Vec2 {
    float x = 0.0f;
    float y = 0.0f;
};

constexpr Vec2 operator+(Vec2 left, Vec2 right) { return {left.x + right.x, left.y + right.y}; }
constexpr Vec2 operator-(Vec2 left, Vec2 right) { return {left.x - right.x, left.y - right.y}; }
constexpr Vec2 operator*(Vec2 vector, float scale) { return {vector.x * scale, vector.y * scale}; }

inline float length(Vec2 vector) { return std::sqrt(vector.x * vector.x + vector.y * vector.y); }

// Unit vector in the direction of `vector`, or (0, -1) (straight up) for a zero vector, so a
// caller never divides by zero when two points coincide.
inline Vec2 normalized(Vec2 vector)
{
    const float vectorLength = length(vector);
    if (vectorLength <= 0.0001f) {
        return {0.0f, -1.0f};
    }
    return {vector.x / vectorLength, vector.y / vectorLength};
}

// Sprite rotation, in radians clockwise from "up", that makes an up-facing sprite point along
// `direction`. Every rotating asset is drawn facing up (docs/assets-guide.md §2).
inline float rotationFacing(Vec2 direction) { return std::atan2(direction.x, -direction.y); }

} // namespace bloons
