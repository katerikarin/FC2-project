#include "LevelSelectWidget.h"
#include <QPainter>
#include <QPen>
#include <QFile>

namespace {
const char* kChamberNames[5] = {
    "CHAMBER I: AWAKENING HALL",
    "CHAMBER II: SHIFTING PILLARS",
    "CHAMBER III: VENOM CATACOMBS",
    "CHAMBER IV: ECHOING SANCTUM",
    "CHAMBER V: CORE OF THE UNOWN"
};
} // namespace

LevelSelectWidget::LevelSelectWidget(QWidget* parent)
    : QWidget(parent)
{
    hide();

    // Extract front-facing 24x24 frame from each explorer sprite sheet
    QPixmap sheetA(QStringLiteral(":/sprites/trainer1.png"));
    QPixmap sheetB(QStringLiteral(":/sprites/trainer2.png"));
    if (!sheetA.isNull())
        m_explorerAPix = sheetA.copy(0, 0, 24, 24);
    if (!sheetB.isNull())
        m_explorerBPix = sheetB.copy(0, 0, 24, 24);

    m_headerLbl = new QLabel(QStringLiteral("RUINS EXPEDITION MAP"), this);
    m_headerLbl->setAlignment(Qt::AlignCenter);
    m_headerLbl->setStyleSheet(
        QStringLiteral(
            "background: transparent;"
            "color: #ffde12;"
            "font-size: 24px;"
            "font-weight: bold;"
            "letter-spacing: 2px;"
            )
        );

    for (int i = 0; i < 5; ++i) {
        const int lvl = i + 1;
        auto* btn = new QPushButton(QString::number(lvl), this);
        btn->setFixedSize(56, 56);
        btn->setCursor(Qt::PointingHandCursor);
        m_nodeBtns[i] = btn;

        connect(btn, &QPushButton::clicked, this, [this, lvl]() {
            if (!m_nodeBtns[lvl - 1]->isEnabled())
                return;

            if (m_selectedLevel != lvl) {
                // 1st click: outline node + walk trainer icons over
                selectNode(lvl, true);
            } else {
                // 2nd click on already-selected node: launch level
                emit levelConfirmed(lvl);
            }
        });
    }

    m_infoLbl = new QLabel(this);
    m_infoLbl->setAlignment(Qt::AlignCenter);
    m_infoLbl->setStyleSheet(
        QStringLiteral(
            "background-color: rgba(18, 28, 23, 235);"
            "color: #ecf0f1;"
            "border: 2px solid #4e6e58;"
            "border-radius: 8px;"
            "padding: 10px 18px;"
            "font-size: 14px;"
            )
        );

    m_enterBtn = new QPushButton(QStringLiteral("ENTER CHAMBER ▶"), this);
    m_enterBtn->setCursor(Qt::PointingHandCursor);
    m_enterBtn->setStyleSheet(
        QStringLiteral(
            "QPushButton {"
            "  background-color: #234d34;"
            "  color: #ffde12;"
            "  border: 2px solid #ffde12;"
            "  border-radius: 8px;"
            "  padding: 10px 22px;"
            "  font-size: 15px;"
            "  font-weight: bold;"
            "}"
            "QPushButton:hover {"
            "  background-color: #2f6645;"
            "}"
            )
        );
    connect(m_enterBtn, &QPushButton::clicked, this, [this]() {
        if (m_nodeBtns[m_selectedLevel - 1]->isEnabled()) {
            emit levelConfirmed(m_selectedLevel);
        }
    });

    m_backBtn = new QPushButton(QStringLiteral("← SAVE FILES"), this);
    m_backBtn->setCursor(Qt::PointingHandCursor);
    m_backBtn->setStyleSheet(
        QStringLiteral(
            "QPushButton {"
            "  background-color: #16221c;"
            "  color: #ecf0f1;"
            "  border: 2px solid #4e6e58;"
            "  border-radius: 6px;"
            "  padding: 8px 16px;"
            "  font-weight: bold;"
            "}"
            "QPushButton:hover {"
            "  border-color: #ffde12;"
            "  color: #ffde12;"
            "}"
            )
        );
    connect(m_backBtn, &QPushButton::clicked, this, &LevelSelectWidget::backRequested);

    m_walkAnim = new QVariantAnimation(this);
    m_walkAnim->setDuration(380);
    m_walkAnim->setStartValue(0.0);
    m_walkAnim->setEndValue(1.0);
    connect(m_walkAnim, &QVariantAnimation::valueChanged, this, [this](const QVariant& v) {
        const double t = v.toReal();
        m_trainerPos = m_walkStart + (m_walkEnd - m_walkStart) * t;
        update();
    });
}

bool LevelSelectWidget::isMapImplemented(int levelNumber) const
{
    if (levelNumber == 5)
        return QFile::exists(QStringLiteral(":/maps/level5_phase1.txt"));
    return QFile::exists(QStringLiteral(":/maps/level%1.txt").arg(levelNumber));
}

QPointF LevelSelectWidget::nodeCenter(int index) const
{
    // Winding ruin trail across the screen (5 nodes)
    const double relX[5] = {0.16, 0.34, 0.52, 0.70, 0.85};
    const double relY[5] = {0.58, 0.38, 0.56, 0.36, 0.50};
    return QPointF(width() * relX[index], height() * relY[index]);
}

