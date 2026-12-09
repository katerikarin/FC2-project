#include "TitleScreen.h"
#include "mainwindow.h"
#include <QFile>
#include <QRandomGenerator>
#include <cmath>

namespace {
QList<int> findAvailableLevels() {
    QList<int> found;
    for (int i = 1; i <= Config::TotalLevels; ++i) {
        if (QFile::exists(QStringLiteral(":/maps/level%1.txt").arg(i))) {
            found.append(i);
        }
    }
    if (found.isEmpty())
        found.append(1);
    return found;
}
} // namespace

TitleScreen::TitleScreen(QGraphicsScene* scene,
                         QGraphicsView* view,
                         Level* level,
                         QWidget* parent)
    : QWidget(parent)
    , m_scene(scene)
    , m_view(view)
    , m_level(level)
{
    hide();

    m_logoPix        = QPixmap(QStringLiteral(":/sprites/title_logo.png"));
    m_promptWhitePix = QPixmap(QStringLiteral(":/sprites/click_to_start_white.png"));
    m_promptBlackPix = QPixmap(QStringLiteral(":/sprites/click_to_start_black.png"));

    m_fadeOverlay = new QWidget(this);
    m_fadeOverlay->setStyleSheet(QStringLiteral("background-color: #000000;"));
    m_fadeOverlay->setAttribute(Qt::WA_TransparentForMouseEvents);

    m_fadeEffect = new QGraphicsOpacityEffect(m_fadeOverlay);
    m_fadeEffect->setOpacity(0.0);
    m_fadeOverlay->setGraphicsEffect(m_fadeEffect);
    m_fadeOverlay->hide();

    m_fadeAnim = new QVariantAnimation(this);
    m_fadeAnim->setDuration(550);
    connect(m_fadeAnim, &QVariantAnimation::valueChanged, this, [this](const QVariant& val) {
        m_fadeEffect->setOpacity(val.toReal());
    });

    m_logoLabel = new QLabel(this);
    m_logoLabel->setAlignment(Qt::AlignCenter);
    m_logoLabel->setAttribute(Qt::WA_TransparentForMouseEvents);
    m_logoLabel->setStyleSheet(QStringLiteral("background: transparent;"));

    m_promptLabel = new QLabel(this);
    m_promptLabel->setAlignment(Qt::AlignCenter);
    m_promptLabel->setAttribute(Qt::WA_TransparentForMouseEvents);
    m_promptLabel->setStyleSheet(QStringLiteral("background: transparent;"));
}

void TitleScreen::updateSpriteScaling()
{
    if (m_logoPix.isNull() || m_promptWhitePix.isNull() || m_promptBlackPix.isNull())
        return;

    const int pixelMult = qMax(1, width() / 560);

    const QPixmap scaledLogo = m_logoPix.scaled(
        m_logoPix.size() * pixelMult,
        Qt::KeepAspectRatio,
        Qt::FastTransformation
        );
    m_logoLabel->setPixmap(scaledLogo);
    m_logoLabel->resize(scaledLogo.size());

    const QPixmap& activePrompt = m_promptIsWhite ? m_promptWhitePix : m_promptBlackPix;
    const QPixmap scaledPrompt = activePrompt.scaled(
        activePrompt.size() * pixelMult,
        Qt::KeepAspectRatio,
        Qt::FastTransformation
        );
    m_promptLabel->setPixmap(scaledPrompt);
    m_promptLabel->resize(scaledPrompt.size());

    m_baseLogoX = (width() - m_logoLabel->width()) / 2;
    m_baseLogoY = static_cast<int>(height() * 0.16);
    m_logoLabel->move(m_baseLogoX, m_baseLogoY);

    const int promptX = (width() - m_promptLabel->width()) / 2;
    const int promptY = static_cast<int>(height() * 0.76);
    m_promptLabel->move(promptX, promptY);
}

void TitleScreen::syncLayout(const QRect& viewportRect)
{
    setGeometry(viewportRect);
    m_fadeOverlay->setGeometry(rect());
    updateSpriteScaling();

    m_fadeOverlay->raise();
    m_logoLabel->raise();
    m_promptLabel->raise();
}

void TitleScreen::startShowcase()
{
    setOverlayVisible(true);
    m_active = true;
    m_transitioning = false;
    m_firstLoad = true;
    m_flashAccum = 0.0;
    m_promptIsWhite = true;
    m_animTime = 0.0;
    m_shakeAccum = 0.0;

    m_fadeAnim->stop();
    m_fadeEffect->setOpacity(0.0);
    m_fadeOverlay->hide();

    loadShowcaseLevel(1);
    updateSpriteScaling();
    show();
    raise();
}

void TitleScreen::stopShowcase()
{
    m_active = false;
    m_transitioning = false;
    m_fadeAnim->stop();
    m_fadeOverlay->hide();
    hide();
}

