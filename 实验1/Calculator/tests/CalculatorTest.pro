#-------------------------------------------------
#
# 实验1：计算器逻辑自动化测试（Qt Test 框架）
# 与被测程序共用同一份 calculator.h/.cpp/.ui，测试鼠标点击与键盘输入两条输入路径
#
#-------------------------------------------------

QT       += core gui widgets testlib

greaterThan(QT_MAJOR_VERSION, 4): QT += widgets

TARGET    = CalculatorTest
TEMPLATE  = app

CONFIG   += c++17 testcase console
CONFIG   -= app_bundle

INCLUDEPATH += $$PWD/..

SOURCES += \
    CalculatorTest.cpp \
    ../calculator.cpp

HEADERS += \
    ../calculator.h

FORMS += \
    ../calculator.ui