void LevelSelectWidget::updateNodePositions()
{
    m_headerLbl->setGeometry(0, 22, width(), 40);

    for (int i = 0; i < 5; ++i) {
        const QPointF c = nodeCenter(i);
        m_nodeBtns[i]->move(static_cast<int>(c.x()) - 28, static_cast<int>(c.y()) - 28);
    }

    const int infoW = qMin(520, width() - 180);
    m_infoLbl->setGeometry((width() - infoW) / 2, height() - 125, infoW, 64);

    m_enterBtn->adjustSize();
    m_enterBtn->move((width() - m_enterBtn->width()) / 2, height() - 52);

    m_backBtn->adjustSize();
    m_backBtn->move(24, height() - 48);

    m_trainerPos = nodeCenter(m_selectedLevel - 1);
}

void LevelSelectWidget::resizeEvent(QResizeEvent* event)
{
    QWidget::resizeEvent(event);
    updateNodePositions();
}

void LevelSelectWidget::loadProgress(const SaveSlotData& slotData)
{
    m_saveData = slotData;
    m_selectedLevel = qBound(1, slotData.highestUnlocked, 5);
    if (!isMapImplemented(m_selectedLevel)) {
        m_selectedLevel = 1;
    }

    updateNodePositions();
    selectNode(m_selectedLevel, false);
}

void LevelSelectWidget::selectNode(int levelNumber, bool animateWalk)
{
    m_selectedLevel = levelNumber;

    // Refresh node button styles (locked vs unlocked vs cleared vs selected outline)
    for (int i = 0; i < 5; ++i) {
        const int lvl = i + 1;
        const bool cleared  = m_saveData.levelCleared[i];
        const bool unlocked = ((lvl <= m_saveData.highestUnlocked) || cleared) && isMapImplemented(lvl);
        const bool selected = (lvl == m_selectedLevel);

        m_nodeBtns[i]->setEnabled(unlocked);

        QString bg = !unlocked ? QStringLiteral("#1c201e")
                     : cleared   ? QStringLiteral("#23593a")
                               : QStringLiteral("#293d33");
        QString border = selected  ? QStringLiteral("4px solid #ffde12")
                         : !unlocked ? QStringLiteral("2px solid #3c423f")
                                     : QStringLiteral("3px solid #7fa88c");
        QString fg = !unlocked ? QStringLiteral("#666e6a") : QStringLiteral("#ffffff");

        m_nodeBtns[i]->setStyleSheet(
            QStringLiteral(
                "QPushButton {"
                "  background-color: %1;"
                "  border: %2;"
                "  border-radius: 28px;"
                "  color: %3;"
                "  font-size: 18px;"
                "  font-weight: bold;"
                "}"
                ).arg(bg, border, fg)
            );
    }

    const int idx = m_selectedLevel - 1;
    const int best = m_saveData.bestTimeSec[idx];
    const QString recordStr = (best > 0)
                                  ? QStringLiteral("Best Time: %1m %2s").arg(best / 60).arg(best % 60, 2, 10, QChar('0'))
                                  : QStringLiteral("Not Yet Cleared");

    m_infoLbl->setText(
        QStringLiteral("%1\n%2  |  Click node again or press Enter Chamber")
            .arg(QString::fromLatin1(kChamberNames[idx]), recordStr)
        );

    const QPointF targetPos = nodeCenter(idx);
    if (animateWalk) {
        m_walkAnim->stop();
        m_walkStart = m_trainerPos;
        m_walkEnd = targetPos;
        m_walkAnim->start();
    } else {
        m_trainerPos = targetPos;
        update();
    }
}

void LevelSelectWidget::paintEvent(QPaintEvent* event)
{
    Q_UNUSED(event);
    QPainter p(this);
    p.fillRect(rect(), QColor(10, 15, 13, 225));
    QPixmap nodeSheet(QStringLiteral(":/sprites/level_nodes_sheet.png"));
    if (!nodeSheet.isNull()) {
        const int frameSize = nodeSheet.height(); // 96x96 per frame
        for (int i = 0; i < 5; ++i) {
            const QPointF c = nodeCenter(i);
            const QPixmap icon = nodeSheet.copy(i * frameSize, 0, frameSize, frameSize)
                                     .scaled(56, 56, Qt::KeepAspectRatio, Qt::FastTransformation);
            p.drawPixmap(static_cast<int>(c.x()) - 28, static_cast<int>(c.y()) - 28, icon);
        }
    }

    // Draw ancient stone path connecting nodes 1 -> 5
    for (int i = 0; i < 4; ++i) {
        const QPointF a = nodeCenter(i);
        const QPointF b = nodeCenter(i + 1);
        const bool pathUnlocked = ((i + 2) <= m_saveData.highestUnlocked) && isMapImplemented(i + 2);

        QPen pen(pathUnlocked ? QColor(255, 222, 18, 200) : QColor(80, 95, 88, 150),
                 4,
                 pathUnlocked ? Qt::SolidLine : Qt::DashLine);
        p.setPen(pen);
        p.drawLine(a, b);
    }

    // Draw Explorer A & Explorer B sprites standing right above the active node
    if (!m_explorerAPix.isNull() && !m_explorerBPix.isNull()) {
        const QPixmap sprA = m_explorerAPix.scaled(36, 36, Qt::KeepAspectRatio, Qt::FastTransformation);
        const QPixmap sprB = m_explorerBPix.scaled(36, 36, Qt::KeepAspectRatio, Qt::FastTransformation);

        const int cx = static_cast<int>(m_trainerPos.x());
        const int cy = static_cast<int>(m_trainerPos.y()) - 52;
        p.drawPixmap(cx - 32, cy, sprA);
        p.drawPixmap(cx + 2,  cy, sprB);
    }
}