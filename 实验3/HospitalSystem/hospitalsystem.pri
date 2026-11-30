# 主程序与截图/录屏程序共用的源文件清单
INCLUDEPATH += $$PWD

SOURCES += \
    $$PWD/database.cpp \
    $$PWD/delegates.cpp \
    $$PWD/patientdialog.cpp \
    $$PWD/doctordialog.cpp \
    $$PWD/departmentdialog.cpp \
    $$PWD/mainwindow.cpp

HEADERS += \
    $$PWD/database.h \
    $$PWD/delegates.h \
    $$PWD/patientdialog.h \
    $$PWD/doctordialog.h \
    $$PWD/departmentdialog.h \
    $$PWD/mainwindow.h \
    $$PWD/apptheme.h

RESOURCES += $$PWD/resources.qrc
