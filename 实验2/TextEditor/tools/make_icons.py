# -*- coding: utf-8 -*-
"""生成 TextEditor 工具栏/菜单图标（32x32 透明背景 PNG）。"""
import os
from PIL import Image, ImageDraw, ImageFont

OUT = r"D:\1-dgut\QT\实验2\TextEditor\icons"
os.makedirs(OUT, exist_ok=True)

S = 32
INK = (39, 68, 114, 255)      # 深蓝
ACC = (192, 80, 77, 255)      # 红
GOLD = (230, 168, 44, 255)
WHITE = (255, 255, 255, 255)

font_paths = [
    r"C:\Windows\Fonts\segoeuib.ttf",
    r"C:\Windows\Fonts\arialbd.ttf",
    r"C:\Windows\Fonts\msyhbd.ttc",
]
FP = next((p for p in font_paths if os.path.exists(p)), None)


def new_img():
    img = Image.new("RGBA", (S, S), (0, 0, 0, 0))
    return img, ImageDraw.Draw(img)


def font(size):
    return ImageFont.truetype(FP, size) if FP else ImageFont.load_default()


def save(img, name):
    img.save(os.path.join(OUT, name + ".png"))


def rounded(d, box, r, outline=INK, width=3, fill=None):
    d.rounded_rectangle(box, radius=r, outline=outline, width=width, fill=fill)


def glyph_center(d, text, size, color=INK, dy=0):
    f = font(size)
    bb = d.textbbox((0, 0), text, font=f)
    w, h = bb[2] - bb[0], bb[3] - bb[1]
    d.text(((S - w) / 2 - bb[0], (S - h) / 2 - bb[1] + dy), text, font=f, fill=color)


# ---- new: 页面 + 折角 + 加号 ----
img, d = new_img()
d.polygon([(8, 4), (20, 4), (25, 9), (25, 28), (8, 28)], outline=INK, width=3)
d.line([(20, 4), (20, 9), (25, 9)], fill=INK, width=3)
d.line([(16, 14), (16, 23)], fill=ACC, width=3)
d.line([(11.5, 18.5), (20.5, 18.5)], fill=ACC, width=3)
save(img, "new")

# ---- open: 文件夹 ----
img, d = new_img()
d.polygon([(3, 11), (12, 11), (14, 8), (22, 8), (22, 11), (29, 11), (29, 26), (3, 26)],
          outline=INK, width=3)
d.line([(3, 15), (29, 15)], fill=GOLD, width=3)
save(img, "open")

# ---- save: 软盘 ----
img, d = new_img()
rounded(d, (5, 5, 27, 27), 3, width=3)
d.rectangle((10, 5, 21, 14), outline=INK, width=3)
d.rectangle((10, 18, 22, 27), outline=INK, width=3)
save(img, "save")

# ---- saveas: 软盘 + 星标 ----
img, d = new_img()
rounded(d, (3, 5, 22, 27), 3, width=3)
d.rectangle((7, 5, 17, 12), outline=INK, width=3)
d.rectangle((7, 17, 18, 27), outline=INK, width=3)
f = font(15)
d.text((18, 12), "+", font=f, fill=ACC)
save(img, "saveas")


# ---- undo / redo：弧线箭头 ----
def arrow(d, mirrored=False):
    if mirrored:
        d.arc((7, 8, 29, 30), 200, 340, fill=INK, width=3)
        d.polygon([(4, 12), (12, 11), (7, 19)], fill=INK)
    else:
        d.arc((3, 8, 25, 30), 200, 340, fill=INK, width=3)
        d.polygon([(28, 12), (20, 11), (25, 19)], fill=INK)


img, d = new_img()
arrow(d, False)
save(img, "undo")

img, d = new_img()
arrow(d, True)
save(img, "redo")

# ---- cut: 剪刀 ----
img, d = new_img()
d.line([(11, 7), (23, 23)], fill=INK, width=3)
d.line([(21, 7), (9, 23)], fill=INK, width=3)
d.ellipse((4, 19, 11, 27), outline=ACC, width=3)
d.ellipse((21, 19, 28, 27), outline=ACC, width=3)
save(img, "cut")

# ---- copy: 两个矩形 ----
img, d = new_img()
rounded(d, (4, 4, 20, 20), 2, width=3)
rounded(d, (11, 11, 28, 28), 2, width=3)
save(img, "copy")

