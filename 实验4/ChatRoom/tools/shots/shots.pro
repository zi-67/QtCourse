QT += core gui widgets network
CONFIG += c++17
TEMPLATE = app
TARGET = ChatDemo

INCLUDEPATH += ../../common ../../server ../../client

SOURCES += \
    demo.cpp \
    ../../server/chatserver.cpp \
    ../../server/clientworker.cpp \
    ../../server/serverwindow.cpp \
    ../../client/chatclient.cpp \
    ../../client/clientwindow.cpp

HEADERS += \
    ../../server/chatserver.h \
    ../../server/clientworker.h \
    ../../server/serverwindow.h \
    ../../client/chatclient.h \
    ../../client/clientwindow.h \
    ../../common/chatprotocol.h \
    ../../common/chatstyle.h