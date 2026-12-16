// Short descriptions shown when a system or component is clicked in the English deck.
// Keys match the data-info attributes in index.html. Sources: docs/architecture.md (systems table)
// and the header comments in src/components/.
window.DECK_INFO = {
  "system:Input": ["InputSystem", "Reads SDL events into the Cursor entity (Pointer, Position), in the logical 1920×1080 coordinates. Returns false when the window is closed."],
  "system:Button": ["ButtonSystem", "Turns clicks into requests: BuildMode, StartRoundRequest, RestartRequest. Greys out buttons that cannot be used and opens and closes the dialogs."],
  "system:ShopCard": ["ShopCardSystem", "Shows the card of the shop button under the mouse and hides the others. No card while a dialog is open."],
  "system:Placement": ["PlacementSystem", "In build mode a ghost tower follows the mouse. Box2D checks the spot against the path, forests, rocks, water and other towers. Left click places the tower and pays."],
  "system:RoundStart": ["RoundStartSystem", "Preparing + StartRoundRequest: the round becomes Active and the spawner starts over."],
  "system:Restart": ["RestartSystem", "RestartRequest: every entity gets DestroyRequest, and a new game is created."],
  "system:Spawn": ["SpawnSystem", "During an active round, creates bloons from the ROUNDS table, group after group."],
  "system:PathMovement": ["PathMovementSystem", "Moves every bloon along the path by its speed and computes its Position. At the end of the path it adds ReachedExit."],
  "system:Targeting": ["TargetingSystem", "Asks Box2D for the bloons in the tower’s range and picks the one furthest along the path. Writes Target and turns the tower’s sprite."],
  "system:Attack": ["AttackSystem", "Counts down Cooldown. When the tower is ready and its target is still a bloon, fires at the point where the projectile will meet it (D38)."],
  "system:Physics": ["PhysicsSystem", "Copies bloon positions into Box2D, steps the Box2D world (1/60 s, 4 sub-steps), and copies projectile positions back to Position."],
  "system:Collision": ["CollisionSystem", "Reads the Box2D sensor events. A dart tags the bloon Popped; a bomb tags every bloon in its radius. The projectile gets DestroyRequest."],
  "system:Pop": ["PopSystem", "For every Popped bloon: +$1, its children from the LAYERS table, a pop effect, and DestroyRequest on the parent."],
  "system:Leak": ["LeakSystem", "For every bloon with ReachedExit: the player loses its leak cost in lives, and the bloon gets DestroyRequest."],
  "system:Lifetime": ["LifetimeSystem", "Counts down Lifetime. At zero the entity gets DestroyRequest: effects, and projectiles that missed."],
  "system:RoundEnd": ["RoundEndSystem", "Round active, spawner done and no bloons left: bonus money, the next round, back to Preparing."],
  "system:GameEnd": ["GameEndSystem", "No lives left: Lost (checked first). Round 10 finished: Won."],
  "system:Cleanup": ["CleanupSystem", "Destroys everything marked DestroyRequest: Box2D bodies first, then the Box2D world of a destroyed level, then the entities. Ends with World::flush() (D57)."],
  "system:Animation": ["AnimationSystem", "Advances the sprite sheet frame by elapsed time and stops on the last frame."],
  "system:Render": ["RenderSystem", "Clears the screen and draws every visible Sprite, one pass per draw layer."],
  "system:Hud": ["HudSystem", "Draws money, lives, round X/10, shop prices (red when too expensive) and the win or loss banner."],
  "system:PhysicsDebug": ["PhysicsDebugSystem", "F1 turns it on and off. Draws the Box2D shapes with SDL, one color per collision category (D40)."],

  "component:Position": ["Position · Dense", "Center of the entity in logical screen pixels (1920×1080)."],
  "component:Sprite": ["Sprite · Dense", "What to draw: one frame of a texture, its size, rotation and tint. The texture itself belongs to SdlContext."],
  "component:Body": ["Body · Dense", "Handle of the entity’s Box2D body: kinematic for bloons, static for towers, a dynamic sensor for projectiles. CleanupSystem destroys it."],
  "component:Bloon": ["Bloon · Dense", "The bloon’s layer. Speed, children, color and leak cost are read from the LAYERS table."],
  "component:PathFollower": ["PathFollower · Dense", "The path segment the bloon is on, the distance it traveled, and its speed."],
  "component:Tower": ["Tower · Sparse", "Which of the 8 towers this is. Price, range, cooldown and projectile come from the TOWERS table."],
  "component:Cooldown": ["Cooldown · Sparse", "Time until the tower may fire again. 0 = ready."],
  "component:Target": ["Target · Sparse", "The bloon the tower aims at, chosen again every step. An id can be reused, so Attack checks it before firing."],
  "component:Wallet": ["Wallet · Sparse", "The player’s money. Written by Pop, Placement and RoundEnd."],
  "component:Lives": ["Lives · Sparse", "The player’s remaining lives. Written only by Leak."],
  "component:BuildMode": ["BuildMode · Sparse", "Whether the player is placing a tower, and which one."]
};
