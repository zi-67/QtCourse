# -*- coding: utf-8 -*-
"""抓取“数据库连接失败”的提示框与禁用登录后的主界面，用于实验报告异常场景截图。

做法：以错误的数据库目录启动程序 -> 用 Win32 枚举窗口 -> PrintWindow 截图 -> 关闭窗口。
"""

import ctypes
import os
import subprocess
import time
from ctypes import wintypes

from PIL import Image

USER32 = ctypes.windll.user32
GDI32 = ctypes.windll.gdi32

# 高分屏下先声明 DPI 感知，否则 GetWindowRect/PrintWindow 拿到的是缩放后的逻辑坐标，
# 截图会把对话框右侧和底部裁掉。
try:
    ctypes.windll.shcore.SetProcessDpiAwareness(2)
except Exception:  # noqa: BLE001
    USER32.SetProcessDPIAware()

EXE = r"D:\1-dgut\QT\实验3\HospitalSystem\build\release\HospitalSystem.exe"
SHOTS = r"D:\1-dgut\QT\实验3\screenshots"
PW_CLIENTONLY = 0


class RECT(ctypes.Structure):
    _fields_ = [("left", ctypes.c_long), ("top", ctypes.c_long),
                ("right", ctypes.c_long), ("bottom", ctypes.c_long)]


def find_window(prefix):
    found = []

    @ctypes.WINFUNCTYPE(wintypes.BOOL, wintypes.HWND, wintypes.LPARAM)
    def callback(hwnd, _):
        if not USER32.IsWindowVisible(hwnd):
            return True
        length = USER32.GetWindowTextLengthW(hwnd)
        if length:
            buf = ctypes.create_unicode_buffer(length + 1)
            USER32.GetWindowTextW(hwnd, buf, length + 1)
            if buf.value.startswith(prefix):
                found.append(hwnd)
                return False
        return True

    USER32.EnumWindows(callback, 0)
    return found[0] if found else None


def grab(hwnd, path):
    rect = RECT()
    USER32.GetWindowRect(hwnd, ctypes.byref(rect))
    width = rect.right - rect.left
    height = rect.bottom - rect.top
    hdc = USER32.GetWindowDC(hwnd)
    mem_dc = GDI32.CreateCompatibleDC(hdc)
    bitmap = GDI32.CreateCompatibleBitmap(hdc, width, height)
    GDI32.SelectObject(mem_dc, bitmap)
    USER32.PrintWindow(hwnd, mem_dc, 2)

    class BITMAPINFOHEADER(ctypes.Structure):
        _fields_ = [("biSize", wintypes.DWORD), ("biWidth", ctypes.c_long),
                    ("biHeight", ctypes.c_long), ("biPlanes", wintypes.WORD),
                    ("biBitCount", wintypes.WORD), ("biCompression", wintypes.DWORD),
                    ("biSizeImage", wintypes.DWORD), ("biXPelsPerMeter", ctypes.c_long),
                    ("biYPelsPerMeter", ctypes.c_long), ("biClrUsed", wintypes.DWORD),
                    ("biClrImportant", wintypes.DWORD)]

    header = BITMAPINFOHEADER()
    header.biSize = ctypes.sizeof(BITMAPINFOHEADER)
    header.biWidth = width
    header.biHeight = -height
    header.biPlanes = 1
    header.biBitCount = 32
    header.biCompression = 0

    buffer = ctypes.create_string_buffer(width * height * 4)
    GDI32.GetDIBits(mem_dc, bitmap, 0, height, buffer, ctypes.byref(header), 0)
    image = Image.frombuffer("RGBA", (width, height), buffer, "raw", "BGRA", 0, 1)
    image.convert("RGB").save(path, "PNG")
    GDI32.DeleteObject(bitmap)
    GDI32.DeleteDC(mem_dc)
    USER32.ReleaseDC(hwnd, hdc)
    print("saved", path, width, "x", height)


def close(hwnd):
    USER32.PostMessageW(hwnd, 0x0010, 0, 0)  # WM_CLOSE


def main():
    env = dict(os.environ)
    env["HOSPITAL_DB_DIR"] = r"Z:\hospital_not_exist\data"
    env["PATH"] = r"D:\Qt\6.7.2\mingw_64\bin;D:\Qt\Tools\mingw1120_64\bin;" + env["PATH"]
    proc = subprocess.Popen([EXE], env=env)
    time.sleep(4)

    box = find_window("数据库连接失败")
    if box:
        grab(box, os.path.join(SHOTS, "26_db_error.png"))
        close(box)
        time.sleep(1)
    else:
        print("未找到错误提示框")

    main_window = find_window("医院诊疗信息管理系统")
    if main_window:
        grab(main_window, os.path.join(SHOTS, "27_db_disabled.png"))
        close(main_window)
    else:
        print("未找到主窗口")

    time.sleep(0.6)
    proc.kill()


if __name__ == "__main__":
    main()
