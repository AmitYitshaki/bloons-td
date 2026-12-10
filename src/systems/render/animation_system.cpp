#include "systems/render/animation_system.h"

#include "core/ecs.h"

#include <algorithm>

namespace bloons {

void AnimationSystem::update(float frameSeconds)
{
    static const bagel::Mask animatedMask = maskOf<Sprite, Animation>();
    forEachEntity(animatedMask, [frameSeconds](bagel::Entity entity) {
        Animation& animation = component<Animation>(entity);
        animation.elapsedSeconds += frameSeconds;
        const int frame = static_cast<int>(animation.elapsedSeconds / animation.secondsPerFrame);
        component<Sprite>(entity).frame = std::min(frame, animation.frameCount - 1);
    });
}

} // namespace bloons
