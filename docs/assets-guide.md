# מדריך Assets — גרפיקה שנוצרת בכלי AI

> כל asset במשחק נוצר לפי המסמך הזה. **הפרומפטים המוכנים לכל asset** (חובה, שיפורים ולעתיד) נמצאים ב־[`asset-prompts.md`](asset-prompts.md). **הכלי שמתאים תמונה לגודל של המשחק ובודק את כל ה־assets** הוא `tools/asset_tool.py`. הוא ממשיך את `ASSET_PROMPTS.md` מה־POC של מטלה 2, ומעודכן לרזולוציה 1920×1080 ולתוכן של מטלה 3.

## 1. תהליך
1. פותחים שיחה חדשה עם כלי ה־AI, ושולחים פעם אחת את **Prompt ההקשר** (§4).
2. לכל asset: ממלאים את **תבנית ה־prompt** (§5) מהשורה שלו בטבלה (§3), ושולחים.
3. שומרים את התוצאה המקורית בתיקיית עבודה מקומית, בשם הקובץ מהטבלה. אפשר להשתמש ב־`assets_src/<category>/` בזמן ההכנה ולהעביר את המקורות לארכיון מקומי מחוץ לריפו לפני commit.
4. מכינים את הגרסה הסופית עם `python tools/asset_tool.py fit <מקור> <יעד>`, או עם `sheet` לגיליון שמורכב מ־frames נפרדים. הכלי מקטין לגודל המדויק לפי `src/data/sprites.h` וכותב ל־`assets/`.
5. מריצים `python tools/asset_tool.py check` ועוברים על ה־**checklist** (§6). asset שנכשל חוזר ל־AI עם הסעיף שנכשל בלבד.
6. מעדכנים את עמודת הסטטוס בטבלה: זמני ← נוצר ← נבדק ← בריפו.

**מצב סופי (13.12.2026):** ה־assets שבריפו הם **הגרפיקה של ההגשה** (D48). הבסיס נוצר ב־`tools/make_placeholder_assets.py` מה־sprites של המוקאפ במטלה 2 ומציור פרוצדורלי, ותמונות הממשק החדשות (כרטיסי החנות, חלון ההוראות, חלון ה־Restart) נוצרות ב־`tools/asset_tool.py`. התהליך שלמעלה והפרומפטים ב־[`asset-prompts.md`](asset-prompts.md) נשארים להחלפה עתידית: כל קובץ שמוחלף חייב לשמור על אותו שם, גודל ומספר frames, אחרת צריך לעדכן את `src/data/sprites.h`.

**עדכון גרפי (16.12.2026):** המפה, שישה מגדלים וחלק מהממשק הוחלפו (D50–D51). תיקיית `assets/` מכילה בדיוק את קובצי ה־PNG שמופיעים ב־`TEXTURES`, כי הבנייה מעתיקה אותה בשלמותה. `assets_src/fonts/` נשאר בריפו עם הגופן והרישיון הדרושים לכלי יצירת הממשק. קובצי גרפיקה ברזולוציית מקור וטיוטות נשמרים בארכיון מחוץ לריפו (D53).

## 2. מוסכמות טכניות
| נושא | כלל |
|---|---|
| **רזולוציה** | המשחק מצויר ב־1920×1080 לוגי. קובץ ב־`assets/` נשמר **בגודל התצוגה שלו, 1:1** (D26) |
| **פורמט** | PNG עם שקיפות אמיתית (alpha). חריגים: המפה ורקע הפאנל, שהם אטומים |
| **sprite sheet** | **שורה אופקית אחת**, כל ה־frames באותו גודל, **בלי רווחים ובלי מסגרות**. האובייקט ממורכז באותה נקודה בכל frame, ורק החלק המונפש זז |
| **כיוון** | כל מה שמסתובב במשחק (מגדלים, חץ) **מצויר כשהוא פונה למעלה (צפון)**. הקוד מסובב לפי זווית ש־0 שלה = למעלה |
| **מבט** | top-down מלא, לכל מה שעל המפה |
| **צבע מהקוד** | הבלון והאפקט pop מצוירים **בלבן ואפור בלבד**, והקוד צובע אותם (tint) |
| **טקסט** | **אין טקסט בתמונות שה־AI מייצר.** מילים ומספרים נכתבים בפונט הסטנדרטי, DejaVu Sans Bold (D34), עם `tools/asset_tool.py text` ו־`digits` |
| **שמות** | `snake_case`, עם קידומת לפי קטגוריה: `bloon_`, `tower_`, `projectile_`, `fx_`, `ui_`, `map_`, `font_`. גיליון מסתיים ב־`_sheet` |
| **עיגול טווח** | טבעת לבנה חצי־שקופה אחת, שהקוד מגדיל וצובע בירוק או באדום |

