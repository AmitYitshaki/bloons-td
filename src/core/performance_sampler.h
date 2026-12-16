// Samples process memory and summarizes frame timings for logs/performance.csv (D54).
#pragma once

#include <chrono>
#include <cstdint>

struct SDL_Renderer;

namespace bloons {

class LogFile;
enum class Phase : std::uint8_t;

// Game-owned diagnostics. Tracks the current reporting interval without storing per-frame samples.
class PerformanceSampler {
public:
    using Clock = std::chrono::steady_clock;

    void begin(LogFile& log);
    void snapshot(LogFile& log, SDL_Renderer* renderer, const char* event);
    void recordFrame(LogFile& log, SDL_Renderer* renderer, Clock::duration simulationDuration,
                     Clock::duration renderDuration, int simulationSteps, bool keepRunning);

private:
    struct State {
        int levelId = -1;
        int round = 0;
        Phase phase{};
    };

    static State currentState();
    void writeSample(LogFile& log, SDL_Renderer* renderer, const char* event, State state);

    Clock::time_point _startedAt{};
    State _lastState{};
    std::uint64_t _totalFrames = 0;
    int _intervalFrames = 0;
    int _intervalSteps = 0;
    Clock::duration _simulationTime{};
    Clock::duration _maxSimulationFrameTime{};
    Clock::duration _renderTime{};
    Clock::duration _maxRenderTime{};
};

} // namespace bloons
