#!/usr/bin/env python3
"""Generate Vita2MIC sce_sys launcher and LiveArea assets."""

from __future__ import annotations

from pathlib import Path

from PIL import Image, ImageDraw, ImageFont

ROOT = Path(__file__).resolve().parents[1]
SCE = ROOT / "sce_sys"

BG = (26, 31, 46)
BG2 = (18, 22, 34)
ACCENT = (80, 220, 120)
VITA_BLUE = (0, 102, 204)
WHITE = (240, 245, 255)
MUTED = (120, 130, 150)


def get_source_art_path() -> Path:
    candidates = [
        Path("/home/ellie/.cursor/projects/home-ellie-Documents-PSVita-Vita2MIC/assets/Gemini_Generated_Image_rr9m2crr9m2crr9m-eddd1e23-296d-4d2a-b580-75e0e102f0e7.png"),
        Path("/home/ellie/.cursor/projects/home-ellie-Documents-PSVita-Vita2MIC/assets/Gemini_Generated_Image_i47hj2i47hj2i47h-db4ac20f-d169-4957-8cff-a6020e0a251b.png"),
        ROOT / "assets" / "vita-mic-logo.png",
    ]
    for path in candidates:
        if path.exists():
            return path
    raise FileNotFoundError("No source artwork found for Vita assets.")


def lerp(a: int, b: int, t: float) -> int:
    return int(a + (b - a) * t)


def gradient(size: tuple[int, int], c1: tuple[int, int, int], c2: tuple[int, int, int]) -> Image.Image:
    w, h = size
    img = Image.new("RGB", size)
    px = img.load()
    for y in range(h):
        t = y / max(h - 1, 1)
        row = (lerp(c1[0], c2[0], t), lerp(c1[1], c2[1], t), lerp(c1[2], c2[2], t))
        for x in range(w):
            px[x, y] = row
    return img


def load_font(size: int) -> ImageFont.FreeTypeFont | ImageFont.ImageFont:
    for path in (
        "/usr/share/fonts/truetype/dejavu/DejaVuSans-Bold.ttf",
        "/usr/share/fonts/dejavu/DejaVuSans-Bold.ttf",
        "/usr/share/fonts/google-noto/NotoSans-Bold.ttf",
    ):
        try:
            return ImageFont.truetype(path, size)
        except OSError:
            continue
    return ImageFont.load_default()


def load_source_art() -> Image.Image:
    return Image.open(get_source_art_path()).convert("RGBA")


def contain(image: Image.Image, size: tuple[int, int], margin: int = 0) -> Image.Image:
    max_w = max(1, size[0] - margin * 2)
    max_h = max(1, size[1] - margin * 2)
    scale = min(max_w / image.width, max_h / image.height)
    scaled = image.resize(
        (max(1, int(image.width * scale)), max(1, int(image.height * scale))),
        Image.Resampling.LANCZOS,
    )
    canvas = Image.new("RGBA", size, (0, 0, 0, 0))
    x = (size[0] - scaled.width) // 2
    y = (size[1] - scaled.height) // 2
    canvas.alpha_composite(scaled, (x, y))
    return canvas


def crop_lower_text(image: Image.Image) -> Image.Image:
    # Removes the lower caption area from the supplied artwork for tighter icon/layout crops.
    return image.crop((80, 120, 930, 840))


def add_credit(image: Image.Image, text: str, size: int, y: int) -> Image.Image:
    out = image.convert("RGBA")
    draw = ImageDraw.Draw(out)
    font = load_font(size)
    bbox = draw.textbbox((0, 0), text, font=font)
    tw = bbox[2] - bbox[0]
    x = (out.width - tw) // 2
    shadow = (0, 0, 0, 220)
    color = (240, 225, 170, 255)
    draw.text((x + 1, y + 1), text, fill=shadow, font=font)
    draw.text((x, y), text, fill=color, font=font)
    return out


