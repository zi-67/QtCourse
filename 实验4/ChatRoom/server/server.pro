QT += core gui widgets network
CONFIG += c++17

TARGET = chatserver
TEMPLATE = app

INCLUDEPATH += ../common

SOURCES += \
    main.cpp \
    chatserver.cpp \
    clientworker.cpp \
    serverwindow.cpp

HEADERS += \
    chatserver.h \
    clientworker.h \
    serverwindow.h \
    ../common/chatprotocol.h \
    ../common/chatstyle.h