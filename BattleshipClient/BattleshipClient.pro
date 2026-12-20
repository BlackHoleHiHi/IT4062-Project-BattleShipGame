QT       += core gui network

greaterThan(QT_MAJOR_VERSION, 4): QT += widgets

CONFIG += c++11

# You can make your code fail to compile if it uses deprecated APIs.
# In order to do so, uncomment the following line.
#DEFINES += QT_DISABLE_DEPRECATED_BEFORE=0x060000    # disables all the APIs deprecated before Qt 6.0.0

SOURCES += \
    blast.cpp \
    boardcell.cpp \
    gamemanager.cpp \
    HistoryReplay/itemhistory.cpp \
    UserRanking/itemuser.cpp \
    UserRanking/listrank.cpp \
    main.cpp \
    mainwindow.cpp \
    HistoryReplay/replaymanager.cpp \
    ship.cpp

HEADERS += \
    blast.h \
    boardcell.h \
    gamemanager.h \
    HistoryReplay/itemhistory.h \
    UserRanking/itemuser.h \
    UserRanking/listrank.h \
    mainwindow.h \
    HistoryReplay/replaymanager.h \
    ship.h \
    utils.h

FORMS += \
    HistoryReplay/itemhistory.ui \
    UserRanking/itemuser.ui \
    UserRanking/listrank.ui \
    mainwindow.ui

# Default rules for deployment.
qnx: target.path = /tmp/$${TARGET}/bin
else: unix:!android: target.path = /opt/$${TARGET}/bin
!isEmpty(target.path): INSTALLS += target
