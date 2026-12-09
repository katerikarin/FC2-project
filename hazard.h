#ifndef HAZARD_H
#define HAZARD_H

#include <QGraphicsRectItem>
#include <QElapsedTimer>
#include <QColor>
#include "Explorer.h"

// Base class for every stationary damage source (task C3).
// Level calls update(a, b) every tick and reset() on a level restart.
// Damage is applied in steps, not every frame: each hazard keeps a per-explorer
// cooldown (L1-08). Explorer::takeDamage has its own protection window too

class Hazard : public QGraphicsRectItem
{
public:
    Hazard(int x, int y, int w, int h, int damage);
    virtual ~Hazard() = default;

    // virtual so a subclass can change when and how it hurts (moving or timed hazards)
    virtual void update(Explorer* a, Explorer* b);
    virtual void reset();

    int getDamage() const;

protected:
    // subclasses draw their own look; flashing() is true right after a hit
    bool flashing() const;

    // hooks for subclasses: isActive() false means the hazard cannot hurt right now
    // (a tide that is calm), onHurt() runs after damage was dealt (e.g. sweep the trainer away)
    virtual bool isActive() const;
    virtual void onHurt(Explorer* explorer);

    bool touches(Explorer* explorer) const;

private:
    void tryHurt(Explorer* explorer, QElapsedTimer& cooldown);

    int damage;
    QElapsedTimer cooldownA;     // last time this hazard hurt explorer A
    QElapsedTimer cooldownB;     // last time this hazard hurt explorer B
    QElapsedTimer flashTimer;    // visual feedback on the hazard itself
};

// Metal spikes on the floor.
class SpikeHazard : public Hazard
{
public:
    SpikeHazard(int x, int y, int w, int h, int damage = 10);
protected:
    void paint(QPainter* painter, const QStyleOptionGraphicsItem* option, QWidget* widget) override;
};

// Green poison pool. Weaker than spikes, so it reads as a different hazard type.
class PoisonPool : public Hazard
{
public:
    PoisonPool(int x, int y, int w, int h, int damage = 5);
protected:
    void paint(QPainter* painter, const QStyleOptionGraphicsItem* option, QWidget* widget) override;
};

// V2 24x24 sprite-backed spike trap (:/sprites/spikes.png: 72x24, 3 frames)
class TileSpikeHazard : public Hazard
{
public:
    TileSpikeHazard(int x, int y, int tileSize = 24, int damage = 10);
    void triggerBurst();

protected:
    void paint(QPainter* painter, const QStyleOptionGraphicsItem* option, QWidget* widget) override;

private:
    QPixmap sheet;
    QElapsedTimer burstTimer;
};

// V2 24x24 sprite-backed poison spill (:/sprites/poison_spill.png: 96x24, 2 variants x 2 frames)
class TilePoisonHazard : public Hazard
{
public:
    TilePoisonHazard(int x, int y, int variant = 0, int tileSize = 24, int damage = 5);

protected:
    void paint(QPainter* painter, const QStyleOptionGraphicsItem* option, QWidget* widget) override;

private:
    QPixmap sheet;
    int variantIndex;
    QElapsedTimer animTimer;
};

#endif // HAZARD_H
