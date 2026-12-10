// Storage warm-up for the engine's component stores; see warmUpComponentStorage().
#include "components/components.h"

#include <cassert>
#include <type_traits>

namespace bloons {
namespace {

// Adds a default-constructed T at ids 2*capacity-1 for capacity = 100, 200, 400, 800, so each
// ensure() call needs exactly one doubling (the engine's stores start with capacity 100).
template <class T>
void growStore()
{
    constexpr int initialEngineCapacity = 100;
    for (int capacity = initialEngineCapacity; capacity < ENTITY_CAPACITY; capacity *= 2) {
        const int id = (2 * capacity - 1 < ENTITY_CAPACITY) ? 2 * capacity - 1 : ENTITY_CAPACITY - 1;
        bagel::World::addComponent<T>(bagel::Entity{static_cast<bagel::EntityId>(id)}, T{});
    }
}

template <class... Components>
void growAllStores(ComponentList<Components...>)
{
    (growStore<Components>(), ...);
}

// Registers SparseStore<T>::del as T's deleter, for every Sparse component. See
// registerSparseDeleters() in components.h.
template <class T>
void registerDeleterIfSparse()
{
    if constexpr (std::is_same_v<typename bagel::StoreType<T>::Type, bagel::SparseStore<T>>) {
        bagel::World::registerDeleter<T>(&bagel::SparseStore<T>::del);
    }
}

template <class... Components>
void registerAllSparseDeleters(ComponentList<Components...>)
{
    (registerDeleterIfSparse<Components>(), ...);
}

} // namespace

void registerSparseDeleters()
{
    registerAllSparseDeleters(AllComponents{});
}

void warmUpComponentStorage()
{
    registerSparseDeleters();

    // Create ids 0 .. ENTITY_CAPACITY-1 so that every id used below exists.
    for (int index = 0; index < ENTITY_CAPACITY; ++index) {
        [[maybe_unused]] const bagel::Entity entity = bagel::World::createEntity();
        assert(entity.id == index && "warmUpComponentStorage must run on an empty world");
    }

    growAllStores(AllComponents{});

    // Destroy in reverse order: the engine reuses the most recently freed id first, so after
    // this loop new entities get ids 0, 1, 2, ... again and ids stay compact.
    for (int index = ENTITY_CAPACITY - 1; index >= 0; --index) {
        bagel::World::destroyEntity(bagel::Entity{static_cast<bagel::EntityId>(index)});
    }
}

} // namespace bloons
