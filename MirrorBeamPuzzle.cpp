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
    beamTicks = 0;
    timerTicks = 0;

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

    // the mirrors are chained in the order of the list: a switch turns its own mirror
    // and the next one on the chain, the chain is drawn on the floor so the players can see it
    for (int i = 0; i + 1 < mirrorCells.size(); i++) {
        QGraphicsLineItem* chain = new QGraphicsLineItem(mirrorCells[i].x() * t + t / 2, mirrorCells[i].y() * t + t / 2,
                                                         mirrorCells[i + 1].x() * t + t / 2, mirrorCells[i + 1].y() * t + t / 2);
        chain->setPen(QPen(QColor("#b08d57"), 2, Qt::DashLine));
        chain->setZValue(0.8);
        scene->addItem(chain);
    }

    // the seconds left are shown above the lens
    timerText = new QGraphicsSimpleTextItem("");
    QFont timerFont;
    timerFont.setBold(true);
    timerFont.setPixelSize(14);
    timerText->setFont(timerFont);
    timerText->setBrush(QBrush(QColor("#fff59d")));
    timerText->setPen(QPen(QColor("#3a2a00"), 1));
    timerText->setPos(lensCell.x() * t + 4, (lensCell.y() - 1) * t + 4);
    timerText->setZValue(13);
    scene->addItem(timerText);

    // crystals, each one has an Unown letter on it
    crystalCells = map->cellsWith('C');
    for (int i = 0; i < crystalCells.size(); i++) {
        QPolygonF diamond;
        diamond << QPointF(t / 2, 1) << QPointF(t - 1, t / 2) << QPointF(t / 2, t - 1) << QPointF(1, t / 2);
        QGraphicsPolygonItem* crystal = new QGraphicsPolygonItem(diamond);
        crystal->setPos(crystalCells[i].x() * t, crystalCells[i].y() * t);
        crystal->setBrush(QBrush(QColor("#6fd6ff")));
        crystal->setPen(QPen(QColor("#1d6b8a"), 2));
        crystal->setZValue(12);   // above the beam so the letter can still be read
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

    // the beam stays for a moment then goes away
    if (beamTicks > 0) {
        beamTicks--;
        if (beamTicks == 0) {
            hideBeam();
            if (!isSolved()) {
                for (int i = 0; i < crystalItems.size(); i++)
                    crystalItems[i]->setBrush(QBrush(QColor("#6fd6ff")));
            }
        }
    }

    if (isSolved())
        return;

    // after the first turn there are 20 seconds, then the mirrors slide back
    if (timerTicks > 0) {
        timerTicks--;
        timerText->setText(QString::number((timerTicks * 16 + 999) / 1000));   // seconds left, rounded up
        if (timerTicks == 0) {
            resetMirrors();
            emit timeUp();
        }
    }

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
        // the next mirror on the chain turns too
        if (i + 1 < mirrorCells.size()) {
            mirrorSlash[i + 1] = !mirrorSlash[i + 1];
            drawMirror(i + 1);
        }
        if (timerTicks == 0)
            timerTicks = 20 * 1000 / 16;   // 20 seconds of 16 ms ticks
    }
}

// the mirrors go back to how they were at the start and the clock stops
void MirrorBeamPuzzle::resetMirrors()
{
    mirrorSlash = startSlash;
    for (int i = 0; i < mirrorCells.size(); i++)
        drawMirror(i);
    timerTicks = 0;
    timerText->setText("");
}

bool MirrorBeamPuzzle::fireBeam(Explorer* a)
{
    if (isSolved() || a->gridCell() != lensCell)
        return false;

    hideBeam();
    int t = TileMap::TileSize;

    // the beam starts in the middle of the lens and goes right
    int col = lensCell.x();
    int row = lensCell.y();
    int dx = 1;
    int dy = 0;
    QPointF from(col * t + t / 2, row * t + t / 2);
    int hitCrystal = -1;

    // move one tile at a time until the beam hits something (60 is more than the map size)
    for (int step = 0; step < 60; step++) {
        col = col + dx;
        row = row + dy;
        QPointF here(col * t + t / 2, row * t + t / 2);

        hitCrystal = crystalCells.indexOf(QPoint(col, row));
        if (hitCrystal != -1) {
            addBeamLine(from, here);
            break;
        }

        int m = mirrorCells.indexOf(QPoint(col, row));
        if (m != -1) {
            // the beam turns in the middle of the mirror
            addBeamLine(from, here);
            from = here;
            int oldDx = dx;
            if (mirrorSlash[m]) {
                // '/' : going right turns up, going up turns right
                dx = -dy;
                dy = -oldDx;
            } else {
                // '\' : going right turns down, going down turns right
                dx = dy;
                dy = oldDx;
            }
            continue;
        }

        // a wall stops the beam at the edge of the tile
        if (!map->isWalkableCell(col, row)) {
            QPointF edge(here.x() - dx * t / 2, here.y() - dy * t / 2);
            addBeamLine(from, edge);
            break;
        }
    }

    beamTicks = 50;   // about 0.8 seconds at 16 ms a tick

    if (hitCrystal != -1) {
        if (crystalLetters.mid(hitCrystal, 1) == answer) {
            crystalItems[hitCrystal]->setBrush(QBrush(QColor("#fff59d")));
            timerTicks = 0;
            timerText->setText("");
            markSolved();
        } else {
            // wrong crystal: it turns red, the mirrors go back to the start
            // and the level punishes the players
            crystalItems[hitCrystal]->setBrush(QBrush(QColor("#e74c3c")));
            resetMirrors();
            emit wrongCrystal();
        }
    }
    return true;
}

void MirrorBeamPuzzle::addBeamLine(QPointF from, QPointF to)
{
    QGraphicsLineItem* line = new QGraphicsLineItem(from.x(), from.y(), to.x(), to.y());
    line->setPen(QPen(QColor(255, 240, 120, 220), 4));
    line->setZValue(11);
    scene->addItem(line);
    beamLines.append(line);
}

void MirrorBeamPuzzle::hideBeam()
{
    for (int i = 0; i < beamLines.size(); i++) {
        scene->removeItem(beamLines[i]);
        delete beamLines[i];
    }
    beamLines.clear();
}

void MirrorBeamPuzzle::reset()
{
    hideBeam();
    beamTicks = 0;
    solvedFlag = false;
    lastCellB = QPoint(-1, -1);
    resetMirrors();
    for (int i = 0; i < crystalItems.size(); i++)
        crystalItems[i]->setBrush(QBrush(QColor("#6fd6ff")));
}
