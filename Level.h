#ifndef LEVEL_H
#define LEVEL_H

#include <QObject>
#include <QGraphicsScene>
#include <QGraphicsRectItem>
#include <QList>
#include <QSet>
#include <QRectF>
#include <QStringList>
#include "Explorer.h"
#include "Puzzle.h"
#include "Sigil.h"
#include "hazard.h"
#include "world.h"
#include "TileMap.h"
#include <QGraphicsPixmapItem>
#include "SteppingStonePuzzle.h"
#include "PressurePlatePuzzle.h"
#include "MirrorBeamPuzzle.h"
#include "LetterDialPuzzle.h"
#include "PatrolHazard.h"
#include "DarkPathPuzzle.h"
#include "Level5.h"
#include "ForestSpringPuzzle.h"
#include "BasinPuzzle.h"
#include "TideHazard.h"
#include "TideCrossingPuzzle.h"
#include "StrengthPuzzle.h"

// Holds everything inside one level: the two explorers, the walls, the exit and the puzzles.
// MainWindow calls update() every game tick and reset() when the level restarts.
class Level : public QObject
{
    Q_OBJECT

public:
    Level(QGraphicsScene* scene, QObject* parent = nullptr, const QString& configDirectory = QString());

    void loadLevel(int levelNumber);
    void update();
    void update(double elapsedSeconds);
    void reset();
    void triggerFlash();
    void triggerWaterCannon();
    void requestClue();

    // keys are remembered while they are held so both players can move together
    void keyPressed(int key);
    void keyReleased(int key);
    void clearHeldKeys();

    Explorer* getExplorerA();
    Explorer* getExplorerB();
    bool bothAtExit();
    int mapPixelWidth() const;
    int mapPixelHeight() const;

    void unloadLevel();
    void randomizeDemoConfig();

    void debugJumpLevel5Phase(int phaseNumber);
    bool hasCameraOverride() const;
    QPointF cameraOverrideTarget() const;
    void onMousePress(const QPointF& scenePos);
    void onMouseMove(const QPointF& scenePos);
    void onMouseRelease(const QPointF& scenePos);


signals:
    void clueCollected(int clueId);
    void dialogueRequested(const QStringList& pages, const QString& speaker = QString());
    void level5Completed();

private slots:
    void openGate();
    void openEntrance();
    void weakenGate();
    void openTreasure();
    void onWrongPlateTriggered();
    void showSigilLetter(int clueId);
    void onPuzzleMistake();
    void onMirrorTimeUp();
    void onBasinsFilled();
    void onWrongBasin();
    void onPumpIsOff();
    void onTideSettled();
    void onGotMachop();
    void onBouldersReset();
    void openTowerExit();

private:
    QGraphicsRectItem* addWall(int x, int y, int w, int h);
    void addSolid(const QRectF& r);       // invisible collision rectangle; World draws the wall art
    void keepInside(Explorer* explorer);  // helper safety net: never let an explorer leave the play area
    void moveExplorer(Explorer* explorer, int dx, int dy);
    void moveExplorer(Explorer* explorer, int dx, int dy, double elapsedSeconds);
    bool hitsWall(Explorer* explorer);
    void updateExplorerGrid(Explorer* explorer, int dx, int dy, double elapsedSeconds);
    bool canStepToCell(int col, int row) const;

    void updateEntranceVisual();
    void updateFlashEffect(double elapsedSeconds);
    PressurePlatePuzzle* platePuzzle = nullptr;
    MirrorBeamPuzzle* mirrorPuzzle = nullptr;
    LetterDialPuzzle* dialPuzzle = nullptr;
    LetterDialPuzzle* treasureLock = nullptr;
    DarkPathPuzzle* darkPuzzle = nullptr;
    ForestSpringPuzzle* forestPuzzle = nullptr;
    BasinPuzzle* basinPuzzle = nullptr;           // level 3: pump hall
    TideCrossingPuzzle* tidePuzzle = nullptr;     // level 3: tidal channel
    QList<TideHazard*> tides;                     // level 3: the flooding water
    StrengthPuzzle* strengthPuzzle = nullptr;
    QList<TileSpikeHazard*> tileSpikes;
    QList<PatrolHazard*> patrollers;    // moving hazards, they start on P in the map

    QGraphicsPixmapItem* entranceItem = nullptr;
    QPixmap entranceSheet;
    QGraphicsPixmapItem* flashFxItem = nullptr;
    QPixmap flashFxSheet;
    double flashFxRemaining = 0.0;
    SteppingStonePuzzle* steppingPuzzle = nullptr;

    QGraphicsScene* scene;
    Explorer* explorerA;
    Explorer* explorerB;
    QList<QGraphicsRectItem*> walls;
    QGraphicsRectItem* exitZone;
    QGraphicsRectItem* gate;
    QSet<int> heldKeys;

    World* world;
    TileMap* tileMap;
    bool useLegacyWorld = false;
    QList<Hazard*> hazards;

    void updateGateVisual();
    void updateWaterCannonEffect(double elapsedSeconds);

    bool entranceOpen = false;
    bool gateWeakened = false;
    bool gateCleared = false;


    QGraphicsPixmapItem* gateItem = nullptr;
    QPixmap gateSheet;
    QList<QGraphicsPixmapItem*> cannonFxItems;
    QPixmap cannonFxSheet;
    double cannonFxRemaining = 0.0;
    Explorer::Facing cannonFxDir = Explorer::Up;

    QList<Puzzle*> puzzles;
    Sigil* sigil;

    void checkDialogueTriggers();
    void checkLevel2Dialogue();
    void requestClueLevel2();
    void checkLevel3Dialogue();
    void requestClueLevel3();
    void checkLevel4Dialogue();
    void requestClueLevel4();

    // which level is loaded right now, and the puzzles of each level
    QString configDirectory;
    int currentLevel = 1;
    void buildLevel1Puzzles();
    void buildLevel2Puzzles();
    void buildLevel3Puzzles();
    void buildLevel4Puzzles();
    void buildLevel5Puzzles();

    bool area1IntroShown = false;
    bool area2IntroShown = false;
    bool corridorIntroShown = false;
    bool boulderIntroShown = false;
    bool gateIntroShown = false;
    bool pumpHintShown = false;     // level 3: the 'pump is off' message only shows once

    Level5* level5 = nullptr;
};

#endif // LEVEL_H
