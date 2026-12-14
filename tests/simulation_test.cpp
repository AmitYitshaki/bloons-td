// Headless tests of the game rules and the Box2D integration: no window, no textures.
// Every test starts from a fresh game created through the real RestartSystem path.
// Run: build with -DBLOONS_BUILD_TESTS=ON (preset "tests"), then `ctest` or ./simulation_test.

#include "core/ecs.h"
#include "core/game.h"
#include "core/path.h"
#include "core/physics.h"
#include "data/map.h"
#include "data/rounds.h"
#include "data/ui.h"
#include "entities/bloon.h"
#include "entities/game_setup.h"
#include "entities/tower.h"
#include "systems/input/button_system.h"
#include "systems/input/placement_system.h"
#include "systems/input/restart_system.h"
#include "systems/input/round_start_system.h"
#include "systems/input/shop_card_system.h"
#include "systems/simulation/cleanup_system.h"
#include "systems/simulation/leak_system.h"
#include "systems/simulation/path_movement_system.h"
#include "systems/simulation/pop_system.h"

#include <chrono>
#include <cmath>
#include <cstdio>
#include <vector>

using namespace bloons;

namespace {

int failures = 0;

#define CHECK(condition)                                                                       \
    do {                                                                                       \
        if (!(condition)) {                                                                    \
            std::printf("  FAIL %s:%d: %s\n", __FILE__, __LINE__, #condition);                \
            ++failures;                                                                        \
        }                                                                                      \
    } while (false)

bagel::Entity level() { return *findFirstEntity(maskOf<RoundState, Spawner, PhysicsWorld>()); }
bagel::Entity player() { return *findFirstEntity(maskOf<Wallet, Lives, BuildMode>()); }
b2WorldId world() { return component<PhysicsWorld>(level()).id; }

int countEntities(bagel::Mask mask)
{
    int count = 0;
    forEachEntity(mask, [&count](bagel::Entity) { ++count; });
    return count;
}

int countBloons() { return countEntities(maskOf<Bloon>()); }

int countLiveEntities()
{
    int count = 0;
    const int issued = issuedEntityCount();
    for (int id = 0; id < issued; ++id) {
        if (bagel::World::mask(bagel::Entity{static_cast<bagel::EntityId>(id)}).ctz() != -1) {
            ++count;
        }
    }
    return count;
}

void newGame()
{
    addTag<RestartRequest>(level());
    RestartSystem::update();
    CleanupSystem::update();
}

void step(int count = 1)
{
    for (int index = 0; index < count; ++index) {
        runSimulationStep(SIMULATION_STEP_SECONDS);
    }
}

void startRound()
{
    addTag<StartRoundRequest>(level());
    RoundStartSystem::update();
}

bool near(float a, float b) { return std::fabs(a - b) < 0.01f; }

void testPathGeometry()
{
    std::printf("path geometry\n");
    // The compile-time distance table (D49) matches the same sums computed with std::sqrt.
    float runTimeDistance = 0.0f;
    for (int point = 1; point < PATH_POINT_COUNT; ++point) {
        runTimeDistance += length(PATH_POINTS[point] - PATH_POINTS[point - 1]);
        CHECK(near(PATH_POINT_DISTANCES[point], runTimeDistance));
    }
    CHECK(near(compileTimeSquareRoot(2.0f), std::sqrt(2.0f)));
    const Vec2 start = pathPosition(makePathFollower(0.0f, 0.0f));
    CHECK(near(start.x, PATH_POINTS[0].x) && near(start.y, PATH_POINTS[0].y));
    const Vec2 corner = pathPosition(makePathFollower(340.0f, 0.0f));   // first segment is 340 long
    CHECK(near(corner.x, 300.0f) && near(corner.y, 180.0f));
    const Vec2 down = pathPosition(makePathFollower(390.0f, 0.0f));
    CHECK(near(down.x, 300.0f) && near(down.y, 230.0f));
    const Vec2 end = pathPosition(makePathFollower(PATH_LENGTH, 0.0f));
    CHECK(near(end.x, PATH_POINTS[PATH_POINT_COUNT - 1].x) && near(end.y, PATH_POINTS[PATH_POINT_COUNT - 1].y));

    PathFollower follower = makePathFollower(PATH_LENGTH - 1.0f, 0.0f);
    CHECK(updatePathSegment(follower));
    follower.distance += 2.0f;
    CHECK(!updatePathSegment(follower));
}

void testPlacementRules()
{
    std::printf("placement rules\n");
    newGame();
    const b2WorldId physics = world();
    CHECK(PlacementSystem::isSpotValid(physics, TowerKind::DartMonkey, {620.0f, 120.0f}));        // north field
    CHECK(PlacementSystem::isSpotValid(physics, TowerKind::BombCannon, {410.0f, 420.0f}));        // the pocket
    CHECK(!PlacementSystem::isSpotValid(physics, TowerKind::MonkeyBoat, {620.0f, 120.0f}));       // land
    CHECK(!PlacementSystem::isSpotValid(physics, TowerKind::DartMonkey, {300.0f, 350.0f}));       // on path
    CHECK(!PlacementSystem::isSpotValid(physics, TowerKind::DartMonkey, {880.0f, 490.0f}));       // in lake
    CHECK(PlacementSystem::isSpotValid(physics, TowerKind::MonkeyBoat, {880.0f, 490.0f}));        // central lake
    CHECK(PlacementSystem::isSpotValid(physics, TowerKind::MonkeyBoat, {150.0f, 350.0f}));        // entrance pond
    CHECK(PlacementSystem::isSpotValid(physics, TowerKind::CannonBoatFast, {1130.0f, 700.0f}));   // long lake
    CHECK(!PlacementSystem::isSpotValid(physics, TowerKind::DartMonkey, {850.0f, 150.0f}));       // forest
    CHECK(!PlacementSystem::isSpotValid(physics, TowerKind::DartMonkey, {250.0f, 700.0f}));       // forest
    CHECK(!PlacementSystem::isSpotValid(physics, TowerKind::DartMonkey, {660.0f, 120.0f}));       // touches forest
    CHECK(!PlacementSystem::isSpotValid(physics, TowerKind::DartMonkey, {20.0f, 700.0f}));        // off screen
    CHECK(!PlacementSystem::isSpotValid(physics, TowerKind::DartMonkey, {1430.0f, 600.0f}));      // under panel
    CHECK(!PlacementSystem::isSpotValid(physics, TowerKind::DartMonkey, {463.0f, 180.0f}));       // on a bush
    CHECK(!PlacementSystem::isSpotValid(physics, TowerKind::BombCannon, {463.0f, 120.0f}));       // grazes it
    CHECK(PlacementSystem::isSpotValid(physics, TowerKind::DartMonkey, {463.0f, 247.0f}));        // clear
    CHECK(!PlacementSystem::isSpotValid(physics, TowerKind::DartMonkey, {44.0f, 729.0f}));        // on a rock
    CHECK(!PlacementSystem::isSpotValid(physics, TowerKind::DartMonkey, {44.0f, 785.0f}));        // grazes it

    createTower(physics, TowerKind::DartMonkey, {620.0f, 120.0f});
    CHECK(!PlacementSystem::isSpotValid(physics, TowerKind::DartMonkey, {620.0f, 170.0f}));       // overlaps
    CHECK(PlacementSystem::isSpotValid(physics, TowerKind::DartMonkey, {620.0f, 210.0f}));        // 90 px apart
}

void testPopSplitsIntoChildren()
{
    std::printf("pop splits a black bloon into 4 yellows\n");
    newGame();
    const int moneyBefore = component<Wallet>(player()).money;
    const bagel::Entity black = createBloon(world(), LayerKind::Black, 500.0f);
    addTag<Popped>(black);
    PopSystem::update();
    CleanupSystem::update();
    CHECK(countBloons() == 4);
    forEachEntity(maskOf<Bloon, PathFollower>(), [](bagel::Entity bloon) {
        CHECK(component<Bloon>(bloon).layer == LayerKind::Yellow);
        CHECK(std::fabs(component<PathFollower>(bloon).distance - 500.0f) <= 2.0f * CHILD_SPACING_PIXELS);
    });
    CHECK(component<Wallet>(player()).money == moneyBefore + POP_REWARD);
    CHECK(countEntities(maskOf<Animation>()) == 1);   // the pop effect
}

void testLeakCostsLives()
{
    std::printf("a leaking yellow costs 5 lives\n");
    newGame();
    createBloon(world(), LayerKind::Yellow, PATH_LENGTH);
    PathMovementSystem::update(SIMULATION_STEP_SECONDS);
    LeakSystem::update();
    CleanupSystem::update();
    CHECK(component<Lives>(player()).lives == START_LIVES - leakCost(LayerKind::Yellow));
    CHECK(countBloons() == 0);
}

void testDartPopsBloon()
{
    std::printf("a dart monkey pops a red bloon (Box2D sensor vs kinematic bloon)\n");
    newGame();
    createTower(world(), TowerKind::DartMonkey, {150.0f, 90.0f});   // above the first segment
    createBloon(world(), LayerKind::Red, 0.0f);
    const int moneyBefore = component<Wallet>(player()).money;
    int steps = 0;
    while (countBloons() > 0 && steps < 300) {
        step();
        ++steps;
    }
    CHECK(countBloons() == 0);
    CHECK(component<Wallet>(player()).money == moneyBefore + POP_REWARD);
    CHECK(component<Lives>(player()).lives == START_LIVES);
    std::printf("  popped after %d steps\n", steps);
}

void testInterceptPoint()
{
    std::printf("the predicted meeting point is reached by bloon and projectile at the same time\n");
    // A red bloon 100 px into the first (horizontal) segment, a tower 150 px below that segment.
    const float bloonSpeed = layerDefinition(LayerKind::Red).speedPixelsPerSecond;
    const float projectileSpeed = projectileDefinition(ProjectileKind::Bomb).speedPixelsPerSecond;
    const PathFollower bloon = makePathFollower(100.0f, bloonSpeed);
    const Vec2 origin = pathPosition(bloon) + Vec2{0.0f, 150.0f};
    const Vec2 meeting = predictInterceptPoint(bloon, origin, projectileSpeed);

    CHECK(near(meeting.y, PATH_POINTS[0].y));   // still on the first segment
    const float bloonSeconds = (meeting.x - pathPosition(bloon).x) / bloonSpeed;
    const float projectileSeconds = length(meeting - origin) / projectileSpeed;
    CHECK(bloonSeconds > 0.0f);
    CHECK(std::fabs(bloonSeconds - projectileSeconds) < 0.005f);
}

void testBombHitsCrossingBloon()
{
    std::printf("a bomb fired at a fast bloon crossing the edge of the range hits it (D38)\n");
    // Aimed at where the bloon is when the shot leaves, the slow bomb arrives about 60 px behind
    // the red bloon and misses; aimed at the predicted meeting point, it hits.
    newGame();
    createTower(world(), TowerKind::BombCannon, {150.0f, 10.0f});   // 170 px above the first segment
    createBloon(world(), LayerKind::Red, 0.0f);
    int shots = 0;
    int previousProjectiles = 0;
    for (int steps = 0; steps < 240 && countBloons() > 0; ++steps) {
        step();
        const int projectiles = countEntities(maskOf<Projectile>());
        if (projectiles > previousProjectiles) {
            ++shots;
        }
        previousProjectiles = projectiles;
    }
    CHECK(shots == 1);         // the bloon crosses the range in less than one cooldown
    CHECK(countBloons() == 0);
}

void testBombSplash()
{
    std::printf("one bomb pops several bunched bloons\n");
    newGame();
    for (int index = 0; index < 5; ++index) {
        createBloon(world(), LayerKind::Red, 40.0f + 12.0f * static_cast<float>(index));
    }
    createTower(world(), TowerKind::BombCannon, {80.0f, 90.0f});
    step(1);   // targeting + first shot
    int steps = 1;
    while (countEntities(maskOf<Projectile>()) > 0 && steps < 120) {
        step();
        ++steps;
    }
    CHECK(countBloons() <= 1);   // all (or all but a straggler) popped by the first bomb
    std::printf("  %d of 5 bloons left after the first bomb\n", countBloons());
}

// Plays rounds automatically: starts each round when Preparing, until the game ends.
void playUntilGameOver(int maxSteps, int* peakLiveEntities, double* averageStepMicroseconds)
{
    int peak = 0;
    double totalMicroseconds = 0.0;
    int steps = 0;
    while (steps < maxSteps) {
        const Phase phase = component<RoundState>(level()).phase;
        if (phase == Phase::Won || phase == Phase::Lost) {
            break;
        }
        if (phase == Phase::Preparing) {
            startRound();
        }
        const auto begin = std::chrono::steady_clock::now();
        step();
        totalMicroseconds += std::chrono::duration<double, std::micro>(std::chrono::steady_clock::now() - begin).count();
        ++steps;
        if (steps % 30 == 0) {
            const int live = countLiveEntities();
            peak = live > peak ? live : peak;
        }
    }
    if (peakLiveEntities != nullptr) {
        *peakLiveEntities = peak;
    }
    if (averageStepMicroseconds != nullptr) {
        *averageStepMicroseconds = steps > 0 ? totalMicroseconds / steps : 0.0;
    }
}

void testUndefendedGameIsLost()
{
    std::printf("without towers the game is lost in round 5\n");
    newGame();
    playUntilGameOver(60 * 60 * 20, nullptr, nullptr);
    const RoundState& roundState = component<RoundState>(level());
    CHECK(roundState.phase == Phase::Lost);
    CHECK(roundState.round == 4);   // leaks: 15 + 30 + 40 + 70 = 155 < 200, round 5 adds 117
    CHECK(component<Lives>(player()).lives == 0);
}

void testRoundOneEconomy()
{
    std::printf("round 1 pays $1 per pop plus the bonus\n");
    newGame();
    createTower(world(), TowerKind::DartMonkeyFast, {150.0f, 90.0f});
    createTower(world(), TowerKind::DartMonkeyFast, {410.0f, 420.0f});
    const int moneyBefore = component<Wallet>(player()).money;
    startRound();
    int steps = 0;
    while (component<RoundState>(level()).phase == Phase::Active && steps < 60 * 120) {
        step();
        ++steps;
    }
    const int leaked = START_LIVES - component<Lives>(player()).lives;
    const int popped = roundLayerCount(ROUNDS[0]) - leaked;
    CHECK(component<RoundState>(level()).phase == Phase::Preparing);
    CHECK(component<RoundState>(level()).round == 1);
    CHECK(component<Wallet>(player()).money == moneyBefore + popped * POP_REWARD + roundBonus(1));
    std::printf("  popped %d, leaked %d, round took %.1f s\n", popped, leaked, steps * SIMULATION_STEP_SECONDS);
}

void placeTowersEverywhere()
{
    // A dense defense along the whole path: every valid spot on a grid, alternating kinds.
    int placed = 0;
    for (float y = 60.0f; y < PLAY_AREA_HEIGHT; y += 95.0f) {
        for (float x = 60.0f; x < PLAY_AREA_WIDTH; x += 95.0f) {
            const TowerKind land = (placed % 2 == 0) ? TowerKind::DartMonkeyFast : TowerKind::BombCannonFast;
            const TowerKind water = (placed % 2 == 0) ? TowerKind::MonkeyBoatFast : TowerKind::CannonBoatFast;
            for (const TowerKind kind : {land, water}) {
                if (PlacementSystem::isSpotValid(world(), kind, {x, y})) {
                    createTower(world(), kind, {x, y});
                    ++placed;
                    break;
                }
            }
        }
    }
    std::printf("  placed %d towers\n", placed);
}

void testFullGameStress()
{
    std::printf("full game with a dense defense (load test)\n");
    newGame();
    placeTowersEverywhere();
    int peak = 0;
    double averageMicroseconds = 0.0;
    playUntilGameOver(60 * 60 * 30, &peak, &averageMicroseconds);
    const RoundState& roundState = component<RoundState>(level());
    CHECK(roundState.phase == Phase::Won);
    std::printf("  result: %s at round %d, lives %d, money %d\n", roundState.phase == Phase::Won ? "WON" : "not won",
                roundState.round, component<Lives>(player()).lives, component<Wallet>(player()).money);
    std::printf("  peak live entities %d, highest id issued %d, average step %.1f us\n", peak,
                issuedEntityCount() - 1, averageMicroseconds);
}

void testRoundTenCrowd()
{
    std::printf("round 10 with a thin defense (entity-count load test)\n");
    newGame();
    component<RoundState>(level()).round = ROUND_COUNT - 1;
    // A few bomb towers late on the path: they split whites and blacks into crowds of children.
    createTower(world(), TowerKind::BombCannonFast, {1350.0f, 600.0f});
    createTower(world(), TowerKind::BombCannonFast, {1150.0f, 1030.0f});
    createTower(world(), TowerKind::CannonBoatFast, {1130.0f, 800.0f});
    int peak = 0;
    double averageMicroseconds = 0.0;
    playUntilGameOver(60 * 60 * 10, &peak, &averageMicroseconds);
    // Ids are reused, so the highest id ever issued stays close to the peak of live entities.
    CHECK(issuedEntityCount() < 2 * peak + 100);
    std::printf("  peak live entities %d, highest id issued %d, average step %.1f us, lives left %d\n", peak,
                issuedEntityCount() - 1, averageMicroseconds, component<Lives>(player()).lives);
}

// Balance check (D45): a bot that plays like a reasonable player. It pays for its towers with the
// money it earns, puts each one on the valid spot that covers the most path, buys in a fixed
// order (cheap towers first, then fast ones) and buys during rounds too. It must win, but only
// after losing many lives: if it wins easily, the game has become too easy; if it loses, too hard.
std::vector<Vec2> pathSamples()
{
    std::vector<Vec2> samples;
    for (float distance = 0.0f; distance < PATH_LENGTH; distance += 8.0f) {
        samples.push_back(pathPosition(makePathFollower(distance, 0.0f)));
    }
    return samples;
}

bool buyAtBestSpot(const std::vector<Vec2>& samples, TowerKind land, TowerKind water)
{
    int& money = component<Wallet>(player()).money;
    if (money < towerDefinition(land).price) {
        return false;
    }
    int bestCoverage = -1;
    Vec2 bestSpot{};
    TowerKind bestKind = land;
    for (float y = 30.0f; y < PLAY_AREA_HEIGHT; y += 30.0f) {
        for (float x = 30.0f; x < PLAY_AREA_WIDTH; x += 30.0f) {
            for (const TowerKind kind : {land, water}) {
                if (!PlacementSystem::isSpotValid(world(), kind, {x, y})) {
                    continue;
                }
                const float range = towerDefinition(kind).rangePixels;
                int coverage = 0;
                for (const Vec2 sample : samples) {
                    coverage += length(sample - Vec2{x, y}) <= range ? 1 : 0;
                }
                if (coverage > bestCoverage) {
                    bestCoverage = coverage;
                    bestSpot = {x, y};
                    bestKind = kind;
                }
            }
        }
    }
    if (bestCoverage < 0) {
        return false;
    }
    createTower(world(), bestKind, bestSpot);
    money -= towerDefinition(bestKind).price;
    return true;
}

void testReasonablePlayerWinsNarrowly()
{
    std::printf("a reasonable player wins, but loses many lives (balance, D45)\n");
    struct Purchase {
        TowerKind land;
        TowerKind water;
    };
    constexpr Purchase BUY_ORDER[] = {
        {TowerKind::DartMonkey, TowerKind::MonkeyBoat},
        {TowerKind::DartMonkey, TowerKind::MonkeyBoat},
        {TowerKind::BombCannon, TowerKind::CannonBoat},
        {TowerKind::DartMonkey, TowerKind::MonkeyBoat},
        {TowerKind::BombCannon, TowerKind::CannonBoat},
        {TowerKind::DartMonkeyFast, TowerKind::MonkeyBoatFast},
        {TowerKind::BombCannonFast, TowerKind::CannonBoatFast},
    };
    constexpr int ORDER_LENGTH = static_cast<int>(std::size(BUY_ORDER));
    newGame();
    const std::vector<Vec2> samples = pathSamples();
    int purchases = 0;
    for (int steps = 0; steps < 60 * 60 * 40; ++steps) {
        const Phase phase = component<RoundState>(level()).phase;
        if (phase == Phase::Won || phase == Phase::Lost) {
            break;
        }
        if (phase == Phase::Preparing || steps % 30 == 0) {
            // After the list, alternate the two fast towers.
            for (;;) {
                const Purchase& next = BUY_ORDER[purchases < ORDER_LENGTH ? purchases
                                                                          : ORDER_LENGTH - 2 + purchases % 2];
                if (!buyAtBestSpot(samples, next.land, next.water)) {
                    break;
                }
                ++purchases;
            }
        }
        if (phase == Phase::Preparing) {
            startRound();
        }
        step();
    }
    const int lives = component<Lives>(player()).lives;
    std::printf("  %s with %d lives, %d towers\n",
                component<RoundState>(level()).phase == Phase::Won ? "won" : "lost", lives, purchases);
    CHECK(component<RoundState>(level()).phase == Phase::Won);
    CHECK(lives <= START_LIVES / 2);   // before D45 it won with 125 lives
}

void testSparseDeletionKeepsOtherEntitiesIntact()
{
    std::printf("destroying an entity keeps the Sparse components of the others intact\n");
    newGame();
    const bagel::Entity first = createTower(world(), TowerKind::DartMonkey, {100.0f, 100.0f});
    const bagel::Entity middle = createTower(world(), TowerKind::BombCannon, {100.0f, 200.0f});
    const bagel::Entity last = createTower(world(), TowerKind::DartMonkeyFast, {100.0f, 900.0f});
    component<Cooldown>(first).remainingSeconds = 1.0f;
    component<Cooldown>(last).remainingSeconds = 3.0f;
    addTag<DestroyRequest>(middle);
    CleanupSystem::update();   // SparseStore::del moves the last entry into the freed slot
    CHECK(component<Tower>(first).kind == TowerKind::DartMonkey);
    CHECK(component<Tower>(last).kind == TowerKind::DartMonkeyFast);
    CHECK(near(component<Cooldown>(first).remainingSeconds, 1.0f));
    CHECK(near(component<Cooldown>(last).remainingSeconds, 3.0f));
    const bagel::Entity reused = createTower(world(), TowerKind::CannonBoat, {1300.0f, 880.0f});
    CHECK(reused.id == middle.id);   // the engine reuses the freed id
    CHECK(component<Tower>(reused).kind == TowerKind::CannonBoat);
    CHECK(component<Tower>(first).kind == TowerKind::DartMonkey);
    CHECK(component<Tower>(last).kind == TowerKind::DartMonkeyFast);
}

void testRestartResetsEverything()
{
    std::printf("restart creates exactly one fresh game\n");
    newGame();
    createTower(world(), TowerKind::DartMonkey, {620.0f, 120.0f});
    createBloon(world(), LayerKind::White, 100.0f);
    component<Wallet>(player()).money = 5;
    newGame();
    CHECK(countEntities(maskOf<RoundState>()) == 1);
    CHECK(countEntities(maskOf<Wallet>()) == 1);
    CHECK(countEntities(maskOf<Tower>()) == 0);
    CHECK(countBloons() == 0);
    CHECK(component<Wallet>(player()).money == START_MONEY);
    CHECK(component<Lives>(player()).lives == START_LIVES);
    CHECK(component<RoundState>(level()).round == 0);
    CHECK(PlacementSystem::isSpotValid(world(), TowerKind::DartMonkey, {620.0f, 120.0f}));   // old tower gone
}

} // namespace

// One frame of the input phase with a left click (or Escape) at a logical position, through the
// real systems, in the same order as Game::runFrame.
void click(Vec2 at, bool escape = false)
{
    Pointer& pointer = component<Pointer>(*findFirstEntity(maskOf<Pointer>()));
    pointer = Pointer{at.x, at.y, !escape, false, escape};
    ButtonSystem::update();
    ShopCardSystem::update();
    PlacementSystem::update();
    RestartSystem::update();
    CleanupSystem::update();
    component<Pointer>(*findFirstEntity(maskOf<Pointer>())) = Pointer{at.x, at.y, false, false, false};
}

// One frame of the input phase with the pointer at a logical position and no click.
void hover(Vec2 at)
{
    component<Pointer>(*findFirstEntity(maskOf<Pointer>())) = Pointer{at.x, at.y, false, false, false};
    ButtonSystem::update();
    ShopCardSystem::update();
}

bool isDialogOpen() { return findFirstEntity(maskOf<DialogElement>()).has_value(); }

void testRestartDialog()
{
    std::printf("the panel's restart button asks first, pauses the game; Cancel / Escape close it (D39)\n");
    newGame();
    startRound();
    step(120);
    const int bloonsBefore = countBloons();
    CHECK(bloonsBefore > 0);

    click(PANEL_RESTART_BUTTON_POSITION);
    CHECK(isDialogOpen());
    CHECK(!isSimulationRunning());
    CHECK(countBloons() == bloonsBefore);   // nothing was restarted yet

    click({SHOP_COLUMN_X[0], SHOP_ROW_Y[0]});   // the shop is locked behind the dialog
    CHECK(!component<BuildMode>(player()).active);
    click(START_BUTTON_POSITION);
    CHECK(isDialogOpen());

    click(DIALOG_CANCEL_POSITION);
    CHECK(!isDialogOpen());
    CHECK(isSimulationRunning());
    CHECK(countBloons() == bloonsBefore);   // the game goes on where it was

    click(PANEL_RESTART_BUTTON_POSITION);
    click({0.0f, 0.0f}, true);              // Escape
    CHECK(!isDialogOpen());

    click(PANEL_RESTART_BUTTON_POSITION);
    click(DIALOG_CONFIRM_POSITION);
    CHECK(!isDialogOpen());
    CHECK(countBloons() == 0);
    CHECK(component<RoundState>(level()).round == 0);
    CHECK(component<RoundState>(level()).phase == Phase::Preparing);
    CHECK(component<Wallet>(player()).money == START_MONEY);
    CHECK(countEntities(maskOf<RoundState>()) == 1);
}

std::vector<TowerKind> visibleCards();

void testEndScreenDisablesThePanel()
{
    std::printf("on the end screen only its Restart button works; the panel is greyed out (D47)\n");
    newGame();
    component<RoundState>(level()).phase = Phase::Lost;
    hover({SHOP_COLUMN_X[0], SHOP_ROW_Y[0]});
    CHECK(visibleCards().empty());
    click(PANEL_RESTART_BUTTON_POSITION);
    click(HELP_BUTTON_POSITION);
    CHECK(!isDialogOpen());
    CHECK(component<RoundState>(level()).phase == Phase::Lost);
    forEachEntity(maskOf<Sprite, Button>(), [](bagel::Entity button) {
        const bool isEndRestart = component<Button>(button).action == ButtonAction::Restart;
        CHECK(isEndRestart || component<Sprite>(button).tintRgba == TINT_DISABLED);
    });
}

void testOpeningTheDialogLeavesBuildMode()
{
    std::printf("opening the restart dialog leaves build mode\n");
    newGame();
    click({SHOP_COLUMN_X[0], SHOP_ROW_Y[0]});
    CHECK(component<BuildMode>(player()).active);
    click(PANEL_RESTART_BUTTON_POSITION);
    CHECK(!component<BuildMode>(player()).active);
    CHECK(countEntities(maskOf<Preview>()) == 0);
    click(DIALOG_CANCEL_POSITION);
}

// The tower kinds whose shop card is visible.
std::vector<TowerKind> visibleCards()
{
    std::vector<TowerKind> kinds;
    forEachEntity(maskOf<Sprite, ShopCard>(), [&](bagel::Entity card) {
        if (component<Sprite>(card).visible) {
            kinds.push_back(component<ShopCard>(card).towerKind);
        }
    });
    return kinds;
}

void testShopCards()
{
    std::printf("hovering a shop button shows only its card; leaving it or opening a dialog hides it (D43)\n");
    newGame();
    CHECK(countEntities(maskOf<ShopCard>()) == static_cast<int>(TowerKind::Count));
    for (int row = 0; row < 4; ++row) {
        for (int column = 0; column < 2; ++column) {
            hover({SHOP_COLUMN_X[column] + SHOP_BUTTON_WIDTH * 0.45f, SHOP_ROW_Y[row] + SHOP_BUTTON_HEIGHT * 0.45f});
            const std::vector<TowerKind> shown = visibleCards();
            CHECK(shown.size() == 1 && shown[0] == SHOP_LAYOUT[row][column]);
        }
    }
    hover({400.0f, 400.0f});   // over the map
    CHECK(visibleCards().empty());

    click(PANEL_RESTART_BUTTON_POSITION);
    hover({SHOP_COLUMN_X[0], SHOP_ROW_Y[0]});
    CHECK(visibleCards().empty());   // the shop is inactive behind the dialog
    click(DIALOG_CANCEL_POSITION);
    hover({SHOP_COLUMN_X[0], SHOP_ROW_Y[0]});
    CHECK(visibleCards().size() == 1);
}

// Whether a dialog part with this texture exists (tells which page of a window is open).
bool isShown(TextureId texture)
{
    bool found = false;
    forEachEntity(maskOf<Sprite, DialogElement>(), [&](bagel::Entity entity) {
        found = found || component<Sprite>(entity).texture == texture;
    });
    return found;
}

void testInstructionsDialog()
{
    std::printf("the \"?\" button opens the instructions; Next / Back switch pages; Play / Escape close (D44)\n");
    newGame();
    CHECK(!isDialogOpen());   // a restart does not show the instructions again
    click({SHOP_COLUMN_X[0], SHOP_ROW_Y[0]});
    CHECK(component<BuildMode>(player()).active);

    click(HELP_BUTTON_POSITION);
    CHECK(isShown(TextureId::DialogInstructions) && !isShown(TextureId::DialogBloons));
    CHECK(countEntities(maskOf<DialogElement>()) == 4);
    CHECK(!isSimulationRunning());
    CHECK(!component<BuildMode>(player()).active);   // opening it leaves build mode

    click(INSTRUCTIONS_NEXT_POSITION);
    CHECK(isShown(TextureId::DialogBloons) && !isShown(TextureId::DialogInstructions));
    CHECK(countEntities(maskOf<DialogElement>()) == 4);   // the first page is gone
    click(HELP_BUTTON_POSITION);                          // the panel is locked behind the window
    CHECK(isShown(TextureId::DialogBloons));
    click(INSTRUCTIONS_BACK_POSITION);
    CHECK(isShown(TextureId::DialogInstructions) && !isShown(TextureId::DialogBloons));

    click(INSTRUCTIONS_PLAY_POSITION);
    CHECK(!isDialogOpen());
    CHECK(isSimulationRunning());

    click(HELP_BUTTON_POSITION);
    click(INSTRUCTIONS_NEXT_POSITION);
    click({0.0f, 0.0f}, true);   // Escape closes either page
    CHECK(!isDialogOpen());
}

int main()
{
    initializeGameWorldServices();
    createNewGame();

    testPathGeometry();
    testPlacementRules();
    testPopSplitsIntoChildren();
    testLeakCostsLives();
    testDartPopsBloon();
    testInterceptPoint();
    testBombHitsCrossingBloon();
    testBombSplash();
    testRoundOneEconomy();
    testUndefendedGameIsLost();
    testFullGameStress();
    testReasonablePlayerWinsNarrowly();
    testRoundTenCrowd();
    testSparseDeletionKeepsOtherEntitiesIntact();
    testRestartResetsEverything();
    testRestartDialog();
    testEndScreenDisablesThePanel();
    testOpeningTheDialogLeavesBuildMode();
    testShopCards();
    testInstructionsDialog();

    std::printf(failures == 0 ? "ALL TESTS PASSED\n" : "%d CHECK(S) FAILED\n", failures);
    return failures == 0 ? 0 : 1;
}
