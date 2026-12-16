"""Build speaker-notes.pdf: one page per slide, with a picture of the slide and its Hebrew notes.

The notes are the <aside class="notes"> blocks in index.html (the same text the N key shows),
so edit them there and run this script again:

    python presentation/build_speaker_notes.py

Needs Microsoft Edge (headless) to take the slide pictures and to print the PDF.
"""

import html
import re
import shutil
import subprocess
import sys
import tempfile
from pathlib import Path

DECK_DIRECTORY = Path(__file__).resolve().parent
DECK_FILE = DECK_DIRECTORY / "index.html"
OUTPUT_FILE = DECK_DIRECTORY / "speaker-notes.pdf"
EDGE_CANDIDATES = [
    Path(r"C:\Program Files (x86)\Microsoft\Edge\Application\msedge.exe"),
    Path(r"C:\Program Files\Microsoft\Edge\Application\msedge.exe"),
]

PAGE_STYLE = """
@page { size: A4; margin: 14mm 16mm; }
* { box-sizing: border-box; }
body { margin: 0; font-family: "Segoe UI", Arial, sans-serif; color: #2b1d10; font-size: 11.5pt; line-height: 1.5; }
.page { break-after: page; }
.page:last-child { break-after: auto; }
header { display: flex; align-items: baseline; gap: 10px; border-bottom: 2px solid #8a5a2e; padding-bottom: 4px; margin-bottom: 8px; }
header .number { font-weight: 700; color: #8a5a2e; }
header .title { font-weight: 700; font-size: 14pt; direction: ltr; unicode-bidi: isolate; }
header .time { margin-inline-start: auto; color: #6b5440; }
img.slide { display: block; width: 100%; border: 1px solid #d9c9a6; border-radius: 4px; margin-bottom: 8px; }
h4 { margin: 10px 0 4px; color: #8a5a2e; font-size: 12pt; }
p { margin: 0 0 7px; }
.qa p { margin-bottom: 6px; }
body { font-size: 12pt; line-height: 1.6; }
ul { margin: 0; padding-inline-start: 18px; }
li { margin-bottom: 4px; }
h1 { font-size: 20pt; margin: 0 0 4px; }
.subtitle { color: #6b5440; margin-bottom: 14px; }
table { width: 100%; border-collapse: collapse; }
td, th { text-align: right; padding: 5px 6px; border-bottom: 1px solid #e4d4b1; }
th { color: #8a5a2e; }
td.english { direction: ltr; unicode-bidi: isolate; }
.keys { margin-top: 14px; color: #6b5440; }
h2 { font-size: 15pt; margin: 0 0 6px; color: #5b3a1f; }
h3 { font-size: 12.5pt; margin: 12px 0 3px; }
pre { direction: ltr; text-align: left; margin: 4px 0 6px; padding: 7px 10px; background: #2a1d12; color: #f1e6cf;
      border-radius: 4px; font: 10.5pt/1.45 Consolas, "Cascadia Code", monospace; white-space: pre-wrap; }
code { direction: ltr; unicode-bidi: isolate; font-family: Consolas, monospace; background: #f1e6cf; padding: 0 3px; border-radius: 3px; }
"""


COMMANDS_PAGE = """
<section class="page">
<h2>פקודות שימושיות</h2>
<p>כל הפקודות רצות מתיקיית השורש של הפרויקט, ב־PowerShell. הן משתמשות בבניית ה־Release שב־<code>build/clion-release</code>, שנבנית מ־CLion (פרופיל Release).</p>

<h3>1. הפעלת המשחק במצב רגיל</h3>
<p>בקובץ <code>build/clion-release/game.cfg</code> צריך להיות <code>mode = normal</code> (זו ברירת המחדל). רק אזהרות ושגיאות מופיעות בקונסול.</p>
<pre>.\\build\\clion-release\\bloons_td.exe</pre>

<h3>2. הפעלת המשחק במצב פיתוח (development)</h3>
<p>משנים ב־<code>build/clion-release/game.cfg</code> ל־<code>mode = development</code>, סוגרים את המשחק אם הוא פתוח, ומפעילים עם אותה פקודה. המשחק כותב <code>game.log</code> ו־<code>performance.csv</code> לתיקייה <code>build/clion-release/logs/</code>. כל הרצה מחליפה את הקבצים הקודמים.</p>
<pre>.\\build\\clion-release\\bloons_td.exe</pre>
<p>בשביל בניית Debug (עם debugger), בלי CLion:</p>
<pre>cmake --preset debug
cmake --build --preset debug
.\\build\\debug\\bloons_td.exe</pre>

<h3>3. הרצת הסימולציה החוזרת (מדידת הביצועים)</h3>
<p>התסריט בונה את ה־replay, פותח את המשחק, משחק את כל 10 הסיבובים דרך החנות האמיתית וסוגר את החלון. <b>לא להזיז את העכבר מעל החלון</b> בזמן ההרצה. כל הרצה נשמרת בתיקייה משלה תחת <code>build/clion-release/replay/runs/</code>.</p>
<pre>.\\tools\\run_performance_replay.ps1</pre>
<p>אותה הרצה בלי חלון, עם renderer תוכנה (הזמנים לא ניתנים להשוואה להרצה עם חלון):</p>
<pre>.\\tools\\run_performance_replay.ps1 -Offscreen</pre>

<h3>4. הבדיקות האוטומטיות</h3>
<p><code>simulation_test</code> בודק את החוקים, את הפיזיקה ומשחקים שלמים בלי חלון.</p>
<pre>cmake --preset tests
cmake --build --preset tests
ctest --preset tests</pre>

<h3>5. המצגת וההערות</h3>
<p>המצגת: לפתוח את <code>presentation/index.html</code> בדפדפן (F מסך מלא, N הערות). אחרי שינוי בהערות, לבנות מחדש את הקובץ הזה:</p>
<pre>python presentation\\build_speaker_notes.py</pre>
</section>
"""


