#ifndef PATROLHAZARD_H
#define PATROLHAZARD_H

#include "hazard.h"
#include "TileMap.h"
#include <QPoint>

// Moving hazard for levels 2-5: a wild Unown (or a water Pokemon in level 3) that floats left and right across a room.
// It turns around when the next tile is a wall. Touching it hurts like the other hazards
// (the damage and the cooldown come from Hazard).
// P in the map is where it starts.
class PatrolHazard : public Hazard
{
public:
    PatrolHazard(TileMap* map, QPoint startCell, int damage = 15);

    // Level calls this every tick before the hazards check the explorers
    void move();
    void backToStart();

    // level 3: draw it as a wild water Pokemon (blue dome with tentacles) instead of the dark Unown
    void setWaterLook(bool on) { waterLook = on; }

protected:
    void paint(QPainter* painter, const QStyleOptionGraphicsItem* option, QWidget* widget) override;

private:
    TileMap* map;
    QPoint startCell;
    int direction;      // 1 = going right, -1 = going left
    double speed;       // pixels every tick
    bool waterLook = false;
};

#endif // PATROLHAZARD_H
