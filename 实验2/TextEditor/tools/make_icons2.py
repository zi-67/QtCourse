# -*- coding: utf-8 -*-
"""微调 5 个图标：new / open / saveas / undo / redo / wrap。"""
import os
from PIL import Image, ImageDraw, ImageFont

OUT = r"D:\1-dgut\QT\实验2\TextEditor\icons"
S = 32
INK = (39, 68, 114, 255)
ACC = (192, 80, 77, 255)
GOLD = (230, 168, 44, 255)
LIGHT = (255, 232, 150, 255)


def new_img():
    img = Image.new("RGBA", (S, S), (0, 0, 0, 0))
    return img, ImageDraw.Draw(img)


def save(img, name):
    img.save(os.path.join(OUT, name + ".png"))


# new：页面 + 折角 + 小加号
img, d = new_img()
d.polygon([(8, 4), (20, 4), (25, 9), (25, 28), (8, 28)], outline=INK, width=3)
d.line([(20, 4), (20, 9), (25, 9)], fill=INK, width=3)
d.line([(16, 18), (16, 26)], fill=ACC, width=3)
d.line([(12, 22), (20, 22)], fill=ACC, width=3)
save(img, "new")

# open：文件夹（带标签页）
img, d = new_img()
d.polygon([(3, 9), (11, 9), (13, 6), (27, 6), (27, 25), (3, 25)], fill=LIGHT, outline=INK, width=3)
d.polygon([(3, 12), (27, 12), (27, 25), (3, 25)], fill=GOLD, outline=INK, width=3)
save(img, "open")

# saveas：软盘 + 加号
img, d = new_img()
d.rounded_rectangle((5, 5, 27, 27), radius=3, outline=INK, width=3)
d.rectangle((10, 5, 21, 14), outline=INK, width=3)
d.rectangle((10, 18, 18, 27), outline=INK, width=3)
d.line([(22, 18), (22, 25)], fill=ACC, width=3)
d.line([(18.5, 21.5), (25.5, 21.5)], fill=ACC, width=3)
save(img, "saveas")


# undo / redo：U 形回转箭头
def uturn(d, mirrored=False):
    if mirrored:
        d.arc((10, 13, 27, 27), 180, 360, fill=INK, width=3)   # 顶部半圆
        d.line([(27, 20), (27, 11)], fill=INK, width=3)
        d.polygon([(21, 11), (33, 11), (27, 3)], fill=INK)      # 右侧箭头朝上
        d.line([(10, 20), (10, 26)], fill=INK, width=3)
    else:
        d.arc((5, 13, 22, 27), 0, 180, fill=INK, width=3)
        d.line([(5, 20), (5, 11)], fill=INK, width=3)
        d.polygon([(-1, 11), (11, 11), (5, 3)], fill=INK)
        d.line([(22, 20), (22, 26)], fill=INK, width=3)


img, d = new_img()
uturn(d, False)
save(img, "undo")

img, d = new_img()
uturn(d, True)
save(img, "redo")

# wrap：折行返回箭头
img, d = new_img()
d.line([(4, 7), (27, 7)], fill=INK, width=3)
d.line([(4, 14), (27, 14)], fill=INK, width=3)
d.line([(4, 24), (22, 24)], fill=ACC, width=3)
d.line([(22, 24), (22, 12)], fill=ACC, width=3)
d.polygon([(16, 12), (28, 12), (22, 19)], fill=ACC)
save(img, "wrap")

print("ok")
