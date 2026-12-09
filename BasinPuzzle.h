#ifndef BASINPUZZLE_H
#define BASINPUZZLE_H

#include "Puzzle.h"
#include "TileMap.h"
#include <QGraphicsScene>
#include <QGraphicsRectItem>
#include <QGraphicsEllipseItem>
#include <QGraphicsSimpleTextItem>
#include <QList>
#include <QPoint>
#include <QString>

// Level 3 puzzle: the pump hall. It needs both trainers and an earlier clue.
// Four stone basins (C in the map) are carved with Unown letters. They have to be filled in the
// order of the letters on the sigils the players already carry (sigil 1, then sigil 2).
//   Trainer 1 stands on the pump plate (Z) and uses Flash: the pump runs for 7 seconds.
//   Trainer 2 shoots Water Cannon at the basins while the pump runs. Without the pump the water is lost.
// A wrong basin empties all of them and sends wrongBasin() so Level can punish the mistake.
class BasinPuzzle : public Puzzle
{
    Q_OBJECT

public:
    // basinLetters: the letter of every basin in the order they appear in the map (left to right, top to bottom)
    // answer: the letters to fill, in order
    BasinPuzzle(QGraphicsScene* scene, TileMap* map, QString basinLetters, QString answer, QObject* parent = nullptr);

    void update(Explorer* a, Explorer* b) override;
    void reset() override;

    // Level calls this every tick with the seconds that passed (the pump timer)
    void advance(double seconds);

    // trainer 1 used Flash, it only works on the pump plate
    bool startPump(Explorer* a);

    // the water cannon reached this cell. Returns true when the cell is a basin (the shot ends there)
    bool cannonHit(QPoint cell);

    bool pumpRunning() const { return pumpLeft > 0.0; }
    int filledCount() const { return filled; }

signals:
    void wrongBasin();
    void pumpIsOff();       // a basin was shot while the pump was not running
    void basinFilled(int count);

private:
    void drawBasin(int i);
    void drawPump();

    QList<QPoint> basinCells;
    QString basinLetters;
    QString answer;
    QList<bool> basinFull;
    QList<QGraphicsRectItem*> basinItems;
    QList<QGraphicsRectItem*> waterItems;
    QList<QGraphicsSimpleTextItem*> letterItems;

    QPoint pumpCell;
    QGraphicsEllipseItem* pumpItem;
    QGraphicsSimpleTextItem* pumpText;

    double pumpLeft;
    int filled;             // how many of the answer letters are already filled, in order
};

#endif // BASINPUZZLE_H
