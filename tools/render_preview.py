#!/usr/bin/env python3
"""Render a deterministic desktop preview of the 240x320 device scenes."""

from pathlib import Path
from PIL import Image, ImageDraw, ImageFont


W, H = 240, 320
FONT_PATH = "/System/Library/Fonts/STHeiti Medium.ttc"
FONT = ImageFont.truetype(FONT_PATH, 15)
SMALL = ImageFont.truetype(FONT_PATH, 12)
TITLE = ImageFont.truetype(FONT_PATH, 20)


def rr(draw, box, radius, fill, outline=None, width=1):
    draw.rounded_rectangle(box, radius=radius, fill=fill, outline=outline, width=width)


def text_center(draw, box, text, font, fill):
    left, top, right, bottom = box
    bounds = draw.multiline_textbbox((0, 0), text, font=font, align="center", spacing=5)
    tw, th = bounds[2] - bounds[0], bounds[3] - bounds[1]
    draw.multiline_text(((left + right - tw) / 2, (top + bottom - th) / 2), text,
                        font=font, fill=fill, align="center", spacing=5)


def draw_corridor(draw):
    draw.rectangle((0, 0, W, H), fill="#071426")
    rr(draw, (8, 48, 232, 239), 18, "#17213d")
    rr(draw, (8, 220, 232, 312), 18, "#271e37")
    rr(draw, (164, 67, 210, 131), 18, "#0a1026")
    draw.ellipse((172, 75, 202, 105), fill="#d9ecff")
    draw.ellipse((186, 72, 212, 110), fill="#0a1026")
    rr(draw, (24, 72, 76, 136), 4, "#9c793c")
    rr(draw, (29, 77, 71, 131), 2, "#111a32")
    text_center(draw, (29, 77, 71, 131), "幽灵", SMALL, "#c7d4f5")
    for i in range(4):
        draw.rectangle((34 + i * 48, 246 + i * 2, 68 + i * 48, 249 + i * 2), fill="#473a55")


def draw_luigi(draw, ox=22, oy=126, jump=False):
    if jump:
        oy -= 20
    rr(draw, (ox + 6, oy + 48, ox + 28, oy + 96), 7, "#47515c")
    rr(draw, (ox + 9, oy + 53, ox + 25, oy + 81), 5, "#26b34a")
    rr(draw, (ox + 26, oy + 27, ox + 64, oy + 64), 13, "#f2b98b")
    rr(draw, (ox + 22, oy + 18, ox + 64, oy + 35), 10, "#26b34a")
    rr(draw, (ox + 47, oy + 28, ox + 71, oy + 36), 4, "#26b34a")
    draw.text((ox + 37, oy + 16), "L", font=SMALL, fill="white")
    rr(draw, (ox + 53, oy + 39, ox + 60, oy + 47), 2, "#16130f")
    rr(draw, (ox + 45, oy + 51, ox + 65, oy + 57), 3, "#3c2418")
    rr(draw, (ox + 25, oy + 62, ox + 67, oy + 96), 9, "#26b34a")
    rr(draw, (ox + 32, oy + 70, ox + 62, oy + 99), 5, "#1769aa")
    rr(draw, (ox + 22, oy + 66, ox + 33, oy + 91), 5, "#f2b98b")
    rr(draw, (ox + 18, oy + 84, ox + 34, oy + 96), 6, "white")
    rr(draw, (ox + 36, oy + 96, ox + 49, oy + 119), 4, "#1769aa")
    rr(draw, (ox + 53, oy + 96, ox + 66, oy + 119), 4, "#1769aa")
    rr(draw, (ox + 29, oy + 113, ox + 53, oy + 122), 4, "#5a301c")
    rr(draw, (ox + 50, oy + 113, ox + 76, oy + 122), 4, "#5a301c")
    rr(draw, (ox + 64, oy + 77, ox + 80, oy + 85), 4, "#afc0c9")


def draw_ghost(draw):
    rr(draw, (142, 138, 212, 210), 30, "#f7fbff")
    rr(draw, (139, 183, 163, 211), 12, "#f7fbff")
    rr(draw, (188, 183, 212, 211), 12, "#f7fbff")
    rr(draw, (158, 160, 167, 175), 5, "#17213d")
    rr(draw, (184, 160, 193, 175), 5, "#17213d")
    rr(draw, (170, 183, 184, 193), 6, "#6b2f59")


def draw_coins(draw):
    for row in range(3):
        for col in range(3 - row):
            x, y = 147 + col * 24 + row * 12, 183 - row * 22
            draw.ellipse((x, y, x + 22, y + 22), fill="#ffd23f", outline="#f09918", width=3)


def draw_dirt(draw):
    draw.ellipse((138, 204, 216, 216), fill="#321923")
    rr(draw, (141, 183, 213, 211), 14, "#59301e")
    draw.ellipse((145, 168, 180, 203), fill="#74401f")
    draw.ellipse((163, 152, 201, 202), fill="#8e542d")
    draw.ellipse((185, 172, 214, 203), fill="#6b3a22")
    rr(draw, (154, 184, 166, 191), 4, "#b7a28b")
    rr(draw, (193, 188, 206, 196), 4, "#8e857d")
    draw.rectangle((173, 147, 176, 157), fill="#456a35")
    draw.ellipse((166, 145, 176, 151), fill="#69a84d")
    draw.ellipse((175, 143, 185, 149), fill="#83be55")
    draw.ellipse((150, 175, 157, 180), fill="#b68555")
    draw.ellipse((181, 165, 187, 170), fill="#c09363")


def panel(kind, title, prompt):
    image = Image.new("RGB", (W, H))
    draw = ImageDraw.Draw(image)
    draw_corridor(draw)
    rr(draw, (16, 14, 224, 42), 10, "#0c1830")
    draw.text((24, 20), "金币 8", font=SMALL, fill="#ffd23f")
    draw.text((96, 20), "骨头 3", font=SMALL, fill="#f4e8cb")
    draw.text((172, 20), "分 12", font=SMALL, fill="white")
    draw_luigi(draw, jump=kind == "monster")
    if kind == "monster": draw_ghost(draw)
    elif kind == "coins": draw_coins(draw)
    elif kind == "dirt": draw_dirt(draw)
    rr(draw, (16, 270, 224, 304), 12, "#0c1830")
    text_center(draw, (16, 270, 224, 304), prompt, FONT, "white")
    draw.text((12, 50), title, font=SMALL, fill="#a6b8dd")
    return image


def main():
    scenes = [
        panel("ready", "安全走廊", "最下：走一步"),
        panel("monster", "遇到怪兽", "最下：跳过去"),
        panel("coins", "遇到金币", "最上：吸金币"),
        panel("dirt", "遇到土堆", "中间：吹散"),
    ]
    sheet = Image.new("RGB", (W * 4, H), "#071426")
    for index, scene in enumerate(scenes):
        sheet.paste(scene, (index * W, 0))
    output = Path("releases/luigi-haunted-step-0.1.3-preview.png")
    output.parent.mkdir(parents=True, exist_ok=True)
    sheet.save(output)
    print(output)


if __name__ == "__main__":
    main()
