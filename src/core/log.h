// Logging macros over SDL_Log. Messages go to the console and, once Game has started, also to
// logs/game.log next to the executable (see LogFile). Debug messages compile to nothing in
// Release builds, so they cost nothing inside hot loops there; still, do not log per entity per
// step (docs/conventions.md §7).
#pragma once

#include <SDL3/SDL_iostream.h>
#include <SDL3/SDL_log.h>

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

    // Opens `<folder>/game.log` (creating the folder) and routes SDL logging through this object.
    bool open(const char* folder);

private:
    static void writeMessage(void* userData, int category, SDL_LogPriority priority, const char* message);

    SDL_IOStream* _file = nullptr;
};

} // namespace bloons
