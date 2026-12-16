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
- **קטגוריות** (`b2Filter.categoryBits` / `maskBits`): `Bloon`, `Projectile`, `Tower`, `Path`, `Water`, `Forest`, `Obstacle` (שיחים וסלעים, D41).

### 2.3 שימושים
| שימוש | מנגנון | מערכת |
|---|---|---|
| פגיעת קליע בבלון | ה־shape של הקליע הוא sensor (`isSensor`, `enableSensorEvents`), ולבלון יש `enableSensorEvents`. בכל צעד קוראים את `b2World_GetSensorEvents`, ומשתמשים ב־begin events | CollisionSystem |
| בחירת מטרה | `b2World_OverlapShape` עם עיגול ברדיוס הטווח (`b2MakeProxy`), מסונן לקטגוריית `Bloon` | TargetingSystem |
| רדיוס פצצה | אותו דבר, עם רדיוס הפיצוץ | CollisionSystem |
| חוקיות הצבה | `b2World_OverlapShape` של בסיס המגדל מול `Path`, `Tower`, `Forest`, `Obstacle` ו־`Water` (מגדל יבשה). למגדל מים: בדיקה שהמרכז בתוך shape של `Water` | PlacementSystem |

**אומת:** בקוד של Box2D 3.2 (`src/sensor.c`), sensor שואל את שלושת העצים (static, kinematic, dynamic). הבדיקה `a dart monkey pops a red bloon` ב־`tests/simulation_test.cpp` מראה שזה עובד גם בפועל. שאילתות world ב־3.2 מקבלות origin מסוג `b2Pos`, ומעבירים `b2Pos_zero`.

**למה kinematic ו־dynamic:** ב־Box2D, bodies קינמטיים לא מתנגשים עם static או עם kinematic אחרים, ו־dynamic מתנגש עם כולם. לכן בלונים לא "נתקעים" במסלול או זה בזה, וקליע דינמי עם sensor מזהה אותם בלי שום תגובה פיזיקלית.

## 3. ישויות (12)
כל ישות נוצרת רק דרך פונקציית יצירה ב־`src/entities/`.

| ישות | פונקציית יצירה (קובץ) | רכיבים |
|---|---|---|
| Level | `createLevel()` (`level`) | Position, Sprite (רקע), RoundState, Spawner, PhysicsWorld. יוצרת גם את ה־world ו־static body אחד עם המסלול (capsules), האגמים והיערות (polygons) |
| Player | `createPlayer()` (`player`) | Wallet, Lives, BuildMode |
| Cursor | `createCursor()` (`player`) | Position, Pointer |
| Button | `createButton(...)` (`ui_elements`) | Position, Sprite, Button |
| Decoration | `createDecoration(...)` (`ui_elements`) | Position, Sprite. תמונה סטטית: רקע הפאנל, אייקוני HUD, אייקוני החנות |
| חלון Restart | `createRestartDialog()` (`ui_elements`) | 4 ישויות: 2 Decoration (רקע מכהה, תיבת השאלה) ו־2 Button (Restart, Cancel), כולן עם התגית `DialogElement` (D39) |
| חלון הוראות | `createInstructionsDialog(page)` (`ui_elements`) | עמוד אחד בכל פעם, 4 ישויות עם `DialogElement`: רקע מכהה, תיבת העמוד, Button של Play ו־Button של Next או Back (D44) |
| כרטיס חנות | `createShopCard(kind, buttonCenter)` (`ui_elements`) | Position, Sprite (מוסתר), ShopCard. אחד לכל מגדל, מעל האייקון שלו בחנות (D43) |
| Bloon | `createBloon(world, layer, pathDistance)` (`bloon`) | Position, Sprite, Body (kinematic), Bloon, PathFollower |
| Tower | `createTower(world, kind, center)` (`tower`) | Position, Sprite, Body (static), Tower, Cooldown, Target |
| PlacementPreview | `createPlacementPreview(kind, center)` (`tower`) | Position, Sprite, Preview |
| Projectile | `createProjectile(world, kind, origin, direction)` (`projectile`) | Position, Sprite, Body (dynamic + sensor), Projectile, Lifetime |
| Effect | `createEffect(kind, center, tint)` (`effect`) | Position, Sprite, Animation, Lifetime |

