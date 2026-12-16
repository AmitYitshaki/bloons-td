// Bloon layers (docs/game-design.md §3): one row per layer. A bloon is a single layer; popping
// it destroys the bloon and creates `childCount` bloons of the `child` layer (D07, D08).
#pragma once

#include "data/sprites.h"

#include <array>
#include <cstddef>
#include <cstdint>
#include <iterator>

namespace bloons {

enum class LayerKind : std::uint8_t { Red, Blue, Yellow, Black, White, Count };

struct LayerDefinition {
    LayerKind child;              // layer of the children; meaningful only when childCount > 0
    int childCount;               // 0 = the bloon is gone, 1 = peels, >1 = splits
    float speedPixelsPerSecond;   // deeper layers are faster (D13)
    float radiusPixels;           // collision radius; the sprite is drawn slightly larger
    std::uint32_t tintRgba;       // color applied to the white bloon sprite
};

constexpr LayerDefinition LAYERS[] = {
    /* Red    */ {LayerKind::Count, 0, 240.0f, 27.0f, 0xE53935FF},
    /* Blue   */ {LayerKind::Red, 1, 195.0f, 27.0f, 0x1E88E5FF},
    /* Yellow */ {LayerKind::Blue, 2, 150.0f, 27.0f, 0xFDD835FF},
    /* Black  */ {LayerKind::Yellow, 4, 105.0f, 30.0f, 0x303030FF},
    /* White  */ {LayerKind::Black, 4, 80.0f, 33.0f, 0xF5F5F5FF},
};
static_assert(std::size(LAYERS) == static_cast<std::size_t>(LayerKind::Count), "one row per LayerKind");

constexpr const LayerDefinition& layerDefinition(LayerKind layer) { return LAYERS[static_cast<int>(layer)]; }

// Lives lost when a bloon of this layer escapes: the layer itself plus every layer inside it.
// The same number is the money a fully popped bloon is worth and the count of bloon entities
// it creates during its life. The recursion runs only at compile time, to fill LEAK_COSTS (D49).
constexpr int computeLeakCost(LayerKind layer)
{
    const LayerDefinition& definition = layerDefinition(layer);
    return definition.childCount == 0 ? 1 : 1 + definition.childCount * computeLeakCost(definition.child);
}

constexpr std::array<int, std::size(LAYERS)> computeLeakCosts()
{
    std::array<int, std::size(LAYERS)> costs{};
    for (std::size_t layer = 0; layer < costs.size(); ++layer) {
        costs[layer] = computeLeakCost(static_cast<LayerKind>(layer));
    }
    return costs;
}

// One row per LayerKind, computed by the compiler.
constexpr std::array<int, std::size(LAYERS)> LEAK_COSTS = computeLeakCosts();

constexpr int leakCost(LayerKind layer) { return LEAK_COSTS[static_cast<int>(layer)]; }

static_assert(leakCost(LayerKind::Red) == 1);
static_assert(leakCost(LayerKind::Blue) == 2);
static_assert(leakCost(LayerKind::Yellow) == 5);
static_assert(leakCost(LayerKind::Black) == 21);
static_assert(leakCost(LayerKind::White) == 85);

constexpr int POP_REWARD = 1;                    // money per popped layer
constexpr float CHILD_SPACING_PIXELS = 18.0f;    // path distance between split children
constexpr float BLOON_SPRITE_SCALE = 2.3f;       // sprite size = radius * scale (art has a knot)

} // namespace bloons
