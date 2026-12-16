# פרומפטים ל־assets — מה לבקש מכלי ה־AI

> המסמך משלים את [`assets-guide.md`](assets-guide.md), שמגדיר את המוסכמות (גדלים, שמות, כיוון, שקיפות). כאן יש **פרומפט מוכן לכל asset**, בשלושה חלקים:
> - **A. חובה (25):** כל מה שהמשחק טוען היום. בהגשה נשארה הגרפיקה הנוכחית (D48), והפרומפטים מוכנים להחלפה עתידית.
> - **B. שיפורים:** לא חובה, אבל ייפו את המשחק. כל אחד דורש שינוי קוד קטן, שמפורט לידו.
> - **C. לעתיד:** לא נחוצים לדמו. מוכנים למקרה שנרחיב את המשחק.
>
> הפרומפטים באנגלית, כי כלי תמונות מבינים אותה הכי טוב. ההסברים בעברית.

---

## 0. איך עובדים

### 0.1 התהליך לכל asset
1. **שיחה חדשה עם הכלי:** שולחים פעם אחת את **P0 (הקשר)**.
2. **עוגן סגנון:** את A13 (בלון) ואת A14 (קוף) מייצרים **ראשונים**. אחרי שהם מאושרים, **מצרפים אותם כתמונת רפרנס לכל בקשה אחרת** ומוסיפים: `Match the art style of the attached reference images exactly.` זה הדבר שהכי משפיע על עקביות הסגנון.
3. **שולחים את הפרומפט** של ה־asset. כל פרומפט עומד בפני עצמו.
4. **שומרים את המקור** בגודל המלא שהכלי החזיר. `assets_src/<תיקייה>/` יכולה לשמש להכנה מקומית, ואת המקורות שומרים בארכיון מחוץ לריפו לפני commit.
5. **מתאימים לגודל המשחק** עם הכלי שלנו (הפקודה רשומה לכל asset):
   ```
   python tools/asset_tool.py fit  <מקור> <יעד>            # תמונה אחת
   python tools/asset_tool.py sheet <יעד> <frame0> <frame1> ...   # גיליון מ־frames נפרדים
   ```
   הכלי קורא את הגודל ומספר ה־frames מ־`src/data/sprites.h`, וכותב ל־`assets/`.
6. **בודקים:** `python tools/asset_tool.py check` (גודל, שקיפות, frames ריקים), ואז מריצים את המשחק.
7. **מעדכנים סטטוס** בטבלאות כאן וב־`assets-guide.md`.

### 0.2 גיליונות אנימציה (sprite sheets)
כלי AI מתקשים לצייר כמה frames עקביים בתמונה אחת. שתי דרכים:
- **דרך א' (מהירה):** הפרומפט מבקש את כל ה־frames בשורה אחת. אחרי זה `fit` לגיליון השלם. אם frame אחד יצא לא טוב: `split`, מתקנים אותו ובונים מחדש עם `sheet`.
- **דרך ב' (עקבית יותר, מומלצת למגדלים):** מבקשים קודם את frame 0 לבד. לכל frame הבא מצרפים את frame 0 ומבקשים: `Same image, same position and size, only change: <the change>`. בסוף בונים עם `sheet`.

### 0.3 כשהכלי לא מצליח לייצר רקע שקוף
מבקשים: `Solid flat magenta background (#FF00FF), no gradient, no shadow on the background.`, ואז מוסיפים לפקודה `--key FF00FF`.

### 0.4 כללים לכל הבקשות
- **מקוריות:** המשחק בהשראת Bloons TD, אבל **לא מעתיקים** דמויות, לוגואים או עיצובים של משחק קיים. כל פרומפט כולל `original design`.
- **אין טקסט בתמונות בכלל.** מילים ומספרים נכתבים בפונט הסטנדרטי (DejaVu Sans Bold, D34) עם `asset_tool.py text` / `digits`.
- **מה שמסתובב במשחק** (מגדלים, חץ) **פונה למעלה.**
- **גודל יצירה:** מבקשים את היחס שרשום בכל asset, ברזולוציה הגבוהה ביותר שהכלי נותן. הכלי שלנו מקטין.

### 0.5 מקרא סטטוס
`זמני` = placeholder בריפו · `נוצר` = יש מקור ב־`assets_src/` · `נבדק` = עבר `check` והורץ במשחק · `בריפו` = commit · `לא התחיל`

---

## P0 — פרומפט הקשר (שולחים פעם אחת בתחילת כל שיחה)

