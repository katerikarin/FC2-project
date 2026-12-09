#ifndef TIDEHAZARD_H
#define TIDEHAZARD_H

#include "hazard.h"
#include <QRectF>

// Level 3 hazard: a band of flooded floor where the tide comes in and goes out.
// The cycle is calm -> warning (the water ripples, still safe) -> flood.
// Only the flood hurts: 10 damage and the trainer is swept back to the south bank.
// Flash can hold the tide back for a few seconds (calm()), and a mistake in the
// basin hall makes it flood at once (surge()).
// It overrides the hooks of Hazard (isActive and onHurt) so Level can treat it like any other hazard.
class TideHazard : public Hazard
{
public:
    enum Phase { Calm, Warning, Flood };

    // band is the flooded area in scene pixels, landingRow is the row of tiles where swept trainers land
    TideHazard(const QRectF& band, int landingRow, int damage = 10);

    // Level calls this every tick with the seconds that passed
    void advance(double seconds);
    void reset() override;

    // Flash: the tide stays calm for this many seconds
    void calm(double seconds);
    // the tide floods right now for a short time
    void surge();

    Phase phase() const;
    bool isCalmedByFlash() const { return calmLeft > 0.0; }

protected:
    bool isActive() const override;
    void onHurt(Explorer* explorer) override;
    void paint(QPainter* painter, const QStyleOptionGraphicsItem* option, QWidget* widget) override;

private:
    int landingRow;
    double cycleTime;     // seconds since the cycle started
    double calmLeft;      // seconds of Flash calm that are left
    double surgeLeft;     // seconds of forced flood that are left
    double animTime;      // only used to move the ripples
};

#endif // TIDEHAZARD_H