`createNewGame()` (`game_setup`) יוצרת את כל הישויות של משחק חדש. היא נקראת בעליית המשחק וב־RestartSystem.

**Decoration** נוספה תוך כדי המימוש (D31). פאנל הצד, האייקונים ואייקוני החנות הם תמונות סטטיות. במקום מערכת או רכיב מיוחד, הם ישויות עם Position ו־Sprite בלבד, ו־RenderSystem מציירת אותם כמו כל דבר אחר.

## 4. רכיבים (28 מתוך `MaxComponents = 35`)
כלל האחסון (D20): **D**ense לרכיבים של ישויות רבות (בלונים, קליעים, אפקטים), **S**parse לשאר, **T**ag לרכיב בלי שדות. מערכות ופונקציות יצירה כוללות **רק** את `components/components.h` (D30).

| קובץ | רכיב | שדות | אחסון | כותבים | קוראים |
|---|---|---|---|---|---|
| common.h | `Position` | `x, y` (מרכז הישות) | D | PathMovement, Physics, Placement, Input | כמעט כולן |
| | `Sprite` | `texture, frame, width, height, rotationRadians, tintRgba, layer, visible` | D | יצירה, Targeting (סיבוב), Animation, Button (אפור, הסתרה), Placement | Render |
| | `Animation` | `frameCount, secondsPerFrame, elapsedSeconds` | D | Animation | Animation |
| | `Lifetime` | `remainingSeconds` | D | Lifetime | Lifetime |
| | `DestroyRequest` | – | T | Collision, Pop, Leak, Lifetime, Placement, Restart | Cleanup |
| physics.h | `Body` | `b2BodyId id` | D | יצירה | Physics, Cleanup |
| bloon.h | `Bloon` | `LayerKind layer` | D | יצירה | Pop, Leak, Targeting, RoundEnd |
| | `PathFollower` | `segment, distance, speedPixelsPerSecond` (תחילת הקטע נקראת מ־`PATH_POINT_DISTANCES`, D49) | D | PathMovement | Targeting, Pop, Physics |
| | `Popped` | – (אירוע) | T | Collision | Pop |
| | `ReachedExit` | – (אירוע) | T | PathMovement | Leak |
| tower.h | `Tower` | `TowerKind kind` | S | יצירה | Targeting, Attack |
| | `Cooldown` | `remainingSeconds` | S | Attack | Attack |
| | `Target` | `EntityId bloon` | S | Targeting | Attack |
| projectile.h | `Projectile` | `ProjectileKind kind` | D | יצירה | Collision, Physics |
| player.h | `Wallet` | `money` | S | Pop, Placement, RoundEnd | Button, Placement, Hud |
| | `Lives` | `lives` | S | Leak | GameEnd, Hud |
| | `BuildMode` | `active, towerKind` | S | Button, Placement | Placement |
| | `Pointer` | `x, y, leftPressed, rightPressed, cancelPressed, debugTogglePressed` ("pressed" = רק בפריים של הלחיצה) | S | Input | Button, Placement, PhysicsDebug |
| level.h | `RoundState` | `round, Phase phase` | S | RoundStart, RoundEnd, GameEnd | Game loop, Spawn, Button, Placement, Hud |
| | `Spawner` | `groupIndex, spawnedInGroup, secondsToNext, finished` | S | Spawn, RoundStart | RoundEnd |
| | `PhysicsWorld` | `b2WorldId id` | S | createLevel | כל מי שקורא ל־Box2D, Cleanup |
| | `StartRoundRequest` | – | T | Button | RoundStart |
| | `RestartRequest` | – | T | Button | Restart |
| | `PhysicsDebugView` | – (תצוגת ה־debug דולקת) | T | PhysicsDebug | PhysicsDebug |
| ui.h | `Button` | `ButtonAction action, towerKind, width, height` | S | יצירה | Button, Hud (מחירים) |
| | `Preview` | `towerKind, valid` | S | Placement | Render (עיגול טווח) |
| | `ShopCard` | `towerKind` | S | יצירה | ShopCard |
| | `DialogElement` | – (חלק מהחלון הפתוח) | T | יצירה, Button (סגירה) | Button, Game loop (השהיה) |

