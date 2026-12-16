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

#include <SDL3/SDL_filesystem.h>
#include <SDL3/SDL_iostream.h>

#include <algorithm>
#include <memory>
#include <optional>
#include <string>
#include <string_view>

namespace bloons {
namespace {

std::string_view trim(std::string_view text)
{
    const auto first = text.find_first_not_of(" \t\r");
    if (first == std::string_view::npos) {
        return {};
    }
    return text.substr(first, text.find_last_not_of(" \t\r") - first + 1);
}

// Read one mode assignment, allowing blank lines, comments, CRLF and an optional UTF-8 BOM.
RunMode readRunMode(const std::string& path)
{
    SDL_PathInfo fileInfo{};
    if (!SDL_GetPathInfo(path.c_str(), &fileInfo)) {
        return RunMode::Normal;
    }
    std::size_t size = 0;
    const std::unique_ptr<char, decltype(&SDL_free)> file(static_cast<char*>(SDL_LoadFile(path.c_str(), &size)),
                                                         SDL_free);
    if (!file) {
        SDL_LogWarn(SDL_LOG_CATEGORY_APPLICATION, "Cannot read game.cfg: %s. Using normal mode.", SDL_GetError());
        return RunMode::Normal;
    }

    std::string_view contents(file.get(), size);
    if (contents.starts_with("\xEF\xBB\xBF")) {
        contents.remove_prefix(3);
    }
    std::optional<RunMode> configured;
    while (!contents.empty()) {
        const auto newline = contents.find('\n');
        auto line = contents.substr(0, newline);
        contents = newline == std::string_view::npos ? std::string_view{} : contents.substr(newline + 1);
        line = trim(line.substr(0, line.find('#')));
        if (line.empty()) {
            continue;
        }
        const auto equals = line.find('=');
        if (configured || equals == std::string_view::npos || trim(line.substr(0, equals)) != "mode") {
            configured.reset();
            break;
        }
        const auto value = trim(line.substr(equals + 1));
        if (value == "development") {
            configured = RunMode::Development;
        } else if (value == "normal") {
            configured = RunMode::Normal;
        } else {
            break;
        }
    }
    if (!configured) {
        SDL_LogWarn(SDL_LOG_CATEGORY_APPLICATION,
                    "Expected mode = normal or mode = development in game.cfg. Using normal mode.");
    }
    return configured.value_or(RunMode::Normal);
}

} // namespace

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

bool Game::initialize(int windowWidth, int windowHeight, bool maximized, RunMode mode)
{
    const char* basePath = SDL_GetBasePath();
    if (mode == RunMode::FromConfig) {
        mode = basePath != nullptr ? readRunMode(std::string(basePath) + "game.cfg") : RunMode::Normal;
    }
    if (mode == RunMode::Development) {
        if (basePath != nullptr) {
            _logFile.open((std::string(basePath) + "logs").c_str());
        } else {
            BLOONS_LOG_ERROR("Cannot locate the game directory for development logs: %s", SDL_GetError());
        }
        _performance.begin(_logFile);
    } else {
        _logFile.limitConsoleToWarnings();
    }
    if (!_sdl.initialize("Bloons TD - ECS", windowWidth, windowHeight, maximized)) {
        // A missing texture is not fatal (the sprite is skipped); a failed window is.
        if (_sdl.renderer() == nullptr) {
            return false;
        }
        BLOONS_LOG_ERROR("Some assets are missing; continuing without them");
    }
    _performance.snapshot(_logFile, _sdl.renderer(), "graphics_ready");
    initializeGameWorldServices();
    createNewGame();
    createInstructionsDialog(InstructionsPage::HowToPlay);   // once per launch, not after a restart (D44)
    _performance.snapshot(_logFile, _sdl.renderer(), "game_ready");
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
    const bool profileFrame = _logFile.hasPerformanceFile();
    const auto simulationStart =
        profileFrame ? PerformanceSampler::Clock::now() : PerformanceSampler::Clock::time_point{};
    int simulationSteps = 0;
    _accumulatorSeconds += std::min(frameSeconds, MAX_FRAME_SECONDS);
    while (_accumulatorSeconds >= SIMULATION_STEP_SECONDS) {
        if (isSimulationRunning()) {
            runSimulationStep(SIMULATION_STEP_SECONDS);
            ++simulationSteps;
        }
        _accumulatorSeconds -= SIMULATION_STEP_SECONDS;
    }

    // Render phase: once per frame. Present (and any VSync wait) happens outside this measurement.
    const auto drawStart = profileFrame ? PerformanceSampler::Clock::now() : PerformanceSampler::Clock::time_point{};
    AnimationSystem::update(frameSeconds);
    RenderSystem::update(_sdl);
    HudSystem::update(_sdl);
    PhysicsDebugSystem::update(_sdl);   // on top of everything, when turned on with F1
    if (profileFrame) {
        _performance.recordFrame(_logFile, _sdl.renderer(), drawStart - simulationStart,
                                 PerformanceSampler::Clock::now() - drawStart, simulationSteps, keepRunning);
    }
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
