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
        f"<title>Speaker notes</title><style>{PAGE_STYLE}</style></head><body>{cover}{pages}</body></html>",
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