**הפניה לישות אחרת** (`Target.bloon`): במנוע אין generation counter. id של ישות שנמחקה יכול להימסר לישות חדשה. לכן AttackSystem בודקת לפני כל ירייה שלישות יש עדיין את ה־mask של בלון. `Target` מחושב מחדש בכל צעד, לפני Attack.

**ids וזיכרון (D36):** המנוע ממחזר ids, ולכן ה־id הגבוה ביותר קרוב לשיא הישויות החיות (בבדיקת העומס: 310). המערכים של המנוע גדלים לפי הצורך (`DynamicBag::ensure`, `realloc`). לכן reference לרכיב לא נשמר מעבר ליצירת ישות שמוסיפה רכיב מאותו סוג (`conventions.md` §4.13).

## 5. מערכות (22) ולולאת המשחק

### 5.1 הלולאה (`core/game.cpp`)
```
runFrame(frameSeconds):
    InputSystem, ButtonSystem, ShopCardSystem, PlacementSystem, RoundStartSystem, RestartSystem
    CleanupSystem                              // מחיקת המשחק הישן אחרי Restart
    accumulator += min(frameSeconds, 0.25)
    while accumulator >= 1/60:
        if phase is Preparing or Active: runSimulationStep(1/60)     // D28
        accumulator -= 1/60
    AnimationSystem, RenderSystem, HudSystem, PhysicsDebugSystem
present()
```
- **`runSimulationStep`** היא פונקציה חופשית וציבורית. הבדיקות מריצות את הסימולציה דרכה, בלי חלון.
- **מערכות שצריכות את SDL** (Input, Render, Hud, PhysicsDebug) מקבלות את `SdlContext` כפרמטר. אין renderer גלובלי (D29).

### 5.2 סדר הריצה
🧱 = קוראת ל־Box2D.

**קלט, בכל פריים (`systems/input/`)**
| # | מערכת | אחריות |
|---|---|---|
| 1 | InputSystem | אירועי SDL ← `Pointer` ו־`Position` של ה־Cursor, בקואורדינטות לוגיות. מחזירה false כשהחלון נסגר |
| 2 | ButtonSystem | לחיצה ← `BuildMode` / `StartRoundRequest` / `RestartRequest`, פתיחה וסגירה של חלון ה־Restart (D39) ושל חלון ההוראות, ומעבר בין העמודים שלו (D44). בנוסף: קנייה שאין כסף בשבילה באפור, Start באפור מחוץ ל־Preparing, כפתור "שחק שוב" מוסתר עד סוף המשחק. כשחלון פתוח, כל כפתור מחוץ לו אפור ולא מגיב |
| 3 | ShopCardSystem | הכרטיס של כפתור החנות שהעכבר מעליו ← `Sprite.visible`, וכל השאר מוסתרים. כשחלון פתוח אין כרטיס (D43) |
| 4 | PlacementSystem 🧱 | במצב בנייה: מגדל־רפאים תחת הסמן וחוקיות (`isSpotValid`). לחיצה שמאלית מציבה ומשלמת. לחיצה ימנית, Esc או סוף המשחק מבטלים |
| 5 | RestartSystem | `RestartRequest` ← `DestroyRequest` לכל הישויות, ו־`createNewGame()` |
| 6 | RoundStartSystem | Preparing + `StartRoundRequest` ← Active, ומאפסת את ה־Spawner |

