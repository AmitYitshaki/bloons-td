// PhysicsDebugSystem (docs/architecture.md §5.2 #21).
#pragma once

namespace bloons {

class SdlContext;

// Developer view of the physics: when on, draws every Box2D shape over the game exactly as Box2D
// sees it, each in the color of its category (PhysicsDebugColor): path band, water, forests,
// tower footprints, bloons and projectiles. F1 turns it on and off. Used to check that the drawn
// map matches the shapes built from data/map.h, and to see why a spot rejects a tower (D40).
// The shapes come from b2World_Draw; this system only supplies the SDL drawing callbacks.
//   Entities: Cursor (Pointer), Level (PhysicsWorld, PhysicsDebugView)
//   Reads:    Pointer (debugTogglePressed); every shape of the level's world
//   Writes:   PhysicsDebugView (tag) on the Level
struct PhysicsDebugSystem {
    static void update(const SdlContext& sdl);
};

} // namespace bloons