# ---- paste: 剪贴板 ----
img, d = new_img()
rounded(d, (7, 6, 25, 28), 3, width=3)
d.rounded_rectangle((12, 3, 20, 8), radius=2, outline=INK, width=3, fill=(255, 255, 255, 255))
d.line([(11, 14), (21, 14)], fill=INK, width=2)
d.line([(11, 19), (21, 19)], fill=INK, width=2)
d.line([(11, 24), (17, 24)], fill=INK, width=2)
save(img, "paste")

# ---- selectall: 虚线框 ----
img, d = new_img()
for x0 in range(4, 29, 6):
    d.line([(x0, 5), (min(x0 + 3, 28), 5)], fill=INK, width=3)
    d.line([(x0, 27), (min(x0 + 3, 28), 27)], fill=INK, width=3)
for y0 in range(4, 29, 6):
    d.line([(5, y0), (5, min(y0 + 3, 28))], fill=INK, width=3)
    d.line([(27, y0), (27, min(y0 + 3, 28))], fill=INK, width=3)
f = font(13)
d.text((12, 9), "A", font=f, fill=ACC)
save(img, "selectall")

# ---- font: 字母 A ----
img, d = new_img()
d.line([(7, 26), (16, 6)], fill=INK, width=3)
d.line([(16, 6), (25, 26)], fill=INK, width=3)
d.line([(11, 18), (21, 18)], fill=INK, width=3)
save(img, "font")

# ---- fontcolor: A + 红色色条 ----
img, d = new_img()
d.line([(8, 22), (15, 5)], fill=INK, width=3)
d.line([(15, 5), (22, 22)], fill=INK, width=3)
d.line([(11, 15), (19, 15)], fill=INK, width=3)
d.rectangle((5, 25, 27, 29), fill=ACC)
save(img, "fontcolor")

# ---- background: 填充色块 ----
img, d = new_img()
d.rounded_rectangle((6, 8, 26, 26), radius=3, fill=(255, 232, 150, 255), outline=INK, width=3)
d.line([(20, 3), (27, 10)], fill=INK, width=3)
d.polygon([(17, 5), (26, 14), (20, 16)], fill=GOLD)
save(img, "background")

# ---- wrap: 折行箭头 ----
img, d = new_img()
d.line([(4, 8), (22, 8)], fill=INK, width=3)
d.line([(4, 16), (20, 16)], fill=INK, width=3)
d.arc((14, 12, 28, 24), 90, 270, fill=ACC, width=3)
d.polygon([(18, 20), (18, 28), (12, 24)], fill=ACC)
d.line([(4, 24), (24, 24)], fill=ACC, width=3)
save(img, "wrap")

# ---- linenumbers: 行号 ----
img, d = new_img()
f = font(9)
for i, y in enumerate((7, 14, 21, 28)):
    d.text((3, y - 5), str(i + 1), font=f, fill=ACC)
for y in (8, 15, 22, 29 - 4):
    d.line([(13, y), (28, y)], fill=INK, width=2)
save(img, "linenumbers")

# ---- find: 放大镜 ----
img, d = new_img()
d.ellipse((5, 5, 22, 22), outline=INK, width=3)
d.line([(20, 20), (27, 27)], fill=INK, width=4)
save(img, "find")

# ---- replace: 放大镜 + 箭头 ----
img, d = new_img()
d.ellipse((3, 6, 17, 20), outline=INK, width=3)
d.line([(15, 18), (21, 24)], fill=INK, width=3)
d.line([(21, 13), (29, 13)], fill=ACC, width=3)
d.polygon([(25, 8), (25, 18), (30, 13)], fill=ACC)
save(img, "replace")

# ---- about: i ----
img, d = new_img()
d.ellipse((4, 4, 28, 28), outline=INK, width=3)
d.ellipse((14.5, 8.5, 18, 12), fill=INK)
d.rectangle((14.5, 14, 18, 24), fill=INK)
save(img, "about")

# ---- autosave: 时钟 ----
img, d = new_img()
d.ellipse((4, 4, 28, 28), outline=INK, width=3)
d.line([(16, 9), (16, 16)], fill=ACC, width=3)
d.line([(16, 16), (22, 19)], fill=ACC, width=3)
save(img, "autosave")

# ---- 应用图标：带文字的页面 ----
img, d = new_img()
d.rounded_rectangle((6, 3, 26, 29), radius=3, fill=(255, 255, 255, 255), outline=INK, width=3)
for y, w in ((10, 13), (15, 13), (20, 9), (25, 11)):
    d.line([(10, y), (10 + w, y)], fill=INK, width=2)
save(img, "appicon")

print("icons ->", OUT, len(os.listdir(OUT)))
