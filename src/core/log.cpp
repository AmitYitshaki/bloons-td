#include "core/log.h"

#include <SDL3/SDL_filesystem.h>
#include <SDL3/SDL_iostream.h>

#include <string>

namespace bloons {

LogFile::~LogFile()
{
    if (_file != nullptr) {
        SDL_SetLogOutputFunction(SDL_GetDefaultLogOutputFunction(), nullptr);
        SDL_CloseIO(_file);
    }
}

bool LogFile::open(const char* folder)
{
    SDL_CreateDirectory(folder);
    const std::string path = std::string(folder) + "/game.log";
    // SDL_IOFromFile takes a UTF-8 path; std::fopen on Windows would misread a non-ASCII
    // folder (docs/decisions.md D37).
    _file = SDL_IOFromFile(path.c_str(), "w");
    if (_file == nullptr) {
        return false;
    }
    SDL_SetLogOutputFunction(&LogFile::writeMessage, this);
    return true;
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