## 3. רשימת ה־assets
גדלים בפיקסלים. **frames** = מספר frames × גודל frame.

### מפה ופאנל (`assets/maps`, `assets/ui`)
| קובץ | גודל | frames | תוכן | סטטוס |
|---|---|---|---|---|
| `map_meadow.png` | 1440×1080 | – | לפי ה־layout של D33: מסלול מתפתל ברוחב ~90px משמאל ולמטה, בריכה, אגם מרכזי, אגם ארוך ושני יערות. קישוטים מעטים, לא על המסלול, לא במים ולא ביערות. **שיחים וסלעים חוסמים הצבה (D41):** אם המפה מזיזה אותם, מעדכנים את `OBSTACLES` ב־`map.h` | סופי |
| `ui_panel.png` | 480×1080 | – | רקע עץ או קלף לפאנל הצד, עם אזור פנימי ריק | סופי |
| `ui_shop_button.png` | 210×185 | – | מסגרת כפתור לחנות, עם אזור פנימי ריק לאייקון ולמחיר | סופי |
| `ui_start_sheet.png` | 360×76 | 2 × 180×76 | כפתור ירוק עם משולש play, בפינה העליונה של הפאנל (D42). frame 0 רגיל, frame 1 לחוץ/לא פעיל (מוצג בזמן סיבוב) | סופי |
| `ui_restart_sheet.png` | 600×96 | 2 × 300×96 | כפתור כתום עם חץ מעגלי. רגיל ולחוץ | סופי |
| `ui_icon_coin.png` | 48×48 | – | מטבע זהב | סופי |
| `ui_icon_heart.png` | 48×48 | – | לב אדום | סופי |
| `ui_icon_round.png` | 48×48 | – | דגל אדום על מוט (אייקון הסיבוב ב־HUD) | סופי |
| `ui_range_ring.png` | 512×512 | – | טבעת לבנה, מילוי חצי־שקוף (~25%) ושפה אטומה יותר | סופי |
| `ui_banner_victory.png` | 900×300 | – | באנר "VICTORY" חגיגי | סופי |
| `ui_banner_defeat.png` | 900×300 | – | באנר "DEFEAT" | סופי |
| `ui_restart_icon.png` | 80×80 | – | כפתור Restart קטן לפאנל: מסגרת כמו כפתור החנות, עם חץ מעגלי (D39) | סופי |
| `ui_dialog_dim.png` | 16×16 | – | שחור חצי־שקוף אחיד (alpha ~150). הקוד מותח אותו על אזור המשחק | סופי |
| `ui_dialog_restart.png` | 760×380 | – | תיבת חלון בסגנון הפאנל, עם "Restart the game?" ו־"Your progress will be lost." בפונט הסטנדרטי | סופי |
| `ui_dialog_confirm.png` | 240×90 | – | כפתור כתום "Restart" | סופי |
| `ui_dialog_cancel.png` | 240×90 | – | כפתור ירוק "Cancel" | סופי |
| `ui_help_icon.png` | 80×80 | – | כפתור "?" לפאנל, משמאל ל־Restart: אותה מסגרת, עם עיגול כחול וסימן שאלה לבן (D44) | סופי |
| `ui_dialog_instructions.png` | 900×780 | – | עמוד 1 של חלון ההוראות, "How to Play": 9 נקודות על חוקי המשחק, ו־"1/2" בפינה (D44) | סופי |
| `ui_dialog_bloons.png` | 900×780 | – | עמוד 2, "Know the Bloons": שרשרת הפיצול של 5 הבלונים, ולכל אחד ערך ב־$ ועלות בחיים, מחושבים מ־`bloons.h`. ו־"2/2" בפינה (D44) | סופי |
| `ui_dialog_play.png` | 240×90 | – | כפתור ירוק "Play" שסוגר את חלון ההוראות | סופי |
| `ui_dialog_next.png` | 200×80 | – | כפתור כחול "Next ▶" (עמוד 1 ← 2) | סופי |
| `ui_dialog_back.png` | 200×80 | – | כפתור כחול "◀ Back" (עמוד 2 ← 1) | סופי |
| `ui_tower_cards_sheet.png` | 198×128 | 8 | כרטיסי ההסבר של החנות, frame לכל מגדל לפי סדר `TowerKind`. מיוצר ב־`asset_tool.py cards` מהטבלה ב־`towers.h` (D43) | סופי |
<!-- the 6 rows above (D44) are drawn by `asset_tool.py instructions` -->
| `font_digits_sheet.png` | 576×64 | 12 × 48×64 | `0 1 2 3 4 5 6 7 8 9 / $`, לבן עם קו מתאר כהה. נוצר מהפונט הסטנדרטי (`asset_tool.py digits`) | סופי |

