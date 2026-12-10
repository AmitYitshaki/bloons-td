# ארכיטקטורה — ECS, Box2D ו־SDL

> המסמך מתאר **איך** הלוגיקה של [`game-design.md`](game-design.md) ממומשת. הנימוקים להחלטות נמצאים ב־[`decisions.md`](decisions.md), עם הפניות בצורה (Dxx).

## 1. עקרונות

1. **ישות = id.** אין לה קוד. כל מה שהישות "יודעת" נמצא ברכיבים שלה.
2. **רכיב = נתונים בלבד.** struct של POD, trivially copyable, בלי מצביעים בעלים ובלי containers של std. הסיבה: המנוע מאחסן רכיבים במערכים שמנוהלים ב־`malloc`/`realloc` (`DynamicBag`).
3. **מערכת = התנהגות.** פונקציה סטטית `update()` עם אחריות של משפט אחד, שעוברת על הישויות שה־mask שלהן מתאים.
4. **אין משתנים גלובליים.** כסף וחיים נמצאים בישות Player, שלב המשחק בישות Level, והקלט בישות Cursor. נתונים קבועים של המשחק הם טבלאות `constexpr` ב־`src/data/`. אלה כללי המשחק, לא מצב.
5. **סוג = enum + שורה בטבלה.** ישות שומרת רק את ה־enum שלה ואת מה שמשתנה אצלה.
6. **אירוע = תגית זמנית.** `Popped`, `ReachedExit` ו־`StartRoundRequest` מוצמדות לישות היעד, ומערכת אחת צורכת כל אחת מהן.
7. **מחיקה נדחית.** ישות מסומנת ב־`DestroyRequest`, ורק `CleanupSystem` מוחקת אותה, בסוף הפריים (D09).
8. **גבולות ספריות.** SDL נקרא רק מ־`core/sdl_context`, מ־InputSystem וממערכות הציור. Box2D נקרא רק מ־`core/physics`, מפונקציות היצירה, ומהמערכות שמסומנות ב־🧱 בטבלת המערכות.

## 2. Box2D

### 2.1 בעלות על מיקום (D17)
| ישות | סוג body | מי מזיז | כיוון הסנכרון |
|---|---|---|---|
| Bloon | kinematic | PathMovementSystem (חוק משחק) | ECS ← `Position` ← body |
| Projectile | dynamic, בלי כבידה | Box2D (מהירות קבועה) | body → `Position` |
| Tower | static | לא זז | – |
| מסלול, מים | static, על body אחד של ה־Level | לא זזים | – |

### 2.2 הגדרות
- **יחידות:** עולם = פיקסלים לוגיים של 1920×1080. קוראים `b2SetLengthUnitsPerMeter(48.0f)` פעם אחת, לפני יצירת ה־world. זו ההמלצה של התיעוד למשחקים שעובדים בפיקסלים. 48px הוא בערך גודל של בלון.
- **world:** כבידה (0,0). ה־`b2WorldId` נשמר ברכיב `PhysicsWorld` של ישות ה־Level.
- **צעד:** `b2World_Step(worldId, 1.0f/60.0f, 4)` (D19).
- **קישור לישות:** ה־`userData` של כל body הוא ה־`EntityId`, שמומר ל־`void*`. מ־shape שחוזר מאירוע או משאילתה מגיעים לישות דרך `b2Shape_GetBody` ו־`b2Body_GetUserData`. ההמרות נמצאות רק ב־`core/physics`.
- **קטגוריות** (`b2Filter.categoryBits` / `maskBits`): `Bloon`, `Projectile`, `Tower`, `Path`, `Water`.

### 2.3 שימושים
| שימוש | מנגנון | מערכת |
|---|---|---|
| פגיעת קליע בבלון | ה־shape של הקליע הוא sensor (`isSensor`, `enableSensorEvents`), ולבלון יש `enableSensorEvents`. בכל צעד קוראים את `b2World_GetSensorEvents`, ומשתמשים ב־begin events | CollisionSystem |
| בחירת מטרה | `b2World_OverlapShape` עם עיגול ברדיוס הטווח (`b2MakeProxy`), מסונן לקטגוריית `Bloon` | TargetingSystem |
| רדיוס פצצה | אותו דבר, עם רדיוס הפיצוץ | CollisionSystem |
| חוקיות הצבה | `b2World_OverlapShape` של בסיס המגדל מול `Path`, `Tower` ו־`Water` (מגדל יבשה). למגדל מים: בדיקה שהמרכז בתוך shape של `Water` | PlacementSystem |

