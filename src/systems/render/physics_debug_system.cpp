#include "systems/render/physics_debug_system.h"

#include "core/ecs.h"
#include "core/physics.h"
#include "core/sdl_context.h"
#include "data/ui.h"

#include <cmath>
#include <cstdint>
#include <numbers>

namespace bloons {
namespace {

constexpr int CIRCLE_SEGMENTS = 32;
constexpr int HALF_CIRCLE_SEGMENTS = CIRCLE_SEGMENTS / 2;
constexpr int MAX_OUTLINE_POINTS = 2 * (HALF_CIRCLE_SEGMENTS + 1);   // a capsule: two half circles
static_assert(MAX_OUTLINE_POINTS >= CIRCLE_SEGMENTS && MAX_OUTLINE_POINTS >= B2_MAX_POLYGON_VERTICES,
              "every outline must fit in the fixed buffers (no allocation per frame)");
constexpr float FILL_ALPHA = 0.3f;   // translucent fill, so the game stays visible underneath

SDL_FColor toColor(b2HexColor color, float alpha)
{
    const auto rgb = static_cast<std::uint32_t>(color);
    return {static_cast<float>((rgb >> 16) & 0xFF) / 255.0f, static_cast<float>((rgb >> 8) & 0xFF) / 255.0f,
            static_cast<float>(rgb & 0xFF) / 255.0f, alpha};
}

// Fills a convex outline with a translucent color (a triangle fan) and strokes it opaque.
void drawConvexOutline(SDL_Renderer* renderer, const SDL_FPoint* points, int count, b2HexColor color)
{
    const SDL_FColor fill = toColor(color, FILL_ALPHA);
    SDL_Vertex vertices[MAX_OUTLINE_POINTS];
    for (int index = 0; index < count; ++index) {
        vertices[index] = SDL_Vertex{points[index], fill, SDL_FPoint{0.0f, 0.0f}};
    }
    int indices[3 * (MAX_OUTLINE_POINTS - 2)];
    int indexCount = 0;
    for (int corner = 1; corner + 1 < count; ++corner) {
        indices[indexCount++] = 0;
        indices[indexCount++] = corner;
        indices[indexCount++] = corner + 1;
    }
    SDL_RenderGeometry(renderer, nullptr, vertices, count, indices, indexCount);

    const SDL_FColor line = toColor(color, 1.0f);
    SDL_SetRenderDrawColorFloat(renderer, line.r, line.g, line.b, line.a);
    SDL_RenderLines(renderer, points, count);
    SDL_RenderLine(renderer, points[count - 1].x, points[count - 1].y, points[0].x, points[0].y);
}

// Box2D debug-draw callbacks. Box2D works in logical pixels here (D25), so world coordinates are
// drawn as they are; `context` is the SDL renderer.

void drawSolidPolygon(b2WorldTransform transform, const b2Vec2* vertices, int vertexCount, float /*radius*/,
                      b2HexColor color, void* context)
{
    SDL_FPoint points[MAX_OUTLINE_POINTS];
    for (int index = 0; index < vertexCount; ++index) {
        const b2Vec2 point = b2TransformPoint(transform, vertices[index]);
        points[index] = SDL_FPoint{point.x, point.y};
    }
    drawConvexOutline(static_cast<SDL_Renderer*>(context), points, vertexCount, color);
}

void drawSolidCircle(b2WorldTransform transform, b2Vec2 center, float radius, b2HexColor color, void* context)
{
    const b2Vec2 worldCenter = b2TransformPoint(transform, center);
    SDL_FPoint points[CIRCLE_SEGMENTS];
    for (int index = 0; index < CIRCLE_SEGMENTS; ++index) {
        const float angle = 2.0f * std::numbers::pi_v<float> * static_cast<float>(index) / CIRCLE_SEGMENTS;
        points[index] =
            SDL_FPoint{worldCenter.x + radius * std::cos(angle), worldCenter.y + radius * std::sin(angle)};
    }
    drawConvexOutline(static_cast<SDL_Renderer*>(context), points, CIRCLE_SEGMENTS, color);
}

// A capsule (one path segment): a half circle around each end, joined by straight sides.
void drawSolidCapsule(b2Pos start, b2Pos end, float radius, b2HexColor color, void* context)
{
    const float axisAngle = std::atan2(end.y - start.y, end.x - start.x);
    const float halfTurn = std::numbers::pi_v<float>;
    SDL_FPoint points[MAX_OUTLINE_POINTS];
    int count = 0;
    auto addHalfCircle = [&](b2Pos center, float firstAngle) {
        for (int index = 0; index <= HALF_CIRCLE_SEGMENTS; ++index) {
            const float angle = firstAngle + halfTurn * static_cast<float>(index) / HALF_CIRCLE_SEGMENTS;
            points[count++] =
                SDL_FPoint{center.x + radius * std::cos(angle), center.y + radius * std::sin(angle)};
        }
    };
    addHalfCircle(end, axisAngle - halfTurn / 2.0f);     // around the end, facing away from the start
    addHalfCircle(start, axisAngle + halfTurn / 2.0f);   // around the start, facing away from the end
    drawConvexOutline(static_cast<SDL_Renderer*>(context), points, count, color);
}

void drawLine(b2Pos start, b2Pos end, b2HexColor color, void* context)
{
    auto* renderer = static_cast<SDL_Renderer*>(context);
    const SDL_FColor line = toColor(color, 1.0f);
    SDL_SetRenderDrawColorFloat(renderer, line.r, line.g, line.b, line.a);
    SDL_RenderLine(renderer, start.x, start.y, end.x, end.y);
}

} // namespace

void PhysicsDebugSystem::update(const SdlContext& sdl)
{
    static const bagel::Mask cursorMask = maskOf<Pointer>();
    static const bagel::Mask levelMask = maskOf<PhysicsWorld>();
    static const bagel::Mask debugViewMask = maskOf<PhysicsDebugView>();

    const std::optional<bagel::Entity> cursor = findFirstEntity(cursorMask);
    const std::optional<bagel::Entity> level = findFirstEntity(levelMask);
    if (!cursor || !level) {
        return;
    }
    if (component<Pointer>(*cursor).debugTogglePressed) {
        if (hasComponents(*level, debugViewMask)) {
            removeComponent<PhysicsDebugView>(*level);
        } else {
            addTag<PhysicsDebugView>(*level);
        }
    }
    if (!hasComponents(*level, debugViewMask)) {
        return;
    }

    SDL_Renderer* renderer = sdl.renderer();
    SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_BLEND);   // for the translucent fills
    b2DebugDraw draw = b2DefaultDebugDraw();                      // unused callbacks stay no-ops
    draw.DrawSolidPolygonFcn = drawSolidPolygon;
    draw.DrawSolidCircleFcn = drawSolidCircle;
    draw.DrawSolidCapsuleFcn = drawSolidCapsule;
    draw.DrawLineFcn = drawLine;
    draw.drawingBounds = b2AABB{{0.0f, 0.0f},
                                {static_cast<float>(LOGICAL_WIDTH), static_cast<float>(LOGICAL_HEIGHT)}};
    draw.drawShapes = true;
    draw.context = renderer;
    b2World_Draw(component<PhysicsWorld>(*level).id, &draw);
    SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_NONE);
}

} // namespace bloons
