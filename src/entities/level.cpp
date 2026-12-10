#include "entities/level.h"

#include "core/ecs.h"
#include "core/physics.h"
#include "data/map.h"

namespace bloons {
namespace {

void createStaticTerrain(b2WorldId world, bagel::Entity level)
{
    b2BodyDef bodyDefinition = b2DefaultBodyDef();
    bodyDefinition.type = b2_staticBody;
    bodyDefinition.userData = userDataFromEntity(level);
    const b2BodyId terrain = b2CreateBody(world, &bodyDefinition);

    // The path band: one capsule per segment, as wide as the drawn path.
    b2ShapeDef pathShape = b2DefaultShapeDef();
    pathShape.filter.categoryBits = PhysicsCategory::Path;
    for (int segment = 0; segment + 1 < PATH_POINT_COUNT; ++segment) {
        const b2Capsule capsule{toBox2D(PATH_POINTS[segment]), toBox2D(PATH_POINTS[segment + 1]), PATH_WIDTH / 2.0f};
        b2CreateCapsuleShape(terrain, &pathShape, &capsule);
    }

    // The lakes: convex polygons.
    b2ShapeDef waterShape = b2DefaultShapeDef();
    waterShape.filter.categoryBits = PhysicsCategory::Water;
    for (const LakeDefinition& lake : LAKES) {
        b2Vec2 points[MAX_LAKE_POINTS];
        for (int index = 0; index < lake.pointCount; ++index) {
            points[index] = toBox2D(lake.points[index]);
        }
        const b2Hull hull = b2ComputeHull(points, lake.pointCount);
        const b2Polygon polygon = b2MakePolygon(&hull, 0.0f);
        b2CreatePolygonShape(terrain, &waterShape, &polygon);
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