### בלונים ומגדלים (`assets/sprites`)
| קובץ | גודל | frames | תוכן | סטטוס |
|---|---|---|---|---|
| `bloon_base.png` | 72×72 | – | בלון עגול עם קשר, **לבן ואפור בלבד** | סופי |
| `tower_dart_monkey_sheet.png` | 448×112 | 4 × 112×112 | קוף על יבשה, זורק חץ (idle, משיכה לאחור, שחרור, חזרה) | סופי |
| `tower_dart_monkey_fast_sheet.png` | 448×112 | 4 × 112×112 | אותו קוף בגרסה "משודרגת": בנדנה וסמלים מוזהבים | סופי |
| `tower_bomb_cannon_sheet.png` | 448×112 | 4 × 112×112 | תותח על בסיס עץ (idle, רתע, הבזק, עשן) | סופי |
| `tower_bomb_cannon_fast_sheet.png` | 448×112 | 4 × 112×112 | תותח כפול או משוריין, עם פרטי זהב | סופי |
| `tower_monkey_boat_sheet.png` | 448×112 | 4 × 112×112 | סירת עץ קטנה עם קוף שזורק חץ. הסירה לא זזה בין frames | סופי |
| `tower_monkey_boat_fast_sheet.png` | 448×112 | 4 × 112×112 | סירה עם מפרש מוזהב | סופי |
| `tower_cannon_boat_sheet.png` | 448×112 | 4 × 112×112 | סירת תותח | סופי |
| `tower_cannon_boat_fast_sheet.png` | 448×112 | 4 × 112×112 | ספינת תותחים משוריינת עם פרטי זהב | סופי |

### קליעים ואפקטים (`assets/sprites`)
| קובץ | גודל | frames | תוכן | סטטוס |
|---|---|---|---|---|
| `projectile_dart.png` | 24×72 | – | חץ שפונה למעלה | סופי |
| `projectile_bomb.png` | 48×48 | – | פצצה שחורה עגולה עם פתיל | סופי |
| `fx_pop_sheet.png` | 864×144 | 6 × 144×144 | פיצוץ בלון: התפרצות וכוכב, **לבן בלבד**, נעלם ב־frame 5 | סופי |
| `fx_explosion_sheet.png` | 1344×224 | 6 × 224×224 | כדור אש ועשן, נעלם ב־frame 5. הקוטר תואם לרדיוס פצצה של 105px | סופי |

אפשר להשתמש ב־assets של ה־POC רק כרפרנס לסגנון. הגדלים שלהם מותאמים ל־1280×720.

