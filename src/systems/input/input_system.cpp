#include "systems/input/input_system.h"

#include "core/ecs.h"
#include "core/sdl_context.h"

namespace bloons {

bool InputSystem::update(const SdlContext& sdl)
{
    static const bagel::Mask cursorMask = maskOf<Position, Pointer>();
    const std::optional<bagel::Entity> cursor = findFirstEntity(cursorMask);

    Pointer pointer;
    if (cursor) {
        pointer = component<Pointer>(*cursor);
    }
    // "Pressed" flags describe this frame only.
    pointer.leftPressed = false;
    pointer.rightPressed = false;
    pointer.cancelPressed = false;
    pointer.debugTogglePressed = false;

    bool keepRunning = true;
    SDL_Event event;
    while (SDL_PollEvent(&event)) {
        // Window coordinates -> logical 1920x1080 coordinates (letterboxing and scaling, D25).
        SDL_ConvertEventToRenderCoordinates(sdl.renderer(), &event);
        switch (event.type) {
        case SDL_EVENT_QUIT:
            keepRunning = false;
            break;
        case SDL_EVENT_MOUSE_MOTION:
            pointer.x = event.motion.x;
            pointer.y = event.motion.y;
            break;
        case SDL_EVENT_MOUSE_BUTTON_DOWN:
            pointer.x = event.button.x;
            pointer.y = event.button.y;
            if (event.button.button == SDL_BUTTON_LEFT) {
                pointer.leftPressed = true;
            } else if (event.button.button == SDL_BUTTON_RIGHT) {
                pointer.rightPressed = true;
            }
            break;
        case SDL_EVENT_KEY_DOWN:
            if (event.key.key == SDLK_ESCAPE) {
                pointer.cancelPressed = true;
            } else if (event.key.key == SDLK_F1 && !event.key.repeat) {   // held key: toggle once
                pointer.debugTogglePressed = true;
            }
            break;
        default:
            break;
        }
    }

    if (cursor) {
        component<Pointer>(*cursor) = pointer;
        component<Position>(*cursor) = Position{pointer.x, pointer.y};
    }
    return keepRunning;
}

} // namespace bloons
