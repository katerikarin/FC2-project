#ifndef LETTERDIALPUZZLE_H
#define LETTERDIALPUZZLE_H

#include "Puzzle.h"
#include <QGraphicsScene>
#include <QGraphicsEllipseItem>
#include <QGraphicsLineItem>
#include <QGraphicsPixmapItem>
#include <QGraphicsSimpleTextItem>
#include <QPixmap>
#include <QList>
#include <QPoint>
#include <QRectF>
#include <QString>

// A lock made of stone dials. Each dial shows one Unown letter and
// stepping onto a dial turns it to the next letter.
// When the dials spell the word, both trainers stand on the two confirm plates at the same time.
// If the word is wrong when they both stand there, wrongWord() is sent and the dials go back to the start.
//
// This is the puzzle that uses the letters from the earlier sigils (G O L D):
//   level 2: one dial, answer "G" (sigil 1)
//   level 3: two dials, answer "GO" (sigils 1 and 2)
//   level 4: three dials, answer "GOL"
//   level 5 treasure: four dials, answer "GOLD"
class LetterDialPuzzle : public Puzzle
{
    Q_OBJECT

public:
    LetterDialPuzzle(QGraphicsScene* scene, QList<QPoint> dialCells, QString answer,
                     QRectF plateA, QRectF plateB, QObject* parent = nullptr);

    void update(Explorer* a, Explorer* b) override;
    void reset() override;

    // the word the dials show right now
    QString currentWord();

    // linked dials: turning a dial also turns the dial on its right,
    // so the players have to work out how many times to step on each one
    void setLinked(bool on);

signals:
    void wrongWord();

private:
    void drawDial(int i);
    void turnDialUnder(Explorer* e, QPoint& lastCell);
    bool standsOn(Explorer* e, QRectF plate);
    void setPlateFrame(QGraphicsPixmapItem* item, int frame);

    QGraphicsScene* scene;
    QString wheel;                    // the letters every dial goes through, in order
    QString answer;

    QList<QPoint> dialCells;
    QList<int> dialIndex;             // which letter of the wheel each dial is showing
    QList<QGraphicsEllipseItem*> dialItems;
    QList<QGraphicsSimpleTextItem*> dialTexts;

    QRectF plateA;
    QRectF plateB;
    QPixmap plateSheet;
    QGraphicsPixmapItem* plateItemA;
    QGraphicsPixmapItem* plateItemB;

    QPoint lastCellA;                 // a dial only turns once each time someone steps on it
    QPoint lastCellB;
    bool bothWereOnPlates;            // so the word is checked once, when the second trainer arrives
    bool linked;
};

#endif // LETTERDIALPUZZLE_H
