#include "LevelCompleteWidget.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QPainter>
#include <QEvent>
#include <QPixmap>
#include <qdrawutil.h>

class PixelActionButton : public QPushButton
{
public:
    QPixmap normalPix;
    QPixmap disabledPix;
    bool highlight = false;

    PixelActionButton(const QString& text, const QPixmap& norm, const QPixmap& dis, bool isGold, QWidget* parent = nullptr)
        : QPushButton(text, parent), normalPix(norm), disabledPix(dis), highlight(isGold)
    {
        setFlat(true);
        setFocusPolicy(Qt::NoFocus);
        setCursor(Qt::PointingHandCursor);
        setMinimumSize(190, 52);
        updateTextStyle();
    }

    void updateTextStyle()
    {
        const QString col = !isEnabled() ? QStringLiteral("#6a756f")
                          : highlight    ? QStringLiteral("#ffde12")
                                         : QStringLiteral("#ecf0f1");
        setStyleSheet(
            QStringLiteral(
                "QPushButton {"
                "  background: transparent;"
                "  border: none;"
                "  color: %1;"
                "  font-size: 14px;"
                "  font-weight: bold;"
                "}"
                "QPushButton:hover { color: #ffffff; }"
            ).arg(col)
        );
    }

protected:
    void changeEvent(QEvent* e) override
    {
        QPushButton::changeEvent(e);
        if (e->type() == QEvent::EnabledChange) {
            updateTextStyle();
            update();
        }
    }

    void paintEvent(QPaintEvent*) override
    {
        QPainter p(this);
        const QPixmap& src = isEnabled() ? normalPix : disabledPix;
        if (!src.isNull()) {
            qDrawBorderPixmap(&p, rect(), QMargins(20, 16, 20, 16),
                              src, src.rect(), QMargins(20, 16, 20, 16));
        }

        p.setFont(font());
        p.setPen(!isEnabled() ? QColor("#6a756f")
               : underMouse() ? QColor("#ffffff")
               : highlight    ? QColor("#ffde12")
                              : QColor("#ecf0f1"));
        p.drawText(rect(), Qt::AlignCenter, text());
    }
};

LevelCompleteWidget::LevelCompleteWidget(QWidget* parent)
    : QWidget(parent)
{
    hide();

    const QPixmap stonePix(QStringLiteral(":/sprites/btn_pixel.png"));
    const QPixmap goldPix(QStringLiteral(":/sprites/btn_pixel_gold.png"));

    auto* root = new QVBoxLayout(this);
    root->setContentsMargins(64, 56, 64, 48);
    root->setSpacing(22);

    root->addStretch(1);

    m_titleLbl = new QLabel(this);
    m_titleLbl->setAlignment(Qt::AlignCenter);
    m_titleLbl->setStyleSheet(
        QStringLiteral("background: transparent; color: #ffde12; font-size: 30px; font-weight: bold; letter-spacing: 2px;")
    );
    root->addWidget(m_titleLbl);

    m_statsLbl = new QLabel(this);
    m_statsLbl->setAlignment(Qt::AlignCenter);
    m_statsLbl->setMinimumWidth(460);
    m_statsLbl->setStyleSheet(
        QStringLiteral(
            "background-color: rgba(20, 31, 26, 240);"
            "border: 3px solid #4a6858;"
            "border-radius: 8px;"
            "padding: 24px 36px;"
            "color: #ecf0f1;"
            "font-size: 16px;"
            "line-height: 140%;"
        )
    );
    root->addWidget(m_statsLbl, 0, Qt::AlignCenter);

    m_saveStatus = new QLabel(this);
    m_saveStatus->setAlignment(Qt::AlignCenter);
    m_saveStatus->setFixedHeight(24);
    m_saveStatus->setStyleSheet(QStringLiteral("background: transparent; color: #2ecc71; font-weight: bold; font-size: 15px;"));
    root->addWidget(m_saveStatus);

    root->addStretch(1);

    auto* btnRow = new QHBoxLayout();
    btnRow->setSpacing(18);

    m_saveBtn = new PixelActionButton(QStringLiteral("SAVE PROGRESS"), goldPix, stonePix, true, this);
    connect(m_saveBtn, &QPushButton::clicked, this, &LevelCompleteWidget::saveRequested);

    m_nextBtn = new PixelActionButton(QStringLiteral("NEXT LEVEL ▶"), goldPix, stonePix, true, this);
    connect(m_nextBtn, &QPushButton::clicked, this, &LevelCompleteWidget::nextLevelRequested);

    m_mapBtn = new PixelActionButton(QStringLiteral("LEVEL MENU"), stonePix, stonePix, false, this);
    connect(m_mapBtn, &QPushButton::clicked, this, &LevelCompleteWidget::levelMenuRequested);

    m_menuBtn = new PixelActionButton(QStringLiteral("MAIN MENU"), stonePix, stonePix, false, this);
    connect(m_menuBtn, &QPushButton::clicked, this, &LevelCompleteWidget::mainMenuRequested);

    btnRow->addStretch();
    btnRow->addWidget(m_saveBtn);
    btnRow->addWidget(m_nextBtn);
    btnRow->addWidget(m_mapBtn);
    btnRow->addWidget(m_menuBtn);
    btnRow->addStretch();
    root->addLayout(btnRow);
}

void LevelCompleteWidget::paintEvent(QPaintEvent*)
{
    QPainter p(this);
    p.fillRect(rect(), QColor(8, 12, 10, 215));
}

void LevelCompleteWidget::showResults(int levelNumber, int timeSec, int cluesCollected, bool nextLevelAvailable)
{
    m_titleLbl->setText(QStringLiteral("CHAMBER %1 COMPLETED!").arg(levelNumber));
    const QString rewardStr = (levelNumber == 4) ? QStringLiteral("Master Ball") : QStringLiteral("Sigil %1").arg(levelNumber);

    m_statsLbl->setText(
        QStringLiteral(
            "EXPEDITION SUMMARY\n\n"
            "Chamber: %1\n"
            "Clear Time: %2m %3s\n"
            "Artifact Recovered: %4\n"
            "Total Clues Found: %5 / 5"
        ).arg(levelNumber)
         .arg(timeSec / 60)
         .arg(timeSec % 60, 2, 10, QChar('0'))
         .arg(rewardStr)
         .arg(cluesCollected)
    );

    m_saveStatus->clear();
    m_saveBtn->setEnabled(true);
    m_saveBtn->setText(QStringLiteral("SAVE PROGRESS"));

    m_nextBtn->setEnabled(nextLevelAvailable);
    m_nextBtn->setText(nextLevelAvailable ? QStringLiteral("NEXT LEVEL ▶") : QStringLiteral("MORE SOON..."));

    show();
    raise();
}

void LevelCompleteWidget::markSaved()
{
    m_saveStatus->setText(QStringLiteral("SAVED TO FILE ✓"));
    m_saveBtn->setEnabled(false);
    m_saveBtn->setText(QStringLiteral("SAVED ✓"));
}