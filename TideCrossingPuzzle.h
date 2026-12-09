#ifndef TIDECROSSINGPUZZLE_H
#define TIDECROSSINGPUZZLE_H

#include "Puzzle.h"
#include "TideHazard.h"
#include "TileMap.h"
#include <QGraphicsScene>
#include <QGraphicsEllipseItem>
#include <QPoint>

// Level 3 puzzle: the tidal channel.
// A wide band of water (T in the map) floods every few seconds and sweeps trainers back.
// Trainer 1 stands on the moon stone (Q) and uses Flash, which holds the tide back for 6 seconds.
// That is enough time for both trainers to cross, but only if they are ready together.
// It is solved when both trainers stand on the north bank, then the tide settles.
class TideCrossingPuzzle : public Puzzle
{
    Q_OBJECT

public:
    TideCrossingPuzzle(QGraphicsScene* scene, TileMap* map, TideHazard* tide, QObject* parent = nullptr);

    void update(Explorer* a, Explorer* b) override;
    void reset() override;

    // trainer 1 used Flash, it only works on the moon stone
    bool calmTide(Explorer* a);

private:
    TideHazard* tide;
    QPoint moonCell;
    int northRow;        // the row above the water, both trainers have to reach it
    QGraphicsEllipseItem* moonItem;
    QGraphicsEllipseItem* moonCut;
};

#endif // TIDECROSSINGPUZZLE_H
