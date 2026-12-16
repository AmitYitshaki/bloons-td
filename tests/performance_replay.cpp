// Replays a full game through SDL input and the normal frame loop for repeatable profiling (D55).
#include "core/ecs.h"
#include "core/game.h"
#include "data/rounds.h"
#include "data/ui.h"

#include <SDL3/SDL.h>

#include <cstdio>
#include <string_view>

using namespace bloons;

namespace {

struct Purchase {
    int firstRound;
    Phase phase;
    TowerKind kind;
    Vec2 center;
};

// Fixed, cannon-heavy strategy based on the balance bot's placement search. The last two
// optional purchases from that search were left out to give the replay some budget margin.
constexpr Purchase PURCHASES[] = {
    {1, Phase::Preparing, TowerKind::BombCannon, {630.0f, 450.0f}},
    {1, Phase::Preparing, TowerKind::MonkeyBoat, {870.0f, 480.0f}},
    {4, Phase::Preparing, TowerKind::BombCannon, {1140.0f, 270.0f}},
    {5, Phase::Active, TowerKind::BombCannon, {870.0f, 600.0f}},
    {6, Phase::Active, TowerKind::BombCannon, {420.0f, 420.0f}},
    {7, Phase::Active, TowerKind::BombCannon, {630.0f, 540.0f}},
    {8, Phase::Active, TowerKind::BombCannon, {630.0f, 630.0f}},
    {8, Phase::Active, TowerKind::BombCannon, {420.0f, 330.0f}},
    {9, Phase::Active, TowerKind::CannonBoat, {1140.0f, 360.0f}},
    {9, Phase::Active, TowerKind::CannonBoat, {1140.0f, 480.0f}},
    {9, Phase::Active, TowerKind::BombCannon, {390.0f, 510.0f}},
    {10, Phase::Preparing, TowerKind::BombCannon, {390.0f, 780.0f}},
    {10, Phase::Active, TowerKind::BombCannon, {1140.0f, 840.0f}},
    {10, Phase::Active, TowerKind::BombCannon, {210.0f, 270.0f}},
    {10, Phase::Active, TowerKind::CannonBoat, {1140.0f, 570.0f}},
    {10, Phase::Active, TowerKind::BombCannon, {870.0f, 360.0f}},
    {10, Phase::Active, TowerKind::CannonBoat, {180.0f, 390.0f}},
    {10, Phase::Active, TowerKind::BombCannon, {930.0f, 810.0f}},
};

constexpr int STEPS_PER_DRAW = 4;
constexpr float REPLAY_FRAME_SECONDS = STEPS_PER_DRAW * SIMULATION_STEP_SECONDS;
constexpr int MAX_DRAW_FRAMES = 60 * 60 * 20 / STEPS_PER_DRAW;

// Process the actual button and placement systems without advancing game time between clicks.
bool click(Game& game, Vec2 center)
{
    SDL_Event event{};
    event.type = SDL_EVENT_MOUSE_BUTTON_DOWN;
    event.button.windowID = SDL_GetWindowID(game.sdl().window());
    event.button.button = SDL_BUTTON_LEFT;
    event.button.down = true;
    if (!SDL_RenderCoordinatesToWindow(game.sdl().renderer(), center.x, center.y, &event.button.x,
                                       &event.button.y) || !SDL_PushEvent(&event)) {
        std::fprintf(stderr, "Cannot send replay click: %s\n", SDL_GetError());
        return false;
    }
    return game.runFrame(0.0f);
}

bool buyTower(Game& game, bagel::Entity player, const Purchase& purchase)
{
    for (std::size_t row = 0; row < std::size(SHOP_LAYOUT); ++row) {
        for (std::size_t column = 0; column < std::size(SHOP_LAYOUT[row]); ++column) {
            if (SHOP_LAYOUT[row][column] == purchase.kind) {
                const int money = component<Wallet>(player).money;
                return click(game, {SHOP_COLUMN_X[column], SHOP_ROW_Y[row]}) && click(game, purchase.center) &&
                       component<Wallet>(player).money == money - towerDefinition(purchase.kind).price;
            }
        }
    }
    return false;
}

} // namespace

