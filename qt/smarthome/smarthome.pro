QT       += core gui

greaterThan(QT_MAJOR_VERSION, 4): QT += widgets

CONFIG += c++11
DEFINES += QT_DEPRECATED_WARNINGS

SOURCES += \
    dht11.cpp \
    lightsensor.cpp \
    led.cpp \
    main.cpp \
    mqtt.cpp \
    stepper.cpp \
    sr501.cpp \
    widget.cpp

HEADERS += \
    dht11.h \
    lightsensor.h \
    led.h \
    mqtt.h \
    stepper.h \
    sr501.h \
    widget.h

FORMS += \
    widget.ui

RESOURCES += \
    res.qrc

unix:!macx: LIBS += -L$$PWD/lib/ -lmqttclient -lpthread

INCLUDEPATH += \
    $$PWD/include \
    $$PWD/include/test \
    $$PWD/include/common \
    $$PWD/include/common/log \
    $$PWD/include/mqtt \
    $$PWD/include/mqttclient \
    $$PWD/include/network \
    $$PWD/include/platform/linux

DEPENDPATH += \
    $$PWD/include \
    $$PWD/include/test \
    $$PWD/include/common \
    $$PWD/include/common/log \
    $$PWD/include/mqtt \
    $$PWD/include/mqttclient \
    $$PWD/include/network \
    $$PWD/include/platform/linux

qnx: target.path = /tmp/$${TARGET}/bin
else: unix:!android: target.path = /opt/$${TARGET}/bin
!isEmpty(target.path): INSTALLS += target
