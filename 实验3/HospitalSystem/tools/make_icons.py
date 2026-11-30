import os
from PIL import Image, ImageDraw

OUT = r"D:\1-dgut\QT\实验3\HospitalSystem\icons"
os.makedirs(OUT, exist_ok=True)

BLUE = (43, 108, 176, 255)
DARK = (31, 45, 61, 255)
WHITE = (255, 255, 255, 255)
FG = WHITE
SIZE = 32


def canvas():
    img = Image.new("RGBA", (SIZE, SIZE), (0, 0, 0, 0))
    return img, ImageDraw.Draw(img)


def save(img, name):
    img.save(os.path.join(OUT, name + ".png"), "PNG")


def icon_patient():
    img, d = canvas()
    d.ellipse((11, 5, 21, 15), outline=WHITE, width=2)
    d.arc((5, 14, 27, 30), 180, 360, fill=WHITE, width=2)
    save(img, "patient")


def icon_doctor():
    img, d = canvas()
    d.ellipse((10, 4, 22, 16), outline=WHITE, width=2)
    d.arc((4, 15, 28, 33), 180, 360, fill=WHITE, width=2)
    d.line((23, 8, 23, 18), fill=WHITE, width=2)
    d.arc((19, 16, 27, 24), 0, 180, fill=WHITE, width=2)
    save(img, "doctor")


def icon_dept():
    img, d = canvas()
    d.rectangle((7, 6, 25, 27), outline=WHITE, width=2)
    for y in (11, 16, 21):
        d.line((11, y, 14, y), fill=WHITE, width=2)
        d.line((18, y, 21, y), fill=WHITE, width=2)
    d.line((14, 27, 14, 23), fill=WHITE, width=2)
    d.line((18, 27, 18, 23), fill=WHITE, width=2)
    save(img, "dept")


def icon_log():
    img, d = canvas()
    d.rectangle((8, 5, 24, 27), outline=WHITE, width=2)
    for y in (11, 16, 21):
        d.line((12, y, 20, y), fill=WHITE, width=2)
    save(img, "log")


def icon_query():
    img, d = canvas()
    d.ellipse((6, 6, 20, 20), outline=WHITE, width=2)
    d.line((20, 20, 27, 27), fill=WHITE, width=3)
    save(img, "query")


def icon_db():
    img, d = canvas()
    d.ellipse((7, 5, 25, 11), outline=WHITE, width=2)
    d.line((7, 8, 7, 24), fill=WHITE, width=2)
    d.line((25, 8, 25, 24), fill=WHITE, width=2)
    d.arc((7, 21, 25, 27), 0, 180, fill=WHITE, width=2)
    save(img, "database")


def icon_about():
    img, d = canvas()
    d.ellipse((5, 5, 27, 27), outline=WHITE, width=2)
    d.ellipse((14, 9, 18, 13), fill=WHITE)
    d.line((16, 15, 16, 23), fill=WHITE, width=2)
    save(img, "about")


def icon_plus():
    img, d = canvas()
    d.line((16, 7, 16, 25), fill=WHITE, width=3)
    d.line((7, 16, 25, 16), fill=WHITE, width=3)
    save(img, "add")


def icon_edit():
    img, d = canvas()
    d.polygon([(7, 25), (9, 19), (21, 7), (25, 11), (13, 23)], outline=WHITE)
    d.line((9, 19, 13, 23), fill=WHITE, width=2)
    save(img, "edit")


def icon_delete():
    img, d = canvas()
    d.line((8, 10, 24, 10), fill=WHITE, width=2)
    d.line((13, 6, 19, 6), fill=WHITE, width=2)
    d.line((10, 10, 11, 26), fill=WHITE, width=2)
    d.line((22, 10, 21, 26), fill=WHITE, width=2)
    d.line((11, 26, 21, 26), fill=WHITE, width=2)
    save(img, "delete")


def icon_search():
    img, d = canvas()
    d.ellipse((6, 6, 20, 20), outline=WHITE, width=2)
    d.line((20, 20, 26, 26), fill=WHITE, width=3)
    save(img, "search")


def icon_reset():
    img, d = canvas()
    d.arc((6, 7, 26, 27), 40, 320, fill=WHITE, width=2)
    d.polygon([(24, 5), (25, 13), (18, 10)], fill=WHITE)
    save(img, "reset")


def icon_logout():
    img, d = canvas()
    d.arc((4, 6, 20, 26), 90, 270, fill=WHITE, width=2)
    d.line((12, 16, 27, 16), fill=WHITE, width=2)
    d.polygon([(22, 11), (28, 16), (22, 21)], fill=WHITE)
    save(img, "logout")


def icon_refresh():
    img, d = canvas()
    d.arc((7, 7, 25, 25), 30, 300, fill=WHITE, width=2)
    d.polygon([(23, 5), (26, 12), (18, 11)], fill=WHITE)
    save(img, "refresh")


def icon_exec():
    img, d = canvas()
    d.polygon([(10, 7), (25, 16), (10, 25)], fill=WHITE)
    save(img, "exec")


def icon_clear():
    img, d = canvas()
    d.line((9, 9, 23, 23), fill=WHITE, width=3)
    d.line((23, 9, 9, 23), fill=WHITE, width=3)
    save(img, "clear")


def icon_app():
    img, d = canvas()
    d.rounded_rectangle((2, 2, 30, 30), radius=7, fill=(43, 108, 176, 255))
    d.rectangle((14, 7, 18, 25), fill=WHITE)
    d.rectangle((7, 14, 25, 18), fill=WHITE)
    img.save(os.path.join(OUT, "app.png"), "PNG")
    img.resize((64, 64), Image.LANCZOS).save(os.path.join(OUT, "app_64.png"), "PNG")


icon_patient()
icon_doctor()
icon_dept()
icon_log()
icon_query()
icon_db()
icon_about()
icon_plus()
icon_edit()
icon_delete()
icon_search()
icon_reset()
icon_logout()
icon_refresh()
icon_exec()
icon_clear()
icon_app()
print("icons:", sorted(os.listdir(OUT)))