def findEdge():
    for candidate in EDGE_CANDIDATES:
        if candidate.exists():
            return candidate
    sys.exit("Microsoft Edge was not found; it is needed to take the slide pictures and print the PDF.")


def readSlides():
    """Return one (label, title, time, notes HTML) per slide, numbered like the deck's counter."""
    document = DECK_FILE.read_text(encoding="utf-8")
    sections = re.findall(r"<section (.*?)>(.*?)</section>", document, flags=re.S)
    slides = []
    coreNumber = backupNumber = 0
    coreCount = sum(1 for attributes, _ in sections
                    if "data-backup" not in attributes and "data-uncounted" not in attributes)
    for attributes, body in sections:
        title = html.unescape(re.search(r'data-title="(.*?)"', attributes).group(1))
        if "data-uncounted" in attributes:
            label = "גיבוי"
        elif "data-backup" in attributes:
            backupNumber += 1
            label = f"B{backupNumber}"
        else:
            coreNumber += 1
            label = f"{coreNumber} / {coreCount}"
        notes = re.search(r'<aside class="notes"(?: data-time="(.*?)")?>(.*?)</aside>', body, flags=re.S)
        time = html.unescape(notes.group(1) or "") if notes else ""
        slides.append((label, title, time, notes.group(2) if notes else ""))
    return slides


def takeSlidePictures(edge, slideCount, pictureDirectory):
    for number in range(1, slideCount + 1):
        url = DECK_FILE.as_uri() + f"?clean#{number}"
        picture = pictureDirectory / f"slide{number}.png"
        subprocess.run([str(edge), "--headless=new", "--disable-gpu", "--hide-scrollbars",
                        "--window-size=1920,1080", f"--screenshot={picture}", url],
                       check=True, capture_output=True)
        if not picture.exists():
            sys.exit(f"Edge did not save the picture of slide {number}.")


def writeNotesPage(slides, pagePath):
    rows = "".join(
        f"<tr><td><bdi dir=\"ltr\">{html.escape(label)}</bdi></td><td class=\"english\">{html.escape(title)}</td><td>{html.escape(time)}</td></tr>"
        for label, title, time, _ in slides)
    cover = (
        "<section class=\"page\"><h1>Bloons TD ECS: הערות דובר</h1>"
        "<div class=\"subtitle\"><span dir=\"ltr\">Ido Hibner &amp; Amit Yitshaki</span>. דף לכל שקופית: מה אומרים, ומה עונים אם ישאלו.</div>"
        f"<table><tr><th>שקופית</th><th>כותרת</th><th>זמן</th></tr>{rows}</table>"
        "<div class=\"keys\">במצגת: חצים או רווח למעבר, F למסך מלא, N להערות האלה, Esc לסגירת כרטיס הסבר."
        " השקופיות מ־B1 והלאה מוצגות רק אם המרצה שואל.</div></section>")
    pages = "".join(
        f"<section class=\"page\"><header><span class=\"number\">שקופית <bdi dir=\"ltr\">{html.escape(label)}</bdi></span>"
        f"<span class=\"title\">{html.escape(title)}</span><span class=\"time\">{html.escape(time)}</span></header>"
        f"<img class=\"slide\" src=\"slide{index}.png\" alt=\"\">{notes}</section>"
        for index, (label, title, time, notes) in enumerate(slides, start=1))
    pagePath.write_text(
        "<!DOCTYPE html><html lang=\"he\" dir=\"rtl\"><head><meta charset=\"utf-8\">"
        f"<title>Speaker notes</title><style>{PAGE_STYLE}</style></head><body>{cover}{COMMANDS_PAGE}{pages}</body></html>",
        encoding="utf-8")


def main():
    edge = findEdge()
    slides = readSlides()
    workDirectory = Path(tempfile.mkdtemp(prefix="speaker-notes-"))
    try:
        takeSlidePictures(edge, len(slides), workDirectory)
        pagePath = workDirectory / "notes.html"
        writeNotesPage(slides, pagePath)
        pdfPath = workDirectory / "speaker-notes.pdf"
        subprocess.run([str(edge), "--headless=new", "--disable-gpu", "--no-pdf-header-footer",
                        f"--print-to-pdf={pdfPath}", pagePath.as_uri()],
                       check=True, capture_output=True)
        if not pdfPath.exists():
            sys.exit("Edge did not print the PDF.")
        shutil.copyfile(pdfPath, OUTPUT_FILE)
    finally:
        shutil.rmtree(workDirectory, ignore_errors=True)
    print(f"Wrote {OUTPUT_FILE} ({len(slides)} slides)")


if __name__ == "__main__":
    main()
