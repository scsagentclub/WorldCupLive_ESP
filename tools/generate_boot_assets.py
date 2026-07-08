#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""
Generate 2026 World Cup boot animation frames for M5StickS3 (135x240, 24-bit BMP).
Output: ../data/boot/frame_XX.bmp

Design elements:
- FIFA World Cup 2026 stylized logo (gold trophy + "26")
- #WeAre26 hashtag
- Three host-nation mascots: Maple (moose), Zayu (jaguar), Clutch (eagle)
"""

from PIL import Image, ImageDraw, ImageFont
import os
import math

W, H = 135, 240
OUT_DIR = os.path.join(os.path.dirname(__file__), '..', 'data', 'boot')
NUM_FRAMES = 16

# Colors
C_BG_TOP = (10, 14, 39)      # dark navy
C_BG_BOT = (0, 0, 0)          # black
C_GOLD = (255, 215, 0)
C_GOLD_DARK = (180, 140, 0)
C_RED = (220, 40, 40)         # Canada
C_GREEN = (20, 160, 60)       # Mexico
C_BLUE = (30, 90, 180)        # USA
C_WHITE = (255, 255, 255)
C_SILVER = (180, 180, 180)


def ensure_dir(path):
    os.makedirs(path, exist_ok=True)


def gradient_bg(draw, top, bottom):
    for y in range(H):
        t = y / H
        r = int(top[0] * (1 - t) + bottom[0] * t)
        g = int(top[1] * (1 - t) + bottom[1] * t)
        b = int(top[2] * (1 - t) + bottom[2] * t)
        draw.line([(0, y), (W, y)], fill=(r, g, b))


def draw_star(draw, cx, cy, r, fill, points=5):
    pts = []
    for i in range(points * 2):
        angle = math.pi / 2 + i * math.pi / points
        rad = r if i % 2 == 0 else r * 0.4
        px = cx + math.cos(angle) * rad
        py = cy - math.sin(angle) * rad
        pts.append((px, py))
    draw.polygon(pts, fill=fill)


def draw_trophy(draw, cx, cy, scale, alpha=255):
    """Stylized FIFA World Cup trophy."""
    s = scale
    # Base
    draw.rounded_rectangle(
        [int(cx - 22*s), int(cy + 38*s), int(cx + 22*s), int(cy + 46*s)],
        radius=int(3*s), fill=C_GOLD_DARK, outline=C_GOLD, width=1
    )
    draw.rounded_rectangle(
        [int(cx - 18*s), int(cy + 34*s), int(cx + 18*s), int(cy + 38*s)],
        radius=int(2*s), fill=C_GOLD
    )
    # Stem
    draw.rectangle([int(cx - 5*s), int(cy + 12*s), int(cx + 5*s), int(cy + 34*s)], fill=C_GOLD)
    # Cup body
    draw.polygon([
        (int(cx - 14*s), int(cy + 12*s)),
        (int(cx + 14*s), int(cy + 12*s)),
        (int(cx), int(cy - 18*s))
    ], fill=C_GOLD)
    # Inner cup (black)
    draw.polygon([
        (int(cx - 8*s), int(cy + 6*s)),
        (int(cx + 8*s), int(cy + 6*s)),
        (int(cx), int(cy - 6*s))
    ], fill=(20, 20, 20))
    # Handles
    draw.arc([int(cx - 22*s), int(cy + 8*s), int(cx - 10*s), int(cy + 26*s)],
             start=180, end=360, fill=C_GOLD, width=int(3*s))
    draw.arc([int(cx + 10*s), int(cy + 8*s), int(cx + 22*s), int(cy + 26*s)],
             start=0, end=180, fill=C_GOLD, width=int(3*s))
    # Shine highlight
    draw.line([(int(cx - 6*s), int(cy - 8*s)), (int(cx - 2*s), int(cy + 8*s))], fill=(255, 255, 200), width=int(2*s))


def draw_26_text(draw, cx, cy, alpha=255):
    """Large '26' behind trophy, centered to fit 135px width."""
    try:
        font_big = ImageFont.truetype("arialbd.ttf", 78)
    except Exception:
        font_big = ImageFont.load_default()

    text = "26"
    # Measure using textbbox if available
    try:
        bbox = draw.textbbox((0, 0), text, font=font_big)
        tw = bbox[2] - bbox[0]
    except Exception:
        tw = 90
    x = cx - tw // 2
    # Shadow
    draw.text((x + 2, cy + 2), text, font=font_big, fill=(30, 30, 50))
    # Two-tone: '2' red, '6' blue by splitting per character
    try:
        bbox2 = draw.textbbox((0, 0), "2", font=font_big)
        w2 = bbox2[2] - bbox2[0]
    except Exception:
        w2 = 42
    draw.text((x, cy), "2", font=font_big, fill=C_RED)
    draw.text((x + w2 - 4, cy), "6", font=font_big, fill=C_BLUE)


def _intpts(pts):
    """Cast points/rectangles to integers. Handles flat list or list of tuples."""
    if not pts:
        return pts
    if isinstance(pts[0], (tuple, list)):
        return [(int(x), int(y)) for x, y in pts]
    return [int(v) for v in pts]

def draw_mascot_maple(draw, cx, cy, s):
    """Simplified Maple the Moose (Canada)."""
    # Head
    draw.ellipse(_intpts([cx - 10*s, cy - 8*s, cx + 10*s, cy + 12*s]), fill=(139, 90, 60))
    # Antlers
    draw.line(_intpts([(cx - 8*s, cy - 6*s), (cx - 18*s, cy - 18*s)]), fill=(80, 50, 30), width=int(3*s))
    draw.line(_intpts([(cx + 8*s, cy - 6*s), (cx + 18*s, cy - 18*s)]), fill=(80, 50, 30), width=int(3*s))
    draw.ellipse(_intpts([cx - 20*s, cy - 20*s, cx - 16*s, cy - 16*s]), fill=(80, 50, 30))
    draw.ellipse(_intpts([cx + 16*s, cy - 20*s, cx + 20*s, cy - 16*s]), fill=(80, 50, 30))
    # Ears
    draw.ellipse(_intpts([cx - 12*s, cy - 4*s, cx - 6*s, cy + 2*s]), fill=(139, 90, 60))
    draw.ellipse(_intpts([cx + 6*s, cy - 4*s, cx + 12*s, cy + 2*s]), fill=(139, 90, 60))
    # Maple leaf on forehead (red)
    draw.polygon(_intpts([
        (cx, cy - 8*s),
        (cx - 4*s, cy - 2*s),
        (cx - 2*s, cy - 2*s),
        (cx - 3*s, cy + 2*s),
        (cx, cy + 1*s),
        (cx + 3*s, cy + 2*s),
        (cx + 2*s, cy - 2*s),
        (cx + 4*s, cy - 2*s),
    ]), fill=C_RED)
    # Eyes
    draw.ellipse(_intpts([cx - 4*s, cy - 1*s, cx - 2*s, cy + 1*s]), fill=C_WHITE)
    draw.ellipse(_intpts([cx + 2*s, cy - 1*s, cx + 4*s, cy + 1*s]), fill=C_WHITE)
    draw.ellipse(_intpts([cx - 3*s, cy, cx - 2*s, cy + 1*s]), fill=(0, 0, 0))
    draw.ellipse(_intpts([cx + 3*s, cy, cx + 4*s, cy + 1*s]), fill=(0, 0, 0))


def draw_mascot_zayu(draw, cx, cy, s):
    """Simplified Zayu the Jaguar (Mexico)."""
    # Head
    draw.ellipse(_intpts([cx - 10*s, cy - 8*s, cx + 10*s, cy + 10*s]), fill=(220, 160, 60))
    # Ears
    draw.polygon(_intpts([(cx - 10*s, cy - 6*s), (cx - 14*s, cy - 14*s), (cx - 5*s, cy - 10*s)]), fill=(200, 140, 50))
    draw.polygon(_intpts([(cx + 10*s, cy - 6*s), (cx + 14*s, cy - 14*s), (cx + 5*s, cy - 10*s)]), fill=(200, 140, 50))
    # Spots
    draw.ellipse(_intpts([cx - 6*s, cy - 4*s, cx - 3*s, cy - 1*s]), fill=(40, 30, 20))
    draw.ellipse(_intpts([cx + 4*s, cy - 5*s, cx + 7*s, cy - 2*s]), fill=(40, 30, 20))
    draw.ellipse(_intpts([cx - 2*s, cy + 2*s, cx + 1*s, cy + 5*s]), fill=(40, 30, 20))
    # Green mask/accents
    draw.polygon(_intpts([
        (cx - 7*s, cy - 2*s), (cx, cy + 4*s), (cx + 7*s, cy - 2*s),
        (cx + 4*s, cy - 6*s), (cx - 4*s, cy - 6*s)
    ]), fill=C_GREEN)
    # Eyes
    draw.ellipse(_intpts([cx - 5*s, cy - 2*s, cx - 2*s, cy + 1*s]), fill=C_WHITE)
    draw.ellipse(_intpts([cx + 2*s, cy - 2*s, cx + 5*s, cy + 1*s]), fill=C_WHITE)
    draw.ellipse(_intpts([cx - 4*s, cy - 1*s, cx - 3*s, cy]), fill=(0, 0, 0))
    draw.ellipse(_intpts([cx + 3*s, cy - 1*s, cx + 4*s, cy]), fill=(0, 0, 0))
    # Nose
    draw.ellipse(_intpts([cx - 2*s, cy + 4*s, cx + 2*s, cy + 7*s]), fill=(30, 30, 30))


def draw_mascot_clutch(draw, cx, cy, s):
    """Simplified Clutch the Bald Eagle (USA)."""
    # White head
    draw.ellipse(_intpts([cx - 9*s, cy - 8*s, cx + 9*s, cy + 4*s]), fill=C_WHITE)
    # Brown body
    draw.ellipse(_intpts([cx - 8*s, cy, cx + 8*s, cy + 12*s]), fill=(80, 50, 30))
    # Beak
    draw.polygon(_intpts([(cx - 3*s, cy + 1*s), (cx + 3*s, cy + 1*s), (cx, cy + 7*s)]), fill=(255, 200, 0))
    # Eyes
    draw.ellipse(_intpts([cx - 5*s, cy - 3*s, cx - 2*s, cy]), fill=(200, 220, 255))
    draw.ellipse(_intpts([cx + 2*s, cy - 3*s, cx + 5*s, cy]), fill=(200, 220, 255))
    draw.ellipse(_intpts([cx - 4*s, cy - 2*s, cx - 3*s, cy - 1*s]), fill=(0, 0, 0))
    draw.ellipse(_intpts([cx + 3*s, cy - 2*s, cx + 4*s, cy - 1*s]), fill=(0, 0, 0))
    # Blue accent (USA)
    draw.arc(_intpts([cx - 10*s, cy - 10*s, cx + 10*s, cy + 2*s]), start=0, end=180, fill=C_BLUE, width=int(2*s))


def draw_frame(idx):
    img = Image.new('RGB', (W, H), (0, 0, 0))
    draw = ImageDraw.Draw(img)
    gradient_bg(draw, C_BG_TOP, C_BG_BOT)

    t = idx / (NUM_FRAMES - 1)
    cx = W // 2

    # Phase control
    fade_in = min(1.0, t * 3.0)
    logo_phase = min(1.0, max(0.0, (t - 0.15) * 2.5))
    text_phase = min(1.0, max(0.0, (t - 0.45) * 2.5))
    mascot_phase = min(1.0, max(0.0, (t - 0.65) * 2.5))

    # Sparkles background
    for i in range(8):
        sx = (i * 17 + idx * 3) % W
        sy = (i * 23 + idx * 2) % (H // 2)
        br = int(80 + 60 * math.sin(idx * 0.5 + i))
        draw.ellipse([sx, sy, sx + 2, sy + 2], fill=(br, br, br + 20))

    # Top text: FIFA WORLD CUP
    try:
        font_top = ImageFont.truetype("arialbd.ttf", 14)
        font_tag = ImageFont.truetype("arialbd.ttf", 16)
        font_name = ImageFont.truetype("arial.ttf", 10)
    except Exception:
        font_top = ImageFont.load_default()
        font_tag = ImageFont.load_default()
        font_name = ImageFont.load_default()

    top_text = "FIFA WORLD CUP"
    try:
        tw = draw.textlength(top_text, font=font_top)
    except Exception:
        bbox = draw.textbbox((0, 0), top_text, font=font_top)
        tw = bbox[2] - bbox[0]
    a = int(255 * fade_in)
    draw.text((int(cx - tw / 2), 10), top_text, font=font_top, fill=(a, a, a))

    # 26 logo
    logo_y = 75
    # "26" behind trophy, slides up slightly
    dy = int((1 - logo_phase) * 20)
    draw_26_text(draw, cx, logo_y + dy)
    # Trophy in front
    draw_trophy(draw, cx, logo_y + dy, 1.0)

    # #WeAre26
    if text_phase > 0:
        tag_text = "#WeAre26"
        try:
            tw2 = draw.textlength(tag_text, font=font_tag)
        except Exception:
            bbox = draw.textbbox((0, 0), tag_text, font=font_tag)
            tw2 = bbox[2] - bbox[0]
        a = int(255 * text_phase)
        # Bright gold with shadow
        draw.text((int(cx - tw2 / 2 + 1), 139), tag_text, font=font_tag, fill=(40, 30, 0))
        draw.text((int(cx - tw2 / 2), 138), tag_text, font=font_tag, fill=(a, a * 230 // 255, 0))

    # Mascots
    if mascot_phase > 0:
        base_y = 180
        offset = int((1 - mascot_phase) * 30)
        positions = [cx - 42, cx, cx + 42]
        # Small country color bars under each mascot
        draw.ellipse([positions[0] - 12, base_y + offset - 10, positions[0] + 12, base_y + offset + 14], fill=C_RED)
        draw.ellipse([positions[1] - 12, base_y + offset - 10, positions[1] + 12, base_y + offset + 14], fill=C_GREEN)
        draw.ellipse([positions[2] - 12, base_y + offset - 10, positions[2] + 12, base_y + offset + 14], fill=C_BLUE)

        draw_mascot_maple(draw, positions[0], base_y + offset - 4, 0.55)
        draw_mascot_zayu(draw, positions[1], base_y + offset - 4, 0.55)
        draw_mascot_clutch(draw, positions[2], base_y + offset - 4, 0.55)

        # Names
        names = ["Maple", "Zayu", "Clutch"]
        for px, name in zip(positions, names):
            try:
                tw3 = draw.textlength(name, font=font_name)
            except Exception:
                bbox = draw.textbbox((0, 0), name, font=font_name)
                tw3 = bbox[2] - bbox[0]
            draw.text((int(px - tw3 / 2), base_y + 20 + offset), name, font=font_name, fill=C_SILVER)

    return img


def main():
    ensure_dir(OUT_DIR)
    # Remove old frames
    for f in os.listdir(OUT_DIR):
        if f.startswith('frame_') and f.endswith('.bmp'):
            os.remove(os.path.join(OUT_DIR, f))

    for i in range(NUM_FRAMES):
        img = draw_frame(i)
        path = os.path.join(OUT_DIR, f"frame_{i+1:02d}.bmp")
        img.save(path, 'BMP')
        print(f"Saved {path}")

    print(f"\nDone. {NUM_FRAMES} frames in {OUT_DIR}")


if __name__ == '__main__':
    main()
