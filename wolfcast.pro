QT += core gui qml quick quickcontrols2 network
CONFIG += c++17 release
TEMPLATE = app
TARGET = wolfcast
HEADERS += src/backend.h
SOURCES += src/main.cpp src/backend.cpp
RESOURCES += src/resources.qrc
