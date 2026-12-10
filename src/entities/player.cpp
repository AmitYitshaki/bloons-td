#include "entities/player.h"

#include "core/ecs.h"
#include "data/rounds.h"

namespace bloons {

bagel::Entity createPlayer()
{
    const bagel::Entity player = createEntityChecked();
    addComponent(player, Wallet{START_MONEY});
    addComponent(player, Lives{START_LIVES});
    addComponent(player, BuildMode{});
    return player;
}

bagel::Entity createCursor()
{
    const bagel::Entity cursor = createEntityChecked();
    addComponent(cursor, Position{});
    addComponent(cursor, Pointer{});
    return cursor;
}

} // namespace bloons