int main(int argumentCount, char** arguments)
{
    if (argumentCount == 2 && std::string_view(arguments[1]) == "--offscreen") {
        if (!SDL_SetHintWithPriority(SDL_HINT_VIDEO_DRIVER, "offscreen", SDL_HINT_OVERRIDE) ||
            !SDL_SetHintWithPriority(SDL_HINT_RENDER_DRIVER, "software", SDL_HINT_OVERRIDE)) {
            std::fprintf(stderr, "Cannot configure offscreen replay: %s\n", SDL_GetError());
            return 1;
        }
    } else if (argumentCount != 1) {
        std::fprintf(stderr, "Usage: performance_replay [--offscreen]\n");
        return 1;
    }

    Game game;
    if (!game.initialize(1600, 900, false, RunMode::Development)) {
        return 1;
    }
    // Replay time is fixed; VSync would only make the benchmark take longer in wall-clock time.
    if (!SDL_SetRenderVSync(game.sdl().renderer(), 0)) {
        BLOONS_LOG_INFO("Replay could not disable VSync: %s", SDL_GetError());
    }
    if (!click(game, INSTRUCTIONS_PLAY_POSITION) || findFirstEntity(maskOf<DialogElement>())) {
        std::fprintf(stderr, "Replay could not dismiss the instructions\n");
        return 1;
    }

    const auto level = *findFirstEntity(maskOf<RoundState>());
    const auto player = *findFirstEntity(maskOf<Wallet, Lives>());
    std::size_t nextPurchase = 0;
    for (int frame = 0; frame < MAX_DRAW_FRAMES; ++frame) {
        const RoundState state = component<RoundState>(level);
        if (state.phase == Phase::Won || state.phase == Phase::Lost) {
            const int completedRounds = state.round;
            const int lives = component<Lives>(player).lives;
            const int money = component<Wallet>(player).money;
            BLOONS_LOG_INFO("Replay result: %s, %d rounds completed, %d towers, %d lives, $%d, %d frames",
                            state.phase == Phase::Won ? "won" : "lost", completedRounds,
                            static_cast<int>(nextPurchase),
                            lives, money, frame);
            SDL_Event quit{};
            quit.type = SDL_EVENT_QUIT;
            if (!SDL_PushEvent(&quit) || game.runFrame(0.0f)) {
                return 1;
            }
            return state.phase == Phase::Won && nextPurchase == std::size(PURCHASES) ? 0 : 1;
        }

        while (nextPurchase < std::size(PURCHASES)) {
            const Purchase& purchase = PURCHASES[nextPurchase];
            const int currentRound = state.round + 1;
            const bool waitUntilActive = purchase.firstRound == currentRound && purchase.phase == Phase::Active &&
                                         state.phase == Phase::Preparing;
            if (currentRound < purchase.firstRound || waitUntilActive ||
                component<Wallet>(player).money < towerDefinition(purchase.kind).price) {
                break;
            }
            if (!buyTower(game, player, purchase)) {
                std::fprintf(stderr, "Replay purchase %zu failed in round %d\n", nextPurchase + 1, currentRound);
                return 1;
            }
            ++nextPurchase;
        }
        if (state.phase == Phase::Preparing &&
            (!click(game, START_BUTTON_POSITION) || component<RoundState>(level).phase != Phase::Active)) {
            std::fprintf(stderr, "Replay could not start round %d\n", state.round + 1);
            return 1;
        }
        if (!game.runFrame(REPLAY_FRAME_SECONDS)) {
            std::fprintf(stderr, "Replay window closed before the game ended\n");
            return 1;
        }
        game.present();
    }

    std::fprintf(stderr, "Replay exceeded its frame limit\n");
    return 1;
}
