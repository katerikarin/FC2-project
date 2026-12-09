#include "DarkPathPuzzle.h"
#include <QBrush>
#include <QPen>

DarkPathPuzzle::DarkPathPuzzle(QGraphicsScene* scene, TileMap* map, QObject* parent)
    : Puzzle(parent)
{
    int t = TileMap::TileSize;
    safeCells = map->cellsWith('j');
    darkCells = map->cellsWith('x');
    for (int i = 0; i < safeCells.size(); i++)
        darkCells.append(safeCells[i]);

    lastCellA = QPoint(-1, -1);
    lastCellB = QPoint(-1, -1);
    glowTicks = 0;

    // the top of the dark part, and the bottom safe stone (you fall back to the tile under it)
    topRow = 1000;
    int bottomRow = -1;
    for (int i = 0; i < darkCells.size(); i++) {
        if (darkCells[i].y() < topRow)
            topRow = darkCells[i].y();
    }
    topRow = topRow - 1;
    for (int i = 0; i < safeCells.size(); i++) {
        if (safeCells[i].y() > bottomRow) {
            bottomRow = safeCells[i].y();
            backCell = QPoint(safeCells[i].x(), safeCells[i].y() + 1);
        }
    }

    QList<QPoint> lantern = map->cellsWith('Q');
    if (lantern.size() > 0)
        lanternCell = lantern[0];
    QGraphicsEllipseItem* lanternItem = new QGraphicsEllipseItem(4, 4, t - 8, t - 8);
    lanternItem->setPos(lanternCell.x() * t, lanternCell.y() * t);
    lanternItem->setBrush(QBrush(QColor("#ffd479")));
    lanternItem->setPen(QPen(QColor("#7a5000"), 2));
    lanternItem->setZValue(1);
    scene->addItem(lanternItem);

    // every dark tile gets a black square on top of the floor, so the safe ones look the same
    for (int i = 0; i < darkCells.size(); i++) {
        QGraphicsRectItem* shadow = new QGraphicsRectItem(0, 0, t, t);
        shadow->setPos(darkCells[i].x() * t, darkCells[i].y() * t);
        shadow->setBrush(QBrush(QColor(5, 5, 12, 235)));
        shadow->setPen(QPen(Qt::NoPen));
        shadow->setZValue(0.9);
        scene->addItem(shadow);
        shadows.append(shadow);
    }

    // the glow on the safe stones, hidden until Flash
    for (int i = 0; i < safeCells.size(); i++) {
        QGraphicsEllipseItem* glow = new QGraphicsEllipseItem(3, 3, t - 6, t - 6);
        glow->setPos(safeCells[i].x() * t, safeCells[i].y() * t);
        glow->setBrush(QBrush(QColor(255, 236, 150, 200)));
        glow->setPen(QPen(QColor(255, 250, 210), 1));
        glow->setZValue(1);
        glow->hide();
        scene->addItem(glow);
        glows.append(glow);
    }
}

void DarkPathPuzzle::showGlow(bool on)
{
    for (int i = 0; i < glows.size(); i++)
        glows[i]->setVisible(on);
}

bool DarkPathPuzzle::lightPath(Explorer* a)
{
    if (isSolved() || a->gridCell() != lanternCell)
        return false;
    showGlow(true);
    glowTicks = 2 * 62;   // about 2 seconds
    return true;
}

// a trainer who just finished a step onto a dark tile that is not safe falls
void DarkPathPuzzle::checkStep(Explorer* e, QPoint& lastCell)
{
    if (e->isMoving())
        return;
    QPoint cell = e->gridCell();
    if (cell == lastCell)
        return;
    lastCell = cell;

    if (darkCells.contains(cell) && !safeCells.contains(cell)) {
        e->takeDamage(15);
        e->placeAt(backCell.x(), backCell.y());
        lastCell = backCell;
    }
}

void DarkPathPuzzle::update(Explorer* a, Explorer* b)
{
    if (isSolved())
        return;

    if (glowTicks > 0) {
        glowTicks--;
        if (glowTicks == 0)
            showGlow(false);
    }

    checkStep(a, lastCellA);
    checkStep(b, lastCellB);

    // both made it across: the safe path stays lit from now on
    if (!a->isMoving() && !b->isMoving() && a->gridCell().y() <= topRow && b->gridCell().y() <= topRow) {
        showGlow(true);
        markSolved();
    }
}

void DarkPathPuzzle::reset()
{
    solvedFlag = false;
    glowTicks = 0;
    lastCellA = QPoint(-1, -1);
    lastCellB = QPoint(-1, -1);
    showGlow(false);
}
