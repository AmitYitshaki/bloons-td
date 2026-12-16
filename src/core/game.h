// The game: owns the SDL resources and runs the main loop (docs/architecture.md §5.1).
//
// Each frame: input systems (once), simulation systems in fixed 1/60 s steps (zero or more times,
// driven by an accumulator, D19), then render systems (once). The simulation runs while the game
// is Preparing or Active and stops when it is Won or Lost, so the final scene stays on screen.
#pragma once

#include "core/log.h"
#include "core/performance_sampler.h"
#include "core/sdl_context.h"

namespace bloons {

constexpr float SIMULATION_STEP_SECONDS = 1.0f / 60.0f;
constexpr float MAX_FRAME_SECONDS = 0.25f;   // bounds the catch-up after a stall (e.g. a debugger break)

// Manual play reads game.cfg. Test drivers can select a mode explicitly.
enum class RunMode { FromConfig, Normal, Development };

// Runs the simulation systems once, in order (docs/architecture.md §5.2 #7-#18). Public so the
// tests can drive the simulation without a window.
void runSimulationStep(float stepSeconds);

// Whether the simulation should run now: the game is Preparing or Active, and no dialog is open
// (an open dialog pauses the game, D39).
bool isSimulationRunning();

// Must run once before any entity is created: configures Box2D for pixel units.
void initializeGameWorldServices();

class Game {
public:
    // Opens the window, loads the assets and creates a new game. `windowWidth` x `windowHeight`
    // is the initial window size; the game always draws in 1920x1080 and scales to the window.
    bool initialize(int windowWidth = 1600, int windowHeight = 900, bool maximized = true,
                    RunMode mode = RunMode::FromConfig);

    // Runs frames until the player closes the window.
    void run();

    // One frame without presenting it: input, simulation steps and drawing. Returns false when
    // the player asked to quit. Separate from run() so tests can capture the drawn frame.
    bool runFrame(float frameSeconds);

    void present() const { _sdl.present(); }
    const SdlContext& sdl() const { return _sdl; }

private:
    LogFile _logFile;   // declared before _sdl: logging stays available while SDL shuts down
    SdlContext _sdl;
    PerformanceSampler _performance;
    float _accumulatorSeconds = 0.0f;
};

} // namespace bloons
