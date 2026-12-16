// Visual smoke test: runs the real game (all systems, real textures) in a 1920x1080 window,
// drives it with injected mouse events (buy, place, start a round, restart) and saves
// screenshots as BMP files. Works without a display through SDL's offscreen video driver.
//
// Usage: render_smoke <output folder>
// The screenshots are checked by eye; the program fails only if the game cannot start or a
// scripted action has no effect.

#include "core/ecs.h"
#include "core/game.h"
#include "data/ui.h"

#include <SDL3/SDL.h>

#include <cstdio>
#include <string>

using namespace bloons;

namespace {

void pushMouseMove(const Game& game, float x, float y)
{
    SDL_Event event{};
    event.type = SDL_EVENT_MOUSE_MOTION;
    event.motion.windowID = SDL_GetWindowID(game.sdl().window());
    event.motion.x = x;
    event.motion.y = y;
    SDL_PushEvent(&event);
}

void pushClick(const Game& game, float x, float y, Uint8 button = SDL_BUTTON_LEFT)
{
    pushMouseMove(game, x, y);
    SDL_Event event{};
    event.type = SDL_EVENT_MOUSE_BUTTON_DOWN;
    event.button.windowID = SDL_GetWindowID(game.sdl().window());
    event.button.button = button;
    event.button.down = true;
    event.button.x = x;
    event.button.y = y;
    SDL_PushEvent(&event);
}

void pushKey(const Game& game, SDL_Keycode key)
{
    SDL_Event event{};
    event.type = SDL_EVENT_KEY_DOWN;
    event.key.windowID = SDL_GetWindowID(game.sdl().window());
    event.key.key = key;
    event.key.down = true;
    SDL_PushEvent(&event);
}

int countEntities(bagel::Mask mask)
{
    int count = 0;
    forEachEntity(mask, [&count](bagel::Entity) { ++count; });
    return count;
}

} // namespace

