#include "Level.h"
#include "mainwindow.h"
#include "LetterTrailPuzzle.h"
#include "AltarPuzzle.h"
#include <QBrush>
#include <QPen>
#include <cmath>
#include <QFile>
#include <QCoreApplication>
#include <QDir>
#include <QDebug>
#include "SpawnHealthSettings.h"
#include <QRandomGenerator>

const double WalkSpeed = 187.5; // 3 scene pixels in a nominal 16 ms tick

Level::Level(QGraphicsScene* scene, QObject* parent, const QString& configDirectory) : QObject(parent)
{
    this->scene = scene;
    this->configDirectory = configDirectory;
    if (this->configDirectory.isEmpty())
        this->configDirectory = QCoreApplication::applicationDirPath() + "/config";
    explorerA = nullptr;
    explorerB = nullptr;
    exitZone = nullptr;
    gate = nullptr;
    sigil = nullptr;
    world = nullptr;
    tileMap = nullptr;
}

void Level::loadLevel(int levelNumber)
{
    unloadLevel();

    if (useLegacyWorld) {
        world = new World(scene);
        QList<QRectF> solids = world->solidRects();
        for (int i = 0; i < solids.size(); i++)
            addSolid(solids[i]);

        // the gap in the divider wall (between the trail room and the altar room)
        // is closed by the gate until the letter trail is solved
        QRectF g = world->gateRect();
        gate = addWall(int(g.x()), int(g.y()), int(g.width()), int(g.height()));
        gate->setBrush(QBrush(QColor("#8a6d3b")));
        gate->setZValue(4);

        hazards.append(new SpikeHazard(448, 544, 96, 48));    // trail room, bottom
        hazards.append(new SpikeHazard(470, 180, 96, 48));    // trail room, top
        hazards.append(new PoisonPool(700, 520, 112, 64));    // altar room, bottom
        hazards.append(new PoisonPool(800, 200, 96, 64));     // altar room, top
        for (int i = 0; i < hazards.size(); i++)
            scene->addItem(hazards[i]);

        // exit in the top right corner
        exitZone = new QGraphicsRectItem(0, 0, 90, 90);
        exitZone->setPos(900, 84);
        exitZone->setBrush(QBrush(QColor("#c9b458")));
        exitZone->setPen(QPen(Qt::NoPen));
        exitZone->setZValue(1);
        scene->addItem(exitZone);

        // the two explorers start in the bottom left
        explorerA = new Explorer(QColor("#3fae5a"), 80, 690, Config::MaxHp);
        explorerB = new Explorer(QColor("#3f7fd6"), 140, 690, Config::MaxHp);
        explorerA->setSpriteSheet(QStringLiteral(":/sprites/trainer1.png"));
        explorerB->setSpriteSheet(QStringLiteral(":/sprites/trainer2.png"));
        scene->addItem(explorerA);
        scene->addItem(explorerB);

        // puzzle 1: the letter trail in the left room
        LetterTrailPuzzle* trailPuzzle = new LetterTrailPuzzle(scene, this);
        puzzles.append(trailPuzzle);
        connect(trailPuzzle, &Puzzle::solved, this, &Level::openGate);

        // sigil 1 sits between the two altars and shows up when the altar puzzle is solved
        sigil = new Sigil(scene, 1, 816, 400, this);
        connect(sigil, &Sigil::collected, this, &Level::clueCollected);

        // puzzle 2: the twin altars in the right room (needs both explorers)
        AltarPuzzle* altarPuzzle = new AltarPuzzle(scene, this);
        puzzles.append(altarPuzzle);
        connect(altarPuzzle, &Puzzle::solved, sigil, &Sigil::appear);
    } else if (levelNumber == 5) {
        currentLevel = 5;
        explorerA = new Explorer(QColor("#3fae5a"), 5 * TileMap::TileSize, 8 * TileMap::TileSize, Config::MaxHp, TileMap::TileSize);
        explorerB = new Explorer(QColor("#3f7fd6"), 9 * TileMap::TileSize, 8 * TileMap::TileSize, Config::MaxHp, TileMap::TileSize);
        explorerA->setFacing(Explorer::Up);
        explorerB->setFacing(Explorer::Up);
        scene->addItem(explorerA);
        scene->addItem(explorerB);

        buildLevel5Puzzles();
    } else {
        // every level has its own map file: level1.txt, level4.txt ...
        currentLevel = levelNumber;
        // level 4 is the ruined tower so it has its own tiles
        QString tileStyle = "";
        if (levelNumber == 4)
            tileStyle = "tower_";
        QString mapStyle = tileStyle;
        if (levelNumber == 2)
            mapStyle = "forest_";
        tileMap = new TileMap(scene, QString(":/maps/level%1.txt").arg(levelNumber), mapStyle);
        QList<QRectF> solids = tileMap->solidRects(entranceOpen, gateCleared);
        for (int i = 0; i < solids.size(); i++)
            addSolid(solids[i]);

        QPointF startA = tileMap->startPosA();
        QPointF startB = tileMap->startPosB();
        int healthA = Config::MaxHp;
        int healthB = Config::MaxHp;
        QString path = QDir(configDirectory).filePath(QString("level%1.json").arg(levelNumber));
        if (QFile::exists(path)) {
            SpawnHealthSettings settings;
            QString error;
            if (settings.load(path, *tileMap, error)) {
                startA = settings.spawnA * TileMap::TileSize;
                startB = settings.spawnB * TileMap::TileSize;
                healthA = settings.maxHealthA;
                healthB = settings.maxHealthB;
            } else {
                qWarning().noquote() << path << error;
            }
        }
        explorerA = new Explorer(QColor("#3fae5a"), int(startA.x()), int(startA.y()), healthA, TileMap::TileSize);
        explorerB = new Explorer(QColor("#3f7fd6"), int(startB.x()), int(startB.y()), healthB, TileMap::TileSize);
        explorerA->setSpriteSheet(QStringLiteral(":/sprites/trainer1.png"));
        explorerB->setSpriteSheet(QStringLiteral(":/sprites/trainer2.png"));
        explorerA->setFacing(Explorer::Up);
        explorerB->setFacing(Explorer::Up);
        scene->addItem(explorerA);
        scene->addItem(explorerB);
        // Hidden rock entrance (48x24, frame 0 = closed, frame 1 = open)
        entranceSheet.load(":/sprites/" + tileStyle + "rock_entrance.png");
        entranceItem = new QGraphicsPixmapItem();
        entranceItem->setPos(tileMap->entranceRect().topLeft());
        entranceItem->setZValue(3);
        scene->addItem(entranceItem);
        updateEntranceVisual();

        // Flash ability VFX (48x24 -> 2 frames of 24x24)
        flashFxSheet.load(QStringLiteral(":/fx/flash_glow.png"));
        flashFxItem = new QGraphicsPixmapItem();
        flashFxItem->setZValue(12);
        flashFxItem->hide();
        scene->addItem(flashFxItem);

        // Area 1 poison spills (p = variant 0, q = variant 1)
        for (const QPoint& cell : tileMap->poisonCellsA()) {
            auto* poison = new TilePoisonHazard(cell.x() * TileMap::TileSize, cell.y() * TileMap::TileSize, 0, TileMap::TileSize, 5);
            hazards.append(poison);
            scene->addItem(poison);
        }
        for (const QPoint& cell : tileMap->poisonCellsB()) {
            auto* poison = new TilePoisonHazard(cell.x() * TileMap::TileSize, cell.y() * TileMap::TileSize, 1, TileMap::TileSize, 5);
            hazards.append(poison);
            scene->addItem(poison);
        }

        // Area 2 spike hazards (S)
        for (const QPoint& cell : tileMap->spikeCells()) {
            auto* spike = new TileSpikeHazard(cell.x() * TileMap::TileSize, cell.y() * TileMap::TileSize, TileMap::TileSize, 10);
            tileSpikes.append(spike);
            hazards.append(spike);
            scene->addItem(spike);
        }

        // moving hazards (P): they float left and right until they hit a wall
        QList<QPoint> patrolCells = tileMap->cellsWith('P');
        for (int i = 0; i < patrolCells.size(); i++) {
            PatrolHazard* patroller = new PatrolHazard(tileMap, patrolCells[i]);
            patroller->setWaterLook(levelNumber == 3);   // level 3 is flooded, so a water creature patrols
            patrollers.append(patroller);
            hazards.append(patroller);
            scene->addItem(patroller);
        }

        // the level's sigil sits at L, its number is the level number
        const QPointF sigilCenter = tileMap->sigilPos() + QPointF(TileMap::TileSize / 2.0, TileMap::TileSize / 2.0);
        sigil = new Sigil(scene, levelNumber, int(sigilCenter.x()), int(sigilCenter.y()), this);
        connect(sigil, &Sigil::collected, this, &Level::clueCollected);

        // the puzzles are different in every level
        if (levelNumber == 1)
            buildLevel1Puzzles();
        else if (levelNumber == 2)
            buildLevel2Puzzles();
        else if (levelNumber == 3)
            buildLevel3Puzzles();
        else if (levelNumber == 4)
            buildLevel4Puzzles();

        // Northern boulder gate (48x48: 0 = intact, 1 = weakened, 2 = cleared black passage)
        gateSheet.load(":/sprites/" + tileStyle + "boulder_gate.png");
        gateItem = new QGraphicsPixmapItem();
        gateItem->setPos(tileMap->gateRect().topLeft());
        gateItem->setZValue(3);
        scene->addItem(gateItem);
        updateGateVisual();

        // Collecting Sigil 1 weakens the boulder gate
        connect(sigil, &Sigil::collected, this, &Level::weakenGate);
        connect(sigil, &Sigil::collected, this, &Level::showSigilLetter);

        // Water Cannon VFX pool (up to 3 tiles of 24x24 animated water stream)
        cannonFxSheet.load(QStringLiteral(":/fx/water_cannon.png"));
        for (int i = 0; i < 3; ++i) {
            auto* fx = new QGraphicsPixmapItem();
            fx->setZValue(12);
            fx->hide();
            scene->addItem(fx);
            cannonFxItems.append(fx);
        }
    }
}

