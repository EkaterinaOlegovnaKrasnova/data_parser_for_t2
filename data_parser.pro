QT       += core gui
QT       += sql
greaterThan(QT_MAJOR_VERSION, 4): QT += widgets

CONFIG += c++17

# You can make your code fail to compile if it uses deprecated APIs.
# In order to do so, uncomment the following line.
#DEFINES += QT_DISABLE_DEPRECATED_BEFORE=0x060000    # disables all the APIs deprecated before Qt 6.0.0

SOURCES += \
    fishbuble_label.cpp \
    main.cpp \
    mainwindow.cpp \
    parcer_window.cpp \
    reader_config_all.cpp \
    reader_mdb.cpp

HEADERS += \
    fishbuble_label.h \
    mainwindow.h \
    parcer_window.h \
    reader_config_all.h \
    reader_mdb.h

FORMS += \
    mainwindow.ui \
    parcer_window.ui

# Default rules for deployment.
qnx: target.path = /tmp/$${TARGET}/bin
else: unix:!android: target.path = /opt/$${TARGET}/bin
!isEmpty(target.path): INSTALLS += target

RESOURCES += \
    res.qrc
include(QXlsx-master/QXlsx/QXlsx.pri)
RC_FILE = app.rc

