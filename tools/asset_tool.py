"""Prepares AI-generated images for the game and checks the assets folder.

Image generators rarely return the exact pixel size the game needs, and they are unreliable at
drawing several animation frames in one sheet. This tool takes their output and makes it fit the
texture table of the game, so a new image is a drop-in replacement for the placeholder.

The required file names, sizes and frame counts are read from src/data/sprites.h (the TEXTURES
table), so the code stays the single source of truth.

Commands (run from the repository root; requires Pillow: pip install pillow):

  python tools/asset_tool.py specs
      Lists every texture the game loads, with its frame size and frame count.

  python tools/asset_tool.py fit <image> <target> [--mode contain|cover|stretch] [--key FF00FF]
      Resizes one image to the target's full size and writes it to assets/<target>.
      <target> is the path from the table, e.g. sprites/bloon_base.png.
      contain (default): keep proportions, pad with transparency.
      cover: keep proportions, crop the overflow (backgrounds, panels).
      stretch: ignore proportions.
      --key removes a solid background color (for generators that cannot do transparency).

  python tools/asset_tool.py sheet <target> <frame0> <frame1> ... [--mode ...] [--key ...]
      Builds a sprite sheet from separately generated frames, in order.

  python tools/asset_tool.py split <image> <frame-count> <output-prefix>
      Cuts a generated sheet into frames (to fix one frame and rebuild with `sheet`).

  python tools/asset_tool.py digits [font.ttf] [--fill FFFFFF] [--stroke 1E140A]
      Draws the digits sheet (0-9 / $); the default font is the game's standard font (D34).

  python tools/asset_tool.py text <image> <target> "<TEXT>" [--fill FFD54F] [--stroke 140C06]
      Fits a text-free banner image to the target and writes TEXT on it, centered, with the
      game's standard font (assets_src/fonts/DejaVuSans-Bold.ttf, D34).

  python tools/asset_tool.py cards
      Draws the tower explanation cards sheet (one frame per tower, in TowerKind order): a dark
      translucent layer with the tower's name, Hits, Speed (level 1-3), Range and Place. The
      values are read from the TOWERS table in src/data/towers.h, so rerun it after a change.

  python tools/asset_tool.py instructions
      Draws the two pages of the instructions window ("How to Play", and "Know the Bloons" with
      each bloon's split, value and leak cost read from the LAYERS table in src/data/bloons.h),
      the "?" panel button and the window's Play / Next / Back buttons (D44).

  python tools/asset_tool.py check
      Verifies every texture: file exists, exact size, transparency where required, and that no
      frame of a sheet is empty.
"""

import argparse
import re
import sys
from pathlib import Path

from PIL import Image, ImageDraw, ImageFont

ROOT = Path(__file__).resolve().parent.parent
SPRITES_HEADER = ROOT / "src" / "data" / "sprites.h"
ASSETS = ROOT / "assets"
OPAQUE = {"maps/map_meadow.png", "ui/ui_panel.png"}   # full backgrounds, no transparency needed
DIGIT_CHARACTERS = "0123456789/$"
STANDARD_FONT = ROOT / "assets_src" / "fonts" / "DejaVuSans-Bold.ttf"


def load_specs():
    pattern = re.compile(r'\{"([^"]+)",\s*(\d+),\s*(\d+),\s*(\d+)\}')
    specs = {}
    for file, frames, width, height in pattern.findall(SPRITES_HEADER.read_text(encoding="utf-8")):
        specs[file] = (int(frames), int(width), int(height))
    if not specs:
        sys.exit(f"no textures found in {SPRITES_HEADER}")
    return specs


def spec_for(target):
    specs = load_specs()
    if target not in specs:
        sys.exit(f"unknown target '{target}'. Run `specs` for the list.")
    return specs[target]


def remove_key_color(image, key_hex, tolerance=60):
    key = tuple(int(key_hex[i:i + 2], 16) for i in (0, 2, 4))
    image = image.convert("RGBA")
    pixels = image.load()
    for y in range(image.height):
        for x in range(image.width):
            r, g, b, a = pixels[x, y]
            if abs(r - key[0]) + abs(g - key[1]) + abs(b - key[2]) <= tolerance:
                pixels[x, y] = (0, 0, 0, 0)
    return image


