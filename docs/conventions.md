# קונבנציות תכנות

> הכללים מחייבים את שני המפתחים ואת כלי ה־AI (ראו `CLAUDE.md` / `AGENTS.md`). כשכלל מתנגש עם קריאות הקוד, עדיפה הקריאות, ומתעדים את החריגה בהערה.

## 1. שפה ופורמט
- **C++20.** הקוד, השמות וההערות באנגלית. מסמכי `docs/` בעברית.
- **פורמט אוטומטי** לפי `.clang-format` בשורש הריפו: 4 רווחים, סוגריים מסולסלים בשורה חדשה לפונקציות ובאותה שורה לבלוקים, 110 תווים בשורה. מריצים לפני כל commit.
- כל header מתחיל ב־`#pragma once`.
- **סדר includes:** ה־header של הקובץ עצמו, אחר כך headers של הפרויקט, אחר כך `bagel.h`, ספריות חיצוניות (`<SDL3/...>`, `<box2d/...>`), ולבסוף הספרייה הסטנדרטית. שורה ריקה בין קבוצות.
- **אין `using namespace`** ב־headers. בקבצי `.cpp` מותר רק `using namespace bloons;`.
- כל הקוד שלנו נמצא ב־`namespace bloons`.

## 2. שמות
| מה | סגנון | דוגמה |
|---|---|---|
| טיפוסים: struct, enum, רכיבים, מערכות | PascalCase | `PathFollower`, `TargetingSystem` |
| פונקציות ומשתנים | camelCase | `createBloon`, `remainingSeconds` |
| ערכי `enum class` | PascalCase | `LayerKind::Black`, `Phase::Active` |
| טבלאות וקבועים `constexpr` | UPPER_SNAKE_CASE | `LAYERS`, `SIMULATION_STEP_SECONDS` |
| חברים פרטיים במחלקה (נדיר, למשל ב־core) | `_camelCase`, כמו במנוע | `_renderer` |
| קבצים ותיקיות | snake_case | `path_movement_system.cpp` |

- **שמות מלאים ומתארים.** `remainingSeconds` ולא `rem`, `towerPosition` ולא `tp`. החריגים המותרים היחידים: `x`, `y`, `id`, ו־`i` בלולאה של שורה אחת.
- **יחידות בשם** כשהן לא מובנות מאליהן: `cooldownSeconds`, `speedPixelsPerSecond`, `rangePixels`.
- **בוליאנים** כשאלה: `isValid`, `hasTarget`, `leftWasDown`.
- **מערכת** = שם + `System`. **פונקציית יצירה** = `create` + שם הישות. **תגית אירוע** = פועל בעבר או בקשה: `Popped`, `ReachedExit`, `StartRoundRequest`.

## 3. תיעוד
- **בראש כל קובץ:** שורה או שתיים, מה הקובץ מכיל ולאיזה סעיף ב־`docs/` הוא שייך.
- **מעל כל רכיב, מערכת ופונקציית יצירה:** הערת בלוק שמסבירה **מה** הוא עושה ו**למה** הוא בנוי כך. למערכת מוסיפים גם על אילו ישויות היא עוברת (ה־masks), מה היא קוראת ומה היא כותבת.
- **הערות בתוך הקוד** מסבירות **למה**, לא **מה**. `// skip: the bloon was already popped by an earlier projectile this step`, ולא `// loop over bloons`.
- **הטון:** מקצועי, למתכנת שקורא את הקוד. לא סגנון של שיחה.
- **הפניה להחלטה:** כשקוד נראה מוזר בלי ההקשר, מפנים ליומן: `// Immediate destruction, see docs/decisions.md D09`.

דוגמה:
```cpp
// Advances every bloon along the level path and derives its Position from the
// travelled distance. Adds ReachedExit when a bloon passes the last path point.
//   Reads:  PathFollower, Bloon
//   Writes: PathFollower, Position, ReachedExit (tag)
// Bloons are moved by game rules, not by physics (docs/decisions.md D17).
struct PathMovementSystem {
    static void update(float stepSeconds);
};
```

