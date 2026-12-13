"""Generates the placeholder assets in assets/ (docs/assets-guide.md lists the final ones).

The placeholders let the game run before the AI-generated art exists. They reuse the sprites of the
assignment-2 mock-up (bloons-sdl-poc/res) where one exists, resized to the sizes of the asset guide,
and draw the rest (map, panel, buttons, digits, boats, fast-tower variants, banners) with Pillow.

The map is drawn from the same path, lake, forest and obstacle coordinates as src/data/map.h; keep
the two in sync.

Usage:
    python tools/make_placeholder_assets.py <mock-up res folder> <output assets folder> <TTF font>
Requires Pillow (pip install pillow).
"""

import math
import random
import sys
from pathlib import Path

from PIL import Image, ImageDraw, ImageFont

# --- Copied from src/data/map.h -------------------------------------------------------------------
PLAY_AREA = (1440, 1080)
PATH_POINTS = [(-40, 180), (300, 180), (300, 520), (120, 520), (120, 880), (520, 880), (520, 330),
               (760, 330), (760, 700), (1000, 700), (1000, 160), (1260, 160), (1260, 940), (900, 940),
               (900, 1120)]
PATH_WIDTH = 90
LAKES = [((150, 350), 60, 60), ((880, 490), 70, 70), ((1130, 560), 70, 230)]   # octagons: center, rx, ry
FORESTS = [(175, 600, 330, 825), (700, 40, 950, 250)]                         # rectangles: l, t, r, b
DECORATIONS = [("bush", 463, 180), ("rock", 44, 729), ("bush", 181, 1025), ("rock", 473, 151),   # OBSTACLES
               ("bush", 613, 846), ("bush", 1387, 156), ("bush", 1377, 838), ("rock", 447, 1014),
               ("bush", 422, 709), ("rock", 1329, 1023), ("rock", 407, 631), ("bush", 396, 71),
               ("bush", 378, 82), ("rock", 216, 58)]
# ---------------------------------------------------------------------------------------------------

OUTLINE = (40, 30, 20, 255)

# --- Copied from src/data/sprites.h (frame sizes of the buttons) ----------------------------------
SHOP_BUTTON_SIZE = (210, 185)
START_BUTTON_SIZE = (180, 76)
END_RESTART_BUTTON_SIZE = (300, 96)
# ---------------------------------------------------------------------------------------------------


def octagon(center, radius_x, radius_y):
    return [(center[0] + radius_x * math.cos(i * math.pi / 4), center[1] + radius_y * math.sin(i * math.pi / 4))
            for i in range(8)]


def resized(image, size):
    return image.resize(size, Image.LANCZOS)


