#include "Level.h"
#include <QtTest>
#include <QPainter>
#include "PatrolHazard.h"
#include "mainwindow.h"

class ForestTest : public QObject
{
    Q_OBJECT
private slots:
    void forestAndReward();
    void reloadAndHazards();
    void windowFlow();
};

void ForestTest::forestAndReward()
{
    QGraphicsScene scene;
    Level level(&scene);
    level.loadLevel(2);
    Explorer* a = level.getExplorerA();
    Explorer* b = level.getExplorerB();
    QVERIFY(a != nullptr && b != nullptr);
    QCOMPARE(a->gridCell(), QPoint(5, 33));
    QCOMPARE(b->gridCell(), QPoint(9, 33));
    QVERIFY(!level.bothAtExit());
    QSignalSpy clueSpy(&level, &Level::clueCollected);

    b->placeAt(8, 24);
    b->setFacing(Explorer::Right);
    int hp = b->getHealth();
    level.triggerWaterCannon(); // wrong: the root is not lit
    QCOMPARE(b->getHealth(), hp - 10);
    level.reset();

    a->placeAt(4, 24);
    b->placeAt(8, 24);
    b->setFacing(Explorer::Right);
    level.triggerFlash();
    a->placeAt(4, 25); // leaving the seal cancels the light
    level.update(0.016);
    level.triggerWaterCannon();
    QCOMPARE(b->getHealth(), hp - 10);
    level.reset();

    a->placeAt(4, 24);
    b->placeAt(8, 24);
    b->setFacing(Explorer::Right);
    level.triggerFlash();
    level.triggerWaterCannon();
    // Approach the divider and walk through it using the real grid update.
    a->placeAt(7, 17);
    b->placeAt(8, 17);
    level.keyPressed(Qt::Key_W);
    level.keyPressed(Qt::Key_Up);
    for (int i = 0; i < 20; i++)
        level.update(0.016);
    level.clearHeldKeys();
    QVERIFY(a->gridCell().y() <= 16 && b->gridCell().y() <= 16);

    // Use controlled placement to test the dial independently of walking timing.
    a->placeAt(3, 5);
    b->placeAt(10, 5);
    level.update(0.016); // A is incorrect
    QCOMPARE(a->getHealth(), a->getMaxHealth() - 15);
    QCOMPARE(b->getHealth(), b->getMaxHealth() - 15);
    QCOMPARE(clueSpy.size(), qsizetype(0));

    a->placeAt(7, 10); // A -> D
    b->placeAt(10, 7);
    level.update(0.016);
    a->placeAt(7, 11);
    level.update(0.016);
    a->placeAt(7, 10); // D -> G
    level.update(0.016);
    a->placeAt(3, 5);
    b->placeAt(10, 5);
    level.update(0.016);
    a->placeAt(7, 5); // collect the visible reward
    level.update(0.016);
    QCOMPARE(clueSpy.size(), qsizetype(1));
    QCOMPARE(clueSpy.at(0).at(0).toInt(), 2);
    QCOMPARE(Sigil::letterFor(2), QString("O"));

    b->placeAt(7, 3);
    b->setFacing(Explorer::Up);
    level.triggerWaterCannon();
    a->placeAt(7, 2);
    QVERIFY(!level.bothAtExit());
    b->placeAt(8, 2);
    QVERIFY(level.bothAtExit());
    level.reset();
    QVERIFY(!level.bothAtExit());
    QCOMPARE(a->getHealth(), a->getMaxHealth());
    QCOMPARE(b->getHealth(), b->getMaxHealth());
    QCOMPARE(a->gridCell(), QPoint(5, 33));
    QCOMPARE(b->gridCell(), QPoint(9, 33));
    level.unloadLevel();
}