// level 1 (mossy cave): stepping stones then the rune plates
void Level::buildLevel1Puzzles()
{
    // Area 1: Stepping stones (1..5) + decoy stones (o)
    steppingPuzzle = new SteppingStonePuzzle(
        scene,
        tileMap->steppingStoneCells(),
        tileMap->decoyStoneCells(),
        TileMap::TileSize,
        this);
    puzzles.append(steppingPuzzle);
    connect(steppingPuzzle, &Puzzle::solved, this, &Level::openEntrance);

    // Area 2: Pressure plates (c -> a -> e) + dual final plates (X & Y)
    QHash<char, QRectF> plateRects;
    for (char id : {'a', 'b', 'c', 'd', 'e'})
        plateRects.insert(id, tileMap->plateRect(id));

    platePuzzle = new PressurePlatePuzzle(
        scene,
        plateRects,
        tileMap->finalPlateRectA(),
        tileMap->finalPlateRectB(),
        this);
    puzzles.append(platePuzzle);
    connect(platePuzzle, &PressurePlatePuzzle::wrongPlateTriggered, this, &Level::onWrongPlateTriggered);
    connect(platePuzzle, &Puzzle::solved, sigil, &Sigil::appear);
}

// Level 2: cooperate at the spring, then use the earlier sigil's letter.
void Level::buildLevel2Puzzles()
{
    QList<QPoint> seals = tileMap->cellsWith('F');
    QList<QPoint> roots = tileMap->cellsWith('J');
    if (seals.size() != 1 || roots.size() != 1)
        return;

    forestPuzzle = new ForestSpringPuzzle(scene, seals[0], roots[0], this);
    puzzles.append(forestPuzzle);
    connect(forestPuzzle, &Puzzle::solved, this, &Level::openEntrance);

    // One shared dial uses the actual letter from Sigil 1, not a duplicate constant.
    dialPuzzle = new LetterDialPuzzle(scene, tileMap->cellsWith('K'), Sigil::letterFor(1),
                                      tileMap->finalPlateRectA(), tileMap->finalPlateRectB(), this);
    puzzles.append(dialPuzzle);
    connect(dialPuzzle, &LetterDialPuzzle::wrongWord, this, &Level::onPuzzleMistake);
    connect(dialPuzzle, &Puzzle::solved, sigil, &Sigil::appear);
  // One shared dial uses the actual letter from Sigil 1, not a duplicate constant.
    dialPuzzle = new LetterDialPuzzle(scene, tileMap->cellsWith('K'), Sigil::letterFor(1),
                                      tileMap->finalPlateRectA(), tileMap->finalPlateRectB(), this);
    puzzles.append(dialPuzzle);
    connect(dialPuzzle, &LetterDialPuzzle::wrongWord, this, &Level::onPuzzleMistake);
    connect(dialPuzzle, &Puzzle::solved, sigil, &Sigil::appear);
}
  
// level 3 (flooded route): the pump hall, then the tidal channel
void Level::buildLevel3Puzzles()
{
    // shallow puddles on the floor, only for looks (W in the map)
    QList<QPoint> puddles = tileMap->cellsWith('W');
    for (int i = 0; i < puddles.size(); i++) {
        QGraphicsEllipseItem* puddle = new QGraphicsEllipseItem(2, 6, TileMap::TileSize - 4, TileMap::TileSize - 12);
        puddle->setPos(puddles[i].x() * TileMap::TileSize, puddles[i].y() * TileMap::TileSize);
        puddle->setBrush(QBrush(QColor(110, 190, 225, 150)));
        puddle->setPen(QPen(Qt::NoPen));
        puddle->setZValue(0.8);
        scene->addItem(puddle);
    }

    // Area 1: the pump hall. The basins have to be filled in the order of sigil 1 then sigil 2
    // (the letters G and O from the top bar). The four basins are carved O, A, G, E from left to right.
    QString answer = Sigil::letterFor(1) + Sigil::letterFor(2);
    basinPuzzle = new BasinPuzzle(scene, tileMap, "OAGE", answer, this);
    puzzles.append(basinPuzzle);
    connect(basinPuzzle, &BasinPuzzle::wrongBasin, this, &Level::onWrongBasin);
    connect(basinPuzzle, &BasinPuzzle::pumpIsOff, this, &Level::onPumpIsOff);
    connect(basinPuzzle, &Puzzle::solved, this, &Level::onBasinsFilled);

    // Area 2: the tidal channel. One band of water covers the T cells, trainers swept away land
    // on the row under it. Flash on the moon stone holds the tide back while both trainers cross.
    QList<QPoint> water = tileMap->cellsWith('T');
    if (water.size() == 0)
        return;
    int minCol = water[0].x();
    int maxCol = water[0].x();
    int minRow = water[0].y();
    int maxRow = water[0].y();
    for (int i = 1; i < water.size(); i++) {
        minCol = qMin(minCol, water[i].x());
        maxCol = qMax(maxCol, water[i].x());
        minRow = qMin(minRow, water[i].y());
        maxRow = qMax(maxRow, water[i].y());
    }
    int t = TileMap::TileSize;
    QRectF band(minCol * t, minRow * t, (maxCol - minCol + 1) * t, (maxRow - minRow + 1) * t);
    TideHazard* tide = new TideHazard(band, maxRow + 1);
    tides.append(tide);
    hazards.append(tide);
    scene->addItem(tide);

    tidePuzzle = new TideCrossingPuzzle(scene, tileMap, tide, this);
    puzzles.append(tidePuzzle);
    connect(tidePuzzle, &Puzzle::solved, sigil, &Sigil::appear);
    connect(tidePuzzle, &Puzzle::solved, this, &Level::onTideSettled);
}