def make_map(out):
    width, height = PLAY_AREA
    image = Image.new("RGBA", (width, height), (104, 170, 64, 255))
    draw = ImageDraw.Draw(image)
    rng = random.Random(7)
    for _ in range(2500):   # grass texture
        x, y = rng.randrange(width), rng.randrange(height)
        shade = rng.choice([(92, 156, 56, 255), (118, 184, 72, 255)])
        draw.ellipse([x - 3, y - 3, x + 3, y + 3], fill=shade)

    for border, color in ((8, (90, 62, 36, 255)), (0, (205, 166, 112, 255))):
        w = PATH_WIDTH + border
        for a, b in zip(PATH_POINTS, PATH_POINTS[1:]):
            draw.line([a, b], fill=color, width=w)
        for point in PATH_POINTS:
            draw.ellipse([point[0] - w / 2, point[1] - w / 2, point[0] + w / 2, point[1] + w / 2], fill=color)

    for center, rx, ry in LAKES:
        draw.polygon(octagon(center, rx + 6, ry + 6), fill=(70, 120, 60, 255))
        draw.polygon(octagon(center, rx, ry), fill=(52, 128, 200, 255))
        draw.polygon(octagon(center, rx * 0.7, ry * 0.85), fill=(70, 150, 220, 255))

    for left, top, right, bottom in FORESTS:   # dense trees: no building here
        draw.rounded_rectangle([left, top, right, bottom], radius=30, fill=(58, 110, 46, 255))
        for y in range(int(top) + 22, int(bottom) - 10, 36):
            for x in range(int(left) + 22 + (y // 36 % 2) * 18, int(right) - 10, 36):
                r = rng.randrange(17, 23)
                draw.ellipse([x - r, y - r, x + r, y + r], fill=rng.choice([(34, 100, 40, 255), (46, 120, 48, 255)]),
                             outline=OUTLINE, width=2)

    for kind, x, y in DECORATIONS:   # bushes and rocks: towers may not overlap them (D41)
        if kind == "bush":
            for dx, dy, r in ((0, 0, 22), (-16, 8, 16), (16, 8, 16)):
                draw.ellipse([x + dx - r, y + dy - r, x + dx + r, y + dy + r], fill=(46, 120, 40, 255), outline=OUTLINE, width=2)
        else:
            draw.ellipse([x - 18, y - 12, x + 18, y + 12], fill=(150, 150, 150, 255), outline=OUTLINE, width=2)
    image.save(out / "maps" / "map_meadow.png")


def rounded_panel(size, fill, border, radius=18, border_width=6):
    image = Image.new("RGBA", size, (0, 0, 0, 0))
    draw = ImageDraw.Draw(image)
    draw.rounded_rectangle([0, 0, size[0] - 1, size[1] - 1], radius=radius, fill=border)
    draw.rounded_rectangle([border_width, border_width, size[0] - 1 - border_width, size[1] - 1 - border_width],
                           radius=max(1, radius - border_width), fill=fill)
    return image


def wide_sheet(size, colors, icon):
    """A two-frame button sheet (normal, pressed/disabled); `icon(draw, width, height)` draws on each frame."""
    width, height = size
    sheet = Image.new("RGBA", (2 * width, height), (0, 0, 0, 0))
    for frame, (fill, border) in enumerate(colors):
        button = rounded_panel(size, fill, border, radius=height // 4)
        icon(ImageDraw.Draw(button), width, height)
        sheet.paste(button, (frame * width, 0), button)
    return sheet


def play_icon(draw, width, height):
    x, y, scale = width / 2, height / 2, height / 96
    draw.polygon([(x - 20 * scale, y - 24 * scale), (x - 20 * scale, y + 24 * scale), (x + 26 * scale, y)],
                 fill=(255, 255, 255, 255), outline=OUTLINE)


def restart_icon(draw, width, height):
    x = width / 2
    draw.arc([x - 24, 22, x + 24, 70], start=40, end=320, fill=(255, 255, 255, 255), width=8)
    draw.polygon([(x + 20, 22), (x + 32, 44), (x + 8, 42)], fill=(255, 255, 255, 255))


def make_buttons(ui):
    """The shop button, the start button (panel) and the end-screen restart button, at the sizes of sprites.h."""
    rounded_panel(SHOP_BUTTON_SIZE, (226, 196, 140, 255), (90, 60, 34, 255)).save(ui / "ui_shop_button.png")
    wide_sheet(START_BUTTON_SIZE, [((76, 175, 80, 255), (27, 94, 32, 255)), ((56, 120, 60, 255), (27, 70, 32, 255))],
               play_icon).save(ui / "ui_start_sheet.png")
    wide_sheet(END_RESTART_BUTTON_SIZE,
               [((245, 140, 40, 255), (150, 70, 10, 255)), ((200, 110, 30, 255), (120, 55, 10, 255))],
               restart_icon).save(ui / "ui_restart_sheet.png")


def make_ui(out, poc, font_path):
    ui = out / "ui"
    panel = Image.new("RGBA", (480, 1080), (120, 82, 48, 255))
    draw = ImageDraw.Draw(panel)
    for y in range(0, 1080, 24):   # wood planks
        draw.line([(0, y), (480, y)], fill=(104, 70, 40, 255), width=2)
    draw.rectangle([0, 0, 7, 1079], fill=(70, 46, 26, 255))
    panel.save(ui / "ui_panel.png")

    make_buttons(ui)

    resized(Image.open(poc / "icon_coin.png").convert("RGBA"), (48, 48)).save(ui / "ui_icon_coin.png")
    resized(Image.open(poc / "icon_heart.png").convert("RGBA"), (48, 48)).save(ui / "ui_icon_heart.png")

    flag = Image.new("RGBA", (48, 48), (0, 0, 0, 0))
    draw = ImageDraw.Draw(flag)
    draw.rectangle([10, 4, 14, 44], fill=(90, 60, 34, 255))
    draw.polygon([(14, 6), (42, 14), (14, 24)], fill=(229, 57, 53, 255), outline=OUTLINE)
    flag.save(ui / "ui_icon_round.png")

    ring = Image.new("RGBA", (512, 512), (0, 0, 0, 0))
    draw = ImageDraw.Draw(ring)
    draw.ellipse([4, 4, 507, 507], fill=(255, 255, 255, 60), outline=(255, 255, 255, 220), width=6)
    ring.save(ui / "ui_range_ring.png")

    font = ImageFont.truetype(font_path, 120)
    for name, text, fill in (("ui_banner_victory.png", "VICTORY!", (255, 213, 79, 255)),
                             ("ui_banner_defeat.png", "DEFEAT", (239, 83, 80, 255))):
        banner = rounded_panel((900, 300), (60, 40, 24, 235), (20, 12, 6, 255), radius=40, border_width=10)
        draw = ImageDraw.Draw(banner)
        draw.text((450, 150), text, font=font, fill=fill, anchor="mm", stroke_width=6, stroke_fill=(20, 12, 6, 255))
        banner.save(ui / name)


def make_digits(out, font_path):
    characters = "0123456789/$"
    sheet = Image.new("RGBA", (48 * len(characters), 64), (0, 0, 0, 0))
    font = ImageFont.truetype(font_path, 52)
    draw = ImageDraw.Draw(sheet)
    for index, character in enumerate(characters):
        draw.text((index * 48 + 24, 32), character, font=font, fill=(255, 255, 255, 255), anchor="mm",
                  stroke_width=4, stroke_fill=(30, 20, 10, 255))
    sheet.save(out / "fonts" / "font_digits_sheet.png")


def frames_of(sheet, count):
    width = sheet.width // count
    return [sheet.crop((i * width, 0, (i + 1) * width, sheet.height)) for i in range(count)]


def join_frames(frames):
    sheet = Image.new("RGBA", (sum(f.width for f in frames), frames[0].height), (0, 0, 0, 0))
    for index, frame in enumerate(frames):
        sheet.paste(frame, (index * frame.width, 0), frame)
    return sheet


def golden(frame):
    """Fast-tower variant: warmer colors, a gold ring and a star badge."""
    pixels = frame.copy()
    tint = Image.new("RGBA", frame.size, (255, 200, 40, 255))
    pixels = Image.composite(Image.blend(pixels, tint, 0.25), pixels, pixels.split()[3])
    result = Image.new("RGBA", frame.size, (0, 0, 0, 0))
    draw = ImageDraw.Draw(result)
    draw.ellipse([6, 6, frame.width - 7, frame.height - 7], outline=(255, 200, 40, 255), width=4)
    result.alpha_composite(pixels)
    draw = ImageDraw.Draw(result)
    cx, cy, r = frame.width - 18, 18, 12
    star = [(cx + (r if i % 2 == 0 else r / 2.3) * math.cos(-math.pi / 2 + i * math.pi / 5),
             cy + (r if i % 2 == 0 else r / 2.3) * math.sin(-math.pi / 2 + i * math.pi / 5)) for i in range(10)]
    draw.polygon(star, fill=(255, 215, 0, 255), outline=OUTLINE)
    return result


def boat(frame):
    """Boat variant: a wooden boat (bow up) with the land tower's frame on it."""
    size = frame.width
    result = Image.new("RGBA", (size, size), (0, 0, 0, 0))
    draw = ImageDraw.Draw(result)
    hull = [(size / 2, 4), (size - 22, 34), (size - 20, size - 14), (20, size - 14), (22, 34)]
    draw.polygon(hull, fill=(150, 98, 52, 255), outline=OUTLINE, width=3)
    inner = [(size / 2, 16), (size - 30, 40), (size - 28, size - 22), (28, size - 22), (30, 40)]
    draw.polygon(inner, fill=(186, 130, 76, 255))
    rider = resized(frame, (int(size * 0.72), int(size * 0.72)))
    offset = (size - rider.width) // 2
    result.alpha_composite(rider, (offset, offset + 4))
    return result


def make_sprites(out, poc):
    sprites = out / "sprites"
    resized(Image.open(poc / "bloon.png").convert("RGBA"), (72, 72)).save(sprites / "bloon_base.png")
    resized(Image.open(poc / "dart.png").convert("RGBA"), (24, 72)).save(sprites / "projectile_dart.png")
    resized(Image.open(poc / "bomb.png").convert("RGBA"), (48, 48)).save(sprites / "projectile_bomb.png")
    resized(Image.open(poc / "pop_sheet.png").convert("RGBA"), (864, 144)).save(sprites / "fx_pop_sheet.png")
    resized(Image.open(poc / "explosion_sheet.png").convert("RGBA"), (1344, 224)).save(sprites / "fx_explosion_sheet.png")

    monkey = frames_of(resized(Image.open(poc / "monkey_sheet.png").convert("RGBA"), (448, 112)), 4)
    cannon = frames_of(resized(Image.open(poc / "cannon_sheet.png").convert("RGBA"), (448, 112)), 4)
    variants = {
        "tower_dart_monkey_sheet.png": monkey,
        "tower_dart_monkey_fast_sheet.png": [golden(f) for f in monkey],
        "tower_bomb_cannon_sheet.png": cannon,
        "tower_bomb_cannon_fast_sheet.png": [golden(f) for f in cannon],
        "tower_monkey_boat_sheet.png": [boat(f) for f in monkey],
        "tower_monkey_boat_fast_sheet.png": [golden(boat(f)) for f in monkey],
        "tower_cannon_boat_sheet.png": [boat(f) for f in cannon],
        "tower_cannon_boat_fast_sheet.png": [golden(boat(f)) for f in cannon],
    }
    for name, frames in variants.items():
        join_frames(frames).save(sprites / name)


def main():
    if len(sys.argv) != 4:
        print(__doc__)
        sys.exit(1)
    poc, out, font_path = Path(sys.argv[1]), Path(sys.argv[2]), sys.argv[3]
    for folder in ("maps", "ui", "fonts", "sprites"):
        (out / folder).mkdir(parents=True, exist_ok=True)
    make_map(out)
    make_ui(out, poc, font_path)
    make_digits(out, font_path)
    make_sprites(out, poc)
    print("placeholder assets written to", out)


if __name__ == "__main__":
    main()
