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
    RoundState, Spawner, PhysicsWorld, StartRoundRequest, RestartRequest,
    // ui
    Button, Preview>;

static_assert(AllComponents::count == 25, "component count changed: update docs/architecture.md §4");
static_assert(AllComponents::count <= bagel::MaxComponents, "the engine supports at most MaxComponents types");
static_assert(AllComponents::allTriviallyCopyable,
              "components must be trivially copyable: the engine stores them with malloc/realloc");

// Largest number of entities alive at the same time. Peak use in round 10 is a few hundred;
// see warmUpComponentStorage() for why this limit exists.
constexpr int ENTITY_CAPACITY = 1600;

// Grows every component store to ENTITY_CAPACITY before the game starts.
//
// bagel::DynamicBag::ensure doubles its capacity at most once per call, so the first time a
// component is added to an entity whose id is at least twice the store's capacity, the write
// lands past the end of the array. Ids grow with the number of live entities, and a store that
// is used rarely (for example Transaction-like events) can be touched for the first time at a
// high id. Adding every component at ids 199, 399, 799 and 1599 grows each store one doubling
// at a time. The engine is not modified (D04); see docs/decisions.md D27.
//
// Must run once, on an empty world, before any other entity is created. Calls
// registerSparseDeleters() first.
void warmUpComponentStorage();

// Registers the delete function of every Sparse component with bagel::World.
//
// The engine means to do this automatically: each SparseStore<T> has a static member
// `RegisterHelper<T> _reg{del}` whose constructor calls World::registerDeleter<T>. But a static
// data member of a class template is only instantiated when something uses it, and nothing
// uses `_reg`, so the registration never happens (verified on GCC 13, Linux and MinGW). Without
// it, World::destroyEntity clears the mask bits of Sparse components but leaves their entries
// in the store. This function registers the same functions through the engine's public API, at
// run time, when ComponentInfo<T>::Index is already assigned. The engine is not modified (D04);
// see docs/decisions.md D32.
void registerSparseDeleters();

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
// Tagged (no data)
template <> struct StoreType<bloons::DestroyRequest> { using Type = TaggedStore<bloons::DestroyRequest>; };
template <> struct StoreType<bloons::Popped> { using Type = TaggedStore<bloons::Popped>; };
template <> struct StoreType<bloons::ReachedExit> { using Type = TaggedStore<bloons::ReachedExit>; };
template <> struct StoreType<bloons::StartRoundRequest> { using Type = TaggedStore<bloons::StartRoundRequest>; };
template <> struct StoreType<bloons::RestartRequest> { using Type = TaggedStore<bloons::RestartRequest>; };
} // namespace bagel
