#include "TideHazard.h"
#include "TileMap.h"
#include <QPainter>
#include <cmath>

// the tide repeats: calm, then a warning, then the flood
const double CalmSeconds = 1.0;
const double WarningSeconds = 0.8;
const double FloodSeconds = 2.2;
const double CycleSeconds = CalmSeconds + WarningSeconds + FloodSeconds;
const double SurgeSeconds = 2.0;

TideHazard::TideHazard(const QRectF& band, int landingRow, int damage)
    : Hazard(int(band.x()), int(band.y()), int(band.width()), int(band.height()), damage)
{
    this->landingRow = landingRow;
    cycleTime = 0.0;
    calmLeft = 0.0;
    surgeLeft = 0.0;
    animTime = 0.0;
    setZValue(3);
}

void TideHazard::advance(double seconds)
{
    // a long pause must not skip the whole warning
    if (seconds > 0.1)
        seconds = 0.1;

    animTime += seconds;
    if (surgeLeft > 0.0) {
        surgeLeft -= seconds;
    } else if (calmLeft > 0.0) {
        calmLeft -= seconds;
        if (calmLeft <= 0.0) {
            calmLeft = 0.0;
            cycleTime = 0.0;    // after the Flash calm the cycle starts again from calm
        }
    } else {
        cycleTime += seconds;
        if (cycleTime >= CycleSeconds)
            cycleTime -= CycleSeconds;
    }
    QGraphicsItem::update();
}

void TideHazard::reset()
{
    Hazard::reset();
    cycleTime = 0.0;
    calmLeft = 0.0;
    surgeLeft = 0.0;
}

void TideHazard::calm(double seconds)
{
    surgeLeft = 0.0;
    calmLeft = seconds;
}

void TideHazard::surge()
{
    calmLeft = 0.0;
    surgeLeft = SurgeSeconds;
}

TideHazard::Phase TideHazard::phase() const
{
    if (surgeLeft > 0.0)
        return Flood;
    if (calmLeft > 0.0)
        return Calm;
    if (cycleTime < CalmSeconds)
        return Calm;
    if (cycleTime < CalmSeconds + WarningSeconds)
        return Warning;
    return Flood;
}

bool TideHazard::isActive() const
{
    return phase() == Flood;
}

// the flood sweeps the trainer back to the south bank (the cell under the band)
void TideHazard::onHurt(Explorer* explorer)
{
    explorer->placeAt(explorer->gridCell().x(), landingRow);
}

void TideHazard::paint(QPainter* painter, const QStyleOptionGraphicsItem* option, QWidget* widget)
{
    Q_UNUSED(option);
    Q_UNUSED(widget);
    QRectF r = rect();
    Phase p = phase();

    // the colour tells the players what the water will do next
    if (p == Calm)
        painter->fillRect(r, isCalmedByFlash() ? QColor(150, 215, 235, 120) : QColor(90, 170, 215, 110));
    else if (p == Warning)
        painter->fillRect(r, QColor(60, 130, 200, 160));
    else
        painter->fillRect(r, flashing() ? QColor(190, 70, 60, 220) : QColor(20, 70, 160, 215));

    // moving ripple lines, faster and closer together while the tide is coming
    double speed = (p == Calm) ? 6.0 : 18.0;
    int gap = (p == Calm) ? 12 : 8;
    painter->setPen(QPen(QColor(235, 248, 255, p == Calm ? 110 : 190), 1));
    for (int row = 0; row * gap < r.height(); row++) {
        double y = row * gap + 3;
        double shift = std::fmod(animTime * speed + row * 5, 12.0);
        for (double x = -12 + shift; x < r.width(); x += 12)
            painter->drawLine(QPointF(x, y), QPointF(x + 6, y));
    }

    // white foam on the edges while it floods
    if (p == Flood) {
        painter->setPen(QPen(QColor(255, 255, 255, 230), 2));
        painter->drawLine(QPointF(0, 1), QPointF(r.width(), 1));
        painter->drawLine(QPointF(0, r.height() - 1), QPointF(r.width(), r.height() - 1));
    }
}
