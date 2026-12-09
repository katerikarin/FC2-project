#include "BasinPuzzle.h"
#include <QBrush>
#include <QPen>
#include <QFont>

const double PumpSeconds = 7.0;

BasinPuzzle::BasinPuzzle(QGraphicsScene* scene, TileMap* map, QString basinLetters, QString answer, QObject* parent)
    : Puzzle(parent)
{
    int t = TileMap::TileSize;
    this->basinLetters = basinLetters;
    this->answer = answer;
    basinCells = map->cellsWith('C');     // already in map order: row by row, left to right
    pumpLeft = 0.0;
    filled = 0;

    QFont letterFont;
    letterFont.setPixelSize(14);
    letterFont.setBold(true);

    for (int i = 0; i < basinCells.size(); i++) {
        basinFull.append(false);

        // stone rim of the basin
        QGraphicsRectItem* rim = new QGraphicsRectItem(1, 1, t - 2, t - 2);
        rim->setPos(basinCells[i].x() * t, basinCells[i].y() * t);
        rim->setBrush(QBrush(QColor("#6f7a80")));
        rim->setPen(QPen(QColor("#2f3a40"), 2));
        rim->setZValue(2);
        scene->addItem(rim);
        basinItems.append(rim);

        // the water inside, only shown when the basin is full
        QGraphicsRectItem* water = new QGraphicsRectItem(4, 4, t - 8, t - 8);
        water->setPos(basinCells[i].x() * t, basinCells[i].y() * t);
        water->setBrush(QBrush(QColor("#3f9fe0")));
        water->setPen(QPen(Qt::NoPen));
        water->setZValue(2.1);
        water->hide();
        scene->addItem(water);
        waterItems.append(water);

        // the Unown letter on the rim
        QString letter = (i < basinLetters.size()) ? QString(basinLetters[i]) : QString("?");
        QGraphicsSimpleTextItem* text = new QGraphicsSimpleTextItem(letter);
        text->setFont(letterFont);
        text->setBrush(QBrush(QColor("#f4f1e0")));
        text->setPos(basinCells[i].x() * t + 7, basinCells[i].y() * t + 3);
        text->setZValue(2.2);
        scene->addItem(text);
        letterItems.append(text);
    }

    // the pump plate
    pumpCell = QPoint(1, 1);
    QList<QPoint> pump = map->cellsWith('Z');
    if (pump.size() > 0)
        pumpCell = pump[0];
    pumpItem = new QGraphicsEllipseItem(2, 2, t - 4, t - 4);
    pumpItem->setPos(pumpCell.x() * t, pumpCell.y() * t);
    pumpItem->setPen(QPen(QColor("#2d4a5a"), 2));
    pumpItem->setZValue(1);
    scene->addItem(pumpItem);

    pumpText = new QGraphicsSimpleTextItem("");
    QFont smallFont;
    smallFont.setPixelSize(10);
    smallFont.setBold(true);
    pumpText->setFont(smallFont);
    pumpText->setBrush(QBrush(QColor("#ffffff")));
    pumpText->setPos(pumpCell.x() * t + 8, pumpCell.y() * t + 6);
    pumpText->setZValue(1.1);
    scene->addItem(pumpText);

    drawPump();
}

// pump plate: grey when it is off, bright blue with the seconds left when it runs
void BasinPuzzle::drawPump()
{
    if (pumpLeft > 0.0) {
        pumpItem->setBrush(QBrush(QColor("#3fb0f0")));
        pumpText->setText(QString::number(int(pumpLeft) + 1));
    } else {
        pumpItem->setBrush(QBrush(QColor("#6a7d88")));
        pumpText->setText("");
    }
}

void BasinPuzzle::drawBasin(int i)
{
    waterItems[i]->setVisible(basinFull[i]);
}

bool BasinPuzzle::startPump(Explorer* a)
{
    if (isSolved() || a->gridCell() != pumpCell)
        return false;
    pumpLeft = PumpSeconds;
    drawPump();
    return true;
}

void BasinPuzzle::advance(double seconds)
{
    if (pumpLeft <= 0.0)
        return;
    pumpLeft -= seconds;
    if (pumpLeft < 0.0)
        pumpLeft = 0.0;
    drawPump();
}

bool BasinPuzzle::cannonHit(QPoint cell)
{
    int index = basinCells.indexOf(cell);
    if (index < 0)
        return false;
    if (isSolved())
        return true;

    // no pump, no water: nothing happens, but the players are told why
    if (pumpLeft <= 0.0) {
        emit pumpIsOff();
        return true;
    }
    if (basinFull[index])
        return true;

    // the basin has to carry the next letter of the answer
    bool right = (filled < answer.size()) && (index < basinLetters.size())
                 && (basinLetters[index] == answer[filled]);
    if (right) {
        basinFull[index] = true;
        drawBasin(index);
        filled++;
        emit basinFilled(filled);
        if (filled == answer.size()) {
            pumpLeft = 0.0;
            drawPump();
            markSolved();
        }
    } else {
        // wrong basin: it overflows, all the basins empty and the order starts again
        filled = 0;
        for (int i = 0; i < basinFull.size(); i++) {
            basinFull[i] = false;
            drawBasin(i);
        }
        emit wrongBasin();
    }
    return true;
}

void BasinPuzzle::update(Explorer* a, Explorer* b)
{
    Q_UNUSED(a);
    Q_UNUSED(b);
    // everything happens when Flash or the cannon is used, the pump timer runs in advance()
}

void BasinPuzzle::reset()
{
    solvedFlag = false;
    pumpLeft = 0.0;
    filled = 0;
    for (int i = 0; i < basinFull.size(); i++) {
        basinFull[i] = false;
        drawBasin(i);
    }
    drawPump();
}
