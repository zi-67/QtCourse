# 截图/录屏驱动工程：复用主程序源码，只替换 main()
QT += core gui widgets

CONFIG += c++17
TEMPLATE = app
TARGET = TextEditorShots

include(../../texteditor.pri)

SOURCES += demo.cpp
