#ifndef FORESTSPRINGPUZZLE_H
#define FORESTSPRINGPUZZLE_H

#include "Puzzle.h"
#include <QGraphicsScene>
#include <QGraphicsRectItem>
#include <QPoint>

// Trainer 1 lights a forest seal; Trainer 2 waters the root while it is lit.
class ForestSpringPuzzle : public Puzzle
{
public:
    ForestSpringPuzzle(QGraphicsScene* scene, QPoint sealCell, QPoint rootCell,
                       QObject* parent = nullptr);
    void update(Explorer* a, Explorer* b) override;
    void reset() override;
    void useFlash(Explorer* a);
    void useWater(Explorer* a, Explorer* b, QPoint hitCell);

private:
    bool onSeal(Explorer* a) const;
    QPoint sealCell;
    QPoint rootCell;
    bool lit;
    QGraphicsRectItem* sealItem;
    QGraphicsRectItem* rootItem;
    void refresh(bool mistake = false);
};

#endif
