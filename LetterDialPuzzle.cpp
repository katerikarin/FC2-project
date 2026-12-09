#include "LetterDialPuzzle.h"
#include "TileMap.h"
#include <QBrush>
#include <QPen>
#include <QFont>

LetterDialPuzzle::LetterDialPuzzle(QGraphicsScene* scene, QList<QPoint> dialCells, QString answer,
                                   QRectF plateA, QRectF plateB, QObject* parent)
    : Puzzle(parent)
{
    this->scene = scene;
    this->dialCells = dialCells;
    this->answer = answer;
    this->plateA = plateA;
    this->plateB = plateB;

    // all the letters of GOLD are on the wheel, plus some wrong ones
    wheel = "ADGLOU";
    lastCellA = QPoint(-1, -1);
    lastCellB = QPoint(-1, -1);
    bothWereOnPlates = false;
    linked = false;

    int t = TileMap::TileSize;

    for (int i = 0; i < dialCells.size(); i++) {
        dialIndex.append(0);

        QGraphicsEllipseItem* dial = new QGraphicsEllipseItem(1, 1, t - 2, t - 2);
        dial->setPos(dialCells[i].x() * t, dialCells[i].y() * t);
        dial->setBrush(QBrush(QColor("#8e8e9a")));
        dial->setPen(QPen(QColor("#3b3b46"), 2));
        dial->setZValue(1);
        scene->addItem(dial);
        dialItems.append(dial);

        QGraphicsSimpleTextItem* text = new QGraphicsSimpleTextItem("", dial);
        QFont font;
        font.setBold(true);
        font.setPixelSize(13);
        text->setFont(font);
        text->setBrush(QBrush(QColor("#1e1e24")));
        dialTexts.append(text);
        drawDial(i);
    }

    // the two confirm plates use the same golden plate picture as level 1
    plateSheet.load(":/sprites/final_plate.png");
    plateItemA = new QGraphicsPixmapItem();
    plateItemA->setPos(plateA.topLeft());
    plateItemA->setZValue(1);
    scene->addItem(plateItemA);
    plateItemB = new QGraphicsPixmapItem();
    plateItemB->setPos(plateB.topLeft());
    plateItemB->setZValue(1);
    scene->addItem(plateItemB);
    setPlateFrame(plateItemA, 2);
    setPlateFrame(plateItemB, 2);
}

void LetterDialPuzzle::setPlateFrame(QGraphicsPixmapItem* item, int frame)
{
    if (plateSheet.isNull())
        return;
    item->setPixmap(plateSheet.copy(frame * 48, 0, 48, 48));
}

// writes the letter of dial i in the middle of the dial
void LetterDialPuzzle::drawDial(int i)
{
    int t = TileMap::TileSize;
    dialTexts[i]->setText(QString(wheel[dialIndex[i]]));
    QRectF box = dialTexts[i]->boundingRect();
    dialTexts[i]->setPos(t / 2 - box.width() / 2, t / 2 - box.height() / 2);
}

QString LetterDialPuzzle::currentWord()
{
    QString word = "";
    for (int i = 0; i < dialIndex.size(); i++)
        word = word + wheel[dialIndex[i]];
    return word;
}

// if the explorer just stepped onto a dial, the dial goes to the next letter
void LetterDialPuzzle::turnDialUnder(Explorer* e, QPoint& lastCell)
{
    if (e->isMoving())
        return;
    QPoint cell = e->gridCell();
    if (cell == lastCell)
        return;
    lastCell = cell;

    int i = dialCells.indexOf(cell);
    if (i != -1) {
        // after the last letter it goes back to the first one
        dialIndex[i] = (dialIndex[i] + 1) % wheel.size();
        drawDial(i);

        // a linked dial pulls the next one with it (the last dial has nothing on its right)
        if (linked && i + 1 < dialIndex.size()) {
            dialIndex[i + 1] = (dialIndex[i + 1] + 1) % wheel.size();
            drawDial(i + 1);
        }
    }
}

void LetterDialPuzzle::setLinked(bool on)
{
    linked = on;
    if (!on)
        return;

    // a stone bar between the dials shows that they are joined
    int t = TileMap::TileSize;
    for (int i = 0; i + 1 < dialCells.size(); i++) {
        QGraphicsLineItem* bar = new QGraphicsLineItem(dialCells[i].x() * t + t / 2, dialCells[i].y() * t + t / 2,
                                                       dialCells[i + 1].x() * t + t / 2, dialCells[i + 1].y() * t + t / 2);
        bar->setPen(QPen(QColor("#5b5b68"), 4));
        bar->setZValue(0.8);
        scene->addItem(bar);
    }
}

bool LetterDialPuzzle::standsOn(Explorer* e, QRectF plate)
{
    if (e->isMoving())
        return false;
    int t = TileMap::TileSize;
    QPointF middle(e->gridCell().x() * t + t / 2, e->gridCell().y() * t + t / 2);
    return plate.contains(middle);
}

void LetterDialPuzzle::update(Explorer* a, Explorer* b)
{
    if (isSolved())
        return;

    turnDialUnder(a, lastCellA);
    turnDialUnder(b, lastCellB);

    // one trainer on each plate (it does not matter who is on which)
    bool aOnA = standsOn(a, plateA);
    bool aOnB = standsOn(a, plateB);
    bool bOnA = standsOn(b, plateA);
    bool bOnB = standsOn(b, plateB);
    bool both = (aOnA && bOnB) || (aOnB && bOnA);

    // plates look pressed when somebody is on them
    if (aOnA || bOnA)
        setPlateFrame(plateItemA, 3);
    else
        setPlateFrame(plateItemA, 2);
    if (aOnB || bOnB)
        setPlateFrame(plateItemB, 3);
    else
        setPlateFrame(plateItemB, 2);

    // check the word only at the moment the second trainer steps on
    if (both && !bothWereOnPlates) {
        if (currentWord() == answer) {
            for (int i = 0; i < dialItems.size(); i++)
                dialItems[i]->setBrush(QBrush(QColor("#7bed9f")));
            markSolved();
        } else {
            for (int i = 0; i < dialIndex.size(); i++) {
                dialIndex[i] = 0;
                drawDial(i);
            }
            emit wrongWord();
        }
    }
    bothWereOnPlates = both;
}

void LetterDialPuzzle::reset()
{
    solvedFlag = false;
    lastCellA = QPoint(-1, -1);
    lastCellB = QPoint(-1, -1);
    bothWereOnPlates = false;
    for (int i = 0; i < dialIndex.size(); i++) {
        dialIndex[i] = 0;
        dialItems[i]->setBrush(QBrush(QColor("#8e8e9a")));
        drawDial(i);
    }
    setPlateFrame(plateItemA, 2);
    setPlateFrame(plateItemB, 2);
}
