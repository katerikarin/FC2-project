#include "PatrolHazard.h"
#include <QPainter>

PatrolHazard::PatrolHazard(TileMap* map, QPoint startCell, int damage)
    : Hazard(startCell.x() * TileMap::TileSize, startCell.y() * TileMap::TileSize,
             TileMap::TileSize, TileMap::TileSize, damage)
{
    this->map = map;
    this->startCell = startCell;
    direction = 1;
    speed = 1.2;
    setZValue(9);   // floats above the floor things but under the explorers
}

void PatrolHazard::move()
{
    int t = TileMap::TileSize;
    double newX = x() + direction * speed;

    // look at the tile in front of it, if it is a wall turn around
    int frontCol;
    if (direction == 1)
        frontCol = int(newX + t - 1) / t;
    else
        frontCol = int(newX) / t;
    int row = int(y()) / t;

    if (!map->isWalkableCell(frontCol, row)) {
        direction = -direction;
        return;
    }
    setX(newX);
    QGraphicsItem::update();   // Hazard has its own update(a, b) so the normal one needs the full name
}

void PatrolHazard::backToStart()
{
    setPos(startCell.x() * TileMap::TileSize, startCell.y() * TileMap::TileSize);
    direction = 1;
}

// a dark round body with one big eye, red for a moment after it hits someone
void PatrolHazard::paint(QPainter* painter, const QStyleOptionGraphicsItem* option, QWidget* widget)
{
    Q_UNUSED(option);
    Q_UNUSED(widget);
    int t = TileMap::TileSize;

    if (waterLook) {
        // blue dome, red eyes and wavy tentacles that sway while it floats
        painter->setRenderHint(QPainter::Antialiasing);
        painter->setPen(QPen(QColor("#1b4b7a"), 2));
        painter->setBrush(flashing() ? QColor("#c0392b") : QColor("#4aa3e8"));
        painter->drawChord(2, 3, t - 4, t - 6, 0, 180 * 16);
        painter->setPen(QPen(QColor("#2f78b8"), 2));
        int sway = (int(x()) / 4) % 2 == 0 ? 1 : -1;
        for (int i = 0; i < 4; i++) {
            int tx = 5 + i * 5;
            painter->drawLine(tx, t / 2 + 1, tx + sway * (i % 2 == 0 ? 2 : -2), t - 3);
        }
        painter->setPen(Qt::NoPen);
        painter->setBrush(QColor("#d8362f"));
        painter->drawEllipse(7, 8, 3, 3);
        painter->drawEllipse(14, 8, 3, 3);
        return;
    }

    if (flashing())
        painter->setBrush(QColor("#c0392b"));
    else
        painter->setBrush(QColor("#2d2a3e"));
    painter->setPen(QPen(QColor("#110f1a"), 2));
    painter->drawEllipse(3, 3, t - 6, t - 6);

    painter->setBrush(Qt::white);
    painter->setPen(Qt::NoPen);
    painter->drawEllipse(7, 7, t - 14, t - 14);

    // the pupil looks the way it is going
    painter->setBrush(QColor("#110f1a"));
    painter->drawEllipse(t / 2 - 2 + direction * 2, t / 2 - 2, 4, 4);
}