def draw_mic(draw: ImageDraw.ImageDraw, cx: int, cy: int, scale: float, fill, stroke=None, width=2):
    s = scale
    body_w = int(34 * s)
    body_h = int(48 * s)
    x0 = cx - body_w // 2
    y0 = cy - body_h // 2 - int(8 * s)
    draw.rounded_rectangle((x0, y0, x0 + body_w, y0 + body_h), radius=int(16 * s), fill=fill, outline=stroke, width=width)
    # grille lines
    for i in range(1, 4):
        yy = y0 + int(body_h * i / 4)
        draw.line((x0 + int(6 * s), yy, x0 + body_w - int(6 * s), yy), fill=stroke or fill, width=max(1, int(1.5 * s)))
    # stand arc
    arc_box = (cx - int(24 * s), cy + int(8 * s), cx + int(24 * s), cy + int(40 * s))
    draw.arc(arc_box, start=0, end=180, fill=stroke or fill, width=max(2, int(3 * s)))
    # stem + base
    draw.line((cx, cy + int(24 * s), cx, cy + int(44 * s)), fill=stroke or fill, width=max(2, int(3 * s)))
    draw.rounded_rectangle(
        (cx - int(22 * s), cy + int(42 * s), cx + int(22 * s), cy + int(50 * s)),
        radius=int(4 * s),
        fill=stroke or fill,
    )


def draw_wifi(draw: ImageDraw.ImageDraw, x: int, y: int, scale: float, color):
    for i, r in enumerate((10, 18, 26)):
        r = int(r * scale)
        draw.arc((x - r, y - r, x + r, y + r), start=300, end=60, fill=color, width=max(2, int(2 * scale)))


def draw_vu_bars(draw: ImageDraw.ImageDraw, x: int, y: int, w: int, h: int, levels=(0.4, 0.7, 0.55, 0.9, 0.35)):
    bar_w = w // (len(levels) * 2)
    gap = bar_w
    for i, lv in enumerate(levels):
        bx = x + i * (bar_w + gap)
        bh = max(4, int(h * lv))
        draw.rounded_rectangle((bx, y + h - bh, bx + bar_w, y + h), radius=2, fill=ACCENT)


def make_icon0() -> Image.Image:
    bg = gradient((128, 128), (10, 10, 16), (2, 2, 6)).convert("RGBA")
    art = contain(load_source_art(), (128, 128), margin=2)
    bg.alpha_composite(art)
    return bg.convert("RGB")


def make_startup() -> Image.Image:
    bg = gradient((280, 158), (20, 24, 34), (8, 10, 18)).convert("RGBA")
    art = contain(load_source_art(), (280, 158), margin=14)
    bg.alpha_composite(art)
    return add_credit(bg, "by Elisalien", 14, 132).convert("RGB")


def make_bg() -> Image.Image:
    bg = gradient((840, 500), (16, 18, 28), (4, 6, 12)).convert("RGBA")
    art = contain(load_source_art(), (840, 500), margin=26)
    bg.alpha_composite(art)
    return add_credit(bg, "by Elisalien", 30, 438).convert("RGB")


def make_pic0() -> Image.Image:
    bg = gradient((960, 544), (12, 14, 22), (2, 3, 8)).convert("RGBA")
    art = contain(load_source_art(), (960, 544), margin=24)
    bg.alpha_composite(art)
    return bg.convert("RGB")


def write_template(path: Path) -> None:
    path.write_text(
        """<?xml version="1.0" encoding="utf-8"?>

<livearea style="a1" format-ver="01.00" content-rev="1">
\t<livearea-background>
\t\t<image>bg.png</image>
\t</livearea-background>

\t<gate>
\t\t<startup-image>startup.png</startup-image>
\t</gate>
</livearea>
""",
        encoding="utf-8",
    )


def save_indexed(image: Image.Image, path: Path) -> None:
    indexed = image.quantize(colors=256, method=Image.Quantize.MEDIANCUT, dither=Image.Dither.FLOYDSTEINBERG)
    indexed.save(path, optimize=True)


def main() -> None:
    live = SCE / "livearea" / "contents"
    live.mkdir(parents=True, exist_ok=True)

    save_indexed(make_icon0(), SCE / "icon0.png")
    save_indexed(make_bg(), live / "bg.png")
    save_indexed(make_startup(), live / "startup.png")
    save_indexed(make_pic0(), SCE / "pic0.png")
    write_template(live / "template.xml")

    print("Wrote Vita2MIC sce_sys assets:")
    for p in sorted(SCE.rglob("*")):
        if p.is_file():
            print(f"  {p.relative_to(ROOT)}  ({p.stat().st_size} bytes)")


if __name__ == "__main__":
    main()