// level 4 (ruined tower): mirror hall then the letter dials
void Level::buildLevel4Puzzles()
{
    // Area 1: the mirror hall. The crystals are O, G, L (top to bottom in the map)
    // and the beam has to hit L, the letter of Sigil 3 (the earlier clue)
    mirrorPuzzle = new MirrorBeamPuzzle(scene, tileMap, "OGL", "L", this);
    puzzles.append(mirrorPuzzle);
    connect(mirrorPuzzle, &MirrorBeamPuzzle::wrongCrystal, this, &Level::onPuzzleMistake);
    connect(mirrorPuzzle, &MirrorBeamPuzzle::timeUp, this, &Level::onMirrorTimeUp);
    connect(mirrorPuzzle, &Puzzle::solved, this, &Level::openEntrance);

    // Area 2: the dark corridor. Flash from the lantern shows the safe stones for a moment
    darkPuzzle = new DarkPathPuzzle(scene, tileMap, this);
    puzzles.append(darkPuzzle);

    // Area 3: the dial chamber. The three dials have to spell G O L (the letters of
    // sigils 1, 2 and 3 in order), then both trainers stand on the golden plates.
    // That makes a Poke Ball with Machop appear for Trainer 2.
    dialPuzzle = new LetterDialPuzzle(scene, tileMap->cellsWith('K'), "GOL",
                                      tileMap->finalPlateRectA(), tileMap->finalPlateRectB(), this);
    dialPuzzle->setLinked(true);   // turning a dial also turns the one on its right
    puzzles.append(dialPuzzle);
    connect(dialPuzzle, &LetterDialPuzzle::wrongWord, this, &Level::onPuzzleMistake);

    // Area 4: the boulder room. Trainer 2 pushes the boulders into the holes with Machop's
    // Strength. The Master Ball behind them is this level's clue (it counts as sigil 4, letter D)
    strengthPuzzle = new StrengthPuzzle(scene, tileMap, this);
    puzzles.append(strengthPuzzle);
    connect(dialPuzzle, &Puzzle::solved, strengthPuzzle, &StrengthPuzzle::showPokeBall);
    connect(strengthPuzzle, &StrengthPuzzle::gotMachop, this, &Level::onGotMachop);
    connect(strengthPuzzle, &StrengthPuzzle::gotMachop, sigil, &Sigil::appear);
    connect(strengthPuzzle, &StrengthPuzzle::bouldersReset, this, &Level::onBouldersReset);
    connect(sigil, &Sigil::collected, this, &Level::openTowerExit);
    sigil->setSprite(":/sprites/master_ball.png");
}

// level 5 (treasure chamber): the final lock uses the clues from all 4 levels.
// The answer is made from the sigil letters so it is not written twice.
// Put the four dials (K) and the two confirm plates (X, Y) in the level 5 map,
// two dials on each trainer's side.
void Level::buildLevel5Puzzles()
{
    level5 = new Level5(scene, explorerA, explorerB, this);
    connect(level5, &Level5::hazardDamaged, this, [this](int dmg) {
        if (explorerA) explorerA->takeDamage(dmg);
        if (explorerB) explorerB->takeDamage(dmg);
    });
    connect(level5, &Level5::dialogueRequested, this, [this](const QString& speaker, const QString& text) {
        emit dialogueRequested(QStringList{text}, speaker);
    });
    connect(level5, &Level5::levelCompleted, this, &Level::level5Completed);
    level5->start();
}

void Level::update()
{
    if (level5 != nullptr && level5->isMovementLocked()) {
        level5->update(Config::TickMs);
        return;
    }
    update(Config::TickMs / 1000.0);
}

void Level::update(double elapsedSeconds)
{
    if (explorerA == nullptr)
        return;

    // explorer A: W A S D
    int ax = 0;
    int ay = 0;
    if (heldKeys.contains(Qt::Key_A)) ax = ax - 1;
    if (heldKeys.contains(Qt::Key_D)) ax = ax + 1;
    if (heldKeys.contains(Qt::Key_W)) ay = ay - 1;
    if (heldKeys.contains(Qt::Key_S)) ay = ay + 1;

    // explorer B: arrow keys
    int bx = 0;
    int by = 0;
    if (heldKeys.contains(Qt::Key_Left)) bx = bx - 1;
    if (heldKeys.contains(Qt::Key_Right)) bx = bx + 1;
    if (heldKeys.contains(Qt::Key_Up)) by = by - 1;
    if (heldKeys.contains(Qt::Key_Down)) by = by + 1;

    if (level5 != nullptr) {
        const int inv = level5->areControlsInverted() ? -1 : 1;
        updateExplorerGrid(explorerA, ax * inv, ay * inv, elapsedSeconds);
        updateExplorerGrid(explorerB, bx * inv, by * inv, elapsedSeconds);

        level5->update(int(elapsedSeconds * 1000.0));
        explorerA->updateDamageFeedback();
        explorerB->updateDamageFeedback();
        return;
    }

    if (tileMap != nullptr) {
        updateExplorerGrid(explorerA, ax, ay, elapsedSeconds);
        updateExplorerGrid(explorerB, bx, by, elapsedSeconds);
    } else {
        QPointF oldA = explorerA->pos();
        QPointF oldB = explorerB->pos();
        moveExplorer(explorerA, ax, ay, elapsedSeconds);
        moveExplorer(explorerB, bx, by, elapsedSeconds);
        explorerA->animate(explorerA->pos() - oldA, elapsedSeconds);
        explorerB->animate(explorerB->pos() - oldB, elapsedSeconds);
    }

    // move the patrollers first so the damage check uses where they are now
    for (int i = 0; i < patrollers.size(); i++)
        patrollers[i]->move();
    // level 3: the tide cycle and the pump timer
    for (int i = 0; i < tides.size(); i++)
        tides[i]->advance(elapsedSeconds);
    if (basinPuzzle != nullptr)
        basinPuzzle->advance(elapsedSeconds);
    for (int i = 0; i < hazards.size(); i++)
        hazards[i]->update(explorerA, explorerB);

    keepInside(explorerA);
    keepInside(explorerB);

    // puzzles check where the explorers are standing
    for (int i = 0; i < puzzles.size(); i++)
        puzzles[i]->update(explorerA, explorerB);
    if (sigil)
        sigil->update(explorerA, explorerB);
    explorerA->updateDamageFeedback();
    explorerB->updateDamageFeedback();
    updateFlashEffect(elapsedSeconds);
    updateWaterCannonEffect(elapsedSeconds);

    if (tileMap != nullptr)
        checkDialogueTriggers();
}

