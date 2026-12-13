// The single entry point to all components. Systems and entity factories include THIS header,
// never an individual component file: the storage choice below (bagel::StoreType) must be
// visible wherever a component type is used, or different translation units would disagree on
// where the component is stored.
//
// Storage rule (D20): Dense for components of numerous entities (bloons, projectiles, effects),
// Sparse for the rest, Tagged for components without data.
#pragma once

#include "components/bloon.h"
#include "components/common.h"
#include "components/level.h"
#include "components/physics.h"
#include "components/player.h"
#include "components/projectile.h"
#include "components/tower.h"
#include "components/ui.h"

#include <bagel.h>

#include <type_traits>

namespace bloons {

template <class... Components>
struct ComponentList {
    static constexpr int count = sizeof...(Components);
    static constexpr bool allTriviallyCopyable = (std::is_trivially_copyable_v<Components> && ...);
};

using AllComponents = ComponentList<
    // common
    Position, Sprite, Animation, Lifetime, DestroyRequest,
    // physics
    Body,
    // bloon
    Bloon, PathFollower, Popped, ReachedExit,
    // tower
    Tower, Cooldown, Target,
    // projectile
    Projectile,
    // player and cursor
    Wallet, Lives, BuildMode, Pointer,
    // level
    RoundState, Spawner, PhysicsWorld, StartRoundRequest, RestartRequest, PhysicsDebugView,
    // ui
    Button, Preview, ShopCard, DialogElement>;

static_assert(AllComponents::count == 28, "component count changed: update docs/architecture.md §4");
static_assert(AllComponents::count <= bagel::MaxComponents, "the engine supports at most MaxComponents types");
static_assert(AllComponents::allTriviallyCopyable,
              "components must be trivially copyable: the engine stores them with malloc/realloc");

} // namespace bloons

// Storage selection: the engine picks a component's store through bagel::StoreType<T>.
namespace bagel {
// Dense
template <> struct StoreType<bloons::Position> { using Type = DenseStore<bloons::Position>; };
template <> struct StoreType<bloons::Sprite> { using Type = DenseStore<bloons::Sprite>; };
template <> struct StoreType<bloons::Animation> { using Type = DenseStore<bloons::Animation>; };
template <> struct StoreType<bloons::Lifetime> { using Type = DenseStore<bloons::Lifetime>; };
template <> struct StoreType<bloons::Body> { using Type = DenseStore<bloons::Body>; };
template <> struct StoreType<bloons::Bloon> { using Type = DenseStore<bloons::Bloon>; };
template <> struct StoreType<bloons::PathFollower> { using Type = DenseStore<bloons::PathFollower>; };
template <> struct StoreType<bloons::Projectile> { using Type = DenseStore<bloons::Projectile>; };
// Sparse
template <> struct StoreType<bloons::Tower> { using Type = SparseStore<bloons::Tower>; };
template <> struct StoreType<bloons::Cooldown> { using Type = SparseStore<bloons::Cooldown>; };
template <> struct StoreType<bloons::Target> { using Type = SparseStore<bloons::Target>; };
template <> struct StoreType<bloons::Wallet> { using Type = SparseStore<bloons::Wallet>; };
template <> struct StoreType<bloons::Lives> { using Type = SparseStore<bloons::Lives>; };
template <> struct StoreType<bloons::BuildMode> { using Type = SparseStore<bloons::BuildMode>; };
template <> struct StoreType<bloons::Pointer> { using Type = SparseStore<bloons::Pointer>; };
template <> struct StoreType<bloons::RoundState> { using Type = SparseStore<bloons::RoundState>; };
template <> struct StoreType<bloons::Spawner> { using Type = SparseStore<bloons::Spawner>; };
template <> struct StoreType<bloons::PhysicsWorld> { using Type = SparseStore<bloons::PhysicsWorld>; };
template <> struct StoreType<bloons::Button> { using Type = SparseStore<bloons::Button>; };
template <> struct StoreType<bloons::Preview> { using Type = SparseStore<bloons::Preview>; };
template <> struct StoreType<bloons::ShopCard> { using Type = SparseStore<bloons::ShopCard>; };
// Tagged (no data)
template <> struct StoreType<bloons::DestroyRequest> { using Type = TaggedStore<bloons::DestroyRequest>; };
template <> struct StoreType<bloons::Popped> { using Type = TaggedStore<bloons::Popped>; };
template <> struct StoreType<bloons::ReachedExit> { using Type = TaggedStore<bloons::ReachedExit>; };
template <> struct StoreType<bloons::StartRoundRequest> { using Type = TaggedStore<bloons::StartRoundRequest>; };
template <> struct StoreType<bloons::RestartRequest> { using Type = TaggedStore<bloons::RestartRequest>; };
template <> struct StoreType<bloons::DialogElement> { using Type = TaggedStore<bloons::DialogElement>; };
template <> struct StoreType<bloons::PhysicsDebugView> { using Type = TaggedStore<bloons::PhysicsDebugView>; };
} // namespace bagel