```text
I am making the art for a small 2D tower-defense game (C++/SDL3, a university course project),
inspired by casual balloon-popping tower-defense games. All designs must be ORIGINAL: do not copy
characters, logos or designs from any existing game. I will ask for assets one at a time.
Keep this context for every following request.

THE GAME
- Top-down map: bright grass, one winding dirt path, and 2-3 small lakes beside the path.
- Balloons float along the path in layers: white splits into 4 black, black into 4 yellow,
  yellow into 2 blue, blue becomes red, red disappears. The game tints ONE white balloon
  sprite to get every color.
- Towers: a dart-throwing monkey and a bomb cannon on land; a monkey in a small boat and a
  cannon on a boat on water. Each tower also has a "fast" premium version: the same tower
  visibly upgraded (gold trim, polished metal, small extra details).
- A wooden side panel shows money, lives and round, a shop of 8 towers and a start button.

ART DIRECTION (every asset)
- Bright, friendly 2D cartoon style, thick dark-brown outlines (about 3-4 px at 128 px size),
  simple cel shading with one highlight and one shadow tone, saturated colors.
- Strict top-down (bird's-eye) view for everything that sits on the map.
- PNG with a REAL transparent background (alpha) unless I say "opaque".
  No checkerboard pattern, no white box, no drop shadow outside the object.
- No text, letters or numbers unless the request explicitly asks for text.
- Anything that rotates in the game (towers, dart) faces STRAIGHT UP (north).
- Centered object with a small even margin; nothing touches the image edges.

SPRITE SHEETS
- Frames in ONE horizontal row, all exactly the same size, no gaps, no borders.
- The object stays at exactly the same position and scale in every frame; only the animated
  part changes.

Reply "ready" and wait for the first request.
```

---

## A. חובה: מה שהמשחק טוען היום (25)

### מפה ופאנל

#### A1 — `maps/map_meadow.png` · מפה
| | |
|---|---|
| גודל במשחק | 1440×1080, **אטום** |
| יחס ליצירה | 4:3 |
| סטטוס | זמני |
| פקודה | `python tools/asset_tool.py fit assets_src/maps/map.png maps/map_meadow.png --mode cover` |

**חשוב:** הקוד יודע איפה המסלול והאגמים לפי `src/data/map.h`. כדי שהמפה החדשה תתאים בלי לסמן אותה מחדש, **מצרפים את המפה הזמנית (`assets/maps/map_meadow.png`) כתמונת layout**. אם המסלול או האגמים זזים, צריך לסמן מחדש את `map.h` (`assets-guide.md` §7).

```text
Repaint the attached layout image as the final game map, opaque PNG, 4:3, as large as possible.
KEEP THE LAYOUT EXACTLY: the dirt path must follow the same route, the same width and the same
corners as in the attached image, and the three lakes must stay at the same positions and sizes.
Original design, bright cartoon style with thick dark-brown outlines, strict top-down view.

- Grass: lush, bright green, with subtle texture and a few lighter patches.
- Dirt path: light sandy brown with darker edges, a few small pebbles and wheel-track details,
  rounded corners exactly where the layout has them. It enters at the left edge and leaves at the
  right edge.
- Lakes: clear blue water with a lighter center, soft foam ring and a sandy or grassy bank.
  Keep their outline simple and roughly round/octagonal, as in the layout.
- Forests: the attached layout has TWO dense forest areas (clusters of dark-green tree crowns,
  top-down). Keep them exactly where they are and the same size: towers cannot be built there.
- Decorations: keep the bushes and rocks of the attached layout exactly where they are and about
  the same size (towers cannot be built on them). Do not add other bushes or rocks; flat flower
  patches are fine, ONLY on grass and away from the path, the lakes and the forests. Keep the
  remaining grass areas open next to the path for building towers.
- No balloons, no towers, no UI, no text.
```
**Checklist:** המסלול רציף ובאותו מקום · שלושת מקווי המים ושני היערות במקום ובאותו גודל · אין קישוט על המסלול, במים או ביערות · השיחים והסלעים במקום של ה־layout (בודקים עם F1 מול `OBSTACLES`) · יש שטחי דשא פנויים ליד המסלול.

**תיאור ה־layout במילים** (גיבוי, אם הכלי לא מקבל תמונה). קואורדינטות באחוזים, מהפינה השמאלית העליונה (D33, `game-design.md` §2.1):
- **המסלול** (רוחב כ־6% מרוחב התמונה): נכנס בשפה השמאלית ב־17% גובה, ואז:
  - ימינה עד 21% רוחב
  - למטה עד 48% גובה
  - שמאלה עד 8%
  - למטה עד 81%
  - ימינה עד 36%
  - למעלה עד 31%
  - ימינה עד 53%
  - למטה עד 65%
  - ימינה עד 69%
  - למעלה עד 15%
  - ימינה עד 87.5%
  - למטה עד 87%
  - שמאלה עד 62.5%
  - למטה, אל מחוץ לשפה התחתונה
