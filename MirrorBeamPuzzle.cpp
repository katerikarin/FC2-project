#include "MirrorBeamPuzzle.h"
#include <QBrush>
#include <QPen>
#include <QFont>
#include <QPolygonF>

MirrorBeamPuzzle::MirrorBeamPuzzle(QGraphicsScene* scene, TileMap* map, QString crystalLetters, QString answer, QObject* parent)
    : Puzzle(parent)
{
    this->scene = scene;
    this->map = map;
    this->crystalLetters = crystalLetters;
    this->answer = answer;
    lastCellB = QPoint(-1, -1);

    int t = TileMap::TileSize;

    // the lens where trainer 1 has to stand
    QList<QPoint> lens = map->cellsWith('Z');
    if (lens.size() > 0)
        lensCell = lens[0];
    QGraphicsEllipseItem* lensItem = new QGraphicsEllipseItem(2, 2, t - 4, t - 4);
    lensItem->setPos(lensCell.x() * t, lensCell.y() * t);
    lensItem->setBrush(QBrush(QColor("#f5d76e")));
    lensItem->setPen(QPen(QColor("#8a6d1d"), 2));
    lensItem->setZValue(1);
    scene->addItem(lensItem);

    // mirrors, they start the way they are drawn in the map file
    QList<QPoint> slashCells = map->cellsWith('/');
    QList<QPoint> backCells = map->cellsWith('\\');
    for (int i = 0; i < slashCells.size(); i++) {
        mirrorCells.append(slashCells[i]);
        startSlash.append(true);
    }
    for (int i = 0; i < backCells.size(); i++) {
        mirrorCells.append(backCells[i]);
        startSlash.append(false);
    }
    mirrorSlash = startSlash;

    for (int i = 0; i < mirrorCells.size(); i++) {
        QPoint cell = mirrorCells[i];

        // stone block under the mirror
        QGraphicsRectItem* base = new QGraphicsRectItem(1, 1, t - 2, t - 2);
        base->setPos(cell.x() * t, cell.y() * t);
        base->setBrush(QBrush(QColor("#5d5d6b")));
        base->setPen(QPen(QColor("#2e2e38"), 1));
        base->setZValue(2);
        scene->addItem(base);

        // the mirror itself is a line, it gets redrawn when it turns
        QGraphicsLineItem* line = new QGraphicsLineItem(base);
        line->setPen(QPen(QColor("#e6f2ff"), 3));
        mirrorLines.append(line);
        drawMirror(i);

        // the switch is the tile right under the mirror
        QPoint sw(cell.x(), cell.y() + 1);
        switchCells.append(sw);
        QGraphicsEllipseItem* button = new QGraphicsEllipseItem(6, 6, t - 12, t - 12);
        button->setPos(sw.x() * t, sw.y() * t);
        button->setBrush(QBrush(QColor("#7f8fa6")));
        button->setPen(QPen(QColor("#2f3640"), 2));
        button->setZValue(1);
        scene->addItem(button);
    }

    // crystals, each one has an Unown letter on it
    crystalCells = map->cellsWith('C');
    for (int i = 0; i < crystalCells.size(); i++) {
        QPolygonF diamond;
        diamond << QPointF(t / 2, 1) << QPointF(t - 1, t / 2) << QPointF(t / 2, t - 1) << QPointF(1, t / 2);
        QGraphicsPolygonItem* crystal = new QGraphicsPolygonItem(diamond);
        crystal->setPos(crystalCells[i].x() * t, crystalCells[i].y() * t);
        crystal->setBrush(QBrush(QColor("#6fd6ff")));
        crystal->setPen(QPen(QColor("#1d6b8a"), 2));
        crystal->setZValue(2);
        scene->addItem(crystal);
        crystalItems.append(crystal);

        QString letter = "?";
        if (i < crystalLetters.size())
            letter = crystalLetters.mid(i, 1);
        QGraphicsSimpleTextItem* text = new QGraphicsSimpleTextItem(letter, crystal);
        QFont font;
        font.setBold(true);
        font.setPixelSize(11);
        text->setFont(font);
        text->setBrush(QBrush(QColor("#0b2e3d")));
        text->setPos(t / 2 - text->boundingRect().width() / 2, t / 2 - text->boundingRect().height() / 2);
    }
}

// draws mirror number i as / or \ inside its block
void MirrorBeamPuzzle::drawMirror(int i)
{
    int t = TileMap::TileSize;
    if (mirrorSlash[i])
        mirrorLines[i]->setLine(4, t - 4, t - 4, 4);
    else
        mirrorLines[i]->setLine(4, 4, t - 4, t - 4);
}

void MirrorBeamPuzzle::update(Explorer* a, Explorer* b)
{
    Q_UNUSED(a);
    if (isSolved())
        return;

    // only trainer 2 can turn the mirrors, and only when he finishes a step
    if (b->isMoving())
        return;
    QPoint cell = b->gridCell();
    if (cell == lastCellB)
        return;
    lastCellB = cell;

    int i = switchCells.indexOf(cell);
    if (i != -1) {
        mirrorSlash[i] = !mirrorSlash[i];
        drawMirror(i);
    }
}

void MirrorBeamPuzzle::reset()
{
    solvedFlag = false;
    lastCellB = QPoint(-1, -1);
    mirrorSlash = startSlash;
    for (int i = 0; i < mirrorCells.size(); i++)
        drawMirror(i);
    for (int i = 0; i < crystalItems.size(); i++)
        crystalItems[i]->setBrush(QBrush(QColor("#6fd6ff")));
}
