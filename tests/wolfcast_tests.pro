QT += core gui testlib network
CONFIG += c++17 testcase
TEMPLATE = app
TARGET = wolfcast_tests
INCLUDEPATH += ../src
HEADERS += ../src/backend.h ../src/discovery.h
SOURCES += wolfcast_tests.cpp ../src/backend.cpp ../src/discovery.cpp