- **מים** (מרכז; רוחב × גובה ביחס לרוחב ולגובה התמונה):
  - **בריכה:** (10%, 32%), 8% × 11%
  - **אגם מרכזי:** (61%, 45%), 10% × 13%
  - **אגם ארוך:** (78%, 52%), 10% × 43%, מאורך אנכית
- **יערות** (מלבנים): x 12–23%, y 56–76% · x 49–66%, y 4–23%

#### A2 — `ui/ui_panel.png` · רקע פאנל הצד
| גודל | 480×1080, **אטום** · יחס ליצירה 9:16 · `fit ... ui/ui_panel.png --mode cover` · זמני |
|---|---|

```text
Opaque vertical UI background panel, 9:16, as large as possible. Original design, cartoon game UI
style with thick dark-brown outlines.
A tall panel of warm wooden planks running horizontally, with a darker carved wooden frame along
the left edge only (this edge borders the game map). The plank area must stay fairly plain and
evenly lit, because buttons, icons and numbers are drawn on top of it: subtle wood grain only,
no knots or strong details in the middle. No text, no icons.
```

#### A3 — `ui/ui_shop_button.png` · מסגרת כפתור חנות
| גודל | 210×185 (D42) · יחס ≈ 8:7 · `fit ... ui/ui_shop_button.png` · זמני |
|---|---|

```text
Single UI button background, nearly square (8:7), transparent background. Original design, cartoon game UI style,
thick dark-brown outline.
A rounded rectangle made of light polished wood (or light parchment) with a darker wooden frame
about 6% of the width, slight bevel and a soft highlight along the top edge.
The inner area must be plain and empty: a tower icon and a price are drawn on it by the game.
No text, no icon.
```

#### A4 — `ui/ui_start_sheet.png` · כפתור התחלת סיבוב (2 frames)
| גודל | 2 × 180×76 (D42) · יחס frame ≈ 2.4:1 · דרך ב' · `sheet ui/ui_start_sheet.png f0.png f1.png` · זמני |
|---|---|

- **frame 0** = רגיל.
- **frame 1** = לחוץ/לא פעיל. המשחק מציג אותו בזמן סיבוב, ואז גם מאפיר אותו.

```text
Wide UI button, about 3:1, transparent background. Original design, cartoon game UI style, thick
dark-brown outline. A rounded green button (fresh leaf green) with a big white "play" triangle
icon in the center, a light top highlight and a darker bottom edge for depth. No text.
```
frame 1, עם frame 0 מצורף:
```text
Same button, same size and position, pressed state: darker green, no top highlight, the button
face shifted slightly down, icon unchanged.
```

#### A5 — `ui/ui_restart_sheet.png` · כפתור "שחק שוב" (2 frames)
| גודל | 2 × 300×96 · כמו A4 · זמני |
|---|---|

```text
Wide UI button, about 3:1, transparent background. Original design, cartoon game UI style, thick
dark-brown outline. A rounded orange button with a big white circular "restart" arrow icon in the
center, light top highlight, darker bottom edge. No text.
```
frame 1: אותו נוסח כמו ב־A4 ("pressed state: darker orange...").

#### A6 — `ui/ui_icon_coin.png` · מטבע · 48×48 · יחס 1:1 · זמני
```text
Small game icon, 1:1, transparent background. Original design, cartoon style, thick dark-brown
outline: a shiny gold coin seen from the front with a raised rim and a white shine highlight.
No symbol or text on it. Must stay readable at 48 px.
```

#### A7 — `ui/ui_icon_heart.png` · לב (חיים) · 48×48 · זמני
```text
Small game icon, 1:1, transparent background. Original design, cartoon style, thick dark-brown
outline: a plump red heart with a white shine highlight. Readable at 48 px.
```

#### A8 — `ui/ui_icon_round.png` · דגל (סיבוב) · 48×48 · זמני
```text
Small game icon, 1:1, transparent background. Original design, cartoon style, thick dark-brown
outline: a small red pennant flag on a wooden pole, waving slightly. Readable at 48 px.
```

#### A9 — `ui/ui_range_ring.png` · עיגול טווח · 512×512 · זמני (אופציונלי)
המשחק מגדיל את העיגול לטווח של המגדל וצובע אותו בירוק או באדום. **הגרסה הזמנית, שצוירה בקוד, מספיקה.** אם רוצים יותר סגנון:
```text
1:1, transparent background. A perfectly round ring that fills the image edge to edge: a solid
white outline about 1.5% of the width, a very faint white fill inside (about 20% opacity),
optionally a subtle dashed inner ring. Pure white and grey only (the game tints it).
No other content.
```