## 4. Prompt ההקשר (שולחים פעם אחת בתחילת שיחה)
```
I am building a small 2D tower-defense game in C++ (SDL3) for a university course,
inspired by "Bloons Tower Defense". I will ask you for game art assets one at a time.
Keep this context for all following requests.

THE GAME
- Top-down map: grass, one winding dirt path, and 2-3 small lakes next to the path.
- Balloons ("bloons") float along the path. Each balloon is a layer: white splits into
  4 black, black into 4 yellow, yellow into 2 blue, blue becomes red, red disappears.
- Towers: a dart-throwing monkey and a bomb cannon on land; a monkey boat and a
  cannon boat on water. Each tower also has a "fast" premium version that looks
  upgraded (gold trim, extra details) but is clearly the same tower.
- A UI side panel shows money, lives, round number, a shop and a start button.

ART DIRECTION (every asset)
- Bright, clean 2D cartoon style with thick dark outlines and simple flat shading,
  like a casual mobile tower-defense game. All assets must look like one set.
- Strict top-down (bird's-eye) view for everything on the map.
- PNG with a REAL transparent background (true alpha): no checkerboard, no box,
  no drop shadow outside the object. (Exception: the map and panel are opaque.)
- No text, letters or numbers inside images unless the request says otherwise.
- Anything that rotates in the game (towers, dart) must FACE STRAIGHT UP (north).
- Always name the returned file exactly as given.

SPRITE SHEETS
- Frames in ONE horizontal row, all exactly the same size, no gaps or borders.
- The object stays centered at the same position in every frame; only the animated
  part changes. I give the exact frame size and count in every request.

Reply "ready" and wait for the first request.
```

## 5. תבנית ל־prompt של asset
```
FILE NAME: <file name> (name the downloadable file exactly this).
Create <a single sprite | a sprite sheet>: exactly <W> x <H> pixels, PNG,
<transparent background (real alpha) | opaque>.
<For sheets: <N> frames in one horizontal row, each exactly <w> x <h> pixels, no gaps.>
Style: cartoon, thick dark outlines, flat shading, top-down view, same set as before.
The object: <description from the table>. <Facing UP if it rotates.>
<Frame list: Frame 0: ..., Frame 1: ...>
<Special rules: white/grey only | no text | ...>
```
**אם הכלי לא מצליח לייצר שקיפות:** מבקשים רקע מגנטה אחיד (`#FF00FF`) ומסירים אותו אחר כך.

**דוגמה ממולאת: `tower_monkey_boat_sheet.png`**
```
FILE NAME: tower_monkey_boat_sheet.png (name the downloadable file exactly this).
Create a sprite sheet: exactly 448 x 112 pixels, PNG, transparent background (real alpha).
4 frames in one horizontal row, each exactly 112 x 112 pixels, no gaps.
Style: cartoon, thick dark outlines, flat shading, top-down view, same set as before.
The object: a small wooden rowing boat seen from directly above, bow POINTING UP,
with a brown monkey sitting in it holding a dart. The boat does not move between
frames; only the monkey's throwing arm moves.
Frame 0: idle. Frame 1: arm pulled back. Frame 2: arm forward, releasing the dart.
Frame 3: follow-through, no dart in hand.
No water around the boat: the background must be fully transparent.
```

## 6. Checklist לכל asset
- [ ] גודל הקובץ וגודל כל frame **מדויקים**
- [ ] רקע שקוף אמיתי (בודקים על רקע כהה ועל רקע בהיר)
- [ ] אובייקט ממורכז, ובגיליון: אותה נקודת מרכז בכל frame
- [ ] פונה למעלה, אם הוא מסתובב
- [ ] אין טקסט, חוץ מבבאנרים
- [ ] עקבי בסגנון עם שאר ה־assets
- [ ] קריא בגודל התצוגה, למשל בלון ב־54px
- [ ] **מפה:** המסלול רציף מקצה לקצה, האגמים צמודים למסלול, אין קישוטים בתוך המים

## 7. אחרי שהמפה מוכנה
את נקודות המסלול ואת הפוליגונים של האגמים מסמנים ידנית על המפה הסופית, ומעתיקים ל־`src/data/map.h`. כל שינוי במפה מחייב לעדכן את הנקודות.
