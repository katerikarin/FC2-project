#include "HUDWidget.h"
#include "Sigil.h"
#include <QPainter>
#include <QFont>
#include <QMouseEvent>

namespace {
constexpr ClueMetadata kClueCatalog[HUDWidget::SigilCount] = {
    {1, "G", "Sigil G: Mossy Stone",    "Recovered from the Inner Sanctum of Chamber 1."},
    {2, "O", "Sigil O: Shifting Rune", "Recovered from the Shifting Pillars of Chamber 2."},
    {3, "L", "Sigil L: Venom Fang",    "Recovered from the Venom Catacombs of Chamber 3."},
    {4, "D", "Sigil D: Master Ball",   "Won with Machop's Strength in the Boulder Room of Chamber 4."},
    {5, "5", "Sigil V: Unown Core",    "Final relic recovered in Chamber 5."}
};

QFont makePixelFont(int pointSize, QWidget* w)
{
    QFont f = w->font();
    f.setPointSize(pointSize);
    f.setStyleStrategy(QFont::NoAntialias);
    return f;
}
} // namespace

const ClueMetadata& HUDWidget::clueInfo(int id)
{
    const int idx = qBound(0, id - 1, SigilCount - 1);
    return kClueCatalog[idx];
}

HUDWidget::HUDWidget(QWidget *parent)
    : QWidget(parent)
{
    m_sigilSheetPix = QPixmap(QStringLiteral(":/sprites/sigil_light.png"));

    QPixmap sheetA(QStringLiteral(":/sprites/trainer1.png"));
    QPixmap sheetB(QStringLiteral(":/sprites/trainer2.png"));
    if (!sheetA.isNull()) m_portraitA = sheetA.copy(4, 2, 24, 24);
    if (!sheetB.isNull()) m_portraitB = sheetB.copy(4, 2, 24, 24);

    m_clueClickTarget = new QPushButton(this);
    m_clueClickTarget->setFlat(true);
    m_clueClickTarget->setFocusPolicy(Qt::NoFocus);
    m_clueClickTarget->setCursor(Qt::PointingHandCursor);
    m_clueClickTarget->setToolTip(QStringLiteral("Show Objective Clue [C]"));
    m_clueClickTarget->setStyleSheet(QStringLiteral("background: transparent; border: none;"));
    connect(m_clueClickTarget, &QPushButton::clicked, this, &HUDWidget::clueButtonClicked);

    setMouseTracking(true);
}

double HUDWidget::uiScale() const
{
    return qMax(1.0, double(width()) / double(BaseDesignW));
}

QRect HUDWidget::hpRectA() const
{
    const double s = uiScale();
    return QRect(qRound(16 * s), qRound(10 * s), qRound(206 * s), qRound(32 * s));
}

QRect HUDWidget::hpRectB() const
{
    const double s = uiScale();
    return QRect(qRound(234 * s), qRound(10 * s), qRound(206 * s), qRound(32 * s));
}

QRect HUDWidget::clueBtnRect() const
{
    const double s = uiScale();
    return QRect(qRound(454 * s), qRound(12 * s), qRound(94 * s), qRound(28 * s));
}

QRect HUDWidget::relicRect(int index) const
{
    const double s = uiScale();
    const int rightEdge = width() - qRound(16 * s);
    const int slotSize = qRound(28 * s);
    const int gap = qRound(6 * s);
    const int totalRelicsW = SigilCount * slotSize + (SigilCount - 1) * gap;
    const int startX = rightEdge - totalRelicsW;
    return QRect(startX + index * (slotSize + gap), qRound(12 * s), slotSize, slotSize);
}

QRect HUDWidget::plaqueRect() const
{
    const double s = uiScale();
    const int firstRelicX = relicRect(0).left();
    const int plaqueW = qRound(260 * s);
    return QRect(firstRelicX - qRound(14 * s) - plaqueW, qRound(12 * s), plaqueW, qRound(28 * s));
}

void HUDWidget::resizeEvent(QResizeEvent* event)
{
    QWidget::resizeEvent(event);
    if (m_clueClickTarget) {
        m_clueClickTarget->setGeometry(clueBtnRect());
    }
}

void HUDWidget::setPlayerHealth(int playerId, int current, int max)
{
    if (playerId == 1) {
        m_maxHpA = qMax(1, max);
        m_hpA = qBound(0, current, m_maxHpA);
    } else {
        m_maxHpB = qMax(1, max);
        m_hpB = qBound(0, current, m_maxHpB);
    }
    update();
}

void HUDWidget::setSigilCollected(int sigilIndex, bool collected)
{
    if (sigilIndex < 1 || sigilIndex > SigilCount) return;
    if (m_collected[sigilIndex - 1] != collected) {
        m_collected[sigilIndex - 1] = collected;
        update();
    }
}

void HUDWidget::setLevelText(const QString& text)
{
    if (m_levelText != text) {
        m_levelText = text;
        update();
    }
}

void HUDWidget::resetCurrentLevelHUD(int maxHpA, int maxHpB)
{
    m_maxHpA = qMax(1, maxHpA);
    m_hpA = m_maxHpA;
    m_maxHpB = qMax(1, maxHpB);
    m_hpB = m_maxHpB;
    m_collected.fill(false);
    update();
}