#### A10 — `ui/ui_banner_victory.png` · באנר ניצחון · 900×300 · יחס 3:1 · זמני
הטקסט נכתב בפונט הסטנדרטי (D34). ה־AI מצייר **באנר בלי טקסט**:
```text
Wide banner, 3:1, transparent background. Original design, cartoon game UI style, thick
dark-brown outline. A festive wooden banner with gold trim and ribbon ends, small stars and
confetti around it. The center of the banner is a plain, evenly colored area for a word that will
be added later. NO text, no letters.
```
מוסיפים את המילה:
```
python tools/asset_tool.py text assets_src/ui/banner_victory.png ui/ui_banner_victory.png "VICTORY!" --fill FFD54F
```

#### A11 — `ui/ui_banner_defeat.png` · באנר הפסד · 900×300 · זמני
```text
Wide banner, 3:1, transparent background. Original design, cartoon game UI style, thick
dark-brown outline. A darker, slightly cracked wooden banner with a few deflated balloon scraps
hanging from it. The center is a plain area for a word added later. NO text, no letters.
```
```
python tools/asset_tool.py text assets_src/ui/banner_defeat.png ui/ui_banner_defeat.png "DEFEAT" --fill EF5350
```

#### A12 — `fonts/font_digits_sheet.png` · ספרות (12 frames של 48×64)
**הוחלט (D34): בלי AI.** הגיליון נוצר מהפונט הסטנדרטי שבריפו:
```
python tools/asset_tool.py digits --fill FFFFFF --stroke 1E140A
```

### בלון ומגדלים

#### A13 — `sprites/bloon_base.png` · בלון · 72×72 · יחס 1:1 · **ראשון לייצור**
```text
Single game sprite, 1:1, transparent background. Original design, cartoon style, thick
dark-brown outline, seen from above at a slight angle. A round party balloon with a small knot
at the bottom, filling about 85% of the image, centered.
IMPORTANT: WHITE and light-grey ONLY (grey shading, white shine highlight). No color at all:
the game tints it red, blue, yellow, black or white.
```
**Checklist:** אין שום צבע · ברק לבן ברור · קריא כשהוא צבוע בשחור, כלומר יש צל אפור בהיר.

#### A14 — `sprites/tower_dart_monkey_sheet.png` · קוף חצים (4 × 112×112) · **שני לייצור**
| דרך ב' · `sheet sprites/tower_dart_monkey_sheet.png f0..f3` · זמני |
|---|

**frame 0** הוא הספרייט הסטטי ואייקון החנות. frames 1–3 מוכנים לאנימציית ירי (`gaps.md`).
```text
Game sprite, 1:1, transparent background. Original design (not based on any existing game
character), cartoon style, thick dark-brown outline, STRICT TOP-DOWN view.
A cute brown monkey seen from directly above, FACING UP (north): we see the top of its head,
shoulders and arms, the tail curling behind. It holds a dart in its right hand, arm relaxed.
Centered, filling about 80% of the image.
```
frames 1–3, עם frame 0 מצורף:
```text
Same monkey, same position, scale and facing, only the throwing arm changes:
frame 1: arm pulled back behind the shoulder, ready to throw.
frame 2: arm stretched forward (up), dart just leaving the hand.
frame 3: follow-through, arm coming back down, hand empty.
```

#### A15 — `sprites/tower_dart_monkey_fast_sheet.png` · קוף חצים מהיר (4 frames)
מצרפים את A14 (כל frame בנפרד):
```text
Same monkey, same pose, position and scale as the attached frame, but as a premium "fast"
version: gold headband, gold wrist guards, a small gold star on the chest, slightly more
determined expression. Keep it clearly the same character.
```

#### A16 — `sprites/tower_bomb_cannon_sheet.png` · תותח (4 × 112×112)
```text
Game sprite, 1:1, transparent background. Original design, cartoon style, thick dark-brown
outline, STRICT TOP-DOWN view. A black iron cannon on a round wooden turntable base, seen from
directly above, the barrel POINTING UP (north), centered, filling about 80% of the image.
```
frames 1–3, עם frame 0 מצורף:
```text
Same cannon, same base position and scale, only the barrel changes:
frame 1: barrel recoiled slightly back toward the base.
frame 2: barrel back in place with a small orange muzzle flash at its tip.
frame 3: idle with a small puff of grey smoke at the tip.
```

