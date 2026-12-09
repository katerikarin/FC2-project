#include "Level.h"
#include <QtTest>

class ForestTest : public QObject
{
    Q_OBJECT
private slots:
    void forestAndReward();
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

QTEST_MAIN(ForestTest)
#include "forest_m2.moc"
