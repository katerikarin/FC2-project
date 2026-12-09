#include "StrengthPuzzle.h"

StrengthPuzzle::StrengthPuzzle(QGraphicsScene* scene, TileMap* map, QObject* parent)
    : Puzzle(parent)
{
    int t = TileMap::TileSize;
    this->map = map;
    machop = false;
    lastCellB = QPoint(-1, -1);

    holeSheet.load(":/sprites/boulder_hole.png");
    QPixmap boulderPix(":/sprites/boulder.png");

    // the holes
    holeCells = map->cellsWith('H');
    for (int i = 0; i < holeCells.size(); i++) {
        QGraphicsPixmapItem* hole = new QGraphicsPixmapItem(holeSheet.copy(0, 0, t, t));
        hole->setPos(holeCells[i].x() * t, holeCells[i].y() * t);
        hole->setZValue(0.5);
        scene->addItem(hole);
        holeItems.append(hole);
        filled.append(false);
    }

    // the boulders
    startCells = map->cellsWith('O');
    for (int i = 0; i < startCells.size(); i++) {
        QGraphicsPixmapItem* boulder = new QGraphicsPixmapItem(boulderPix);
        boulder->setZValue(2);
        scene->addItem(boulder);
        boulderItems.append(boulder);
        boulderCells.append(startCells[i]);
    }

    // the reset rune
    QList<QPoint> rune = map->cellsWith('r');
    runeCell = QPoint(-1, -1);
    if (rune.size() > 0) {
        runeCell = rune[0];
        QGraphicsPixmapItem* runeItem = new QGraphicsPixmapItem(QPixmap(":/sprites/reset_rune.png"));
        runeItem->setPos(runeCell.x() * t, runeCell.y() * t);
        runeItem->setZValue(0.5);
        scene->addItem(runeItem);
    }

    // the poke ball with machop, hidden until the dials are solved
    QList<QPoint> ball = map->cellsWith('T');
    ballCell = QPoint(-1, -1);
    if (ball.size() > 0)
        ballCell = ball[0];
    ballItem = new QGraphicsPixmapItem(QPixmap(":/sprites/poke_ball.png"));
    ballItem->setPos(ballCell.x() * t, ballCell.y() * t);
    ballItem->setZValue(2);
    ballItem->hide();
    scene->addItem(ballItem);

    putBoulders();
}

// every boulder back to its start and every hole open again
void StrengthPuzzle::putBoulders()
{
    int t = TileMap::TileSize;
    for (int i = 0; i < startCells.size(); i++) {
        boulderCells[i] = startCells[i];
        boulderItems[i]->setPos(startCells[i].x() * t, startCells[i].y() * t);
        boulderItems[i]->show();
    }
    for (int i = 0; i < holeCells.size(); i++) {
        filled[i] = false;
        holeItems[i]->setPixmap(holeSheet.copy(0, 0, t, t));
    }
}

void StrengthPuzzle::showPokeBall()
{
    if (!machop)
        ballItem->show();
}

bool StrengthPuzzle::blocks(int col, int row) const
{
    QPoint cell(col, row);
    if (boulderCells.contains(cell))
        return true;
    int h = holeCells.indexOf(cell);
    if (h != -1 && !filled[h])
        return true;
    return false;
}

bool StrengthPuzzle::push(Explorer* b, Explorer* a)
{
    if (!machop || isSolved() || b->isMoving())
        return false;

    int dx = 0;
    int dy = 0;
    if (b->facingDirection() == Explorer::Up) dy = -1;
    else if (b->facingDirection() == Explorer::Down) dy = 1;
    else if (b->facingDirection() == Explorer::Left) dx = -1;
    else dx = 1;

    // is there a boulder right in front of trainer 2?
    QPoint front(b->gridCell().x() + dx, b->gridCell().y() + dy);
    int i = boulderCells.indexOf(front);
    if (i == -1)
        return false;

    QPoint next(front.x() + dx, front.y() + dy);
    if (next == a->gridCell() || next == runeCell)
        return false;

    // into an open hole: the boulder fills it and is gone
    int h = holeCells.indexOf(next);
    if (h != -1 && !filled[h]) {
        filled[h] = true;
        holeItems[h]->setPixmap(holeSheet.copy(TileMap::TileSize, 0, TileMap::TileSize, TileMap::TileSize));
        boulderCells[i] = QPoint(-1, -1);
        boulderItems[i]->hide();

        bool allFilled = true;
        for (int k = 0; k < filled.size(); k++) {
            if (!filled[k])
                allFilled = false;
        }
        if (allFilled)
            markSolved();
        return true;
    }

    // otherwise it needs a free floor tile
    if (!map->isWalkableCell(next.x(), next.y(), true, false) || boulderCells.contains(next))
        return false;

    boulderCells[i] = next;
    boulderItems[i]->setPos(next.x() * TileMap::TileSize, next.y() * TileMap::TileSize);
    return true;
}

void StrengthPuzzle::update(Explorer* a, Explorer* b)
{
    Q_UNUSED(a);
    if (b->isMoving())
        return;
    QPoint cell = b->gridCell();
    if (cell == lastCellB)
        return;
    lastCellB = cell;

    // only trainer 2 can take the poke ball
    if (ballItem->isVisible() && cell == ballCell) {
        ballItem->hide();
        machop = true;
        emit gotMachop();
    }

    // the red rune puts the boulders back (only before it is solved)
    if (cell == runeCell && machop && !isSolved()) {
        putBoulders();
        emit bouldersReset();
    }
}

void StrengthPuzzle::reset()
{
    solvedFlag = false;
    machop = false;
    lastCellB = QPoint(-1, -1);
    ballItem->hide();
    putBoulders();
}