**נקודות לאימות בשלד הראשון (spike):** שאילתות world ב־3.2 מקבלות origin מסוג `b2Pos` (מעבירים `b2Pos_zero`). צריך לבדוק שבפועל sensor על body דינמי מזהה shapes של bodies קינמטיים. אם לא, CollisionSystem תריץ שאילתת overlap לכל קליע, וזה עדיין עובר דרך ה־broadphase.

**למה kinematic ו־dynamic:** ב־Box2D, bodies קינמטיים לא מתנגשים עם static או עם kinematic אחרים, ו־dynamic מתנגש עם כולם. לכן בלונים לא "נתקעים" במסלול או זה בזה, וקליע דינמי עם sensor מזהה אותם בלי שום תגובה פיזיקלית.

## 3. ישויות (9)
כל ישות נוצרת רק דרך פונקציית יצירה ב־`src/entities/`.

| ישות | פונקציית יצירה | רכיבים |
|---|---|---|
| Level | `createLevel()` | Position, Sprite (רקע), RoundState, Spawner, PhysicsWorld. בנוסף יוצרת את ה־world ואת ה־static body של המסלול והמים |
| Player | `createPlayer()` | Wallet, Lives, BuildMode |
| Cursor | `createCursor()` | Position, Pointer |
| Button | `createButton(action, towerKind, position)` | Position, Sprite, Button |
| Bloon | `createBloon(layer, pathDistance)` | Position, Sprite, Body, Bloon, PathFollower |
| Tower | `createTower(kind, position)` | Position, Sprite, Body, Tower, Cooldown, Target |
| Projectile | `createProjectile(kind, from, direction)` | Position, Sprite, Body, Projectile, Lifetime |
| PlacementPreview | `createPlacementPreview(towerKind)` | Position, Sprite, Preview |
| Effect | `createEffect(effectKind, position)` | Position, Sprite, Animation, Lifetime |

## 4. רכיבים (25 מתוך `MaxComponents = 35`)
כלל האחסון (D20): **D**ense לרכיבים של ישויות רבות (בלונים, קליעים, אפקטים), **S**parse לשאר, **T**ag לרכיב בלי שדות.

| קובץ | רכיב | שדות | אחסון | כותבים | קוראים |
|---|---|---|---|---|---|
| common.h | `Position` | `x, y` (מרכז הישות) | D | PathMovement, Physics, Placement, Input | כמעט כולן |
| | `Sprite` | `texture, frame, angle, tint, drawLayer` | D | יצירה, Targeting (זווית), Animation, Button (אפור), Placement (צבע) | Render |
| | `Animation` | `frameCount, frameSeconds, elapsedSeconds` | S | Animation | Animation |
| | `Lifetime` | `remainingSeconds` | D | Lifetime | Lifetime |
| | `DestroyRequest` | – | T | Collision, Pop, Leak, Lifetime, Restart | Cleanup |
| physics.h | `Body` | `b2BodyId id` | D | יצירה | Physics, Collision, Targeting, Cleanup |
| bloon.h | `Bloon` | `LayerKind layer` | D | יצירה | Pop, Leak, Spawn/RoundEnd (ספירה) |
| | `PathFollower` | `segment, distance, speed` | D | PathMovement | Targeting, Pop |
| | `Popped` | – (אירוע) | T | Collision | Pop |
| | `ReachedExit` | – (אירוע) | T | PathMovement | Leak |
| tower.h | `Tower` | `TowerKind kind` | S | יצירה | Targeting, Attack |
| | `Cooldown` | `remainingSeconds` | S | Attack | Attack |
| | `Target` | `EntityId bloon` | S | Targeting | Attack |
| projectile.h | `Projectile` | `ProjectileKind kind` | D | יצירה | Collision |
| player.h | `Wallet` | `money` | S | Pop, Placement, RoundEnd, Restart | Button, Placement, Hud |
| | `Lives` | `lives` | S | Leak | GameEnd, Hud |
| | `BuildMode` | `active, TowerKind towerKind` | S | Button, Placement | Placement |
| | `Pointer` | `x, y, leftDown, leftWasDown, rightDown, rightWasDown, cancelPressed` | S | Input | Button, Placement |
| level.h | `RoundState` | `round, Phase phase` | S | RoundStart, RoundEnd, GameEnd | Game loop, Spawn, Button, Hud |
| | `Spawner` | `groupIndex, spawnedInGroup, secondsToNext` | S | Spawn, RoundStart | RoundEnd |
| | `PhysicsWorld` | `b2WorldId id` | S | createLevel | Physics, Collision, Targeting, Placement |
| | `StartRoundRequest` | – | T | Button | RoundStart |
| | `RestartRequest` | – | T | Button | Restart |
| ui.h | `Button` | `ButtonAction action, TowerKind towerKind, width, height` | S | יצירה | Button |
| | `Preview` | `TowerKind towerKind, valid` | S | Placement | Render (עיגול טווח) |

