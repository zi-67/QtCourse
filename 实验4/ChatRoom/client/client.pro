QT += core gui widgets network
CONFIG += c++17

TARGET = chatclient
TEMPLATE = app

INCLUDEPATH += ../common

SOURCES += \
    main.cpp \
    chatclient.cpp \
    clientwindow.cpp

HEADERS += \
    chatclient.h \
    clientwindow.h \
    ../common/chatprotocol.h \
    ../common/chatstyle.h