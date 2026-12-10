// Owner of the SDL resources: library initialization, the window, the renderer and every
// texture of data/sprites.h. RAII: everything is released in reverse order of creation when the
// object is destroyed. Game owns the single instance and passes it to the systems that draw or
// read input, so there is no global renderer.
#pragma once

#include "data/sprites.h"

#include <SDL3/SDL.h>

#include <array>

namespace bloons {

class SdlContext {
public:
    SdlContext() = default;
    ~SdlContext();
    SdlContext(const SdlContext&) = delete;
    SdlContext& operator=(const SdlContext&) = delete;

    // Initializes SDL video, creates the window and renderer with the logical 1920x1080
    // presentation (D25) and loads all textures. `windowWidth` x `windowHeight` is the initial
    // window size in screen coordinates; the window is resizable and letterboxed.
    bool initialize(const char* title, int windowWidth, int windowHeight, bool maximized);

    SDL_Window* window() const { return _window; }
    SDL_Renderer* renderer() const { return _renderer; }
    SDL_Texture* texture(TextureId id) const { return _textures[static_cast<int>(id)]; }

    // Folder of the executable, where the assets folder is copied by the build.
    const char* basePath() const;

    // Saves what has been drawn so far in this frame (before present()) as a BMP file.
    bool saveScreenshot(const char* path) const;

    void present() const { SDL_RenderPresent(_renderer); }

private:
    bool loadTextures();

    bool _sdlInitialized = false;
    SDL_Window* _window = nullptr;
    SDL_Renderer* _renderer = nullptr;
    std::array<SDL_Texture*, static_cast<int>(TextureId::Count)> _textures{};
};

} // namespace bloons