def fit_image(image, size, mode):
    image = image.convert("RGBA")
    width, height = size
    if mode == "stretch":
        return image.resize(size, Image.LANCZOS)
    scale = (min if mode == "contain" else max)(width / image.width, height / image.height)
    scaled = image.resize((max(1, round(image.width * scale)), max(1, round(image.height * scale))), Image.LANCZOS)
    if mode == "cover":
        left = (scaled.width - width) // 2
        top = (scaled.height - height) // 2
        return scaled.crop((left, top, left + width, top + height))
    canvas = Image.new("RGBA", size, (0, 0, 0, 0))
    canvas.alpha_composite(scaled, ((width - scaled.width) // 2, (height - scaled.height) // 2))
    return canvas


def save(image, target):
    path = ASSETS / target
    path.parent.mkdir(parents=True, exist_ok=True)
    image.save(path)
    print(f"wrote {path.relative_to(ROOT)} {image.size[0]}x{image.size[1]}")


def command_specs(_):
    print(f"{'file':45} {'frames':>6} {'frame size':>11} {'sheet size':>11}")
    for file, (frames, width, height) in load_specs().items():
        print(f"{file:45} {frames:>6} {f'{width}x{height}':>11} {f'{width * frames}x{height}':>11}")


def command_fit(args):
    frames, width, height = spec_for(args.target)
    image = Image.open(args.image)
    if args.key:
        image = remove_key_color(image, args.key)
    save(fit_image(image, (width * frames, height), args.mode), args.target)


def command_sheet(args):
    frames, width, height = spec_for(args.target)
    if len(args.frames) != frames:
        sys.exit(f"{args.target} needs {frames} frames, got {len(args.frames)}")
    sheet = Image.new("RGBA", (width * frames, height), (0, 0, 0, 0))
    for index, frame_path in enumerate(args.frames):
        frame = Image.open(frame_path)
        if args.key:
            frame = remove_key_color(frame, args.key)
        sheet.alpha_composite(fit_image(frame, (width, height), args.mode), (index * width, 0))
    save(sheet, args.target)


def command_split(args):
    image = Image.open(args.image).convert("RGBA")
    width = image.width // args.count
    for index in range(args.count):
        path = Path(f"{args.prefix}{index}.png")
        image.crop((index * width, 0, (index + 1) * width, image.height)).save(path)
        print(f"wrote {path}")


def command_digits(args):
    target = "fonts/font_digits_sheet.png"
    frames, width, height = spec_for(target)
    fill = tuple(int(args.fill[i:i + 2], 16) for i in (0, 2, 4)) + (255,)
    stroke = tuple(int(args.stroke[i:i + 2], 16) for i in (0, 2, 4)) + (255,)
    font = ImageFont.truetype(str(args.font), int(height * 0.82))
    sheet = Image.new("RGBA", (width * frames, height), (0, 0, 0, 0))
    draw = ImageDraw.Draw(sheet)
    for index, character in enumerate(DIGIT_CHARACTERS[:frames]):
        draw.text((index * width + width / 2, height / 2), character, font=font, fill=fill, anchor="mm",
                  stroke_width=max(2, height // 16), stroke_fill=stroke)
    save(sheet, target)


def hex_color(value):
    return tuple(int(value[i:i + 2], 16) for i in (0, 2, 4)) + (255,)


def command_text(args):
    frames, width, height = spec_for(args.target)
    image = fit_image(Image.open(args.image), (width * frames, height), args.mode)
    draw = ImageDraw.Draw(image)
    # Largest font size whose text fits in 80% of the width and 45% of the height.
    size = height
    while size > 8:
        font = ImageFont.truetype(str(args.font), size)
        left, top, right, bottom = draw.textbbox((0, 0), args.text, font=font, stroke_width=max(2, size // 18))
        if right - left <= image.width * 0.8 and bottom - top <= image.height * 0.45:
            break
        size -= 2
    draw.text((image.width / 2, image.height / 2), args.text, font=font, fill=hex_color(args.fill), anchor="mm",
              stroke_width=max(2, size // 18), stroke_fill=hex_color(args.stroke))
    save(image, args.target)


TOWERS_HEADER = ROOT / "src" / "data" / "towers.h"
CARD_TITLE_COLOR = (0xFF, 0xD5, 0x4F, 255)
CARD_TEXT_COLOR = (0xFF, 0xFF, 0xFF, 255)
CARD_STROKE_COLOR = (0x14, 0x0C, 0x06, 255)
CARD_LAYER_COLOR = (20, 12, 6, 179)   # 70% opaque


def load_towers():
    pattern = re.compile(r"/\*\s*(\w+)\s*\*/\s*\{Terrain::(\w+),\s*(\d+),\s*([\d.]+)f,\s*([\d.]+)f,"
                         r"\s*ProjectileKind::(\w+)")
    towers = []
    for name, terrain, price, attack_range, cooldown, projectile in pattern.findall(
            TOWERS_HEADER.read_text(encoding="utf-8")):
        towers.append({"name": name, "terrain": terrain, "price": int(price), "range": float(attack_range),
                       "cooldown": float(cooldown), "projectile": projectile})
    return towers


def tower_title(name):
    words = re.findall(r"[A-Z][a-z]*", name)
    if words[-1] == "Fast":
        words = ["Fast"] + words[:-1]
    return " ".join(words)


def tower_card_lines(tower, slowest_cooldown, longest_range):
    ratio = slowest_cooldown / tower["cooldown"]
    speed_level = 1 if ratio < 1.5 else 2 if ratio < 3 else 3
    hits = "one bloon" if tower["projectile"] == "Dart" else "area"
    attack_range = "long" if tower["range"] >= longest_range else "short"
    return [f"Hits: {hits}", f"Speed: {speed_level}", f"Range: {attack_range}", f"Place: {tower['terrain'].lower()}"]


def fitting_font(draw, text, max_width, size):
    while size > 8:
        font = ImageFont.truetype(str(STANDARD_FONT), size)
        left, _, right, _ = draw.textbbox((0, 0), text, font=font, stroke_width=2)
        if right - left <= max_width:
            return font
        size -= 1
    return ImageFont.truetype(str(STANDARD_FONT), size)


def command_cards(_):
    target = "ui/ui_tower_cards_sheet.png"
    frames, width, height = spec_for(target)
    towers = load_towers()
    if len(towers) != frames:
        print(f"{len(towers)} towers in towers.h but {frames} frames in sprites.h")
        return 1
    slowest_cooldown = max(tower["cooldown"] for tower in towers)
    longest_range = max(tower["range"] for tower in towers)
    sheet = Image.new("RGBA", (width * frames, height), (0, 0, 0, 0))
    draw = ImageDraw.Draw(sheet)
    for index, tower in enumerate(towers):
        left = index * width
        draw.rounded_rectangle((left, 0, left + width - 1, height - 1), radius=14, fill=CARD_LAYER_COLOR)
        title = tower_title(tower["name"])
        draw.text((left + width / 2, 20), title, font=fitting_font(draw, title, width - 14, 22),
                  fill=CARD_TITLE_COLOR, anchor="mm", stroke_width=2, stroke_fill=CARD_STROKE_COLOR)
        line_font = ImageFont.truetype(str(STANDARD_FONT), 18)
        for line_index, line in enumerate(tower_card_lines(tower, slowest_cooldown, longest_range)):
            draw.text((left + 14, 46 + line_index * 22), line, font=line_font, fill=CARD_TEXT_COLOR,
                      anchor="lm", stroke_width=2, stroke_fill=CARD_STROKE_COLOR)
    save(sheet, target)


BLOONS_HEADER = ROOT / "src" / "data" / "bloons.h"
PANEL_BEIGE, PANEL_BROWN = (226, 196, 140, 255), (90, 60, 34, 255)
WOOD, WOOD_DARK = (120, 82, 48, 255), (70, 46, 26, 255)
BULLET, BULLET_BORDER = (245, 140, 40, 255), (150, 70, 10, 255)
GREEN, GREEN_DARK = (67, 160, 71, 255), (27, 94, 32, 255)
BLUE, BLUE_DARK = (30, 90, 170, 255), (15, 50, 110, 255)
WHITE, INK, GOLD = (255, 255, 255, 255), (20, 12, 6, 255), (255, 213, 79, 255)
BODY_TEXT, LIVES_RED = (62, 38, 18, 255), (200, 30, 30, 255)
HOW_TO_PLAY_LINES = [
    "Bloons follow the path to the exit.",
    "Every bloon that escapes costs lives.",
    "Pop bloons with towers to earn money.",
    "Buy a tower in the shop, then click the map.",
    "Land towers go on grass, boats on water -",
    "  not on the path, trees, bushes or rocks.",   # leading spaces: continues the line above
    "Hover a shop button to see what it does.",
    "Right click or Esc cancels a purchase.",
    "Press \u25B6 to send the next round.",
    "Survive all 10 rounds to win!",
]
BLOON_LINES = [
    "Popping a bloon releases the ones inside it.",
    "Each layer you pop gives $1.",
    "An escaping bloon costs 1 life per layer.",
    "Inner bloons are faster - stop them early!",
]


def standard_font(size):
    return ImageFont.truetype(str(STANDARD_FONT), size)


def rounded_box(size, fill, border, width, radius):
    image = Image.new("RGBA", size, (0, 0, 0, 0))
    ImageDraw.Draw(image).rounded_rectangle((1, 1, size[0] - 2, size[1] - 2), radius, fill=fill, outline=border,
                                            width=width)
    return image


def outlined_text(image, words, center, size, fill):
    ImageDraw.Draw(image).text(center, words, font=standard_font(size), fill=fill, anchor="mm",
                               stroke_width=max(2, size // 14), stroke_fill=INK)


def dialog_page(size, title, page_label, page_label_x):
    """An empty window in the style of the restart dialog: wood frame, beige inside, gold title."""
    width, height = size
    image = rounded_box(size, WOOD, WOOD_DARK, 8, 28)
    draw = ImageDraw.Draw(image)
    draw.rounded_rectangle((26, 26, width - 27, height - 27), 20, fill=PANEL_BEIGE, outline=PANEL_BROWN, width=4)
    outlined_text(image, title, (width / 2, 92), 56, GOLD)
    draw.text((page_label_x, height - 90), page_label, font=standard_font(30), fill=PANEL_BROWN, anchor="mm")
    return image


def bullet_lines(image, lines, top):
    draw = ImageDraw.Draw(image)
    for index, line in enumerate(lines):
        y = top + index * 46
        if not line.startswith("  "):
            draw.ellipse((78, y - 7, 92, y + 7), fill=BULLET, outline=BULLET_BORDER, width=2)
        draw.text((112, y), line.strip(), font=standard_font(30), fill=BODY_TEXT, anchor="lm")


def load_layers():
    pattern = re.compile(r"/\*\s*(\w+)\s*\*/\s*\{LayerKind::(\w+),\s*(\d+),\s*[\d.]+f,\s*([\d.]+)f,"
                         r"\s*0x([0-9A-Fa-f]{8})")
    layers = {}
    for name, child, count, radius, rgba in pattern.findall(BLOONS_HEADER.read_text(encoding="utf-8")):
        layers[name] = {"child": child, "count": int(count), "radius": float(radius),
                        "color": tuple(int(rgba[i:i + 2], 16) for i in (0, 2, 4))}

    def value(name):   # the game's leakCost: 1 + childCount x the child's value; Red = 1
        layer = layers[name]
        return 1 if layer["child"] == "Count" else 1 + layer["count"] * value(layer["child"])

    for name, layer in layers.items():
        layer["value"] = value(name)
    return layers


def tinted_bloon(color, size):
    """The bloon sprite tinted like the game does (color modulation of a white base)."""
    red, green, blue, alpha = Image.open(ASSETS / "sprites" / "bloon_base.png").convert("RGBA").split()
    channels = [channel.point(lambda v, c=c: v * c // 255) for channel, c in zip((red, green, blue), color)]
    return Image.merge("RGBA", (*channels, alpha)).resize((size, size), Image.LANCZOS)


def how_to_play_page(target):
    frames, width, height = spec_for(target)
    image = dialog_page((width * frames, height), "How to Play", "1/2", 140)
    bullet_lines(image, HOW_TO_PLAY_LINES, 172)
    save(image, target)


def bloons_page(target):
    frames, width, height = spec_for(target)
    image = dialog_page((width * frames, height), "Know the Bloons", "2/2", width - 140)
    draw = ImageDraw.Draw(image)
    layers = load_layers()
    chain = [max(layers, key=lambda name: layers[name]["value"])]   # the outermost bloon
    while layers[chain[-1]]["child"] != "Count":
        chain.append(layers[chain[-1]]["child"])
    row_y = 230
    for index, name in enumerate(chain):
        layer = layers[name]
        center_x = 130 + index * 160
        size = int(layer["radius"] * 2.9)
        image.alpha_composite(tinted_bloon(layer["color"], size), (int(center_x - size / 2), int(row_y - size / 2)))
        draw.text((center_x, row_y + 70), name, font=standard_font(26), fill=BODY_TEXT, anchor="mm")
        outlined_text(image, f"${layer['value']}", (center_x, row_y + 112), 32, GOLD)
        draw.text((center_x, row_y + 152), f"-{layer['value']} \u2665", font=standard_font(30), fill=LIVES_RED,
                  anchor="mm")
        if index + 1 < len(chain):   # "xN" and an arrow towards the child
            middle = center_x + 80
            draw.text((middle, row_y - 8), f"\u00D7{layer['count']}", font=standard_font(26), fill=BODY_TEXT,
                      anchor="mb")
            draw.text((middle, row_y + 4), "\u25B6", font=standard_font(26), fill=BULLET_BORDER, anchor="mm")
    bullet_lines(image, BLOON_LINES, 450)
    save(image, target)


def text_button(target, words, fill, border, text_size, radius):
    frames, width, height = spec_for(target)
    image = rounded_box((width * frames, height), fill, border, 5, radius)
    outlined_text(image, words, (width / 2, height / 2), text_size, WHITE)
    save(image, target)


def help_icon(target):
    frames, width, height = spec_for(target)
    image = rounded_box((width * frames, height), PANEL_BEIGE, PANEL_BROWN, 4, 14)
    draw = ImageDraw.Draw(image)
    draw.ellipse((width * 0.2, height * 0.2, width * 0.8, height * 0.8), fill=BLUE)
    draw.text((width / 2, height / 2 + 1), "?", font=standard_font(int(height * 0.48)), fill=WHITE, anchor="mm")
    save(image, target)


def command_instructions(_):
    how_to_play_page("ui/ui_dialog_instructions.png")
    bloons_page("ui/ui_dialog_bloons.png")
    text_button("ui/ui_dialog_play.png", "Play", GREEN, GREEN_DARK, 38, 22)
    text_button("ui/ui_dialog_next.png", "Next \u25B6", BLUE, BLUE_DARK, 30, 20)
    text_button("ui/ui_dialog_back.png", "\u25C0 Back", BLUE, BLUE_DARK, 30, 20)
    help_icon("ui/ui_help_icon.png")


def command_check(_):
    problems = 0
    for file, (frames, width, height) in load_specs().items():
        path = ASSETS / file
        if not path.exists():
            print(f"MISSING  {file}")
            problems += 1
            continue
        image = Image.open(path)
        expected = (width * frames, height)
        issues = []
        if image.size != expected:
            issues.append(f"size {image.size[0]}x{image.size[1]}, expected {expected[0]}x{expected[1]}")
        if file not in OPAQUE:
            if image.mode != "RGBA":
                issues.append(f"mode {image.mode}, expected RGBA (transparency)")
            else:
                alpha = image.getchannel("A")
                if alpha.getextrema()[0] == 255:
                    issues.append("no transparent pixels (background not removed?)")
                for index in range(frames):
                    frame_alpha = alpha.crop((index * width, 0, (index + 1) * width, height))
                    if frame_alpha.getextrema()[1] == 0:
                        issues.append(f"frame {index} is empty")
        print(f"{'OK      ' if not issues else 'PROBLEM '} {file}" + ("" if not issues else ": " + "; ".join(issues)))
        problems += bool(issues)
    print(f"\n{problems} problem(s)")
    return 1 if problems else 0


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    sub = parser.add_subparsers(dest="command", required=True)
    sub.add_parser("specs")
    fit = sub.add_parser("fit")
    fit.add_argument("image")
    fit.add_argument("target")
    fit.add_argument("--mode", choices=["contain", "cover", "stretch"], default="contain")
    fit.add_argument("--key")
    sheet = sub.add_parser("sheet")
    sheet.add_argument("target")
    sheet.add_argument("frames", nargs="+")
    sheet.add_argument("--mode", choices=["contain", "cover", "stretch"], default="contain")
    sheet.add_argument("--key")
    split = sub.add_parser("split")
    split.add_argument("image")
    split.add_argument("count", type=int)
    split.add_argument("prefix")
    digits = sub.add_parser("digits")
    digits.add_argument("font", nargs="?", default=STANDARD_FONT)
    digits.add_argument("--fill", default="FFFFFF")
    digits.add_argument("--stroke", default="1E140A")
    text = sub.add_parser("text")
    text.add_argument("image")
    text.add_argument("target")
    text.add_argument("text")
    text.add_argument("--font", default=STANDARD_FONT)
    text.add_argument("--fill", default="FFD54F")
    text.add_argument("--stroke", default="140C06")
    text.add_argument("--mode", choices=["contain", "cover", "stretch"], default="contain")
    sub.add_parser("cards")
    sub.add_parser("instructions")
    sub.add_parser("check")
    args = parser.parse_args()
    handlers = {"specs": command_specs, "fit": command_fit, "sheet": command_sheet, "split": command_split,
                "digits": command_digits, "text": command_text, "cards": command_cards,
                "instructions": command_instructions,
                "check": command_check}
    sys.exit(handlers[args.command](args) or 0)


if __name__ == "__main__":
    main()