void Level::reset()
{
    if (explorerA == nullptr)
        return;

    explorerA->reset();
    explorerB->reset();
    heldKeys.clear();

    if (level5 != nullptr) {
        level5->start();
        return;
    }

    for (int i = 0; i < hazards.size(); i++)
        hazards[i]->reset();
    for (int i = 0; i < patrollers.size(); i++)
        patrollers[i]->backToStart();

    for (int i = 0; i < puzzles.size(); i++)
        puzzles[i]->reset();
    if (sigil)
        sigil->reset();
    if (gate)
        gate->show();
    entranceOpen = false;
    gateCleared = false;
    gateWeakened = false;
    gateCleared = false;
    updateGateVisual();
    cannonFxRemaining = 0.0;
    for (QGraphicsPixmapItem* fx : cannonFxItems)
        fx->hide();

    updateEntranceVisual();
    flashFxRemaining = 0.0;
    if (flashFxItem)
        flashFxItem->hide();
    explorerA->reset();
    explorerB->reset();
    if (tileMap != nullptr) {
        explorerA->setFacing(Explorer::Up);
        explorerB->setFacing(Explorer::Up);
    }
    area1IntroShown = false;
    area2IntroShown = false;
    corridorIntroShown = false;
    boulderIntroShown = false;
    gateIntroShown = false;
    pumpHintShown = false;
}

void Level::clearHeldKeys()
{
    heldKeys.clear();
}

void Level::keyPressed(int key)
{
    heldKeys.insert(key);
}

void Level::keyReleased(int key)
{
    heldKeys.remove(key);
}

Explorer* Level::getExplorerA()
{
    return explorerA;
}

Explorer* Level::getExplorerB()
{
    return explorerB;
}


int Level::mapPixelWidth() const
{
    if (level5 != nullptr) return level5->mapPixelWidth();
    return tileMap ? tileMap->pixelWidth() : World::Cols * World::TileSize;
}

int Level::mapPixelHeight() const
{
    if (level5 != nullptr) return level5->mapPixelHeight();
    return tileMap ? tileMap->pixelHeight() : World::Rows * World::TileSize;
}
QGraphicsRectItem* Level::addWall(int x, int y, int w, int h)
{
    QGraphicsRectItem* wall = new QGraphicsRectItem(0, 0, w, h);
    wall->setPos(x, y);
    wall->setBrush(QBrush(QColor("#55604f")));
    wall->setPen(QPen(Qt::NoPen));
    scene->addItem(wall);
    walls.append(wall);
    return wall;
}

// invisible collision rectangle: World already paints the stone art, so this
// item has no brush and no pen. It must stay "visible" because hitsWall()
// ignores hidden walls (that is how the open gate stops blocking).
void Level::addSolid(const QRectF& r)
{
    QGraphicsRectItem* wall = new QGraphicsRectItem(0, 0, r.width(), r.height());
    wall->setPos(r.x(), r.y());
    wall->setBrush(Qt::NoBrush);
    wall->setPen(QPen(Qt::NoPen));
    scene->addItem(wall);
    walls.append(wall);
}

// Safety net for L1-05: if anything ever pushes an explorer past the outer wall,
// put it back inside the walkable area.
void Level::keepInside(Explorer* explorer) {
    if (tileMap != nullptr || world == nullptr)
        return;

    QRectF area = world->playArea();
    QRectF box = explorer->sceneBoundingRect();

    double dx = 0;
    double dy = 0;
    if (box.left() < area.left())     dx = area.left() - box.left();
    if (box.right() > area.right())   dx = area.right() - box.right();
    if (box.top() < area.top())       dy = area.top() - box.top();
    if (box.bottom() > area.bottom()) dy = area.bottom() - box.bottom();

    if (dx != 0 || dy != 0)
        explorer->moveBy(dx, dy);
}

void Level::openGate()
{
    // a hidden wall does not block (see hitsWall)
    gate->hide();
}

void Level::moveExplorer(Explorer* explorer, int dx, int dy, double elapsedSeconds)
{
    if (dx == 0 && dy == 0)
        return;

    // Limit catch-up after a long pause. A diagonal has length sqrt(2).
    double distance = WalkSpeed * qBound(0.0, elapsedSeconds, 0.1);
    if (dx != 0 && dy != 0)
        distance /= std::sqrt(2.0);

    // Small axis-by-axis steps reuse Malek's collision checks and allow wall sliding.
    while (distance > 0.0) {
        double step = qMin(3.0, distance);
        QPointF before = explorer->pos();
        explorer->moveBy(dx * step, 0);
        if (hitsWall(explorer))
            explorer->setX(before.x());
        explorer->moveBy(0, dy * step);
        if (hitsWall(explorer))
            explorer->setY(before.y());
        distance -= step;
    }
}

bool Level::hitsWall(Explorer* explorer)
{
    for (int i = 0; i < walls.size(); i++) {
        // a hidden wall (like an open gate) does not block
        if (walls[i]->isVisible() && explorer->collidesWithItem(walls[i]))
            return true;
    }
    return false;
}

bool Level::canStepToCell(int col, int row) const
{
    if (level5 != nullptr) {
        const QRectF cellRect(col * TileMap::TileSize + 4, row * TileMap::TileSize + 4,
                              TileMap::TileSize - 8, TileMap::TileSize - 8);
        for (const QRectF& r : level5->solidRects()) {
            if (r.intersects(cellRect))
                return false;
        }
        return true;
    }
    if (tileMap == nullptr)
        return false;
    if (strengthPuzzle != nullptr && strengthPuzzle->blocks(col, row))
        return false;
    return tileMap->isWalkableCell(col, row, entranceOpen, gateCleared);
}

void Level::updateExplorerGrid(Explorer* explorer, int dx, int dy, double elapsedSeconds)
{
    if (explorer == nullptr)
        return;

    if (explorer->isMoving()) {
        explorer->updateStep(elapsedSeconds);
    }

    // Start a new grid step immediately when idle (seamless repeat while key is held)
    if (!explorer->isMoving() && (dx != 0 || dy != 0)) {
        int stepX = 0;
        int stepY = 0;
        if (dy != 0) {
            stepY = (dy < 0) ? -1 : 1;
            explorer->setFacing(stepY < 0 ? Explorer::Up : Explorer::Down);
        } else {
            stepX = (dx < 0) ? -1 : 1;
            explorer->setFacing(stepX < 0 ? Explorer::Left : Explorer::Right);
        }

        const QPoint cur = explorer->gridCell();
        const int nextCol = cur.x() + stepX;
        const int nextRow = cur.y() + stepY;

        // Refuse a step that takes the trainers further apart than the camera
        // can show. Walking closer together is always allowed.
        const Explorer* other = (explorer == explorerA) ? explorerB : explorerA;
        const QPoint mate = other->destinationCell();
        const int gapX = qAbs(nextCol - mate.x());
        const int gapY = qAbs(nextRow - mate.y());
        const bool tooFar =
            (stepX != 0 && gapX > Config::ViewportTilesW - 2 && gapX > qAbs(cur.x() - mate.x())) ||
            (stepY != 0 && gapY > Config::ViewportTilesH - 2 && gapY > qAbs(cur.y() - mate.y()));

        if (!tooFar && canStepToCell(nextCol, nextRow)) {
            explorer->startStepTo(nextCol, nextRow);
        }
    }
}