## 4. כללי ECS
1. **רכיב = struct של נתונים בלבד:** בלי מתודות (חוץ מ־default member initializers), בלי ירושה, בלי מצביעים בעלים, בלי `std::string` או `std::vector`. אורך משתנה = מערך בגודל קבוע.
2. **כל רכיב trivially copyable.** נבדק ב־`static_assert` ב־`components.h`. הסיבה: `DynamicBag` מנהל זיכרון עם `malloc`/`realloc`.
3. **רכיב חדש** נרשם במקום אחד: `components/components.h` (רשימת `AllComponents` ו־`StoreType`). ה־`static_assert` על `MaxComponents` חייב לעבור.
   **כוללים רק את `components/components.h`,** לעולם לא קובץ רכיב בודד (D30).
   **גישה למנוע עוברת דרך `core/ecs.h`:** `maskOf`, `forEachEntity`, `findFirstEntity`, `component<T>`, `addTag<T>`, `createEntityChecked`. תבנית של מערכת:
   ```cpp
   void LifetimeSystem::update(float stepSeconds)
   {
       static const bagel::Mask lifetimeMask = maskOf<Lifetime>();   // built once, on first use
       forEachEntity(lifetimeMask, [stepSeconds](bagel::Entity entity) {
           Lifetime& lifetime = component<Lifetime>(entity);
           ...
       });
   }
   ```
4. **מערכת = struct עם פונקציות סטטיות בלבד,** בלי מצב. כל מצב נמצא ברכיב.
5. **לוגיקה רק במערכות.** פונקציית יצירה רק מרכיבה רכיבים ומאתחלת אותם מהטבלאות. היא לא מחליטה החלטות של משחק.
6. **ישויות נוצרות רק דרך `src/entities/`,** עם `createEntityChecked()`. אין `World::createEntity()` מחוץ לשם.
7. **מחיקה רק דרך `DestroyRequest`.** אין קריאה ל־`World::destroyEntity()` מחוץ ל־CleanupSystem.
8. **הפניה לישות** (`EntityId` בתוך רכיב) נבדקת מחדש לפני שימוש: האם ה־mask של הישות עדיין מתאים. במנוע אין generation counter.
9. **masks נבנים בשימוש הראשון** (`static const` מקומי), לא באתחול סטטי. הסיבה: `ComponentInfo<T>::Index` נקבע באתחול דינמי, ואין סדר מובטח ביניהם.
10. **אין משתנים גלובליים או `static` שמשתנים.** נתונים קבועים = `constexpr` ב־`src/data/`.
11. **סוגים = enum + טבלה.** אין `switch` על סוג בתוך מערכת אם אפשר לקרוא שדה מהטבלה.
12. **בלי ירושה ובלי `virtual`.** המרצה נגד הורשה, וב־ECS אין בה צורך.
13. **reference לרכיב לא שורד יצירת ישות שמוסיפה רכיב מאותו סוג.** המערכים של המנוע גדלים ב־`realloc` ויכולים לזוז בזיכרון (D36). אם צריך ערך אחרי שיוצרים ישות, מעתיקים אותו לפני היצירה, או קוראים ל־`component<T>()` שוב אחריה:
    ```cpp
    const Position from = component<Position>(tower);   // copy: createProjectile adds a Position
    createProjectile(world, kind, {from.x, from.y}, direction);
    ```

## 5. המנוע (`engine/bagel.h`)
- **לא משנים את הקובץ.** עדכון = העתקה מחדש מהריפו של המרצה ועדכון הקומיט ב־README (D04).
- משתמשים רק ב־API הציבורי של `bagel::World`, `Mask`, `MaskBuilder`, `StoreType` ו־`ComponentInfo`.
- **הבאג הידוע ב־`DynamicBag::ensure`** (הכפלה אחת): לא מוסיפים רכיב לישות עם id גבוה מאוד בפעם הראשונה בלי לוודא קיבולת. ה־workaround, אם המרצה לא יתקן, יהיה מתועד ב־`core/` (D09).

## 6. ספריות חיצוניות
- **SDL** נקרא רק מ־`core/sdl_context`, מ־InputSystem וממערכות `systems/render/`.
- **Box2D** נקרא רק מ־`core/physics`, מ־`src/entities/` ומהמערכות המסומנות 🧱 ב־`architecture.md`.
- **בדיקת שגיאות:** כל קריאה ל־SDL שמחזירה `bool` או מצביע נבדקת. בכישלון: `logError(...)` עם `SDL_GetError()`.
- **משאבים חיצוניים** (חלון, renderer, טקסטורות, world) מנוהלים ב־RAII ב־`core/`. לכל משאב יש בעלים אחד וסדר שחרור הפוך ליצירה.
- **מוסכמת יחידות:** פיקסלים לוגיים של 1920×1080 בכל מקום, גם ב־Box2D (D25). זוויות בתוך הקוד ברדיאנים. המרה למעלות רק בקריאה ל־SDL.

