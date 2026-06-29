QT += widgets

CONFIG += c++17

# You can make your code fail to compile if it uses deprecated APIs.
# DEFINES += QT_DISABLE_DEPRECATED_BEFORE=0x060000

SOURCES += \
    main.cpp \
    mainwindow.cpp \
    ../Verification/SHA256.cpp

HEADERS += \
    mainwindow.h \
    ../Verification/SHA256.h

FORMS += \
    mainwindow.ui

LIBS += -ladvapi32

RESOURCES += resources.qrc

# Default rules for deployment.
qnx: target.path = /tmp/$${TARGET}/bin
else: unix:!android: target.path = /opt/$${TARGET}/bin

!isEmpty(target.path): INSTALLS += target