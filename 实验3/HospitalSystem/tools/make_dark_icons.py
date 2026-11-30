import os

from PIL import Image

OUT = r"D:\1-dgut\QT\实验3\HospitalSystem\icons"
COLOR = (43, 108, 176)
for name in os.listdir(OUT):
    if not name.endswith(".png") or name.endswith("_dark.png") or name.startswith("app"):
        continue
    img = Image.open(os.path.join(OUT, name)).convert("RGBA")
    pixels = img.load()
    for y in range(img.height):
        for x in range(img.width):
            r, g, b, a = pixels[x, y]
            if a > 0:
                pixels[x, y] = (COLOR[0], COLOR[1], COLOR[2], a)
    img.save(os.path.join(OUT, name[:-4] + "_dark.png"), "PNG")
print("done")
