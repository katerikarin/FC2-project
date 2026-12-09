#ifndef TITLESCREEN_H
#define TITLESCREEN_H

#include <QWidget>
#include <QGraphicsScene>
#include <QGraphicsView>
#include <QGraphicsOpacityEffect>
#include <QVariantAnimation>
#include <QLabel>
#include <QPixmap>
#include <QPointF>
#include <QMouseEvent>
#include "Level.h"

class TitleScreen : public QWidget
{
    Q_OBJECT

public:
    static constexpr double ShowcaseZoom = 1.4;

    explicit TitleScreen(QGraphicsScene* scene,
                         QGraphicsView* view,
                         Level* level,
                         QWidget* parent = nullptr);

    void startShowcase();
    void stopShowcase();
    void update(double dt);
    void syncLayout(const QRect& viewportRect);
    void setOverlayVisible(bool visible);

signals:
    void startRequested();

protected:
    void mousePressEvent(QMouseEvent* event) override;

private:
    void loadShowcaseLevel(int levelNumber);
    void triggerFadeToNextLevel();
    void updateSpriteScaling();

    QGraphicsScene* m_scene = nullptr;
    QGraphicsView*  m_view  = nullptr;
    Level*          m_level = nullptr;

    QWidget*                m_fadeOverlay = nullptr;
    QGraphicsOpacityEffect* m_fadeEffect  = nullptr;
    QVariantAnimation*      m_fadeAnim    = nullptr;

    QLabel*  m_logoLabel   = nullptr;
    QLabel*  m_promptLabel = nullptr;
    QPixmap  m_logoPix;
    QPixmap  m_promptWhitePix;
    QPixmap  m_promptBlackPix;

    bool    m_active               = false;
    bool    m_transitioning        = false;
    bool    m_firstLoad            = true;
    int     m_currentShowcaseLevel = 1;
    double  m_elapsed              = 0.0;
    double  m_flashAccum           = 0.0;
    bool    m_promptIsWhite        = true;
    QPointF m_camPos;
    QPointF m_camVel               = QPointF(6.0, -14.0);

    // Animation variables for logo hover & shake
    double  m_animTime             = 0.0;
    double  m_shakeAccum           = 0.0;
    int     m_baseLogoX            = 0;
    int     m_baseLogoY            = 0;
};

#endif // TITLESCREEN_H