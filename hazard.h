#ifndef HAZARD_H
#define HAZARD_H

#include <QGraphicsRectItem>
#include <QElapsedTimer>
#include <QColor>
#include <QList>
#include <QPointF>
#include "Explorer.h"

// Base class for every damage source (task C3). Hazards are used polymorphically:
// Level only holds Hazard* and calls tick(), update() and reset() through them,
// so a new hazard type only has to override what it needs.
//   tick(dt)  - per-tick motion/animation hook (default: nothing, i.e. stationary)
//   update(a, b) - damage check, called after tick() every tick
//   reset()      - back to the start state on a level restart
//   touches()    - hit test (default: forgiving rectangle overlap)
// Damage is applied in steps, not every frame: each hazard keeps a per-explorer
// cooldown (L1-08). Explorer::takeDamage has its own protection window too

class Hazard : public QGraphicsRectItem
{
public:
    Hazard(int x, int y, int w, int h, int damage);
    virtual ~Hazard() = default;

    // Time step for hazards that move or animate. Stationary hazards ignore it.
    virtual void tick(double elapsedSeconds);
    virtual void update(Explorer* a, Explorer* b);
    virtual void reset();

    int getDamage() const;

protected:
    // subclasses draw their own look; flashing() is true right after a hit
    bool flashing() const;
    // overridable so a hazard can use a different hit shape than its bounding rect
    virtual bool touches(Explorer* explorer) const;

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

// A hazard that patrols between waypoints (wild creatures, water currents, guardians).
// Waypoints are top-left scene positions; the hazard starts on the first one and walks
// to each in turn at a constant speed. It does not path-find, so the level author
// chooses waypoints along a clear corridor.
class MovingHazard : public Hazard
{
public:
    enum PathMode { PingPong, Loop };   // PingPong: A-B-C-B-A...   Loop: A-B-C-A-B-C...

    MovingHazard(const QList<QPointF>& waypoints, int w, int h, int damage,
                 double speedPxPerSec = 60.0, PathMode mode = PingPong);

    void tick(double elapsedSeconds) override;
    void reset() override;

    // optional stop at every waypoint before turning around (default: none)
    void setPauseAtWaypoints(double seconds);

    // unit vector of the current direction of travel (for drawing a facing)
    QPointF heading() const;

protected:
    void paint(QPainter* painter, const QStyleOptionGraphicsItem* option, QWidget* widget) override;

private:
    void chooseNextTarget();

    QList<QPointF> waypoints;
    double speed;
    PathMode mode;
    int targetIndex = 1;
    int direction = 1;          // +1 / -1, only used by PingPong
    double pauseSeconds = 0.0;
    double pauseLeft = 0.0;
    QPointF headingVec = QPointF(1, 0);
};

// A patrolling wild creature (Levels 2-5). Vector-drawn, with eyes that look where it walks.
class PatrolCreature : public MovingHazard
{
public:
    PatrolCreature(const QList<QPointF>& waypoints, int damage = 10, double speedPxPerSec = 60.0,
                   int tileSize = 24, PathMode mode = PingPong);

protected:
    void paint(QPainter* painter, const QStyleOptionGraphicsItem* option, QWidget* widget) override;
};

#endif // HAZARD_H