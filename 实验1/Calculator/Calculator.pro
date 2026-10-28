#-------------------------------------------------
#
# 实验1：带键盘事件的计算器
# 开发环境：Qt 6.7.2 (MinGW 11.2.0 64-bit) + Qt Creator
#
#-------------------------------------------------

QT       += core gui

greaterThan(QT_MAJOR_VERSION, 4): QT += widgets

TARGET   = Calculator
TEMPLATE = app

CONFIG  += c++17

# 源文件
SOURCES += \
    main.cpp \
    calculator.cpp

HEADERS += \
    calculator.h

FORMS += \
    calculator.ui
