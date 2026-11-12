# 主程序与截图/测试程序共用的源文件清单
# 用 $$PWD 保证被其他目录的 .pro include 时路径仍然正确

INCLUDEPATH += $$PWD

SOURCES += \
    $$PWD/mainwindow.cpp \
    $$PWD/codeeditor.cpp \
    $$PWD/finddialog.cpp \
    $$PWD/replacedialog.cpp \
    $$PWD/aboutdialog.cpp

HEADERS += \
    $$PWD/mainwindow.h \
    $$PWD/codeeditor.h \
    $$PWD/finddialog.h \
    $$PWD/replacedialog.h \
    $$PWD/aboutdialog.h

FORMS += $$PWD/mainwindow.ui

RESOURCES += $$PWD/res.qrc
