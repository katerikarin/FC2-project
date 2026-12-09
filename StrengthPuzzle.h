#ifndef STRENGTHPUZZLE_H
#define STRENGTHPUZZLE_H

#include "Puzzle.h"
#include "TileMap.h"
#include <QGraphicsScene>
#include <QGraphicsPixmapItem>
#include <QPixmap>
#include <QList>
#include <QPoint>

// Level 4 ending, only Trainer 2 can do it.
// When the dials are solved a Poke Ball (T in the map) appears. Trainer 2 picks it up
// and gets Machop. Then Trainer 2 faces a boulder (O) and presses Enter to push it one
// tile with Strength. A boulder pushed into a hole (H) fills it, and when every hole is
// filled the way to the Master Ball is open. Stepping on the red rune (r) puts the
// boulders back if one gets stuck.
class StrengthPuzzle : public Puzzle
{
    Q_OBJECT

public:
    StrengthPuzzle(QGraphicsScene* scene, TileMap* map, QObject* parent = nullptr);

    void update(Explorer* a, Explorer* b) override;
    void reset() override;

    // Enter with Trainer 2. Returns true if a boulder moved
    bool push(Explorer* b, Explorer* a);

    // boulders and open holes cant be walked on
    bool blocks(int col, int row) const;

    bool hasMachop() const { return machop; }

public slots:
    void showPokeBall();

signals:
    void gotMachop();
    void bouldersReset();

private:
    void putBoulders();

    TileMap* map;
    QPixmap holeSheet;

    QList<QPoint> startCells;               // where the boulders start
    QList<QPoint> boulderCells;             // where they are now, (-1, -1) = fell in a hole
    QList<QGraphicsPixmapItem*> boulderItems;

    QList<QPoint> holeCells;
    QList<bool> filled;
    QList<QGraphicsPixmapItem*> holeItems;

    QPoint ballCell;
    QGraphicsPixmapItem* ballItem;
    bool machop;

    QPoint runeCell;
    QPoint lastCellB;
};

#endif // STRENGTHPUZZLE_H
