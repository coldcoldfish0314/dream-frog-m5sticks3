from pathlib import Path
from PIL import Image, ImageDraw, ImageFont
import math


ROOT = Path(__file__).resolve().parents[1]
OUT_DIR = ROOT / "assets"
OUT_DIR.mkdir(exist_ok=True)

W, H = 320, 180
SCALE = 3


def rgb(hex_color):
    hex_color = hex_color.lstrip("#")
    return tuple(int(hex_color[i : i + 2], 16) for i in (0, 2, 4))


COLORS = {
    "bg_top": rgb("#0b142e"),
    "bg_bottom": rgb("#1d3868"),
    "water": rgb("#13535b"),
    "water_line": rgb("#379191"),
    "frog": rgb("#75e79a"),
    "belly": rgb("#c0fbb5"),
    "cheek": rgb("#ff8fb3"),
    "outline": rgb("#255b49"),
    "pink": rgb("#ff6eae"),
    "yellow": rgb("#ffe262"),
    "cyan": rgb("#6aeeee"),
    "white": rgb("#f5fff9"),
    "dark": rgb("#171f2a"),
    "text": rgb("#b4ffe2"),
}


try:
    FONT_BIG = ImageFont.truetype("arialbd.ttf", 28)
    FONT_SMALL = ImageFont.truetype("arial.ttf", 13)
except OSError:
    FONT_BIG = ImageFont.load_default()
    FONT_SMALL = ImageFont.load_default()


def draw_gradient(draw):
    for y in range(H):
        mix = y / (H - 1)
        r = int(COLORS["bg_top"][0] * (1 - mix) + COLORS["bg_bottom"][0] * mix)
        g = int(COLORS["bg_top"][1] * (1 - mix) + COLORS["bg_bottom"][1] * mix)
        b = int(COLORS["bg_top"][2] * (1 - mix) + COLORS["bg_bottom"][2] * mix)
        draw.line((0, y, W, y), fill=(r, g, b))

    for i in range(44):
        x = (i * 37 + 19) % W
        y = (i * 23 + 11) % (H - 42)
        color = COLORS["yellow"] if i % 3 == 0 else (124, 214, 255)
        draw.point((x, y), fill=color)
        if i % 5 == 0:
            draw.point((x + 1, y), fill=color)

    draw.ellipse((-35, H - 35, W + 35, H + 36), fill=COLORS["water"])
    draw.line((0, H - 34, W, H - 34), fill=COLORS["water_line"], width=2)


def block(draw, cx, cy, gx, gy, gw, gh, color, s=SCALE):
    draw.rectangle(
        (cx + gx * s, cy + gy * s, cx + (gx + gw) * s - 1, cy + (gy + gh) * s - 1),
        fill=color,
    )


def draw_frog(draw, x, y, look_x=0, look_y=0):
    s = SCALE
    for args in [
        (-5, -4, 10, 1),
        (-6, -3, 12, 1),
        (-7, -2, 14, 6),
        (-6, 4, 12, 2),
        (-4, 6, 3, 1),
        (1, 6, 3, 1),
        (-5, -6, 3, 3),
        (2, -6, 3, 3),
    ]:
        block(draw, x, y, *args, COLORS["outline"], s=s)

    for args in [
        (-5, -3, 10, 1),
        (-6, -2, 12, 5),
        (-5, 3, 10, 2),
        (-4, 5, 3, 1),
        (1, 5, 3, 1),
    ]:
        block(draw, x, y, *args, COLORS["frog"], s=s)

    block(draw, x, y, -4, -5, 2, 2, COLORS["white"], s=s)
    block(draw, x, y, 2, -5, 2, 2, COLORS["white"], s=s)
    block(draw, x, y, -3 + look_x, -4 + look_y, 1, 1, COLORS["dark"], s=s)
    block(draw, x, y, 3 + look_x, -4 + look_y, 1, 1, COLORS["dark"], s=s)
    block(draw, x, y, -4, -5, 1, 1, COLORS["white"], s=s)
    block(draw, x, y, -3, 1, 6, 3, COLORS["belly"], s=s)
    block(draw, x, y, -6, 0, 2, 1, COLORS["cheek"], s=s)
    block(draw, x, y, 4, 0, 2, 1, COLORS["cheek"], s=s)
    block(draw, x, y, -2, 1, 4, 1, COLORS["dark"], s=s)