void TitleScreen::loadShowcaseLevel(int levelNumber)
{
    if (!m_level || !m_scene || !m_view)
        return;

    m_currentShowcaseLevel = levelNumber;
    m_level->loadLevel(levelNumber);
    if (!m_firstLoad) {
        m_level->randomizeDemoConfig();
    }
    m_firstLoad = false;

    m_scene->setSceneRect(0, 0, m_level->mapPixelWidth(), m_level->mapPixelHeight());
    m_view->setSceneRect(m_scene->sceneRect());

    const double halfW = (Config::LogicalViewW / ShowcaseZoom) / 2.0;
    const double halfH = (Config::LogicalViewH / ShowcaseZoom) / 2.0;

    const double startX = qBound(halfW, m_scene->width() * 0.4, qMax(halfW, m_scene->width() - halfW));
    const double startY = qMax(halfH, m_scene->height() - halfH);
    m_camPos = QPointF(startX, startY);

    auto* rng = QRandomGenerator::global();
    const double dirX = (rng->bounded(2) == 0) ? -1.0 : 1.0;
    const double speedX = 5.0 + rng->bounded(5);
    m_camVel = QPointF(dirX * speedX, -14.0);
    m_elapsed = 0.0;

    m_view->centerOn(m_camPos);
}

void TitleScreen::triggerFadeToNextLevel()
{
    const QList<int> levels = findAvailableLevels();
    if (levels.size() <= 1 || m_transitioning || !m_active)
        return;

    int nextLvl = m_currentShowcaseLevel;
    while (nextLvl == m_currentShowcaseLevel) {
        nextLvl = levels[QRandomGenerator::global()->bounded(levels.size())];
    }

    m_transitioning = true;
    m_fadeOverlay->show();
    m_fadeOverlay->raise();
    m_logoLabel->raise();
    m_promptLabel->raise();

    disconnect(m_fadeAnim, &QVariantAnimation::finished, nullptr, nullptr);
    m_fadeAnim->setStartValue(0.0);
    m_fadeAnim->setEndValue(1.0);

    connect(m_fadeAnim, &QVariantAnimation::finished, this, [this, nextLvl]() {
        if (!m_active)
            return;

        loadShowcaseLevel(nextLvl);

        disconnect(m_fadeAnim, &QVariantAnimation::finished, nullptr, nullptr);
        m_fadeAnim->setStartValue(1.0);
        m_fadeAnim->setEndValue(0.0);
        connect(m_fadeAnim, &QVariantAnimation::finished, this, [this]() {
            m_fadeOverlay->hide();
            m_transitioning = false;
        });
        m_fadeAnim->start();
    });

    m_fadeAnim->start();
}

void TitleScreen::update(double dt)
{
    if (!m_active || !m_view || !m_scene)
        return;

    m_elapsed += dt;
    m_animTime += dt;

    // 1. Rhythmic title hover and shake animation
    // Smooth floating up/down (amplitude 3.5px, frequency ~2.5 rad/s)
    double hoverY = std::sin(m_animTime * 2.5) * 3.5;

    // Subtle ancient ruins vibration/shake (quick periodic pulse every 0.1s)
    m_shakeAccum += dt;
    double shakeX = 0.0;
    if (std::fmod(m_animTime, 1.8) < 0.35) {
        // Shakes slightly at the peak/trough of the hover cycle
        shakeX = (int(m_animTime * 28.0) % 2 == 0 ? 1.0 : -1.0) * (width() > 560 ? 1.5 : 1.0);
    }

    m_logoLabel->move(m_baseLogoX + static_cast<int>(shakeX),
                      m_baseLogoY + static_cast<int>(hoverY));

    // 2. Flash "CLICK ANYWHERE TO START" prompt every 0.45s
    m_flashAccum += dt;
    if (m_flashAccum >= 0.45) {
        m_flashAccum = 0.0;
        m_promptIsWhite = !m_promptIsWhite;
        updateSpriteScaling();
    }

    // 3. Pan zoomed-in camera across map
    const double halfW = (Config::LogicalViewW / ShowcaseZoom) / 2.0;
    const double halfH = (Config::LogicalViewH / ShowcaseZoom) / 2.0;
    const double minX = halfW;
    const double maxX = qMax(halfW, m_scene->width() - halfW);
    const double minY = halfH;
    const double maxY = qMax(halfH, m_scene->height() - halfH);

    m_camPos += m_camVel * dt;

    if (m_camPos.x() <= minX) {
        m_camPos.setX(minX);
        m_camVel.setX(qAbs(m_camVel.x()));
    } else if (m_camPos.x() >= maxX) {
        m_camPos.setX(maxX);
        m_camVel.setX(-qAbs(m_camVel.x()));
    }

    if (findAvailableLevels().size() <= 1) {
        if (m_camPos.y() <= minY) {
            m_camPos.setY(minY);
            m_camVel.setY(qAbs(m_camVel.y()));
        } else if (m_camPos.y() >= maxY) {
            m_camPos.setY(maxY);
            m_camVel.setY(-qAbs(m_camVel.y()));
        }
        m_view->centerOn(m_camPos);
    } else {
        m_camPos.setY(qBound(minY, m_camPos.y(), maxY));
        m_view->centerOn(m_camPos);

        if (!m_transitioning && (m_elapsed >= 14.0 || m_camPos.y() <= minY + 2.0)) {
            triggerFadeToNextLevel();
        }
    }
}

void TitleScreen::mousePressEvent(QMouseEvent* event)
{
    if (m_active && event->button() == Qt::LeftButton) {
        event->accept();
        emit startRequested();
        return;
    }
    QWidget::mousePressEvent(event);
}

void TitleScreen::setOverlayVisible(bool visible)
{
    if (m_logoLabel)   m_logoLabel->setVisible(visible);
    if (m_promptLabel) m_promptLabel->setVisible(visible);
}