int main(int argc, char* argv[])
{
    const std::string outputFolder = argc > 1 ? argv[1] : ".";
    if (SDL_getenv("SDL_VIDEO_DRIVER") == nullptr) {
        SDL_SetHint(SDL_HINT_VIDEO_DRIVER, "offscreen");
    }
    SDL_SetHint(SDL_HINT_RENDER_DRIVER, "software");

    Game game;
    if (!game.initialize(LOGICAL_WIDTH, LOGICAL_HEIGHT, false, RunMode::Development)) {
        std::printf("FAIL: the game did not initialize\n");
        return 1;
    }

    int failures = 0;
    auto shot = [&](const char* name) {
        const std::string path = outputFolder + "/" + name + ".bmp";
        if (!game.sdl().saveScreenshot(path.c_str())) {
            std::printf("FAIL: screenshot %s\n", path.c_str());
            ++failures;
        }
    };
    auto frame = [&](int count = 1) {
        for (int index = 0; index < count; ++index) {
            game.runFrame(SIMULATION_STEP_SECONDS);
            game.present();
        }
    };
    auto expect = [&](bool condition, const char* what) {
        if (!condition) {
            std::printf("FAIL: %s\n", what);
            ++failures;
        }
    };

    // The instructions window opens with the game (D44): page 1, Next to page 2, then Play.
    frame(2);
    shot("00a_instructions");
    expect(countEntities(maskOf<DialogElement>()) == 4, "the instructions open at launch");
    pushClick(game, INSTRUCTIONS_NEXT_POSITION.x, INSTRUCTIONS_NEXT_POSITION.y);
    frame(2);
    shot("00b_instructions_bloons");
    expect(countEntities(maskOf<DialogElement>()) == 4, "Next replaces the page");
    pushClick(game, INSTRUCTIONS_PLAY_POSITION.x, INSTRUCTIONS_PLAY_POSITION.y);
    frame(2);
    expect(countEntities(maskOf<DialogElement>()) == 0, "Play closes the instructions");
    shot("01_start");

    // Hovering a shop button shows its explanation card over the icon (D43).
    pushMouseMove(game, SHOP_COLUMN_X[0], SHOP_ROW_Y[1]);
    frame();
    shot("01b_shop_card");
    expect(countEntities(maskOf<ShopCard>()) == 8, "one card per tower");
    pushMouseMove(game, 700.0f, 460.0f);
    frame();

    // Buy a dart monkey and hover over a valid spot, then over the path.
    pushClick(game, SHOP_COLUMN_X[0], SHOP_ROW_Y[0]);
    frame();
    pushMouseMove(game, 410.0f, 420.0f);   // the pocket
    frame();
    shot("02_preview_valid");
    pushMouseMove(game, 300.0f, 350.0f);   // on the path
    frame();
    shot("03_preview_invalid");
    pushClick(game, 410.0f, 420.0f);
    frame();
    expect(countEntities(maskOf<Tower>()) == 1, "dart monkey placed by clicking");

    // A bomb cannon next to the path. That leaves $50, so the monkey boat ($200) is refused.
    pushClick(game, SHOP_COLUMN_X[0], SHOP_ROW_Y[1]);
    frame();
    pushClick(game, 150.0f, 90.0f);
    frame();
    pushClick(game, SHOP_COLUMN_X[0], SHOP_ROW_Y[2]);
    frame();
    expect(countEntities(maskOf<Preview>()) == 0, "an unaffordable shop button does nothing");
    expect(countEntities(maskOf<Tower>()) == 2, "bomb cannon placed");

    // Right click cancels build mode.
    pushClick(game, SHOP_COLUMN_X[1], SHOP_ROW_Y[0]);
    frame();
    pushClick(game, 700.0f, 460.0f, SDL_BUTTON_RIGHT);
    frame(2);
    expect(countEntities(maskOf<Preview>()) == 0, "right click cancels build mode");
    shot("04_towers_placed");

    // Start round 1 and let it play.
    pushClick(game, START_BUTTON_POSITION.x, START_BUTTON_POSITION.y);
    frame();
    const bagel::Entity level = *findFirstEntity(maskOf<RoundState>());
    expect(component<RoundState>(level).phase == Phase::Active, "start button starts the round");
    frame(240);
    shot("05_round1_action");

    // The panel's restart button asks first; Cancel returns to the running round (D39).
    pushClick(game, PANEL_RESTART_BUTTON_POSITION.x, PANEL_RESTART_BUTTON_POSITION.y);
    frame(2);
    shot("05b_restart_dialog");
    expect(countEntities(maskOf<DialogElement>()) == 4, "the restart button opens the dialog");
    pushClick(game, DIALOG_CANCEL_POSITION.x, DIALOG_CANCEL_POSITION.y);
    frame();
    expect(countEntities(maskOf<DialogElement>()) == 0, "Cancel closes the dialog");
    expect(component<RoundState>(level).phase == Phase::Active, "Cancel keeps the round running");

    // Jump ahead: round 9, with money for a fast tower set, to show many bloons at once.
    component<RoundState>(level).phase = Phase::Preparing;
    component<RoundState>(level).round = 8;
    const bagel::Entity player = *findFirstEntity(maskOf<Wallet>());
    component<Wallet>(player).money = 5000;
    pushClick(game, SHOP_COLUMN_X[1], SHOP_ROW_Y[1]);
    frame();
    pushClick(game, 400.0f, 790.0f);   // beside the bay forest, clear of the bush and the rock
    frame();
    pushClick(game, SHOP_COLUMN_X[1], SHOP_ROW_Y[3]);
    frame();
    pushClick(game, 880.0f, 490.0f);   // central lake
    frame();
    pushClick(game, SHOP_COLUMN_X[0], SHOP_ROW_Y[2]);
    frame();
    pushClick(game, 150.0f, 350.0f);   // entrance pond
    frame();
    expect(countEntities(maskOf<Tower>()) == 5, "fast cannon, cannon boat and monkey boat placed");
    pushClick(game, START_BUTTON_POSITION.x, START_BUTTON_POSITION.y);
    frame(600);
    shot("06_round9_crowd");

    // F1 shows the physics debug view over the crowd, and hides it again (D40).
    pushKey(game, SDLK_F1);
    frame();
    shot("06b_physics_debug");
    expect(countEntities(maskOf<PhysicsDebugView>()) == 1, "F1 turns the physics debug view on");
    pushKey(game, SDLK_F1);
    frame();
    expect(countEntities(maskOf<PhysicsDebugView>()) == 0, "F1 again turns it off");

    // Force a defeat to see the end screen, then restart from it.
    component<Lives>(player).lives = 0;
    frame(2);
    shot("07_defeat");
    pushClick(game, RESTART_BUTTON_POSITION.x, RESTART_BUTTON_POSITION.y);
    frame(2);
    shot("08_after_restart");
    expect(countEntities(maskOf<Tower>()) == 0, "restart removes all towers");
    expect(countEntities(maskOf<RoundState>()) == 1, "restart leaves one level");

    std::printf(failures == 0 ? "render smoke OK\n" : "render smoke: %d failure(s)\n", failures);
    return failures == 0 ? 0 : 1;
}
