// AnimationSystem (docs/architecture.md §5.2 #18).
#pragma once

namespace bloons {

// Advances sprite-sheet animations by real frame time: the sprite shows frame
// elapsed / secondsPerFrame, held on the last frame once the animation is over.
//   Entities: Sprite, Animation
//   Writes:   Animation.elapsedSeconds, Sprite.frame
struct AnimationSystem {
    static void update(float frameSeconds);
};

} // namespace bloons