void ForestTest::reloadAndHazards()
{
    QGraphicsScene scene;
    Level level(&scene);
    level.loadLevel(2);
    QGraphicsScene mapScene;
    TileMap map(&mapScene, ":/maps/level2.txt", "forest_");
    QVERIFY(!map.isWalkableCell(5, 27));
    Explorer* a = level.getExplorerA();
    Explorer* b = level.getExplorerB();
    PatrolHazard* patrol = nullptr;
    for (QGraphicsItem* item : scene.items()) {
        PatrolHazard* candidate = dynamic_cast<PatrolHazard*>(item);
        if (candidate)
            patrol = candidate;
    }
    QVERIFY(patrol);
    QPointF initial = patrol->pos();
    level.update(0.016);
    QVERIFY(patrol->pos() != initial);
    a->placeAt(int(patrol->x() / 24), int(patrol->y() / 24));
    level.update(0.016);
    QVERIFY(a->getHealth() < a->getMaxHealth());
    level.reset();
    QCOMPARE(patrol->pos(), initial);
    a->placeAt(4, 24);
    b->placeAt(8, 24);
    b->setFacing(Explorer::Right);
    QSignalSpy dialogues(&level, &Level::dialogueRequested);
    level.requestClue();
    QVERIFY(!dialogues.isEmpty());
    QString screenshot = qEnvironmentVariable("FOREST_SCREENSHOT");
    if (!screenshot.isEmpty()) {
        QImage image(720, 1776, QImage::Format_ARGB32);
        image.fill(QColor("#14251c"));
        QPainter painter(&image);
        scene.render(&painter, QRectF(image.rect()), QRectF(0, 0, 360, 888));
        painter.end();
        QVERIFY(image.save(screenshot));
    }
    level.triggerFlash();
    level.triggerWaterCannon();
    level.reset();
    b->placeAt(8, 24);
    b->setFacing(Explorer::Right);
    level.triggerWaterCannon();
    QCOMPARE(b->getHealth(), b->getMaxHealth() - 10); // root reset
    level.loadLevel(4); // teammate's mirror/dark-path/dial level still loads
    QVERIFY(level.getExplorerA() && level.getExplorerB());
    level.update(0.016);
    level.reset();
    level.loadLevel(1);
    level.update(0.016);
    level.reset();
    level.loadLevel(2);
    QCOMPARE(level.getExplorerA()->gridCell(), QPoint(5, 33));
    level.unloadLevel();
    QVERIFY(scene.items().isEmpty());
}

void ForestTest::windowFlow()
{
    MainWindow window;
    window.show();
    LevelSelectWidget* select = window.findChild<LevelSelectWidget*>();
    QVERIFY(select);
    select->levelConfirmed(1);
    Level* level = window.findChild<Level*>();
    DialogueBox* dialogue = window.findChild<DialogueBox*>();
    QVERIFY(level && dialogue);
    // Fixture earns the prior clue through the existing completion predicate.
    QGraphicsScene mapScene;
    TileMap map(&mapScene, ":/maps/level1.txt");
    QRectF exit = map.gateRect();
    QPoint cell(int(exit.x() / 24), int(exit.y() / 24));
    Explorer* a = level->getExplorerA();
    Explorer* b = level->getExplorerB();
    Sigil* sigil = level->findChild<Sigil*>();
    QVERIFY(sigil);
    sigil->appear();
    QPointF reward = map.sigilPos();
    a->placeAt(int(reward.x() / 24), int(reward.y() / 24));
    level->update(0.016);
    QVERIFY(window.hasClue(1));
    b->placeAt(cell.x(), cell.y() + 2);
    b->setFacing(Explorer::Up);
    level->triggerWaterCannon();
    a->placeAt(cell.x(), cell.y());
    b->placeAt(cell.x() + 1, cell.y());
    dialogue->clear();
    QVERIFY(QMetaObject::invokeMethod(&window, "onGameTick"));
    QCOMPARE(window.currentState(), GameState::LevelComplete);
    window.findChild<LevelCompleteWidget*>()->nextLevelRequested();
    QCOMPARE(window.currentState(), GameState::Playing);
    QVERIFY(window.windowTitle().contains("2"));
    QVERIFY(window.hasClue(1));
    dialogue->clear();
    a = level->getExplorerA();
    b = level->getExplorerB();
    window.onClueCollected(2);
    a->takeDamage(100);
    QVERIFY(QMetaObject::invokeMethod(&window, "onGameTick"));
    QVERIFY(window.hasClue(1));
    QVERIFY(!window.hasClue(2));
    QCOMPARE(a->getHealth(), 100);
    QCOMPARE(b->getHealth(), 100);
    QCOMPARE(a->gridCell(), QPoint(5, 33));
    QString screenshot = qEnvironmentVariable("FOREST_WINDOW");
    if (!screenshot.isEmpty()) {
        dialogue->clear();
        QApplication::processEvents();
        QVERIFY(window.grab().save(screenshot));
    }
}

QTEST_MAIN(ForestTest)
#include "forest_m2.moc"
