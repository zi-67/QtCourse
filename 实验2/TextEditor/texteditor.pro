QT       += core gui widgets

greaterThan(QT_MAJOR_VERSION, 4): QT += widgets

CONFIG   += c++17
TEMPLATE  = app
TARGET    = TextEditor

# 公共源文件（主程序与自动化截图/测试程序共用）
include(texteditor.pri)

SOURCES += main.cpp
