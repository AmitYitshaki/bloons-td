// Samples the OS and ECS only when a performance row is due (docs/decisions.md D54).
#include "core/performance_sampler.h"

#include "core/ecs.h"
#include "core/log.h"
#include "data/rounds.h"

#include <SDL3/SDL_render.h>

#if defined(_WIN32)
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <psapi.h>
#elif defined(__linux__)
#include <sys/resource.h>
#include <unistd.h>
#endif

#include <algorithm>
#include <cinttypes>
#include <cstdio>

namespace bloons {
namespace {

constexpr int FRAMES_PER_SAMPLE = 300;

struct ProcessMemory {
    std::int64_t residentBytes = -1;
    std::int64_t privateBytes = -1;
    std::int64_t peakResidentBytes = -1;
};

ProcessMemory sampleProcessMemory()
{
    ProcessMemory memory;
#if defined(_WIN32)
    PROCESS_MEMORY_COUNTERS_EX counters{};
    counters.cb = sizeof(counters);
    if (GetProcessMemoryInfo(GetCurrentProcess(), reinterpret_cast<PROCESS_MEMORY_COUNTERS*>(&counters),
                             sizeof(counters))) {
        memory.residentBytes = static_cast<std::int64_t>(counters.WorkingSetSize);
        memory.privateBytes = static_cast<std::int64_t>(counters.PrivateUsage);
        memory.peakResidentBytes = static_cast<std::int64_t>(counters.PeakWorkingSetSize);
    }
#elif defined(__linux__)
    if (std::FILE* statm = std::fopen("/proc/self/statm", "r")) {
        long long totalPages = 0;
        long long residentPages = 0;
        const long pageSize = sysconf(_SC_PAGESIZE);
        if (std::fscanf(statm, "%lld %lld", &totalPages, &residentPages) == 2 && pageSize > 0) {
            memory.residentBytes = static_cast<std::int64_t>(residentPages) * pageSize;
        }
        std::fclose(statm);
    }
    rusage usage{};
    if (getrusage(RUSAGE_SELF, &usage) == 0) {
        memory.peakResidentBytes = static_cast<std::int64_t>(usage.ru_maxrss) * 1024;
    }
#endif
    return memory;
}

const char* phaseName(Phase phase)
{
    switch (phase) {
    case Phase::Preparing: return "preparing";
    case Phase::Active: return "active";
    case Phase::Won: return "won";
    case Phase::Lost: return "lost";
    }
    return "unknown";
}

std::int64_t microseconds(PerformanceSampler::Clock::duration duration)
{
    return std::chrono::duration_cast<std::chrono::microseconds>(duration).count();
}

} // namespace

void PerformanceSampler::begin(LogFile& log)
{
    _startedAt = Clock::now();
    log.writePerformanceLine("event,elapsed_ms,frame,round,phase,renderer,frames_sampled,simulation_steps,"
                             "simulation_step_avg_us,simulation_frame_max_us,draw_avg_us,draw_max_us,"
                             "resident_bytes,private_bytes,peak_resident_bytes,entities,bloons,towers,projectiles");
    snapshot(log, nullptr, "before_graphics");
}

PerformanceSampler::State PerformanceSampler::currentState()
{
    static const bagel::Mask levelMask = maskOf<RoundState>();
    const auto level = findFirstEntity(levelMask);
    if (!level) {
        return {};
    }
    const auto& round = component<RoundState>(*level);
    return {level->id, std::min(round.round + 1, ROUND_COUNT), round.phase};
}

void PerformanceSampler::snapshot(LogFile& log, SDL_Renderer* renderer, const char* event)
{
    if (log.hasPerformanceFile()) {
        writeSample(log, renderer, event, currentState());
    }
}

void PerformanceSampler::recordFrame(LogFile& log, SDL_Renderer* renderer, Clock::duration simulationDuration,
                                     Clock::duration renderDuration, int simulationSteps, bool keepRunning)
{
    if (!log.hasPerformanceFile()) {
        return;
    }
    ++_totalFrames;
    ++_intervalFrames;
    _intervalSteps += simulationSteps;
    if (simulationSteps > 0) {
        _simulationTime += simulationDuration;
        _maxSimulationFrameTime = std::max(_maxSimulationFrameTime, simulationDuration);
    }
    _renderTime += renderDuration;
    _maxRenderTime = std::max(_maxRenderTime, renderDuration);

    const State state = currentState();
    const char* event = nullptr;
    if (!keepRunning) {
        event = "quit";
    } else if (state.levelId != _lastState.levelId) {
        event = "restart";
    } else if (state.phase != _lastState.phase) {
        switch (state.phase) {
        case Phase::Preparing: event = "round_end"; break;
        case Phase::Active: event = "round_start"; break;
        case Phase::Won: event = "won"; break;
        case Phase::Lost: event = "lost"; break;
        }
    } else if (_intervalFrames >= FRAMES_PER_SAMPLE) {
        event = "periodic";
    }
    if (event != nullptr) {
        writeSample(log, renderer, event, state);
    }
}

void PerformanceSampler::writeSample(LogFile& log, SDL_Renderer* renderer, const char* event, State state)
{
    const ProcessMemory memory = sampleProcessMemory();
    const auto elapsed = std::chrono::duration_cast<std::chrono::milliseconds>(Clock::now() - _startedAt);
    const char* rendererName = renderer != nullptr ? SDL_GetRendererName(renderer) : nullptr;
    static const bagel::Mask bloonMask = maskOf<Bloon>();
    static const bagel::Mask towerMask = maskOf<Tower>();
    static const bagel::Mask projectileMask = maskOf<Projectile>();
    int entities = 0;
    int bloons = 0;
    int towers = 0;
    int projectiles = 0;
    const int issued = issuedEntityCount();
    for (int id = 0; id < issued; ++id) {
        const bagel::Mask mask = bagel::World::mask(bagel::Entity{static_cast<bagel::EntityId>(id)});
        entities += mask.ctz() != -1;
        bloons += mask.test(bloonMask);
        towers += mask.test(towerMask);
        projectiles += mask.test(projectileMask);
    }

    char row[384];
    const int characters = std::snprintf(
        row, sizeof(row), "%s,%" PRId64 ",%" PRIu64 ",%d,%s,%s,%d,%d,%" PRId64 ",%" PRId64 ",%" PRId64
        ",%" PRId64 ",%" PRId64 ",%" PRId64 ",%" PRId64 ",%d,%d,%d,%d",
        event, static_cast<std::int64_t>(elapsed.count()), _totalFrames, state.round,
        state.levelId >= 0 ? phaseName(state.phase) : "none", rendererName != nullptr ? rendererName : "none",
        _intervalFrames, _intervalSteps, microseconds(_simulationTime) / std::max(1, _intervalSteps),
        microseconds(_maxSimulationFrameTime), microseconds(_renderTime) / std::max(1, _intervalFrames),
        microseconds(_maxRenderTime), memory.residentBytes, memory.privateBytes, memory.peakResidentBytes,
        entities, bloons, towers, projectiles);
    if (characters > 0 && static_cast<std::size_t>(characters) < sizeof(row)) {
        log.writePerformanceLine(row);
    }
    _lastState = state;
    _intervalFrames = 0;
    _intervalSteps = 0;
    _simulationTime = {};
    _maxSimulationFrameTime = {};
    _renderTime = {};
    _maxRenderTime = {};
}

} // namespace bloons
