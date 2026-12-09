#include "ForestSpringPuzzle.h"
#include "TileMap.h"
#include <QBrush>
#include <QPen>
#include <QFont>
#include <QGraphicsSimpleTextItem>

ForestSpringPuzzle::ForestSpringPuzzle(QGraphicsScene* scene, QPoint sealCell,
                                       QPoint rootCell, QObject* parent)
    : Puzzle(parent)
{
    this->sealCell = sealCell;
    this->rootCell = rootCell;
    lit = false;
    int t = TileMap::TileSize;
    sealItem = scene->addRect(0, 0, t, t, QPen(QColor("#d9c67b"), 2));
    sealItem->setPos(sealCell.x() * t, sealCell.y() * t);
    sealItem->setZValue(2);
    rootItem = scene->addRect(0, 0, t, t, QPen(QColor("#d9c67b"), 2));
    rootItem->setPos(rootCell.x() * t, rootCell.y() * t);
    rootItem->setZValue(2);

    QFont font;
    font.setBold(true);
    font.setPixelSize(9);
    QGraphicsSimpleTextItem* sealText = new QGraphicsSimpleTextItem("E", sealItem);
    sealText->setFont(font);
    sealText->setBrush(Qt::white);
    sealText->setPos((t - sealText->boundingRect().width()) / 2, 1);
    QGraphicsSimpleTextItem* rootText = new QGraphicsSimpleTextItem("JET", rootItem);
    rootText->setFont(font);
    rootText->setBrush(Qt::white);
    rootText->setPos((t - rootText->boundingRect().width()) / 2, 1);
    refresh();
}

bool ForestSpringPuzzle::onSeal(Explorer* a) const
{
    return a != nullptr && !a->isDead() && !a->isMoving() && a->gridCell() == sealCell;
}

void ForestSpringPuzzle::refresh(bool mistake)
{
    if (isSolved()) {
        sealItem->setBrush(QBrush(QColor("#348344")));
        rootItem->setBrush(QBrush(QColor("#348344")));
    } else if (lit) {
        sealItem->setBrush(QBrush(QColor("#ca9a33")));
        rootItem->setBrush(QBrush(QColor("#188b91")));
    } else {
        sealItem->setBrush(QBrush(QColor("#655738")));
        if (mistake)
            rootItem->setBrush(QBrush(QColor("#a43e38")));
        else
            rootItem->setBrush(QBrush(QColor("#604b32")));
    }
}

void ForestSpringPuzzle::useFlash(Explorer* a)
{
    if (!isSolved() && onSeal(a)) {
        lit = true;
        refresh();
    }
}

void ForestSpringPuzzle::useWater(Explorer* a, Explorer* b, QPoint hitCell)
{
    if (isSolved() || hitCell != rootCell || b == nullptr || b->isDead() || b->isMoving())
        return;
    if (lit && onSeal(a)) {
        markSolved();
        refresh();
    } else {
        // An unlit root releases thorns. The existing hit protection still applies.
        b->takeDamage(10);
        lit = false;
        refresh(true);
    }
}

void ForestSpringPuzzle::update(Explorer* a, Explorer* b)
{
    (void)b;
    // The light lasts only while Trainer 1 stays on the seal.
    if (!isSolved() && lit && !onSeal(a)) {
        lit = false;
        refresh();
    }
}

void ForestSpringPuzzle::reset()
{
    solvedFlag = false;
    lit = false;
    refresh();
}
