#include "core/sdl_context.h"

#include "core/log.h"
#include "data/ui.h"

#include <SDL3_image/SDL_image.h>

#include <string>

namespace bloons {

SdlContext::~SdlContext()
{
    for (SDL_Texture*& texture : _textures) {
        if (texture != nullptr) {
            SDL_DestroyTexture(texture);
            texture = nullptr;
        }
    }
    if (_renderer != nullptr) {
        SDL_DestroyRenderer(_renderer);
    }
    if (_window != nullptr) {
        SDL_DestroyWindow(_window);
    }
    if (_sdlInitialized) {
        SDL_Quit();
    }
}

bool SdlContext::initialize(const char* title, int windowWidth, int windowHeight, bool maximized)
{
    if (!SDL_Init(SDL_INIT_VIDEO)) {
        BLOONS_LOG_ERROR("SDL_Init failed: %s", SDL_GetError());
        return false;
    }
    _sdlInitialized = true;

    SDL_WindowFlags flags = SDL_WINDOW_RESIZABLE;
    if (maximized) {
        flags |= SDL_WINDOW_MAXIMIZED;
    }
    if (!SDL_CreateWindowAndRenderer(title, windowWidth, windowHeight, flags, &_window, &_renderer)) {
        BLOONS_LOG_ERROR("SDL_CreateWindowAndRenderer failed: %s", SDL_GetError());
        return false;
    }

    // The game always draws in 1920x1080; SDL scales that to the window and adds black bars when
    // the aspect ratio differs (D25). Mouse events are converted back by InputSystem.
    if (!SDL_SetRenderLogicalPresentation(_renderer, LOGICAL_WIDTH, LOGICAL_HEIGHT,
                                          SDL_LOGICAL_PRESENTATION_LETTERBOX)) {
        BLOONS_LOG_ERROR("SDL_SetRenderLogicalPresentation failed: %s", SDL_GetError());
        return false;
    }
    if (!SDL_SetRenderVSync(_renderer, 1)) {
        BLOONS_LOG_INFO("VSync not available: %s", SDL_GetError());
    }
    return loadTextures();
}

const char* SdlContext::basePath() const
{
    const char* path = SDL_GetBasePath();
    return path != nullptr ? path : "";
}

bool SdlContext::loadTextures()
{
    const std::string assetsFolder = std::string(basePath()) + "assets/";
    bool allLoaded = true;
    for (int index = 0; index < static_cast<int>(TextureId::Count); ++index) {
        const TextureDefinition& definition = TEXTURES[index];
        const std::string path = assetsFolder + definition.file;
        SDL_Texture* texture = IMG_LoadTexture(_renderer, path.c_str());
        if (texture == nullptr) {
            // Keep going so every missing file is reported at once; RenderSystem skips
            // sprites whose texture is missing.
            BLOONS_LOG_ERROR("Cannot load %s: %s", path.c_str(), SDL_GetError());
            allLoaded = false;
            continue;
        }
        SDL_SetTextureScaleMode(texture, SDL_SCALEMODE_LINEAR);
        _textures[index] = texture;
    }
    return allLoaded;
}

bool SdlContext::saveScreenshot(const char* path) const
{
    SDL_Surface* surface = SDL_RenderReadPixels(_renderer, nullptr);
    if (surface == nullptr) {
        BLOONS_LOG_ERROR("SDL_RenderReadPixels failed: %s", SDL_GetError());
        return false;
    }
    const bool saved = SDL_SaveBMP(surface, path);
    SDL_DestroySurface(surface);
    return saved;
}

} // namespace bloons
