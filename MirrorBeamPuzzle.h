#ifndef MIRRORBEAMPUZZLE_H
#define MIRRORBEAMPUZZLE_H

#include "Puzzle.h"
#include "TileMap.h"
#include <QGraphicsScene>
#include <QGraphicsRectItem>
#include <QGraphicsLineItem>
#include <QGraphicsEllipseItem>
#include <QGraphicsPolygonItem>
#include <QGraphicsSimpleTextItem>
#include <QList>
#include <QPoint>
#include <QString>

// Level 4 puzzle: a light beam and mirrors.
// Trainer 1 stands on the lens (Z in the map) and uses Flash, the beam goes right from the lens
// and bounces off the mirrors (/ and \ in the map).
// Trainer 2 turns a mirror by stepping on the switch tile right under it.
// The mirrors are chained: a switch also turns the next mirror on the chain.
// After the first turn there are 20 seconds, then the mirrors slide back (timeUp()).
// The beam has to hit the crystal (C in the map) that has the right letter.
class MirrorBeamPuzzle : public Puzzle
{
    Q_OBJECT

public:
    MirrorBeamPuzzle(QGraphicsScene* scene, TileMap* map, QString crystalLetters, QString answer, QObject* parent = nullptr);

    void update(Explorer* a, Explorer* b) override;
    void reset() override;

    // trainer 1 used Flash, the beam only fires if he is standing on the lens
    bool fireBeam(Explorer* a);

signals:
    void wrongCrystal();
    void timeUp();

private:
    void drawMirror(int i);
    void resetMirrors();
    void addBeamLine(QPointF from, QPointF to);
    void hideBeam();

    QGraphicsScene* scene;
    TileMap* map;

    QPoint lensCell;

    QList<QPoint> mirrorCells;
    QList<bool> mirrorSlash;      // true = '/', false = '\'
    QList<bool> startSlash;       // how each mirror was at the start (for reset)
    QList<QGraphicsLineItem*> mirrorLines;
    QList<QPoint> switchCells;    // the switch of a mirror is the tile under it

    QList<QPoint> crystalCells;
    QString crystalLetters;       // the letter of each crystal, same order as crystalCells
    QList<QGraphicsPolygonItem*> crystalItems;
    QString answer;               // the letter of the crystal the beam has to hit

    QPoint lastCellB;             // a switch only turns once each time trainer 2 steps on it

    QList<QGraphicsLineItem*> beamLines;
    int beamTicks;                // how many more game ticks the beam stays on screen

    int timerTicks;               // time left after the first mirror turns, 0 = not counting
    QGraphicsSimpleTextItem* timerText;
};

#endif // MIRRORBEAMPUZZLE_H
