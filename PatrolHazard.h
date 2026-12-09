#ifndef PATROLHAZARD_H
#define PATROLHAZARD_H

#include "hazard.h"
#include "TileMap.h"
#include <QPoint>

// Moving hazard for level 4: a wild Unown that floats left and right across a room.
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

protected:
    void paint(QPainter* painter, const QStyleOptionGraphicsItem* option, QWidget* widget) override;

private:
    TileMap* map;
    QPoint startCell;
    int direction;      // 1 = going right, -1 = going left
    double speed;       // pixels every tick
};

#endif // PATROLHAZARD_H
