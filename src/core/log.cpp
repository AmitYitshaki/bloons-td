#include "core/log.h"

#include <SDL3/SDL_filesystem.h>
#include <SDL3/SDL_iostream.h>

#include <cstring>
#include <string>

namespace bloons {

LogFile::~LogFile()
{
    if (_file != nullptr) {
        SDL_SetLogOutputFunction(SDL_GetDefaultLogOutputFunction(), nullptr);
        SDL_CloseIO(_file);
    }
    if (_performanceFile != nullptr) {
        SDL_CloseIO(_performanceFile);
    }
    if (_previousConsolePriority) {
        SDL_SetLogPriority(SDL_LOG_CATEGORY_APPLICATION, *_previousConsolePriority);
    }
}

void LogFile::limitConsoleToWarnings()
{
    _previousConsolePriority = SDL_GetLogPriority(SDL_LOG_CATEGORY_APPLICATION);
    SDL_SetLogPriority(SDL_LOG_CATEGORY_APPLICATION, SDL_LOG_PRIORITY_WARN);
}

bool LogFile::open(const char* folder)
{
    if (!SDL_CreateDirectory(folder)) {
        BLOONS_LOG_ERROR("Cannot create log directory: %s", SDL_GetError());
        return false;
    }
    const std::string prefix = std::string(folder) + "/";
    // SDL_IOFromFile takes a UTF-8 path; std::fopen on Windows would misread a non-ASCII
    // folder (docs/decisions.md D37).
    _file = SDL_IOFromFile((prefix + "game.log").c_str(), "w");
    if (_file != nullptr) {
        SDL_SetLogOutputFunction(&LogFile::writeMessage, this);
    } else {
        BLOONS_LOG_ERROR("Cannot open game.log: %s", SDL_GetError());
    }
    _performanceFile = SDL_IOFromFile((prefix + "performance.csv").c_str(), "wb");
    if (_performanceFile == nullptr) {
        BLOONS_LOG_ERROR("Cannot open performance.csv: %s", SDL_GetError());
    }
    return _file != nullptr;
}

void LogFile::writePerformanceLine(const char* line)
{
    if (_performanceFile == nullptr) {
        return;
    }
    if (SDL_IOprintf(_performanceFile, "%s\n", line) != std::strlen(line) + 1 ||
        !SDL_FlushIO(_performanceFile)) {
        BLOONS_LOG_ERROR("Cannot write performance.csv: %s", SDL_GetError());
        SDL_CloseIO(_performanceFile);
        _performanceFile = nullptr;
    }
}

void LogFile::writeMessage(void* userData, int category, SDL_LogPriority priority, const char* message)
{
    auto* self = static_cast<LogFile*>(userData);
    SDL_GetDefaultLogOutputFunction()(nullptr, category, priority, message);
    if (self->_file != nullptr) {
        SDL_IOprintf(self->_file, "%s\n", message);
        SDL_FlushIO(self->_file);
    }
}

} // namespace bloons
