#include "entities/level.h"

#include "core/ecs.h"
#include "core/physics.h"
#include "data/map.h"

namespace bloons {
namespace {

void addPolygon(b2BodyId body, const b2ShapeDef& shapeDefinition, const PolygonArea& area)
{
    b2Vec2 points[MAX_AREA_POINTS];
    for (int index = 0; index < area.pointCount; ++index) {
        points[index] = toBox2D(area.points[index]);
    }
    const b2Hull hull = b2ComputeHull(points, area.pointCount);
    const b2Polygon polygon = b2MakePolygon(&hull, 0.0f);
    b2CreatePolygonShape(body, &shapeDefinition, &polygon);
}

void createStaticTerrain(b2WorldId world, bagel::Entity level)
{
    b2BodyDef bodyDefinition = b2DefaultBodyDef();
    bodyDefinition.type = b2_staticBody;
    bodyDefinition.userData = userDataFromEntity(level);
    const b2BodyId terrain = b2CreateBody(world, &bodyDefinition);

    // The path band: one capsule per segment, as wide as the drawn path.
    b2ShapeDef pathShape = b2DefaultShapeDef();
    pathShape.filter.categoryBits = PhysicsCategory::Path;
    pathShape.material.customColor = PhysicsDebugColor::Path;
    for (int segment = 0; segment + 1 < PATH_POINT_COUNT; ++segment) {
        const b2Capsule capsule{toBox2D(PATH_POINTS[segment]), toBox2D(PATH_POINTS[segment + 1]), PATH_WIDTH / 2.0f};
        b2CreateCapsuleShape(terrain, &pathShape, &capsule);
    }

    // Lakes (water towers only) and forests (no towers): convex polygons.
    b2ShapeDef waterShape = b2DefaultShapeDef();
    waterShape.filter.categoryBits = PhysicsCategory::Water;
    waterShape.material.customColor = PhysicsDebugColor::Water;
    for (const PolygonArea& lake : LAKES) {
        addPolygon(terrain, waterShape, lake);
    }
    b2ShapeDef forestShape = b2DefaultShapeDef();
    forestShape.filter.categoryBits = PhysicsCategory::Forest;
    forestShape.material.customColor = PhysicsDebugColor::Forest;
    for (const PolygonArea& forest : FORESTS) {
        addPolygon(terrain, forestShape, forest);
    }

    // Bushes and rocks (no towers, D41): one capsule each.
    b2ShapeDef obstacleShape = b2DefaultShapeDef();
    obstacleShape.filter.categoryBits = PhysicsCategory::Obstacle;
    obstacleShape.material.customColor = PhysicsDebugColor::Obstacle;
    for (const ObstacleArea& obstacle : OBSTACLES) {
        const b2Capsule capsule{toBox2D(obstacle.axisStart), toBox2D(obstacle.axisEnd), obstacle.radius};
        b2CreateCapsuleShape(terrain, &obstacleShape, &capsule);
    }
}

} // namespace

bagel::Entity createLevel()
{
    const bagel::Entity level = createEntityChecked();

    b2WorldDef worldDefinition = b2DefaultWorldDef();
    worldDefinition.gravity = {0.0f, 0.0f};   // top-down game: nothing falls
    const b2WorldId world = b2CreateWorld(&worldDefinition);
    createStaticTerrain(world, level);

    addComponent(level, Position{PLAY_AREA_WIDTH / 2.0f, PLAY_AREA_HEIGHT / 2.0f});
    Sprite background;
    background.texture = TextureId::Map;
    background.width = PLAY_AREA_WIDTH;
    background.height = PLAY_AREA_HEIGHT;
    background.layer = DrawLayer::Background;
    addComponent(level, background);
    addComponent(level, RoundState{});
    addComponent(level, Spawner{});
    addComponent(level, PhysicsWorld{world});
    return level;
}

} // namespace bloons