void Level::openEntrance()
{
    entranceOpen = true;
    updateEntranceVisual();
}

void Level::updateEntranceVisual()
{
    if (!entranceItem || entranceSheet.isNull())
        return;
    const int frame = entranceOpen ? 1 : 0;
    entranceItem->setPixmap(entranceSheet.copy(frame * 48, 0, 48, 24));
}

void Level::triggerFlash()
{
    if (explorerA == nullptr)
        return;

    if (level5 != nullptr) { level5->onEspeonAbility(); return; }

    flashFxRemaining = 0.6;
    if (flashFxItem && !flashFxSheet.isNull()) {
        flashFxItem->setPos(explorerA->pos());
        flashFxItem->setPixmap(flashFxSheet.copy(0, 0, 24, 24));
        flashFxItem->show();
    }

    // level 2: forest spring seal
    if (forestPuzzle != nullptr && !forestPuzzle->isSolved()) {
        forestPuzzle->useFlash(explorerA);
        // level 3: Flash on the pump plate starts the pump, Flash on the moon stone holds the tide back
    } else if (basinPuzzle != nullptr && basinPuzzle->startPump(explorerA)) {
        // the pump runs now
    } else if (tidePuzzle != nullptr && tidePuzzle->calmTide(explorerA)) {
        // the tide is calm for a few seconds
    } else if (mirrorPuzzle != nullptr && !mirrorPuzzle->isSolved()) {
        mirrorPuzzle->fireBeam(explorerA);
    } else if (darkPuzzle != nullptr && !darkPuzzle->isSolved()) {
        darkPuzzle->lightPath(explorerA);
    } else if (steppingPuzzle != nullptr && !steppingPuzzle->isSolved()) {
        steppingPuzzle->revealNextStone();
    } else if (platePuzzle != nullptr && !platePuzzle->isSolved()) {
        platePuzzle->revealNextPlate();
    }
}

void Level::updateFlashEffect(double elapsedSeconds)
{
    if (flashFxRemaining <= 0.0 || !flashFxItem)
        return;

    flashFxRemaining -= elapsedSeconds;
    if (flashFxRemaining <= 0.0) {
        flashFxRemaining = 0.0;
        flashFxItem->hide();
        return;
    }

    if (explorerA)
        flashFxItem->setPos(explorerA->pos());
    const int frame = (int(flashFxRemaining * 10.0) % 2 == 0) ? 0 : 1;
    flashFxItem->setPixmap(flashFxSheet.copy(frame * 24, 0, 24, 24));
}

void Level::onWrongPlateTriggered()
{
    for (TileSpikeHazard* spike : tileSpikes)
        spike->triggerBurst();

    if (explorerB != nullptr)
        explorerB->takeDamage(10);
}

// level 4 mistakes cost more than level 1: both trainers lose 15 and the spikes come out
void Level::onPuzzleMistake()
{
    for (int i = 0; i < tileSpikes.size(); i++)
        tileSpikes[i]->triggerBurst();
    explorerA->takeDamage(15);
    explorerB->takeDamage(15);
}

bool Level::bothAtExit()
{
    if (tileMap != nullptr) {
        if (!gateCleared || explorerA == nullptr || explorerB == nullptr)
            return false;

        const QRectF exitPassage = tileMap->gateRect();
        const QPointF centerA = explorerA->bodyRect().center();
        const QPointF centerB = explorerB->bodyRect().center();
        return exitPassage.contains(centerA) && exitPassage.contains(centerB);
    }

    if (exitZone == nullptr)
        return false;
    return explorerA->collidesWithItem(exitZone) && explorerB->collidesWithItem(exitZone);
}

void Level::weakenGate()
{
    if (!gateCleared) {
        gateWeakened = true;
        updateGateVisual();
    }
}

// the 20 seconds of the mirror hall ran out, the mirrors already slid back
void Level::onMirrorTimeUp()
{
    QStringList pages;
    pages.append("Too slow! The mirrors slid back to where they started.\nThe clock starts again when a mirror turns.");
    emit dialogueRequested(pages, "MIRROR HALL");
}

// level 3: both basins are full, the rock entrance to the channel opens
void Level::onBasinsFilled()
{
    openEntrance();
    QStringList pages;
    pages.append("G and O. The two basins fill, the pump hums and the rock entrance grinds open!");
    pages.append("Beyond it the tide is coming in. Both Trainers have to cross the channel.");
    emit dialogueRequested(pages, "THE PUMP HALL");
}

// level 3 mistake: wrong basin. It overflows, both trainers lose 10 HP and the order starts again
void Level::onWrongBasin()
{
    explorerA->takeDamage(10);
    explorerB->takeDamage(10);
    QStringList pages;
    pages.append("Wrong basin! It overflows and the cold water hits both of you (-10 HP).\nAll basins drained. Fill them in the order of your first two sigils (top bar).");
    emit dialogueRequested(pages, "THE PUMP HALL");
}

// the cannon hit a basin but the pump was not running (shown once, then it stays quiet)
void Level::onPumpIsOff()
{
    if (pumpHintShown)
        return;
    pumpHintShown = true;
    QStringList pages;
    pages.append("The water drains away, the pump is off.\nTrainer 1: stand on the pump plate and press [E]. It runs for 7 seconds.");
    emit dialogueRequested(pages, "THE PUMP HALL");
}

// level 3: both trainers crossed, the tide settles and Sigil 3 rises
void Level::onTideSettled()
{
    QStringList pages;
    pages.append("The tide settles. Something glows on the north bank, Sigil 3 rose out of the water!");
    emit dialogueRequested(pages, "THE TIDAL CHANNEL");
}

// level 4: trainer 2 picked up the poke ball from the dial chamber
void Level::onGotMachop()
{
    QStringList pages;
    pages.append("Trainer 2 got a Poke Ball. Machop is inside!");
    pages.append("Machop knows Strength. Trainer 2: face a boulder and press [Enter] to push it one tile.\nFill the holes in the room above to reach the Master Ball.");
    emit dialogueRequested(pages, "MACHOP");
}

void Level::onBouldersReset()
{
    QStringList pages;
    pages.append("The red rune glows and the boulders roll back to where they started.");
    emit dialogueRequested(pages, "BOULDER ROOM");
}

// level 4: the master ball opens the way out, no water cannon in this level
void Level::openTowerExit()
{
    gateWeakened = true;
    gateCleared = true;
    updateGateVisual();
}

// level 5: the treasure lock opens the vault, no water cannon needed
void Level::openTreasure()
{
    gateWeakened = true;
    gateCleared = true;
    updateGateVisual();

    QStringList pages;
    pages.append("G - O - L - D. The four seals glow together and the vault door slides open!");
    pages.append("The treasure of the Unown is inside. Walk both Trainers into the vault.");
    emit dialogueRequested(pages, "THE TREASURE LOCK");
}

void Level::updateGateVisual()
{
    if (!gateItem || gateSheet.isNull())
        return;

    int frame = 0;
    if (gateCleared)
        frame = 2;
    else if (gateWeakened)
        frame = 1;

    gateItem->setPixmap(gateSheet.copy(frame * 48, 0, 48, 48));
}