void HUDWidget::drawTrainerBar(QPainter& p, const QRect& r, const QPixmap& portrait,
                               const QString& tag, int hp, int maxHp, const QColor& baseColor)
{
    const double s = uiScale();
    const int px = qMax(1, qRound(s));

    const int portSize = qRound(28 * s);
    if (!portrait.isNull()) {
        p.drawPixmap(QRect(r.left(), r.top() + (r.height() - portSize) / 2, portSize, portSize), portrait);
    }

    const int barX = r.left() + portSize + qRound(8 * s);
    const int barH = qRound(20 * s);
    const int barY = r.top() + (r.height() - barH) / 2;
    const QRect barOuter(barX, barY, r.right() - barX, barH);

    p.fillRect(barOuter, QColor(52, 68, 60));
    const QRect trough = barOuter.adjusted(px, px, -px, -px);
    p.fillRect(trough, QColor(18, 24, 21));

    const double ratio = (maxHp > 0) ? qBound(0.0, double(hp) / double(maxHp), 1.0) : 0.0;
    QColor fillCol = baseColor;
    if (ratio <= 0.25)      fillCol = QColor(214, 48, 49);
    else if (ratio <= 0.50) fillCol = QColor(230, 162, 30);

    const int fillW = static_cast<int>(trough.width() * ratio);
    if (fillW > 0) {
        p.fillRect(QRect(trough.left(), trough.top(), fillW, trough.height()), fillCol);
        p.fillRect(QRect(trough.left(), trough.top(), fillW, qMax(1, qRound(2 * s))), fillCol.lighter(130));
    }

    p.setFont(makePixelFont(qMax(9, qRound(9 * s)), this));
    const QString label = QStringLiteral("%1 %2/%3").arg(tag).arg(hp).arg(maxHp);

    p.setPen(QColor(10, 14, 12));
    p.drawText(trough.adjusted(px, px, px, px), Qt::AlignCenter, label);
    p.setPen(QColor(248, 250, 252));
    p.drawText(trough, Qt::AlignCenter, label);
}

void HUDWidget::paintEvent(QPaintEvent*)
{
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing, false);
    p.setRenderHint(QPainter::SmoothPixmapTransform, false);

    const double s = uiScale();
    const int px = qMax(1, qRound(s));

    p.fillRect(rect(), QColor(14, 20, 17));
    p.fillRect(QRect(0, height() - px, width(), px), QColor(42, 58, 50));

    drawTrainerBar(p, hpRectA(), m_portraitA, QStringLiteral("P1"), m_hpA, m_maxHpA, QColor(39, 174, 96));
    drawTrainerBar(p, hpRectB(), m_portraitB, QStringLiteral("P2"), m_hpB, m_maxHpB, QColor(41, 128, 185));

    const QRect cRect = clueBtnRect();
    const bool hovered = m_clueClickTarget && m_clueClickTarget->underMouse();

    const int capSize = qRound(20 * s);
    const QRect capRect(cRect.left(), cRect.top() + (cRect.height() - capSize) / 2, capSize, capSize);
    p.fillRect(capRect, hovered ? QColor(255, 236, 118) : QColor(225, 182, 46));
    p.fillRect(capRect.adjusted(0, capRect.height() - px * 2, 0, 0), QColor(150, 112, 18));

    p.setFont(makePixelFont(qMax(9, qRound(9 * s)), this));
    p.setPen(QColor(18, 16, 10));
    p.drawText(capRect.adjusted(0, 0, 0, -px), Qt::AlignCenter, QStringLiteral("C"));

    p.setPen(hovered ? QColor(255, 255, 255) : QColor(245, 204, 66));
    p.drawText(QRect(capRect.right() + qRound(6 * s), cRect.top(),
                     cRect.right() - capRect.right() - qRound(6 * s), cRect.height()),
               Qt::AlignVCenter | Qt::AlignLeft, QStringLiteral("CLUE"));

    const QRect pRect = plaqueRect();
    p.setFont(makePixelFont(qMax(10, qRound(10 * s)), this));
    p.setPen(QColor(236, 240, 241));
    p.drawText(pRect, Qt::AlignVCenter | Qt::AlignRight, m_levelText);

    p.setFont(makePixelFont(qMax(9, qRound(9 * s)), this));
    for (int i = 0; i < SigilCount; ++i) {
        const QRect sRect = relicRect(i);
        const bool got = m_collected[i];
        const QString letter = Sigil::letterFor(i + 1);

        p.fillRect(sRect, got ? QColor(245, 196, 46) : QColor(52, 68, 60));
        const QRect inner = sRect.adjusted(px, px, -px, -px);
        p.fillRect(inner, got ? QColor(36, 30, 16) : QColor(18, 25, 22));

        if (got && !m_sigilSheetPix.isNull()) {
            const int inset = qRound(3 * s);
            p.drawPixmap(inner.adjusted(inset, inset, -inset, -inset), m_sigilSheetPix.copy(0, 0, 24, 24));
            if (!letter.isEmpty()) {
                p.setPen(QColor(18, 16, 10));
                p.drawText(inner.adjusted(px, px, px, px), Qt::AlignCenter, letter);
                p.setPen(QColor(255, 236, 118));
                p.drawText(inner, Qt::AlignCenter, letter);
            }
        } else {
            p.setPen(got ? QColor(255, 222, 18) : QColor(135, 150, 142));
            const QString slotText = (got && !letter.isEmpty()) ? letter : QString::number(i + 1);
            p.drawText(inner, Qt::AlignCenter, slotText);
        }
    }
}