## 7. ביצועים
המבחן: סיבוב 10, עם מאות בלונים, קליעים ואפקטים בו־זמנית.
1. **אין הקצאות heap בקוד שרץ כל צעד:** אין `new`, ואין `std::vector` שגדל בתוך `update()`. אם צריך מאגר זמני, מקצים אותו פעם אחת עם קיבולת מספיקה.
2. **mask נשלף פעם אחת לפני הלולאה,** לא בכל איטרציה.
3. **reference לרכיב** (`auto& position = World::getComponent<Position>(e)`), לא עותק, כשכותבים.
4. **בלי לוגים ובלי I/O בתוך לולאות חמות.** הלוגר בנוי כ־macro שמתקמפל לכלום ב־Release מתחת לרמה שנקבעה.
5. **שאילתות מרחביות רק דרך Box2D** (broadphase), לא בלולאה מקוננת של כל הזוגות.
6. **`float` ולא `double`** בנתוני משחק.
7. **קודם מודדים, אחר כך מייעלים.** אופטימיזציה שמסבכת את הקוד נכנסת רק עם מדידה, ומתועדת ב־`decisions.md`.
8. **ערך שנגזר רק מטבלה קבועה מחושב פעם אחת, בזמן קומפילציה, לתוך טבלת `constexpr`.** בזמן ריצה רק ניגשים לטבלה, ולא שומרים עותק שלו ברכיב (D49). פונקציית `constexpr` לבדה לא מספיקה: עם ארגומנט של זמן ריצה היא רצה בזמן ריצה. רק משתנה `constexpr` מחייב את הקומפיילר לחשב. דוגמאות: `LEAK_COSTS` ב־`data/bloons.h`, `PATH_POINT_DISTANCES` ב־`data/map.h`.

## 8. נכונות
- **`assert`** לבדיקת הנחות בזמן ריצה (Debug). **`static_assert`** לטבלאות.
- **`enum class` בלבד,** בלי enum לא מוגבל.
- **`const`** בכל מקום שאפשר. פרמטר שלא משתנה הוא `const&` או ערך.
- **אין מספרי קסם במערכות.** כל מספר של משחק נמצא בטבלה ב־`src/data/`.
- **אזהרות:** `-Wall -Wextra -Wpedantic` על הקוד שלנו. מטרה: אפס אזהרות.

## 9. Git
- **`main` הוא ענף האינטגרציה ותמיד מתקמפל ורץ.** פיתוח, תיקוני באגים, שינויי גרפיקה ותיעוד נעשים בענפי עבודה.
- **לפני שינוי ראשון** בודקים `git status --short --branch`. למשימה חדשה פותחים ענף מ־`main` מעודכן, למשל `feature/targeting-system`. למשימה שכבר התחילה חוזרים לענף שלה.
- **אם העבודה כבר החלה על `main` והשינויים עדיין מקומיים**, יוצרים ענף מהעותק הנוכחי עם `git switch -c feature/<task-name>`. השינויים המקומיים עוברים עם העותק לענף העבודה. אם השינויים שייכים למשימה אחרת, משתמשים בעותק עבודה נפרד.
- **הודעת commit באנגלית, בזמן הווה:** `Add TargetingSystem with Box2D range query`. שורה ראשונה עד 72 תווים.
- **בסיום העבודה פותחים Pull Request ל־`main`.** מסכמים את השינוי ואת הבדיקות שבוצעו. ממזגים דרך ה־PR אחרי build נקי ב־Debug וב־Release, הרצה קצרה והבדיקות הרלוונטיות. שינוי בתכנון מעדכן באותו commit את `docs/`.
- **לפני הגשה:** build מאפס ב־CLion, ריצה מלאה של 10 סיבובים, ויצירת Release בגיטהאב.
- **לא נכנסים לריפו:** תיקיות build, `.idea/` ו־`CMakeUserPresets.json`.

## 10. בדיקות
- `tests/` הוא target נפרד (`BLOONS_BUILD_TESTS`, כבוי כברירת מחדל).
- **בודקים פונקציות טהורות:** מיקום על המסלול לפי מרחק, עלות בריחה, תקינות הטבלאות, חוקיות הצבה.
- באג שנמצא מקבל בדיקה לפני התיקון, אם אפשר.

## 11. עבודה עם כלי AI
- `CLAUDE.md` ו־`AGENTS.md` מפנים למסמך הזה ול־`architecture.md`.
- כל קוד שנוצר ב־AI עובר קריאה מלאה לפני commit. **בשיחה עם המרצה צריך להסביר כל שורה.**
- החלטת תכנון שהתקבלה תוך כדי עבודה עם AI נרשמת ב־`decisions.md`.