def draw_star(draw, cx, cy, color=COLORS["yellow"], r=12):
    pts = [
        (cx, cy - r),
        (cx + 3, cy - 3),
        (cx + r, cy),
        (cx + 3, cy + 3),
        (cx, cy + r),
        (cx - 3, cy + 3),
        (cx - r, cy),
        (cx - 3, cy - 3),
    ]
    draw.polygon(pts, fill=color)
    draw.ellipse((cx - 4, cy - 4, cx + 4, cy + 4), fill=(255, 245, 174))


def draw_drop(draw, x, y, kind, frame):
    bob = int(math.sin((frame + kind * 2) * 0.55) * 3)
    y += bob
    if kind == 0:
        draw.ellipse((x - 8, y - 4, x + 8, y + 12), fill=COLORS["cyan"])
        draw.polygon([(x, y - 14), (x - 7, y + 2), (x + 7, y + 2)], fill=COLORS["cyan"])
        draw.point((x + 3, y - 1), fill=COLORS["white"])
    elif kind == 1:
        draw_star(draw, x, y, COLORS["yellow"], 10)
    else:
        draw.rounded_rectangle((x - 9, y - 7, x + 9, y + 8), radius=5, fill=rgb("#c284ff"))
        draw.ellipse((x - 5, y - 10, x + 1, y - 4), fill=rgb("#edccff"))


def centered(draw, text, y, font, fill):
    bbox = draw.textbbox((0, 0), text, font=font)
    draw.text(((W - (bbox[2] - bbox[0])) // 2, y), text, font=font, fill=fill)


def make_frame(i):
    img = Image.new("RGB", (W, H), COLORS["bg_top"])
    draw = ImageDraw.Draw(img)
    draw_gradient(draw)

    centered(draw, "DREAM FROG", 15, FONT_BIG, COLORS["yellow"])
    centered(draw, "M5StickS3 pixel tongue game", 49, FONT_SMALL, COLORS["text"])

    draw_drop(draw, 78, 92, 0, i)
    draw_drop(draw, 238, 84, 2, i)
    star_x, star_y = 224, 125
    draw_star(draw, star_x, star_y, COLORS["yellow"], 13)

    frog_x = 126 + int(math.sin(i * 0.35) * 3)
    frog_y = 125 + int(math.sin(i * 0.55) * 2)
    tongue_phase = (i % 18) / 17
    if tongue_phase < 0.55:
        p = tongue_phase / 0.55
    else:
        p = 1 - ((tongue_phase - 0.55) / 0.45)
    p = max(0, min(1, p))

    draw_frog(draw, frog_x, frog_y, look_x=1, look_y=0)
    base = (frog_x + 18, frog_y + 7)
    tip = (int(base[0] + (star_x - base[0]) * p), int(base[1] + (star_y - base[1]) * p))
    tongue_color = COLORS["yellow"] if p > 0.88 else COLORS["pink"]
    draw.line((base, tip), fill=tongue_color, width=6)
    draw.ellipse((tip[0] - 5, tip[1] - 5, tip[0] + 5, tip[1] + 5), fill=tongue_color)

    for n in range(7):
        angle = i * 0.25 + n * 0.9
        x = int(star_x + math.cos(angle) * (17 + n % 2 * 5))
        y = int(star_y + math.sin(angle) * (12 + n % 3 * 2))
        draw.point((x, y), fill=COLORS["white"])

    return img


def main():
    frames = [make_frame(i) for i in range(36)]
    gif_path = OUT_DIR / "m5burner-cover-dream-frog.gif"
    png_path = OUT_DIR / "m5burner-cover-dream-frog.png"
    frames[10].save(png_path)
    frames[0].save(
        gif_path,
        save_all=True,
        append_images=frames[1:],
        duration=70,
        loop=0,
        optimize=True,
    )
    print(gif_path)
    print(png_path)


if __name__ == "__main__":
    main()
