// Logging macros over SDL_Log. Normal mode shows warnings and errors on the console.
// Development mode also records logs next to the executable. Debug messages compile to nothing in
// Release builds, so they cost nothing inside hot loops there; still, do not log per entity per
// step (docs/conventions.md §7).
#pragma once

#include <SDL3/SDL_iostream.h>
#include <SDL3/SDL_log.h>

#include <optional>

#define BLOONS_LOG_INFO(...) SDL_LogInfo(SDL_LOG_CATEGORY_APPLICATION, __VA_ARGS__)
#define BLOONS_LOG_ERROR(...) SDL_LogError(SDL_LOG_CATEGORY_APPLICATION, __VA_ARGS__)
#ifdef NDEBUG
#define BLOONS_LOG_DEBUG(...) ((void)0)
#else
#define BLOONS_LOG_DEBUG(...) SDL_LogDebug(SDL_LOG_CATEGORY_APPLICATION, __VA_ARGS__)
#endif

namespace bloons {

// Copies every SDL log message to a file while still printing it to the console. The file is
// owned by this object (RAII) and passed to SDL as callback user data, so logging needs no
// global variable.
class LogFile {
public:
    LogFile() = default;
    ~LogFile();
    LogFile(const LogFile&) = delete;
    LogFile& operator=(const LogFile&) = delete;

    // Keep application warnings and errors on the console during normal play.
    void limitConsoleToWarnings();
    // Opens game.log and performance.csv next to each other and routes SDL logging here.
    bool open(const char* folder);
    bool hasPerformanceFile() const { return _performanceFile != nullptr; }
    void writePerformanceLine(const char* line);

private:
    static void writeMessage(void* userData, int category, SDL_LogPriority priority, const char* message);

    SDL_IOStream* _file = nullptr;
    SDL_IOStream* _performanceFile = nullptr;
    std::optional<SDL_LogPriority> _previousConsolePriority;
};

} // namespace bloons