#### A17 — `sprites/tower_bomb_cannon_fast_sheet.png` · תותח מהיר (4 frames)
```text
Same cannon, same position and scale as the attached frame, but as a premium "fast" version:
polished dark steel barrel with gold bands, reinforced gold-trimmed base, small rivets.
Clearly the same tower.
```

#### A18 — `sprites/tower_monkey_boat_sheet.png` · סירת קוף (4 frames)
```text
Game sprite, 1:1, transparent background (NO water around the boat). Original design, cartoon
style, thick dark-brown outline, STRICT TOP-DOWN view. A small wooden rowing boat seen from
directly above, bow POINTING UP (north), with a brown monkey sitting in the middle holding a dart
(the same monkey design as the attached reference). Boat and monkey centered, filling about 80%.
```
frames 1–3: כמו ב־A14 ("only the throwing arm changes..."), והסירה לא זזה.

#### A19 — `sprites/tower_monkey_boat_fast_sheet.png` · סירת קוף מהירה
```text
Same boat and monkey, same position and scale, premium "fast" version: polished boat with gold
trim and a small gold-and-white sail or flag at the bow; the monkey wears the gold headband of the
fast dart monkey. Clearly the same tower.
```

#### A20 — `sprites/tower_cannon_boat_sheet.png` · סירת תותח (4 frames)
```text
Game sprite, 1:1, transparent background (NO water). Original design, cartoon style, thick
dark-brown outline, STRICT TOP-DOWN view. A small sturdy wooden boat, bow POINTING UP (north),
carrying a black iron cannon on a turntable in its middle, barrel pointing forward (up).
Centered, filling about 80%.
```
frames 1–3: כמו ב־A16 (רתע, הבזק, עשן), והסירה לא זזה.

#### A21 — `sprites/tower_cannon_boat_fast_sheet.png` · סירת תותח מהירה
```text
Same cannon boat, same position and scale, premium "fast" version: armored hull plates with gold
rivets, polished steel cannon with gold bands. Clearly the same tower.
```

### קליעים ואפקטים

#### A22 — `sprites/projectile_dart.png` · חץ · 24×72 · יחס 1:3 · זמני
```text
Single game sprite, tall 1:3, transparent background. Original design, cartoon style, thin
dark-brown outline, top-down. A throwing dart POINTING STRAIGHT UP: grey metal tip at the top,
thin wooden shaft, small red feather fletching at the bottom. Centered, filling the height.
```

#### A23 — `sprites/projectile_bomb.png` · פצצה · 48×48 · זמני
```text
Single game sprite, 1:1, transparent background. Original design, cartoon style, thick
dark-brown outline. A round black cartoon bomb with a white shine highlight and a short lit fuse
with a tiny yellow spark. Centered, readable at 48 px.
```

#### A24 — `sprites/fx_pop_sheet.png` · פיצוץ בלון (6 × 144×144)
דרך א' (גיליון שלם, יחס 6:1) או דרך ב'.
```text
Sprite sheet: 6 frames in one horizontal row, each frame square, no gaps, transparent background.
Cartoon style. A balloon popping: a jagged burst/star shape with small shards flying outward,
centered in every frame. WHITE and light grey ONLY (the game tints it to the balloon's color).
frame 0: small burst. frames 1-2: biggest burst, shards start flying.
frames 3-4: burst shrinks, shards further out and smaller. frame 5: a few faint shards, almost gone.
No text.
```

#### A25 — `sprites/fx_explosion_sheet.png` · פיצוץ פצצה (6 × 224×224)
הקוטר בגיליון תואם לרדיוס הפגיעה של פצצה (105px), ולכן הפיצוץ צריך למלא כמעט את כל ה־frame בשיא.
```text
Sprite sheet: 6 frames in one horizontal row, square frames, no gaps, transparent background.
Cartoon style with thick outlines, top-down. A bomb explosion centered in every frame:
frame 0: small bright yellow-white flash. frames 1-2: orange-yellow fireball growing until it
almost fills the frame. frame 3: fireball breaking into orange flames and dark grey smoke puffs.
frames 4-5: grey smoke puffs drifting outward and fading; frame 5 nearly invisible.
```

---

## B. שיפורים אופציונליים: ייפו את המשחק

> כל asset כאן **עדיין לא נטען במשחק**. השימוש בו דורש:
> 1. שורה חדשה ב־`TEXTURES` (`src/data/sprites.h`).
> 2. ערך חדש ב־`TextureId`.
> 3. שינוי הקוד שמתואר ליד ה־asset.
>
> אחרי הוספת השורה, `asset_tool.py` יודע לבדוק ולהתאים גם אותו.