**סימולציה, dt קבוע (`systems/simulation/`)**
| # | מערכת | אחריות |
|---|---|---|
| 7 | SpawnSystem | ב־Active: יוצרת בלונים לפי `ROUNDS[round]`, קבוצה אחרי קבוצה |
| 8 | PathMovementSystem | מקדמת `PathFollower`, מחשבת `Position`, ו־`ReachedExit` בסוף המסלול |
| 9 | TargetingSystem 🧱 | `queryCircle` ברדיוס הטווח, ובחירת הבלון עם `distance` מקסימלי ← `Target` וסיבוב ה־Sprite |
| 10 | AttackSystem | `Cooldown`. כשהמגדל מוכן ויש לו מטרה תקפה, יוצרת קליע לכיוון נקודת המפגש עם המטרה (`predictInterceptPoint`, D38) |
| 11 | PhysicsSystem 🧱 | בלונים ← `b2Body_SetTransform`, `b2World_Step(1/60, 4)`, קליעים ← `Position` |
| 12 | CollisionSystem 🧱 | `b2World_GetSensorEvents`. חץ ← `Popped`. פצצה ← `queryCircle` ברדיוס הפיצוץ ← `Popped` ואפקט. הקליע ← `DestroyRequest` |
| 13 | PopSystem | `Popped` ← +$1, ילדים לפי `LAYERS`, אפקט pop בצבע השכבה, `DestroyRequest` |
| 14 | LeakSystem | `ReachedExit` ← `Lives -= leakCost`, `DestroyRequest` |
| 15 | LifetimeSystem | `Lifetime` ← `DestroyRequest` |
| 16 | RoundEndSystem | Active, ה־Spawner סיים, ואין בלונים ← בונוס, round++, Preparing |
| 17 | GameEndSystem | חיים ≤ 0 ← Lost (נבדק ראשון). round == 10 ← Won |
| 18 | CleanupSystem 🧱 | שלושה מעברים: `b2DestroyBody` ← `b2DestroyWorld` (של Level שנמחק) ← `World::destroyEntity`. בסוף, `World::flush()` מרוקנת את יומן השינויים של המנוע (D57) |

**ציור, בכל פריים (`systems/render/`)**
| # | מערכת | אחריות |
|---|---|---|
| 19 | AnimationSystem | `frame = elapsed / secondsPerFrame`, נעצר ב־frame האחרון |
| 20 | RenderSystem | ניקוי המסך, ומעבר אחד על הישויות לכל `DrawLayer`. עיגול הטווח של ה־Preview מצויר אחרי שכבת המגדלים |
| 21 | HudSystem | כסף, חיים, סיבוב X/10, מחירי החנות (באדום כשאין מספיק כסף), ובאנר ניצחון או הפסד |
| 22 | PhysicsDebugSystem 🧱 | F1 מדליק ומכבה את `PhysicsDebugView`. כשהוא דולק: `b2World_Draw` עם callbacks של SDL, וכל צורה בצבע של הקטגוריה שלה (D40) |

**הערות לסדר:**
- **Collision רצה מיד אחרי Physics,** כי אירועי ה־sensor תקפים רק עד הצעד הבא.
- **Pop רצה לפני Leak.** בלון שהתפוצץ והגיע ליציאה באותו צעד נחשב פיצוץ, והילדים שלו ממשיכים.
- **הסימולציה רצה גם ב־Preparing** (D28): קליעים ואפקטים מסיימים את הדרך שלהם אחרי סוף הסיבוב. Spawn ו־RoundEnd פועלות רק ב־Active.

## 6. נתונים (`src/data/`)
| קובץ | תוכן |
|---|---|
| `bloons.h` | `enum class LayerKind`, `LAYERS[]` (ילד, מספר ילדים, מהירות, רדיוס, צבע), `LEAK_COSTS` (מחושבת בקומפילציה, D49) |
| `towers.h` | `enum class TowerKind` (8), `TOWERS[]`, `enum class Terrain`, `enum class ProjectileKind`, `PROJECTILES[]` |
| `map.h` | נקודות המסלול ו־`PATH_POINT_DISTANCES` (מחושבת בקומפילציה, D49), פוליגוני האגמים (`LAKES`) והיערות (`FORESTS`), שיחים וסלעים (`OBSTACLES`), גבולות אזור המשחק |
| `effects.h` | `enum class EffectKind`, `EFFECTS[]` (תמונה וגודל ציור של כל אפקט) |
| `rounds.h` | `ROUNDS[10]`: קבוצות של (שכבה, כמות, מרווח), כסף וחיים התחלתיים, נוסחת הבונוס |
| `ui.h` | פריסת הפאנל: מיקומי כפתורים, HUD, צבעים |
| `sprites.h` | `enum class TextureId`, נתיבי קבצים, גודל frame ומספר frames |

כל טבלה מלווה ב־`static_assert` שיש בה שורה לכל ערך של ה־enum.