void Level::triggerWaterCannon()
{
    if (level5 != nullptr) { level5->onUmbreonAbility(); return; }

    if (explorerB == nullptr || tileMap == nullptr)
        return;

    // level 4: trainer 2 has Machop instead, Enter pushes a boulder with Strength
    if (strengthPuzzle != nullptr) {
        strengthPuzzle->push(explorerB, explorerA);
        return;
    }

    cannonFxDir = explorerB->facingDirection();
    int dx = 0;
    int dy = 0;
    if (cannonFxDir == Explorer::Up) dy = -1;
    else if (cannonFxDir == Explorer::Down) dy = 1;
    else if (cannonFxDir == Explorer::Left) dx = -1;
    else if (cannonFxDir == Explorer::Right) dx = 1;

    const QPoint origin = explorerB->gridCell();
    int visibleTiles = 0;

    for (int step = 1; step <= cannonFxItems.size(); ++step) {
        const int col = origin.x() + dx * step;
        const int row = origin.y() + dy * step;
        const char ch = tileMap->cellAt(col, row);

        if (ch == 'J' && forestPuzzle != nullptr) {
            forestPuzzle->useWater(explorerA, explorerB, QPoint(col, row));
        }

        if (ch == 'G') {
            if (gateWeakened && !gateCleared) {
                gateCleared = true;
                updateGateVisual();
            }
            break;
        }

        // level 3: a basin stops the water and gets filled (or the wrong one overflows)
        if (basinPuzzle != nullptr && basinPuzzle->cannonHit(QPoint(col, row)))
            break;

        if (!canStepToCell(col, row))
            break;

        QGraphicsPixmapItem* fx = cannonFxItems[visibleTiles];
        fx->setPos(col * TileMap::TileSize, row * TileMap::TileSize);
        fx->show();
        ++visibleTiles;
    }

    for (int i = visibleTiles; i < cannonFxItems.size(); ++i)
        cannonFxItems[i]->hide();

    cannonFxRemaining = (visibleTiles > 0) ? 0.45 : 0.0;
    if (cannonFxRemaining > 0.0)
        updateWaterCannonEffect(0.0);
}

void Level::updateWaterCannonEffect(double elapsedSeconds)
{
    if (cannonFxRemaining <= 0.0 || cannonFxSheet.isNull())
        return;

    cannonFxRemaining -= elapsedSeconds;
    if (cannonFxRemaining <= 0.0) {
        cannonFxRemaining = 0.0;
        for (QGraphicsPixmapItem* fx : cannonFxItems)
            fx->hide();
        return;
    }

    const int frame = int((0.45 - cannonFxRemaining) * 16.0) % 4;
    QImage img = cannonFxSheet.copy(frame * 24, 0, 24, 24).toImage();

    // Native water_cannon.png shoots upward (North); rotate for Down/Left/Right
    if (cannonFxDir == Explorer::Down)
        img = img.transformed(QTransform().rotate(180));
    else if (cannonFxDir == Explorer::Left)
        img = img.transformed(QTransform().rotate(-90));
    else if (cannonFxDir == Explorer::Right)
        img = img.transformed(QTransform().rotate(90));

    const QPixmap oriented = QPixmap::fromImage(img);
    for (QGraphicsPixmapItem* fx : cannonFxItems) {
        if (fx->isVisible())
            fx->setPixmap(oriented);
    }
}

void Level::checkDialogueTriggers()
{
    if (tileMap == nullptr || explorerA == nullptr || explorerB == nullptr)
        return;
    if (currentLevel == 2) {
        checkLevel2Dialogue();
        return;
    }
    if (currentLevel == 3) {
        checkLevel3Dialogue();
        return;
    }
    if (currentLevel == 4) {
        checkLevel4Dialogue();
        return;
    }
    if (currentLevel != 1)
        return;

    // 1. One-time Area 1 introductory message
    if (!area1IntroShown) {
        area1IntroShown = true;
        emit dialogueRequested(
            QStringList{
                QStringLiteral("A damp cavern stretches north, blocked by a sealed rock wall.\nScattered stepping stones lie half-buried in the dark..."),
                QStringLiteral("Trainer 1: Press [E] to use Flash and reveal the next safe stone.\nTrainer 2: Walk onto the lit stones in order (1 to 5)!")
            },
            QStringLiteral("AREA 1 — DIM CAVERN"));
        return;
    }

    const QPoint cellA = explorerA->gridCell();
    const QPoint cellB = explorerB->gridCell();

    // 2. One-time Area 2 introductory message (rows <= 13 after rock entrance opens)
    if (entranceOpen && !area2IntroShown && (cellA.y() <= 13 || cellB.y() <= 13)) {
        area2IntroShown = true;
        emit dialogueRequested(
            QStringList{
                QStringLiteral("You entered the Inner Sanctum! Five Unown plates cover the floor.\nStepping on the wrong rune triggers the floor spikes."),
                QStringLiteral("Use Flash [E] to uncover the next rune in the sequence,\nthen step onto both golden plates together to summon Sigil 1.")
            },
            QStringLiteral("AREA 2 — INNER SANCTUM"));
        return;
    }

    // 3. One-time message when approaching the northern boulder gate (rows <= 4, cols 5..9)
    const bool nearGateA = (cellA.y() <= 4 && cellA.x() >= 5 && cellA.x() <= 9);
    const bool nearGateB = (cellB.y() <= 4 && cellB.x() >= 5 && cellB.x() <= 9);
    if (!gateIntroShown && (nearGateA || nearGateB)) {
        gateIntroShown = true;
        if (!gateWeakened && !gateCleared) {
            emit dialogueRequested(
                QStringList{
                    QStringLiteral("Massive boulders block the northern exit.\nThey are packed too tightly for Wartortle's Water Cannon right now."),
                    QStringLiteral("Collect Sigil 1 in this chamber to destabilize the gate!")
                },
                QStringLiteral("BOULDER GATE"));
        } else if (gateWeakened && !gateCleared) {
            emit dialogueRequested(
                QStringList{
                    QStringLiteral("Sigil 1's energy cracked the boulder gate wide open!\nFace Trainer 2 toward the boulders and press [Enter] for Water Cannon.")
                },
                QStringLiteral("BOULDER GATE"));
        }
    }
}

// tells the players which letter they just got, they need it in later levels
void Level::showSigilLetter(int clueId)
{
    QString letter = Sigil::letterFor(clueId);
    QStringList pages;
    if (currentLevel == 4) {
        pages.append(QString("You got the Master Ball! The Unown letter %1 is carved on it.").arg(letter));
        pages.append("The stone door at the top of the tower slides open. Walk both Trainers out.");
        emit dialogueRequested(pages, "MASTER BALL");
        return;
    }
    pages.append(QString("You got Sigil %1! The Unown letter %2 is carved on it.").arg(clueId).arg(letter));
    pages.append("Remember it. Your letters stay in the top bar, a sealed door later will ask for them.");
    emit dialogueRequested(pages, QString("SIGIL %1").arg(clueId));
}

