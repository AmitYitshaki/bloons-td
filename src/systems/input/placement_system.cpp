#include "systems/input/placement_system.h"

#include "core/ecs.h"
#include "core/physics.h"
#include "data/map.h"
#include "data/ui.h"
#include "entities/tower.h"

namespace bloons {
namespace {

bool overlapsAny(b2WorldId world, Vec2 center, float radius, std::uint64_t categories)
{
    bool found = false;
    queryCircle(world, center, radius, categories, [&found](bagel::Entity) {
        found = true;
        return false;   // one overlap is enough
    });
    return found;
}

void destroyPreview()
{
    static const bagel::Mask previewMask = maskOf<Preview>();
    forEachEntity(previewMask, [](bagel::Entity preview) { addTag<DestroyRequest>(preview); });
}

} // namespace

bool PlacementSystem::isSpotValid(b2WorldId world, TowerKind kind, Vec2 center)
{
    const float radius = TOWER_FOOTPRINT_RADIUS;
    const bool insidePlayArea = center.x - radius >= 0.0f && center.x + radius <= PLAY_AREA_WIDTH &&
                                center.y - radius >= 0.0f && center.y + radius <= PLAY_AREA_HEIGHT;
    if (!insidePlayArea) {
        return false;
    }
    constexpr std::uint64_t blockingCategories = PhysicsCategory::Path | PhysicsCategory::Tower |
                                                  PhysicsCategory::Forest | PhysicsCategory::Obstacle;
    if (overlapsAny(world, center, radius, blockingCategories)) {
        return false;
    }
    if (towerDefinition(kind).terrain == Terrain::Land) {
        return !overlapsAny(world, center, radius, PhysicsCategory::Water);
    }
    // Water towers: the center must be in a lake (a 1-pixel circle at the center).
    return overlapsAny(world, center, 1.0f, PhysicsCategory::Water);
}

void PlacementSystem::update()
{
    static const bagel::Mask playerMask = maskOf<Wallet, BuildMode>();
    static const bagel::Mask cursorMask = maskOf<Pointer>();
    static const bagel::Mask levelMask = maskOf<RoundState, PhysicsWorld>();
    static const bagel::Mask previewMask = maskOf<Position, Sprite, Preview>();

    const std::optional<bagel::Entity> player = findFirstEntity(playerMask);
    const std::optional<bagel::Entity> cursor = findFirstEntity(cursorMask);
    const std::optional<bagel::Entity> level = findFirstEntity(levelMask);
    if (!player || !cursor || !level) {
        return;
    }
    BuildMode& buildMode = component<BuildMode>(*player);
    Wallet& wallet = component<Wallet>(*player);
    const Pointer& pointer = component<Pointer>(*cursor);
    const RoundState& roundState = component<RoundState>(*level);

    const bool gameOver = roundState.phase == Phase::Won || roundState.phase == Phase::Lost;
    if (buildMode.active && (pointer.rightPressed || pointer.cancelPressed || gameOver)) {
        buildMode.active = false;
    }
    if (!buildMode.active) {
        destroyPreview();
        return;
    }

    const Vec2 cursorPosition{pointer.x, pointer.y};
    std::optional<bagel::Entity> preview = findFirstEntity(previewMask);
    if (!preview) {
        preview = createPlacementPreview(buildMode.towerKind, cursorPosition);
    }

    // The player may pick another tower from the shop while already in build mode.
    Preview& previewState = component<Preview>(*preview);
    Sprite& previewSprite = component<Sprite>(*preview);
    if (previewState.towerKind != buildMode.towerKind) {
        previewState.towerKind = buildMode.towerKind;
        previewSprite.texture = towerDefinition(buildMode.towerKind).texture;
    }

    const b2WorldId world = component<PhysicsWorld>(*level).id;
    const TowerDefinition& tower = towerDefinition(buildMode.towerKind);
    previewState.valid = wallet.money >= tower.price && isSpotValid(world, buildMode.towerKind, cursorPosition);
    component<Position>(*preview) = Position{cursorPosition.x, cursorPosition.y};
    // Over the side panel the preview is hidden: clicks there belong to the buttons.
    previewSprite.visible = cursorPosition.x < PLAY_AREA_WIDTH;

    if (pointer.leftPressed && cursorPosition.x < PLAY_AREA_WIDTH && previewState.valid) {
        createTower(world, buildMode.towerKind, cursorPosition);
        wallet.money -= tower.price;
        buildMode.active = false;
        addTag<DestroyRequest>(*preview);
        BLOONS_LOG_INFO("Placed tower %d at (%.0f, %.0f); money left %d", static_cast<int>(buildMode.towerKind),
                        cursorPosition.x, cursorPosition.y, wallet.money);
    }
}

} // namespace bloons
