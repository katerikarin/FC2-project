QT += testlib
CONFIG += console testcase
CONFIG -= app_bundle
VPATH += "$$PWD/.."
INCLUDEPATH += "$$PWD/.."
include(../RuinsOfTheUnown.pro)
SOURCES -= main.cpp
SOURCES += trainer_feedback_m2.cpp
TARGET = trainer_feedback_m2
