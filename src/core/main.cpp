// Entry point: creates the game and runs it until the window is closed.
#include "core/game.h"

int main(int /*argc*/, char* /*argv*/[])
{
    bloons::Game game;
    if (!game.initialize()) {
        return 1;
    }
    game.run();
    return 0;
}