| # | קובץ | גודל | למה | שינוי קוד נדרש | סטטוס |
|---|---|---|---|---|---|
| B1 | `sprites/fx_shadow.png` | 96×48 | צל רך מתחת לבלונים ולמגדלים, נותן עומק | RenderSystem מציירת צל לכל Sprite בשכבות Bloons ו־Towers (או שדה `hasShadow` ב־Sprite) | לא התחיל |
| B2 | `ui/ui_shop_button_sheet.png` | 3 × 210×185 | רגיל / hover / נבחר | Pointer שומר hover, ו־ButtonSystem בוחרת frame | לא התחיל |
| B3 | `ui/ui_hud_plate.png` | 260×64 | לוחית רקע למספרי ה־HUD | 3 ישויות Decoration ב־`createHud` | לא התחיל |
| B4 | `ui/ui_title_plaque.png` | 440×120 | שלט עם שם המשחק בראש הפאנל (טקסט מ־`asset_tool.py text`) | Decoration אחת, והזזת ה־HUD למטה ב־`data/ui.h` | לא התחיל |
| B5 | `sprites/fx_leak_sheet.png` | 6 × 160×160 | הבזק אדום כשבלון בורח | `createEffect(Leak)` ב־LeakSystem | לא התחיל |
| B6 | `sprites/fx_place_sheet.png` | 6 × 160×160 | ענן אבק כשמציבים מגדל | `createEffect(Place)` ב־PlacementSystem | לא התחיל |
| B7 | `sprites/fx_splash_sheet.png` | 6 × 160×160 | התזת מים כשמציבים סירה | כמו B6, לפי `terrain` | לא התחיל |
| B8 | `sprites/fx_water_shimmer_sheet.png` | 8 × 256×256 | נצנוץ מונפש על האגמים | Decoration לכל אגם, עם Animation בלולאה (שדה `loops` ב־Animation) | לא התחיל |
| B9 | `ui/ui_cursor_sheet.png` | 2 × 48×48 | סמן מצויר (רגיל / לחיצה) | `SDL_HideCursor`, ו־Sprite על ישות ה־Cursor | לא התחיל |
| B10 | `ui/ui_banner_round.png` | 700×160 | באנר "ROUND" קצר בתחילת סיבוב | Effect עם Lifetime ב־RoundStartSystem, ומספר מ־HUD | לא התחיל |
| B11 | `ui/ui_tooltip.png` | 360×200 | חלונית מידע על מגדל בחנות (טווח, קצב) | HudSystem מציירת אותה בזמן hover | לא התחיל |
| B12 | `sprites/fx_pop_word_sheet.png` | 4 × 128×96 | המילה "POP!" קופצת מדי פעם | אפקט אקראי ב־PopSystem | לא התחיל |
| B13 | `ui/app_icon.png` | 256×256 | אייקון לחלון ולשורת המשימות | `SDL_SetWindowIcon` ב־`SdlContext` | לא התחיל |
| B14 | `ui/ui_title_background.png` | 1920×1080 אטום | מסך פתיחה | Phase חדש (`Title`) וכפתור "Play" | לא התחיל |

