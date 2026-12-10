QT += widgets

CONFIG += c++17

# You can make your code fail to compile if it uses deprecated APIs.
# In order to do so, uncomment the following line.
#DEFINES += QT_DISABLE_DEPRECATED_BEFORE=0x060000    # disables all the APIs deprecated before Qt 6.0.0

SOURCES += \
    AltarPuzzle.cpp \
    BasinPuzzle.cpp \
    CreditsWidget.cpp \
    DarkPathPuzzle.cpp \
    DialogueBox.cpp \
    Explorer.cpp \
    SpawnHealthSettings.cpp \
    ForestSpringPuzzle.cpp \
    HUDWidget.cpp \
    Level.cpp \
    LetterDialPuzzle.cpp \
    LetterTrailPuzzle.cpp \
    Level5.cpp \
    LevelCompleteWidget.cpp \
    LevelSelectWidget.cpp \
    MirrorBeamPuzzle.cpp \
    PatrolHazard.cpp \
    PressurePlatePuzzle.cpp \
    Puzzle.cpp \
    SaveManager.cpp \
    SaveSelectWidget.cpp \
    Sigil.cpp \
    SteppingStonePuzzle.cpp \
    TideCrossingPuzzle.cpp \   
    TideHazard.cpp \
    StrengthPuzzle.cpp \
    TileMap.cpp \
    TitleScreen.cpp \
    hazard.cpp \
    world.cpp \
    main.cpp \
    mainwindow.cpp

HEADERS += \
    AltarPuzzle.h \
    BasinPuzzle.h \
    CreditsWidget.h \
    DarkPathPuzzle.h \
    DialogueBox.h \
    Explorer.h \
    SpawnHealthSettings.h \
    ForestSpringPuzzle.h \
    HUDWidget.h \
    Level.h \
    LetterDialPuzzle.h \
    LetterTrailPuzzle.h \
    Level5.h \
    LevelCompleteWidget.h \
    LevelSelectWidget.h \
    MirrorBeamPuzzle.h \
    PatrolHazard.h \
    PressurePlatePuzzle.h \
    Puzzle.h \
    SaveManager.h \
    SaveSelectWidget.h \
    Sigil.h \
    SteppingStonePuzzle.h \
    TideCrossingPuzzle.h \
    TideHazard.h \
    StrengthPuzzle.h \
    TileMap.h \
    TitleScreen.h \
    hazard.h \
    world.h \
    mainwindow.h

FORMS += \
    mainwindow.ui

# Default rules for deployment.
qnx: target.path = /tmp/$${TARGET}/bin
else: unix:!android: target.path = /opt/$${TARGET}/bin
!isEmpty(target.path): INSTALLS += target

RESOURCES += \
    resources.qrc
