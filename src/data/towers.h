// Towers and projectiles (docs/game-design.md §4). Each of the 8 towers is a row of TOWERS;
// there is no "tier" concept in code (D11). Towers have no upgrades, so every tower reads its
// range, cooldown and projectile from this table instead of storing copies.
#pragma once

#include "data/sprites.h"

#include <cstddef>
#include <cstdint>
#include <iterator>

namespace bloons {

enum class Terrain : std::uint8_t { Land, Water };

enum class ProjectileKind : std::uint8_t { Dart, Bomb, Count };

struct ProjectileDefinition {
    float speedPixelsPerSecond;
    float lifetimeSeconds;      // an unspent projectile disappears after this time
    float radiusPixels;         // sensor radius used for hits
    float splashRadiusPixels;   // 0 = pops only the bloon it touches; >0 = pops every bloon in the radius
    TextureId texture;
    float spriteWidth;
    float spriteHeight;
};

constexpr ProjectileDefinition PROJECTILES[] = {
    /* Dart */ {1050.0f, 0.5f, 9.0f, 0.0f, TextureId::Dart, 24.0f, 72.0f},
    /* Bomb */ {675.0f, 0.6f, 15.0f, 105.0f, TextureId::Bomb, 48.0f, 48.0f},
};
static_assert(std::size(PROJECTILES) == static_cast<std::size_t>(ProjectileKind::Count), "one row per ProjectileKind");

constexpr const ProjectileDefinition& projectileDefinition(ProjectileKind kind)
{
    return PROJECTILES[static_cast<int>(kind)];
}

enum class TowerKind : std::uint8_t {
    DartMonkey,
    DartMonkeyFast,
    BombCannon,
    BombCannonFast,
    MonkeyBoat,
    MonkeyBoatFast,
    CannonBoat,
    CannonBoatFast,
    Count
};

struct TowerDefinition {
    Terrain terrain;
    int price;
    float rangePixels;
    float cooldownSeconds;   // time between shots
    ProjectileKind projectile;
    TextureId texture;
};

// The fast version of a tower fires 2x as often. A fast monkey costs 3x; a fast cannon costs 2.25x (D46).
constexpr TowerDefinition TOWERS[] = {
    /* DartMonkey     */ {Terrain::Land, 200, 255.0f, 0.80f, ProjectileKind::Dart, TextureId::TowerDartMonkey},
    /* DartMonkeyFast */ {Terrain::Land, 600, 255.0f, 0.40f, ProjectileKind::Dart, TextureId::TowerDartMonkeyFast},
    /* BombCannon     */ {Terrain::Land, 400, 180.0f, 1.40f, ProjectileKind::Bomb, TextureId::TowerBombCannon},
    /* BombCannonFast */ {Terrain::Land, 900,  180.0f, 0.70f, ProjectileKind::Bomb, TextureId::TowerBombCannonFast},
    /* MonkeyBoat     */ {Terrain::Water, 200, 255.0f, 0.80f, ProjectileKind::Dart, TextureId::TowerMonkeyBoat},
    /* MonkeyBoatFast */ {Terrain::Water, 600, 255.0f, 0.40f, ProjectileKind::Dart, TextureId::TowerMonkeyBoatFast},
    /* CannonBoat     */ {Terrain::Water, 400, 180.0f, 1.40f, ProjectileKind::Bomb, TextureId::TowerCannonBoat},
    /* CannonBoatFast */ {Terrain::Water, 900,  180.0f, 0.70f, ProjectileKind::Bomb, TextureId::TowerCannonBoatFast},
};
static_assert(std::size(TOWERS) == static_cast<std::size_t>(TowerKind::Count), "one row per TowerKind");

constexpr const TowerDefinition& towerDefinition(TowerKind kind) { return TOWERS[static_cast<int>(kind)]; }

constexpr float TOWER_FOOTPRINT_RADIUS = 40.0f;   // placement and overlap radius of every tower
constexpr float TOWER_SPRITE_SIZE = 112.0f;

} // namespace bloons