### B1 — `fx_shadow.png`
```text
1:2 wide, transparent background. A soft, blurry, dark grey ellipse shadow (like the shadow of a
floating object on grass), darkest in the center, fading to fully transparent at the edges,
about 40% maximum opacity. No outline, nothing else.
```
### B2 — `ui_shop_button_sheet.png` (3 frames, דרך ב', עם A3 מצורף)
```text
Same shop button as the attached image, same size and position.
frame 1 (hover): slightly brighter wood and a thin glowing light-yellow outline.
frame 2 (selected): pressed-in look, darker inner area and a gold outline.
```
### B3 — `ui_hud_plate.png`
```text
Wide UI plate, about 4:1, transparent background. Original design, cartoon game UI style, thick
dark-brown outline: a rounded dark wooden plate with a lighter inner bevel, plain inner area for
white numbers. No text, no icons.
```
### B4 — `ui_title_plaque.png`
```text
Wide UI sign, about 11:3, transparent background. Original design, cartoon style, thick
dark-brown outline: a carved wooden sign with two small red balloons tied to its corners and a
plain center area for the title (added later with the standard font). NO text.
```
אחר כך: `python tools/asset_tool.py text <מקור> ui/ui_title_plaque.png "<GAME TITLE>"` (אחרי שהשורה נוספה ל־`sprites.h`).
### B5 — `fx_leak_sheet.png`
```text
Sprite sheet, 6 square frames in one row, transparent background, cartoon style. A red warning
pulse: a red ring with a small exclamation-free burst that expands from the center and fades,
frame 5 almost invisible. Red, white and dark red only. No text.
```
### B6 — `fx_place_sheet.png`
```text
Sprite sheet, 6 square frames in one row, transparent background, cartoon style, top-down.
A ring of light-brown dust puffs bursting outward from the center as if something heavy landed,
growing then fading; frame 5 almost invisible.
```
### B7 — `fx_splash_sheet.png`
```text
Sprite sheet, 6 square frames in one row, transparent background, cartoon style, top-down.
A ring of white-blue water splash droplets and foam bursting outward from the center, growing
then fading; frame 5 almost invisible.
```
### B8 — `fx_water_shimmer_sheet.png`
```text
Sprite sheet, 8 square frames in one row, transparent background. Small white sparkles and thin
light-blue ripple arcs scattered inside a circular area, gently moving and twinkling so the
8 frames loop seamlessly (frame 7 leads back into frame 0). Low opacity (about 50%), no outline,
no water fill.
```
### B9 — `ui_cursor_sheet.png`
```text
Sprite sheet, 2 square frames in one row, transparent background, cartoon style, thick
dark-brown outline. A white cartoon pointing hand; the tip of the index finger is at the TOP-LEFT
corner of each frame (that point is the click position).
frame 0: normal. frame 1: clicking, hand slightly pressed with three short click lines.
```
### B10 — `ui_banner_round.png`
```text
Wide banner, about 4:1, transparent background, cartoon game UI style, thick dark-brown outline:
a ribbon banner in warm red with a plain center. NO text (the word "ROUND" is added with the
standard font, and the game draws the number).
```
### B11 — `ui_tooltip.png`
```text
UI panel, about 9:5, transparent background, cartoon style, thick dark-brown outline: a parchment
note with slightly curled corners and a small pointer triangle at the bottom center. Plain inner
area. No text.
```
### B12 — `fx_pop_word_sheet.png`
```text
Sprite sheet, 4 frames in one row (each 4:3), transparent background, comic style: a small
jagged white burst shape with a dark outline, plain center (the word "POP!" is added with the
standard font on each frame). frame 0: small, frame 1: big, frame 2: slightly smaller, frame 3: faded.
```
### B13 — `app_icon.png`
```text
App icon, 1:1, transparent background, cartoon style, thick dark-brown outline: a cluster of
three balloons (red, blue, yellow) with a dart flying toward them. Original design, no text,
readable at 32 px.
```
### B14 — `ui_title_background.png`
```text
Opaque 16:9 title-screen illustration, cartoon style: a sunny meadow seen from a low angle with a
winding dirt path, colorful balloons floating in the sky and a monkey tower silhouette on a hill.
Leave the upper-center third calm (sky) for a title and the lower-center for a "Play" button.
Original design, no text.
```

---

## C. לעתיד: לא נחוצים לדמו

> רעיונות להרחבה, לפי `game-design.md` §9 (מחוץ להיקף). השמות הם הצעה. כל אחד ייכנס ל־`TEXTURES` רק אם הפיצ'ר ייכנס.

| # | קובץ | גודל | שייך לפיצ'ר |
|---|---|---|---|
| C1 | `ui/ui_icon_upgrade_range.png`, `_rate.png`, `_power.png` | 64×64 | שדרוגי מגדלים |
| C2 | `ui/ui_button_upgrade_sheet.png`, `ui/ui_button_sell_sheet.png` | 2 × 200×72 | שדרוג ומכירה |
| C3 | `ui/ui_selected_ring.png` | 256×256 | בחירת מגדל קיים |
| C4 | `sprites/tower_ice_sheet.png` (+ `_fast`) | 4 × 112×112 | מגדל קרח (מאט/מקפיא) |
| C5 | `sprites/tower_spike_sheet.png` (+ `_fast`) | 4 × 112×112 | מגדל קוצים (8 כיוונים) |
| C6 | `sprites/tower_sniper_sheet.png` (+ `_fast`) | 4 × 112×112 | קוף צלף (טווח אינסופי) |
| C7 | `sprites/projectile_ice.png`, `projectile_spike.png`, `fx_sniper_trail.png` | 24×72 / 32×32 / 32×128 | קליעים למגדלים החדשים |
| C8 | `sprites/fx_frozen_overlay.png` | 72×72 | בלון קפוא |
| C9 | `sprites/bloon_camo_overlay.png` | 72×72 | בלון מוסווה (רק מגדלים מסוימים רואים) |
| C10 | `sprites/bloon_metal.png` | 72×72 | בלון מתכת (חסין לחצים) |
| C11 | `sprites/bloon_ceramic_sheet.png` | 3 × 80×80 | בלון קרמי עם 3 שלבי סדקים |
| C12 | `sprites/boss_blimp_sheet.png` | 4 × 320×160 | בוס: ספינת אוויר עם 4 שלבי נזק |
| C13 | `maps/map_desert.png`, `maps/map_snow.png` | 1440×1080 | מפות נוספות |
| C14 | `ui/ui_icon_speed_sheet.png`, `ui_icon_pause.png`, `ui_icon_settings.png` | 2 × 64 / 64 / 64 | מהירות ×2, השהיה, הגדרות |
| C15 | `sprites/fx_confetti_sheet.png` | 8 × 256×256 | חגיגת ניצחון |

