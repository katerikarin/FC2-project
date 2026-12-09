#include "TideCrossingPuzzle.h"
#include <QBrush>
#include <QPen>

const double FlashCalmSeconds = 6.0;

TideCrossingPuzzle::TideCrossingPuzzle(QGraphicsScene* scene, TileMap* map, TideHazard* tide, QObject* parent)
    : Puzzle(parent)
{
    int t = TileMap::TileSize;
    this->tide = tide;

    // the water band is the T cells, the north bank is the row above it
    QList<QPoint> water = map->cellsWith('T');
    int top = 1000;
    for (int i = 0; i < water.size(); i++) {
        if (water[i].y() < top)
            top = water[i].y();
    }
    northRow = top - 1;

    // the moon stone: a pale round stone with a crescent
    moonCell = QPoint(1, 1);
    QList<QPoint> moon = map->cellsWith('Q');
    if (moon.size() > 0)
        moonCell = moon[0];
    moonItem = new QGraphicsEllipseItem(3, 3, t - 6, t - 6);
    moonItem->setPos(moonCell.x() * t, moonCell.y() * t);
    moonItem->setBrush(QBrush(QColor("#cfe6f2")));
    moonItem->setPen(QPen(QColor("#4f7f99"), 2));
    moonItem->setZValue(1);
    scene->addItem(moonItem);

    // a darker circle on top of the pale one makes the crescent
    moonCut = new QGraphicsEllipseItem(9, 5, t - 10, t - 10);
    moonCut->setPos(moonCell.x() * t, moonCell.y() * t);
    moonCut->setBrush(QBrush(QColor("#5f90a8")));
    moonCut->setPen(QPen(Qt::NoPen));
    moonCut->setZValue(1.1);
    scene->addItem(moonCut);
}

bool TideCrossingPuzzle::calmTide(Explorer* a)
{
    if (isSolved() || a->gridCell() != moonCell)
        return false;
    tide->calm(FlashCalmSeconds);
    return true;
}

void TideCrossingPuzzle::update(Explorer* a, Explorer* b)
{
    if (isSolved())
        return;

    // both trainers made it to the north bank and are standing still
    if (!a->isMoving() && !b->isMoving() && a->gridCell().y() <= northRow && b->gridCell().y() <= northRow) {
        tide->calm(100000.0);   // the tide settles for good
        markSolved();
    }
}

void TideCrossingPuzzle::reset()
{
    solvedFlag = false;
    tide->reset();
}