## 7. עץ הקוד
```
bloons-td/
├─ CMakeLists.txt  CMakePresets.json  CMakeUserPresets.example.json  README.md  CLAUDE.md  AGENTS.md
├─ .vscode/  .gitignore  .gitattributes  .clang-format
├─ engine/bagel.h                      ← של המרצה, בלי שינויים (D04)
├─ external/  SDL/  SDL_image/  box2d/  VERSIONS.md
├─ assets/    maps/  ui/  fonts/  sprites/        ← מועתק ל־<exe dir>/assets
├─ docs/      game-design.md  architecture.md  decisions.md  conventions.md  assets-guide.md  gaps.md
├─ tests/     simulation_test.cpp  render_smoke.cpp
├─ assets_src/fonts/                  ← הפונט הסטנדרטי ורישיונו (D34)
├─ tools/     make_placeholder_assets.py  asset_tool.py
└─ src/
   ├─ core/        main.cpp  game.h/.cpp  ecs.h  vec2.h  log.h/.cpp
   │               path.h/.cpp  physics.h/.cpp  sdl_context.h/.cpp
   ├─ data/        bloons.h  towers.h  map.h  rounds.h  ui.h  sprites.h  effects.h
   ├─ components/  components.h  common.h  physics.h  bloon.h  tower.h
   │               projectile.h  player.h  level.h  ui.h
   ├─ entities/    level  player  ui_elements  bloon  tower  projectile  effect  game_setup   (.h/.cpp)
   └─ systems/
      ├─ input/       input  button  shop_card  placement  restart  round_start  (_system.h/.cpp)
      ├─ simulation/  spawn  path_movement  targeting  attack  physics  collision
      │               pop  leak  lifetime  round_end  game_end  cleanup
      └─ render/      animation  render  hud  physics_debug
```
- **`core/ecs.h`:** עזרים מעל המנוע: `maskOf<...>()`, `forEachEntity(mask, f)`, `findFirstEntity(mask)`, `component<T>(e)`, `addTag<T>(e)`, `createEntityChecked()`.
- **`core/path.h`:** גאומטריה של המסלול: מרחק ← נקודה, וקידום מטמון המקטע.
- **`core/physics.h`:** קטגוריות, המרת Entity↔userData, `queryCircle`, `findPhysicsWorld`.
- **`components/components.h`:** כולל את כל קבצי הרכיבים, ומחזיק את כל ה־`StoreType` specializations, את `AllComponents` ואת ה־`static_assert`s.
- **`tools/make_placeholder_assets.py`:** מייצר את ה־assets הזמניים. המפה מצוירת מאותן קואורדינטות של `data/map.h`.

## 8. מצב המימוש (13.12.2026, גרסת ההגשה)
כל 7 הפרוסות מומשו. המשחק נבדק ב־Linux (GCC 13) וב־Windows 11 (GCC 15.2 של CLion, Debug ו־Release, כולל נתיב בעברית), ושוחק עד הסוף ידנית. פירוט הבדיקות וההגבלות הידועות ב־[`gaps.md`](gaps.md).
1. ✅ שלד: חלון, לולאה, רכיבים, פונקציות יצירה ומערכות.
2. ✅ בלון שנע לאורך המסלול.
3. ✅ מגדל שיורה: Targeting, Attack, Physics, Collision, Pop, Cleanup. כיוון לנקודת המפגש עם הבלון (D38).
4. ✅ כלכלה ובריחה.
5. ✅ חנות והצבה. שיחים וסלעים חוסמים הצבה (D41), וכרטיס הסבר מעל כפתור החנות (D43).
6. ✅ סיבובים, סיום ו־Restart. Restart בכל זמן עם חלון אישור (D39), חלון הוראות בשני עמודים (D44), ובמסך הסיום רק ה־Restart שלו פעיל (D47).
7. ✅ אפקטים ואנימציה, ותצוגת debug של Box2D ב־F1 (D40).

**איזון (D45, D46):** בדיקה קבועה מריצה בוט של "שחקן סביר", שחייב לנצח עם 100 חיים לכל היותר. **עומס** (Windows, build של Debug): הגנה צפופה של 42 מגדלים מנצחת את כל 10 הסיבובים בכ־65 מיקרו־שניות לצעד, ובסיבוב 10 עם הגנה דלילה יש שיא של 671 ישויות חיות בכ־185 מיקרו־שניות לצעד.