### C4 — מגדל קרח
```text
Game sprite, 1:1, transparent background. Original design, cartoon style, thick dark-brown
outline, STRICT TOP-DOWN view, FACING UP. A small round tower made of pale blue ice blocks with a
glowing frost crystal on top, tiny snowflakes around it. Centered, filling about 80%.
```
frames 1–3: `the crystal charges (brighter), releases a ring of frost, then calms down.` · fast: `gold-rimmed ice blocks, larger crystal.`
### C5 — מגדל קוצים
```text
Game sprite, 1:1, transparent background. Original design, cartoon style, thick dark-brown
outline, STRICT TOP-DOWN view. A small round metal turret with 8 short spike launchers evenly
around its rim (like a compass), a dark center hatch. Centered, filling about 80%.
```
### C6 — קוף צלף
```text
Game sprite, 1:1, transparent background. Original design, cartoon style, thick dark-brown
outline, STRICT TOP-DOWN view, FACING UP. A monkey in a green camouflage cap lying prone behind a
long rifle that points straight up. Centered, filling about 80%.
```
### C7 — קליעים חדשים
```text
(ice) Tall 1:3 sprite, transparent: a sharp pale-blue ice shard pointing up, white highlight.
(spike) 1:1 sprite, transparent: a small steel spike/caltrop, top-down.
(sniper trail) Tall 1:4 sprite, transparent: a thin white-yellow streak fading to transparent at
the bottom, for a bullet trail pointing up.
```
### C8 — שכבת קרח על בלון
```text
1:1, transparent background, same framing as the balloon sprite: a semi-transparent crust of pale
blue ice covering a round balloon shape (only the ice, no balloon), with white frost edges and a
few icicles at the bottom.
```
### C9 — שכבת הסוואה
```text
1:1, transparent background, same framing as the balloon sprite: a camouflage pattern (dark green,
olive and brown blotches) clipped exactly to a round balloon shape, about 70% opacity, no outline.
```
### C10 — בלון מתכת
```text
Single game sprite, 1:1, transparent background, cartoon style, thick dark-brown outline: the same
balloon shape as the attached reference but made of dull grey metal with rivets and a sharp steel
shine. Not tinted by the game, so use its own colors.
```
### C11 — בלון קרמי (3 frames)
```text
Same balloon shape, 1:1, transparent: a brown glazed ceramic balloon.
frame 0: intact, shiny. frame 1: a few cracks. frame 2: heavily cracked, a chip missing.
```
### C12 — בוס ספינת אוויר (4 frames)
```text
Game sprite, 2:1, transparent background. Original design, cartoon style, thick dark-brown
outline, top-down: a big oval blue airship balloon with fins at the back and a small gondola,
pointing RIGHT (the direction it travels). Do not copy any existing game's blimp design.
frame 0: intact. frames 1-3: increasing patches, dents and torn spots.
```
### C13 — מפות נוספות
אותו פרומפט כמו A1, עם תמונת layout חדשה (מציירים layout זמני בכלי שלנו, ואז מסמנים ב־`map.h` של המפה):
```text
... (desert) sand dunes and cracked earth instead of grass, cacti and rocks as decorations,
oases instead of lakes ...
... (snow) snowy field instead of grass, pine trees and snowmen as decorations, frozen-edged
ponds instead of lakes ...
```
### C14 — אייקוני שליטה
```text
Small game icons, 1:1 each, transparent background, cartoon style, thick dark-brown outline,
white symbols on round wooden buttons:
(speed sheet, 2 frames) frame 0: single "play" arrow; frame 1: double fast-forward arrows.
(pause) two vertical bars. (settings) a gear.
```
### C15 — קונפטי
```text
Sprite sheet, 8 square frames in one row, transparent background, cartoon style: colorful
confetti pieces and streamers bursting upward from the bottom center, spreading and falling,
fading out by frame 7.
```