**הפניה לישות אחרת** (`Target.bloon`): במנוע אין generation counter. id של ישות שנמחקה יכול להימסר לישות חדשה. לכן מי שקורא הפניה בודק אותה מחדש: האם לישות עדיין יש את ה־mask של בלון. בפועל `Target` מחושב מחדש בכל צעד, לפני Attack, ולכן ההפניה תמיד טרייה.

## 5. מערכות (20) ולולאת המשחק

### 5.1 הלולאה (`core/game.cpp`)
```
while (running):
    inputSystems()                      // פעם בפריים
    accumulator += frameSeconds
    while (accumulator >= STEP):        // STEP = 1/60
        if (phase == Active): simulationSystems(STEP)
        accumulator -= STEP
    renderSystems(frameSeconds)         // פעם בפריים
```
ה־accumulator מוגבל, למשל ל־0.25 שניות, כדי למנוע "ספירלת מוות" אחרי עצירה ב־debugger.

### 5.2 סדר הריצה
🧱 = קוראת ל־Box2D.

**קלט, בכל פריים (`systems/input/`)**
| # | מערכת | אחריות |
|---|---|---|
| 1 | InputSystem | אירועי SDL ← `Pointer` של ה־Cursor, ובקשת יציאה |
| 2 | ButtonSystem | לחיצה על כפתור ← `BuildMode` / `StartRoundRequest` / `RestartRequest`. בנוסף צובעת באפור כפתור שאין כסף בשבילו |
| 3 | PlacementSystem 🧱 | במצב בנייה: מזיזה את ה־Preview, בודקת חוקיות, מציבה ומורידה מחיר, או מבטלת |
| 4 | RestartSystem | מסמנת את כל הישויות למחיקה, ויוצרת מחדש Level, Player, Cursor וכפתורים |
| 5 | RoundStartSystem | Preparing + `StartRoundRequest` ← Active, ומאפסת את ה־Spawner לסיבוב |

**סימולציה, dt קבוע, רק ב־Active (`systems/simulation/`)**
| # | מערכת | אחריות |
|---|---|---|
| 6 | SpawnSystem | יוצרת בלונים לפי `ROUNDS[round]` |
| 7 | PathMovementSystem | מקדמת `PathFollower` ומחשבת `Position`. בסוף המסלול מוסיפה `ReachedExit` |
| 8 | TargetingSystem 🧱 | לכל מגדל: שאילתת עיגול בטווח, ובחירת הבלון עם `distance` מקסימלי ← `Target` וזווית ה־Sprite |
| 9 | AttackSystem | מורידה `Cooldown`. כשהמגדל מוכן ויש לו מטרה, יוצרת קליע ומאפסת את ההמתנה |
| 10 | PhysicsSystem 🧱 | דוחפת את מיקומי הבלונים ל־bodies, מריצה `b2World_Step`, ומעתיקה את מיקומי הקליעים ל־`Position` |
| 11 | CollisionSystem 🧱 | sensor events ← `Popped` לבלון (חץ), או שאילתת רדיוס ← `Popped` לכל הבלונים בה ואפקט פיצוץ (פצצה). הקליע מקבל `DestroyRequest` |
| 12 | PopSystem | `Popped` ← +$1, ילדים לפי `LAYERS`, אפקט pop, `DestroyRequest` |
| 13 | LeakSystem | `ReachedExit` ← `Lives -= leakCost`, `DestroyRequest` |
| 14 | LifetimeSystem | מורידה `Lifetime`. ב־0 מוסיפה `DestroyRequest` |
| 15 | RoundEndSystem | ה־Spawner סיים ואין בלונים ← בונוס, round++, Preparing |
| 16 | GameEndSystem | חיים ≤ 0 ← Lost. הסיבוב האחרון הושלם ← Won |
| 17 | CleanupSystem 🧱 | לכל `DestroyRequest`: `b2DestroyBody` (אם יש `Body`), ואחר כך `World::destroyEntity` |

**ציור, בכל פריים (`systems/render/`)**
| # | מערכת | אחריות |
|---|---|---|
| 18 | AnimationSystem | מקדמת את ה־frame לפי `Animation` |
| 19 | RenderSystem | מציירת Sprites לפי `drawLayer`, ואת עיגול הטווח של ה־Preview |
| 20 | HudSystem | כסף, חיים, סיבוב X/10, והודעת ניצחון או הפסד |

