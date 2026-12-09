#ifndef SIGIL_H
#define SIGIL_H

#include <QObject>
#include <QGraphicsScene>
#include <QGraphicsRectItem>
#include <QGraphicsPixmapItem>
#include <QGraphicsEllipseItem>
#include <QPixmap>
#include <QElapsedTimer>
#include "Explorer.h"

// The clue item. It stays hidden until appear() is called,
// then the first explorer to touch it collects it.
class Sigil : public QObject
{
    Q_OBJECT

public:
    Sigil(QGraphicsScene* scene, int clueId, int x, int y, QObject* parent = nullptr);

    void update(Explorer* a, Explorer* b);
    void reset();

    // every sigil shows one Unown letter (sigil 1 = G, 2 = O, 3 = L, 4 = D)
    // the four letters spell the word that opens the treasure in level 5
    static QString letterFor(int clueId);

    // level 4 shows a master ball instead of the sigil picture (4 frames, 96x24)
    void setSprite(const QString& path);

public slots:
    void appear();

signals:
    void collected(int clueId);

private:
    void updateAnimation();

    QGraphicsRectItem* item = nullptr;
    QGraphicsPixmapItem* spriteItem = nullptr;
    QGraphicsEllipseItem* coin = nullptr;
    QPixmap sheet;
    QElapsedTimer animTimer;
    int clueId;
    bool taken;
};

#endif // SIGIL_H