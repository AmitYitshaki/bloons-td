// Small helpers over the course engine (bagel.h) used by every system: building masks,
// iterating the entities that match a mask, finding a single entity, and creating entities
// within the capacity prepared by warmUpComponentStorage().
#pragma once

#include "components/components.h"
#include "core/log.h"

#include <bagel.h>

#include <cstdlib>
#include <optional>

namespace bloons {

// Mask with the bits of all the given component types, e.g. maskOf<Position, Sprite>().
// ComponentInfo<T>::Index is assigned during dynamic initialization, so masks must not be built
// during static initialization; systems build them on first use (a function-local static).
template <class... Components>
bagel::Mask maskOf()
{
    bagel::MaskBuilder builder;
    (builder.set(bagel::ComponentInfo<Components>::Index), ...);
    return builder.build();
}

// True if the entity has every component in `mask`.
inline bool hasComponents(bagel::Entity entity, bagel::Mask mask) { return bagel::World::mask(entity).test(mask); }

// Number of entity ids issued so far. World::numEntities() returns the last issued id, which is
// the EntityId -1 (65535) before the first entity; adding 1 in EntityId arithmetic gives 0.
inline int issuedEntityCount()
{
    return static_cast<bagel::EntityId>(bagel::World::numEntities() + 1);
}

// Calls `function(entity)` for every entity that has all components in `mask`. The engine has no
// per-component iteration, so this visits every issued id and tests its mask (docs/decisions.md
// D09 explains why ids are kept compact). Entities created during the loop may or may not be
// visited; entities destroyed during the loop are skipped because their mask is cleared.
template <class Function>
void forEachEntity(bagel::Mask mask, Function&& function)
{
    const int count = issuedEntityCount();
    for (int id = 0; id < count; ++id) {
        const bagel::Entity entity{static_cast<bagel::EntityId>(id)};
        if (hasComponents(entity, mask)) {
            function(entity);
        }
    }
}

// The first entity that has all components in `mask`, if any. Used for the single Player,
// Level and Cursor entities.
inline std::optional<bagel::Entity> findFirstEntity(bagel::Mask mask)
{
    const int count = issuedEntityCount();
    for (int id = 0; id < count; ++id) {
        const bagel::Entity entity{static_cast<bagel::EntityId>(id)};
        if (hasComponents(entity, mask)) {
            return entity;
        }
    }
    return std::nullopt;
}

// Creates an entity. Only entity factories (src/entities/) call this. Exceeding ENTITY_CAPACITY
// would corrupt memory in the engine's stores (see warmUpComponentStorage), so it is a fatal
// error with a clear message rather than silent corruption.
inline bagel::Entity createEntityChecked()
{
    const bagel::Entity entity = bagel::World::createEntity();
    if (entity.id >= ENTITY_CAPACITY) {
        BLOONS_LOG_ERROR("Entity capacity exceeded (%d). Raise ENTITY_CAPACITY in components.h.", ENTITY_CAPACITY);
        std::abort();
    }
    return entity;
}

// Shorthands for the engine's component access.
template <class T>
T& component(bagel::Entity entity)
{
    return bagel::World::getComponent<T>(entity);
}

template <class T>
void addComponent(bagel::Entity entity, const T& value)
{
    bagel::World::addComponent<T>(entity, value);
}

// Adds a tag component unless the entity already has it. The engine's stores do not check for
// duplicates, and for data components a second add would leave an orphaned entry.
template <class T>
void addTag(bagel::Entity entity)
{
    if (!hasComponents(entity, maskOf<T>())) {
        bagel::World::addComponent<T>(entity, T{});
    }
}

template <class T>
void removeComponent(bagel::Entity entity)
{
    bagel::World::delComponent<T>(entity);
}

} // namespace bloons