void Level::requestClue()
{
    if (currentLevel == 5 && level5 != nullptr) {
        level5->requestClue();
        return;
    }

    if (tileMap == nullptr)
        return;
    if (currentLevel == 2) {
        requestClueLevel2();
        return;
    }
    if (currentLevel == 3) {
        requestClueLevel3();
        return;
    }
    if (currentLevel == 4) {
        requestClueLevel4();
        return;
    }

    if (currentLevel != 1)
        return;

    if (!entranceOpen) {
        emit dialogueRequested(
            QStringList{
                QStringLiteral("Press [E] with Trainer 1 to illuminate the next stepping stone.\nHave Trainer 2 step onto all 5 stones in order without touching decoys.")
            },
            QStringLiteral("CLUE — AREA 1"));
    } else if (!gateWeakened && !gateCleared) {
        if (platePuzzle != nullptr && !platePuzzle->areRunePlatesSolved()) {
            emit dialogueRequested(
                QStringList{
                    QStringLiteral("Press [E] with Trainer 1 to reveal the next Unown plate.\nStep Trainer 2 onto the 3 plates in sequence while avoiding spikes.")
                },
                QStringLiteral("CLUE — AREA 2"));
        } else {
            emit dialogueRequested(
                QStringList{
                    QStringLiteral("Have both Trainer 1 and Trainer 2 stand on the two large golden plates\nat the same time for 3 seconds to make Sigil 1 appear!")
                },
                QStringLiteral("CLUE — FINAL PLATES"));
        }
    } else if (!gateCleared) {
        emit dialogueRequested(
            QStringList{
                QStringLiteral("The boulder gate is weakened! Move Trainer 2 in front of the gate,\nface Up, and press [Enter] to clear it with Water Cannon.")
            },
            QStringLiteral("CLUE — BOULDER GATE"));
    } else {
        emit dialogueRequested(
            QStringList{
                QStringLiteral("The passage is clear! Walk both Trainers into the dark exit\nat the top of the cave to complete Level 1.")
            },
            QStringLiteral("CLUE — EXIT"));
    }
}

void Level::checkLevel2Dialogue()
{
    if (!area1IntroShown) {
        area1IntroShown = true;
        QStringList pages;
        pages.append("OVERGROWN FOREST: Watch for moving creatures, spikes and poison.");
        pages.append("Trainer 1: stand on the E seal and press E. Stay there to keep it lit.");
        pages.append("Trainer 2: face the JET root from one to three tiles away and press Enter. Watering an unlit root hurts!");
        emit dialogueRequested(pages, "FOREST SPRING");
        return;
    }
    if (entranceOpen && !area2IntroShown &&
        (explorerA->gridCell().y() < 16 || explorerB->gridCell().y() < 16)) {
        area2IntroShown = true;
        QStringList pages;
        pages.append("The root gate is open. The forest dial remembers the letter on your FIRST sigil.");
        pages.append("Step on the dial, leave it, and step again to change its letter. Then stand on the two golden plates together.");
        emit dialogueRequested(pages, "FOREST DIAL");
    }
}

void Level::requestClueLevel2()
{
    QString text;
    if (!entranceOpen)
        text = "Keep Trainer 1 on the E seal after Flash. Trainer 2 faces the JET root and fires Water Cannon within three tiles.";
    else if (dialPuzzle != nullptr && !dialPuzzle->isSolved())
        text = "Set the dial to the letter of Sigil 1, shown in your HUD. Stand on both gold plates together to confirm.";
    else if (!gateWeakened && !gateCleared)
        text = "Pick up Sigil 2 between the plates. Its letter is needed in later levels.";
    else if (!gateCleared)
        text = "Face Trainer 2 north at the cracked gate and use Water Cannon. Both trainers must then enter the exit.";
    else
        text = "Both trainers must enter the open northern passage to finish the forest.";
    QStringList pages;
    pages.append(text);
    emit dialogueRequested(pages, "CLUE - LEVEL 2");
}

// level 3 messages: one at the start, one when they get to the channel, one at the gate
void Level::checkLevel3Dialogue()
{
    if (!area1IntroShown) {
        area1IntroShown = true;
        QStringList pages;
        pages.append("The Flooded Route. Four stone basins stand in a flooded pump hall, each carved with an Unown letter.");
        pages.append("A carving says: Fill the basin of the first seal, then the basin of the second.\nThe seals you carry are the letters in the top bar.");
        pages.append("Trainer 1: stand on the pump plate and press [E]. The pump runs for 7 seconds.\nTrainer 2: face a basin and press [Enter] to shoot Water Cannon (3 tiles).");
        pages.append("A wrong basin overflows: both lose 10 HP. Watch out for the wild water Pokemon drifting in the hall!");
        emit dialogueRequested(pages, "AREA 1 - PUMP HALL");
        return;
    }

    QPoint cellA = explorerA->gridCell();
    QPoint cellB = explorerB->gridCell();

    // the tidal channel is rows 13 to 16, the moon stone bank is below it
    if (entranceOpen && !area2IntroShown && (cellA.y() <= 19 || cellB.y() <= 19)) {
        area2IntroShown = true;
        QStringList pages;
        pages.append("A wide channel of water blocks the way north. Every few seconds the tide floods it\nand sweeps you back to this bank (-10 HP). The water ripples just before it floods.");
        pages.append("Trainer 1: stand on the moon stone and press [E]. Flash holds the tide back for 6 seconds.\nBoth Trainers have to cross before it runs out. A wild water Pokemon patrols the north bank.");
        emit dialogueRequested(pages, "AREA 2 - TIDAL CHANNEL");
        return;
    }

    bool nearGateA = (cellA.y() <= 4 && cellA.x() >= 5 && cellA.x() <= 9);
    bool nearGateB = (cellB.y() <= 4 && cellB.x() >= 5 && cellB.x() <= 9);
    if (!gateIntroShown && gateWeakened && !gateCleared && (nearGateA || nearGateB)) {
        gateIntroShown = true;
        QStringList pages;
        pages.append("Sigil 3 cracked the sealed gate!\nFace Trainer 2 up at the gate and press [Enter] to break it with Water Cannon.");
        emit dialogueRequested(pages, "BOULDER GATE");
    }
}

void Level::checkLevel4Dialogue()
{
    if (!area1IntroShown) {
        area1IntroShown = true;
        QStringList pages;
        pages.append("The Ruined Tower. Old mirrors stand in the hall and three crystals glow with Unown letters.");
        pages.append("A carving on the floor says: Light the crystal of the third seal.\nThe seals you carry are the letters in the top bar.");
        pages.append("Trainer 1: stand on the golden lens and press [E] to shine Flash.\nTrainer 2: step on the round switch under a mirror to turn it.");
        pages.append("The mirrors are chained together. A switch turns its own mirror AND the next one on the chain.\nAfter the first turn you have 20 seconds before they slide back.");
        emit dialogueRequested(pages, "AREA 1 - MIRROR HALL");
        return;
    }

    QPoint cellA = explorerA->gridCell();
    QPoint cellB = explorerB->gridCell();

    // the dark corridor is rows 24 to 32, between the rock entrance and the dial chamber
    if (entranceOpen && !corridorIntroShown && (cellA.y() <= 32 || cellB.y() <= 32)) {
        corridorIntroShown = true;
        QStringList pages;
        pages.append("This hall is pitch dark. Most of the floor stones are broken and drop you back down.");
        pages.append("Trainer 1: stand on the lantern and press [E]. The safe stones glow for 2 seconds.\nRemember the path! Both trainers have to make it across.");
        emit dialogueRequested(pages, "AREA 2 - DARK CORRIDOR");
        return;
    }

    // the dial chamber starts above row 23
    if (entranceOpen && !area2IntroShown && (cellA.y() <= 22 || cellB.y() <= 22)) {
        area2IntroShown = true;
        QStringList pages;
        pages.append("Three stone dials guard the top of the tower, joined by a stone bar.\nStepping on a dial turns it AND the dial on its right.");
        pages.append("The carving reads: Speak the first three seals in the order they were found.\nThen both trainers stand on the golden plates together. A wrong word wakes the spikes.");
        emit dialogueRequested(pages, "AREA 3 - DIAL CHAMBER");
        return;
    }

    // the boulder room is above row 11
    if (!boulderIntroShown && (cellA.y() <= 10 || cellB.y() <= 10)) {
        boulderIntroShown = true;
        QStringList pages;
        pages.append("Heavy boulders and deep holes. The Master Ball shines at the far end.");
        pages.append("Only a strong Pokemon can push these. If a boulder gets stuck,\nTrainer 2 can step on the red rune to put them all back.");
        emit dialogueRequested(pages, "AREA 4 - BOULDER ROOM");
    }
}


