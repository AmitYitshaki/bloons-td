#include "core/game.h"

#include "core/ecs.h"
#include "core/physics.h"
#include "entities/game_setup.h"
#include "entities/ui_elements.h"
#include "systems/input/button_system.h"
#include "systems/input/input_system.h"
#include "systems/input/placement_system.h"
#include "systems/input/restart_system.h"
#include "systems/input/round_start_system.h"
#include "systems/input/shop_card_system.h"
#include "systems/render/animation_system.h"
#include "systems/render/hud_system.h"
#include "systems/render/physics_debug_system.h"
#include "systems/render/render_system.h"
#include "systems/simulation/attack_system.h"
#include "systems/simulation/cleanup_system.h"
#include "systems/simulation/collision_system.h"
#include "systems/simulation/game_end_system.h"
#include "systems/simulation/leak_system.h"
#include "systems/simulation/lifetime_system.h"
#include "systems/simulation/path_movement_system.h"
#include "systems/simulation/physics_system.h"
#include "systems/simulation/pop_system.h"
#include "systems/simulation/round_end_system.h"
#include "systems/simulation/spawn_system.h"
#include "systems/simulation/targeting_system.h"

#include <algorithm>
#include <string>

namespace bloons {

void initializeGameWorldServices()
{
    configurePhysicsUnits();
}

bool isSimulationRunning()
{
    static const bagel::Mask levelMask = maskOf<RoundState>();
    static const bagel::Mask dialogMask = maskOf<DialogElement>();
    const std::optional<bagel::Entity> level = findFirstEntity(levelMask);
    if (!level || findFirstEntity(dialogMask)) {
        return false;
    }
    const Phase phase = component<RoundState>(*level).phase;
    return phase == Phase::Preparing || phase == Phase::Active;
}

void runSimulationStep(float stepSeconds)
{
    SpawnSystem::update(stepSeconds);
    PathMovementSystem::update(stepSeconds);
    TargetingSystem::update();
    AttackSystem::update(stepSeconds);
    PhysicsSystem::update(stepSeconds);
    CollisionSystem::update();   // right after the world step: sensor events are per step
    PopSystem::update();
    LeakSystem::update();
    LifetimeSystem::update(stepSeconds);
    RoundEndSystem::update();
    GameEndSystem::update();
    CleanupSystem::update();
}

bool Game::initialize(int windowWidth, int windowHeight, bool maximized)
{
    if (const char* basePath = SDL_GetBasePath()) {
        _logFile.open((std::string(basePath) + "logs").c_str());
    }
    if (!_sdl.initialize("Bloons TD - ECS", windowWidth, windowHeight, maximized)) {
        // A missing texture is not fatal (the sprite is skipped); a failed window is.
        if (_sdl.renderer() == nullptr) {
            return false;
        }
        BLOONS_LOG_ERROR("Some assets are missing; continuing without them");
    }
    initializeGameWorldServices();
    createNewGame();
    createInstructionsDialog(InstructionsPage::HowToPlay);   // once per launch, not after a restart (D44)
    BLOONS_LOG_INFO("Game initialized");
    return true;
}

bool Game::runFrame(float frameSeconds)
{
    // Input phase: once per frame.
    const bool keepRunning = InputSystem::update(_sdl);
    ButtonSystem::update();
    ShopCardSystem::update();
    PlacementSystem::update();
    RoundStartSystem::update();
    RestartSystem::update();
    CleanupSystem::update();   // a restart marks the old game for destruction

    // Simulation phase: fixed steps (D19).
    _accumulatorSeconds += std::min(frameSeconds, MAX_FRAME_SECONDS);
    while (_accumulatorSeconds >= SIMULATION_STEP_SECONDS) {
        if (isSimulationRunning()) {
            runSimulationStep(SIMULATION_STEP_SECONDS);
        }
        _accumulatorSeconds -= SIMULATION_STEP_SECONDS;
    }

    // Render phase: once per frame.
    AnimationSystem::update(frameSeconds);
    RenderSystem::update(_sdl);
    HudSystem::update(_sdl);
    PhysicsDebugSystem::update(_sdl);   // on top of everything, when turned on with F1
    return keepRunning;
}

void Game::run()
{
    const double ticksPerSecond = static_cast<double>(SDL_GetPerformanceFrequency());
    Uint64 previousTicks = SDL_GetPerformanceCounter();
    bool running = true;
    while (running) {
        const Uint64 nowTicks = SDL_GetPerformanceCounter();
        const auto frameSeconds = static_cast<float>(static_cast<double>(nowTicks - previousTicks) / ticksPerSecond);
        previousTicks = nowTicks;
        running = runFrame(frameSeconds);
        present();
    }
}

} // namespace bloons
