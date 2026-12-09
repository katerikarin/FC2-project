#ifndef DARKPATHPUZZLE_H
#define DARKPATHPUZZLE_H

#include "Puzzle.h"
#include "TileMap.h"
#include <QGraphicsScene>
#include <QGraphicsRectItem>
#include <QGraphicsEllipseItem>
#include <QList>
#include <QPoint>

// Level 4 puzzle: a dark corridor.
// The floor is too dark to see where it is safe. Trainer 1 stands on the lantern (Q in the map)
// and uses Flash, then the safe stones (j) glow for 2 seconds. Every other dark tile (x) drops
// whoever steps on it: 15 damage and back to the bottom of the corridor.
// It is solved when both trainers made it to the row above the dark part.
class DarkPathPuzzle : public Puzzle
{
    Q_OBJECT

public:
    DarkPathPuzzle(QGraphicsScene* scene, TileMap* map, QObject* parent = nullptr);

    void update(Explorer* a, Explorer* b) override;
    void reset() override;

    // trainer 1 used Flash, it only works on the lantern
    bool lightPath(Explorer* a);

private:
    void checkStep(Explorer* e, QPoint& lastCell);
    void showGlow(bool on);

    QList<QPoint> safeCells;
    QList<QPoint> darkCells;
    QList<QGraphicsRectItem*> shadows;      // one black square on every dark tile
    QList<QGraphicsEllipseItem*> glows;     // the light on the safe stones
    QPoint lanternCell;
    QPoint backCell;        // where you land after falling
    int topRow;             // the first row above the dark part

    QPoint lastCellA;
    QPoint lastCellB;
    int glowTicks;
};

#endif // DARKPATHPUZZLE_H