// what the H key says in level 3, depending on how far the players are
void Level::requestClueLevel3()
{
    QString text;
    if (!entranceOpen)
        text = "Fill the basin of sigil 1, then the basin of sigil 2 (letters in the top bar).\nTrainer 1 stands on the pump plate and presses [E]; Trainer 2 shoots Water Cannon at the basins within 7 seconds.";
    else if (tidePuzzle != nullptr && !tidePuzzle->isSolved())
        text = "Trainer 1 stands on the moon stone and presses [E] to hold the tide back for 6 seconds.\nBoth Trainers must reach the north bank before it runs out.";
    else if (!gateWeakened && !gateCleared)
        text = "Sigil 3 rose near the north bank, go pick it up!";
    else if (!gateCleared)
        text = "The gate is cracked! Move Trainer 2 under it,\nface Up, and press [Enter] to break it with Water Cannon.";
    else
        text = "The way is clear! Walk both Trainers into the exit at the top.";

    QStringList pages;
    pages.append(text);
    emit dialogueRequested(pages, "CLUE - LEVEL 3");
}

// what the H key says in level 4, depending on how far the players are
void Level::requestClueLevel4()
{
    QString text;
    if (!entranceOpen)
        text = "A switch turns its mirror and the next one on the chain, so not every switch is needed.\nThe beam from the lens has to reach the crystal with the letter of your third sigil (top bar).";
    else if (darkPuzzle != nullptr && !darkPuzzle->isSolved())
        text = "Trainer 1 shines Flash from the lantern, the safe stones glow for 2 seconds.\nOne trainer walks while the other one remembers, a wrong stone sends you back down.";
    else if (dialPuzzle != nullptr && !dialPuzzle->isSolved())
        text = "Each dial also turns the one on its right. Set the first dial, then the second, then the third,\nuntil they read your first three sigil letters. Then both stand on the golden plates.";
    else if (strengthPuzzle != nullptr && !strengthPuzzle->hasMachop())
        text = "A Poke Ball appeared between the golden plates. Trainer 2 has to pick it up.";
    else if (strengthPuzzle != nullptr && !strengthPuzzle->isSolved())
        text = "Trainer 2 pushes boulders with [Enter]. A boulder can only be pushed from behind,\nso line it up under the holes first, then push it up. The red rune resets them.";
    else if (!gateCleared)
        text = "The holes are filled! Walk up and pick up the Master Ball.";
    else
        text = "The way is clear! Walk both Trainers into the exit at the top of the tower.";

    QStringList pages;
    pages.append(text);
    emit dialogueRequested(pages, "CLUE - LEVEL 4");
}

void Level::unloadLevel()
{
    heldKeys.clear();
    qDeleteAll(findChildren<Puzzle*>(QString(), Qt::FindDirectChildrenOnly));
    puzzles.clear();
    steppingPuzzle = nullptr;
    platePuzzle = nullptr;
    mirrorPuzzle = nullptr;
    dialPuzzle = nullptr;
    treasureLock = nullptr;
    darkPuzzle = nullptr;
    forestPuzzle = nullptr;
    basinPuzzle = nullptr;
    tidePuzzle = nullptr;
    strengthPuzzle = nullptr;

    delete sigil;
    sigil = nullptr;

    delete level5;
    level5 = nullptr;

    if (scene)
        scene->clear();

    explorerA = nullptr;
    explorerB = nullptr;
    exitZone = nullptr;
    gate = nullptr;
    entranceItem = nullptr;
    gateItem = nullptr;
    flashFxItem = nullptr;
    cannonFxItems.clear();
    walls.clear();
    hazards.clear();
    tileSpikes.clear();
    patrollers.clear();
    tides.clear();

    delete tileMap;
    tileMap = nullptr;
    delete world;
    world = nullptr;

    entranceOpen = false;
    gateWeakened = false;
    gateCleared = false;
    flashFxRemaining = 0.0;
    cannonFxRemaining = 0.0;
    area1IntroShown = false;
    area2IntroShown = false;
    corridorIntroShown = false;
    boulderIntroShown = false;
    gateIntroShown = false;
    pumpHintShown = false;
}

void Level::randomizeDemoConfig(){
    if (!tileMap || !explorerA || !explorerB)
        return;

    auto* rng = QRandomGenerator::global();
    entranceOpen = (rng->bounded(2) == 1);
    updateEntranceVisual();

    const int gateState = rng->bounded(3);
    gateWeakened = (gateState >= 1);
    gateCleared  = (gateState == 2);
    updateGateVisual();

    QList<QPoint> walkable;
    for (int r = 2; r < tileMap->rows() - 2; ++r) {
        for (int c = 2; c < tileMap->cols() - 2; ++c) {
            if (tileMap->isWalkableCell(c, r, entranceOpen, gateCleared))
                walkable.append(QPoint(c, r));
        }
    }

    if (!walkable.isEmpty()) {
        const QPoint cellA = walkable[rng->bounded(walkable.size())];
        explorerA->setGridPosition(cellA.x(), cellA.y());
        explorerA->setFacing(static_cast<Explorer::Facing>(rng->bounded(4)));

        QPoint cellB = cellA;
        for (int attempt = 0; attempt < 20; ++attempt) {
            const QPoint cand = walkable[rng->bounded(walkable.size())];
            if (qAbs(cand.x() - cellA.x()) <= 3 && qAbs(cand.y() - cellA.y()) <= 3) {
                cellB = cand;
                break;
            }
        }
        explorerB->setGridPosition(cellB.x(), cellB.y());
        explorerB->setFacing(static_cast<Explorer::Facing>(rng->bounded(4)));
    }
}



void Level::debugJumpLevel5Phase(int phaseNumber)
{
    if (level5 != nullptr)
        level5->debugJumpToPhase(phaseNumber);
}

void Level::onMousePress(const QPointF& scenePos)
{
    if (level5 != nullptr)
        level5->onMousePress(scenePos);
}

void Level::onMouseMove(const QPointF& scenePos)
{
    if (level5 != nullptr)
        level5->onMouseMove(scenePos);
}

void Level::onMouseRelease(const QPointF& scenePos)
{
    if (level5 != nullptr)
        level5->onMouseRelease(scenePos);
}


bool Level::hasCameraOverride() const
{
    return level5 != nullptr && level5->hasCameraOverride();
}

QPointF Level::cameraOverrideTarget() const
{
    if (level5 != nullptr)
        return level5->cameraOverrideTarget();
    return QPointF();
}