QT += testlib
CONFIG += console testcase
CONFIG -= app_bundle
VPATH += "$$PWD/.."
INCLUDEPATH += "$$PWD/.."
include(../RuinsOfTheUnown.pro)
SOURCES -= main.cpp
SOURCES += spawn_health_m2.cpp
TARGET = spawn_health_m2