**הערות לסדר:**
- **CleanupSystem רצה גם מחוץ ל־Active,** כדי לטפל ב־Restart. בפועל היא נקראת אחרי הקלט וגם בסוף הסימולציה.
- **LifetimeSystem נמצאת בסימולציה.** אפקט שהתחיל בסוף סיבוב "קופא" עד הסיבוב הבא. זה מקובל בדמו, ואפשר להעביר אותה ל־render אם זה יפריע.
- **Collision רצה מיד אחרי Physics,** כי אירועי ה־sensor תקפים רק עד הצעד הבא.

## 6. נתונים (`src/data/`)
| קובץ | תוכן |
|---|---|
| `bloons.h` | `enum class LayerKind`, `LAYERS[]` (ילד, מספר ילדים, מהירות, רדיוס, צבע), `constexpr leakCost()` |
| `towers.h` | `enum class TowerKind` (8), `TOWERS[]`, `enum class Terrain`, `enum class ProjectileKind`, `PROJECTILES[]` |
| `map.h` | נקודות המסלול, פוליגוני המים, גבולות אזור המשחק |
| `rounds.h` | `ROUNDS[10]`: קבוצות של (שכבה, כמות, מרווח), כסף וחיים התחלתיים, נוסחת הבונוס |
| `ui.h` | פריסת הפאנל: מיקומי כפתורים, HUD, צבעים |
| `sprites.h` | `enum class TextureId`, נתיבי קבצים, גודל frame ומספר frames |

כל טבלה מלווה ב־`static_assert` שיש בה שורה לכל ערך של ה־enum.

## 7. עץ הקוד
```
bloons-td/
├─ CMakeLists.txt  CMakePresets.json  README.md  CLAUDE.md  AGENTS.md
├─ .vscode/  .gitignore  .gitattributes  .clang-format
├─ engine/bagel.h                      ← של המרצה, בלי שינויים (D04)
├─ external/  SDL/  SDL_image/  box2d/  VERSIONS.md
├─ assets/    sprites/  ui/  maps/  fonts/     ← מועתק ל־<exe dir>/assets
├─ assets_src/                         ← רפרנסים ו־prompts, לא מועתק
├─ docs/      game-design.md  architecture.md  decisions.md  conventions.md  assets-guide.md
├─ tests/
└─ src/
   ├─ core/        main.cpp  game.h/.cpp  log.h
   │               sdl_context.h/.cpp   physics.h/.cpp
   ├─ data/        bloons.h  towers.h  map.h  rounds.h  ui.h  sprites.h
   ├─ components/  components.h  common.h  physics.h  bloon.h  tower.h
   │               projectile.h  player.h  level.h  ui.h
   ├─ entities/    level  player  cursor  button  bloon  tower
   │               projectile  placement_preview  effect          (.h/.cpp)
   └─ systems/
      ├─ input/       input  button  placement  restart  round_start
      ├─ simulation/  spawn  path_movement  targeting  attack  physics
      │               collision  pop  leak  lifetime  round_end  game_end  cleanup
      └─ render/      animation  render  hud                        (.h/.cpp)
```
- **שמות קבצים:** קבצי מערכות נקראים `<name>_system.h/.cpp` (למשל `path_movement_system.cpp`), וקבצי ישויות `<entity>.h/.cpp`. בעץ מופיעים בלי הסיומת, לקיצור.
- **`components/components.h`** כולל את כל קבצי הרכיבים, ומחזיק במקום אחד את כל ה־`StoreType` specializations, את `AllComponents` ואת ה־`static_assert`s: מספר רכיבים ≤ `MaxComponents`, וכולם trivially copyable.
- **`CLAUDE.md` / `AGENTS.md`:** הפניה קצרה ל־`docs/conventions.md` ול־`docs/architecture.md`, כדי שכלי AI (Claude Code, Codex) יעבדו לפי אותם כללים.

## 8. סדר המימוש (פרוסות שכל אחת מהן רצה)
1. **שלד:** חלון, לולאה, כל הרכיבים ופונקציות היצירה, וכל המערכות ריקות. מתקמפל ורץ.
2. בלון שנע לאורך המסלול (Spawn, PathMovement, Render).
3. מגדל שיורה (Targeting, Attack, Physics, Collision, Pop, Cleanup).
4. כלכלה ובריחה (Pop $, Leak, Hud).
5. חנות והצבה (Button, Placement, Preview).
6. סיבובים וסיום (RoundStart, RoundEnd, GameEnd, Restart).
7. אפקטים ואנימציה, ומבחן עומס על סיבוב 10.
