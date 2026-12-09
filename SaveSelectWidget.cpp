#include "SaveSelectWidget.h"
#include <QPixmap>
#include <QPainter>
#include <QResizeEvent>
#include <qdrawutil.h>

class SaveCardButton : public QPushButton
{
public:
    QPixmap normalPix;
    QPixmap selectedPix;
    bool selected = false;

    explicit SaveCardButton(const QPixmap& norm, const QPixmap& sel, QWidget* parent = nullptr)
        : QPushButton(parent), normalPix(norm), selectedPix(sel)
    {
        setFlat(true);
        setStyleSheet(QStringLiteral("background: transparent; border: none;"));
    }

protected:
    void paintEvent(QPaintEvent*) override
    {
        QPainter p(this);
        const QPixmap& src = selected ? selectedPix : normalPix;
        if (!src.isNull()) {
            qDrawBorderPixmap(&p, rect(), QMargins(28, 28, 28, 28),
                              src, src.rect(), QMargins(28, 28, 28, 28));
        }
    }
};

SaveSelectWidget::SaveSelectWidget(QWidget* parent)
    : QWidget(parent)
{
    hide();

    const QPixmap normPix(QStringLiteral(":/sprites/save_card_normal.png"));
    const QPixmap selPix(QStringLiteral(":/sprites/save_card_selected.png"));

    m_headerLbl = new QLabel(QStringLiteral("SELECT SAVE FILE"), this);
    m_headerLbl->setAlignment(Qt::AlignCenter);
    m_headerLbl->setStyleSheet(
        QStringLiteral("background: transparent; color: #ffde12; font-weight: bold;")
        );

    for (int i = 0; i < 3; ++i) {
        const int slotIdx = i + 1;

        auto* btn = new SaveCardButton(normPix, selPix, this);
        btn->setFocusPolicy(Qt::NoFocus);
        btn->setCursor(Qt::PointingHandCursor);

        auto* titleLbl = new QLabel(QStringLiteral("FILE %1").arg(slotIdx), btn);
        titleLbl->setAlignment(Qt::AlignCenter);
        titleLbl->setAttribute(Qt::WA_TransparentForMouseEvents);
        titleLbl->setStyleSheet(QStringLiteral("background: transparent; color: #ecf0f1; font-weight: bold;"));

        auto* detailLbl = new QLabel(btn);
        detailLbl->setAlignment(Qt::AlignCenter);
        detailLbl->setWordWrap(true);
        detailLbl->setAttribute(Qt::WA_TransparentForMouseEvents);
        detailLbl->setStyleSheet(QStringLiteral("background: transparent; color: #bdc3c7;"));

        connect(btn, &QPushButton::clicked, this, [this, slotIdx]() {
            if (m_selectedSlot == slotIdx) return;
            const int prevSlot = m_selectedSlot;
            m_selectedSlot = slotIdx;
            m_confirmErase = false;

            if (prevSlot >= 1 && prevSlot <= 3) {
                m_cards[prevSlot - 1].mainBtn->selected = false;
                m_cards[prevSlot - 1].mainBtn->update();
            }
            m_cards[m_selectedSlot - 1].mainBtn->selected = true;
            m_cards[m_selectedSlot - 1].mainBtn->update();
            refreshSlots(false);
        });

        m_cards[i] = {btn, titleLbl, detailLbl};
    }

    m_backBtn = new QPushButton(QStringLiteral("← TITLE SCREEN"), this);
    m_backBtn->setFocusPolicy(Qt::NoFocus);
    m_backBtn->setCursor(Qt::PointingHandCursor);
    m_backBtn->setStyleSheet(
        QStringLiteral(
            "QPushButton { background-color: #16221c; color: #ecf0f1; border: 2px solid #4e6e58; border-radius: 6px; font-weight: bold; }"
            "QPushButton:hover { border-color: #ffde12; color: #ffde12; }"
            )
        );
    connect(m_backBtn, &QPushButton::clicked, this, &SaveSelectWidget::backRequested);

    m_eraseBtn = new QPushButton(QStringLiteral("ERASE FILE"), this);
    m_eraseBtn->setFocusPolicy(Qt::NoFocus);
    m_eraseBtn->setCursor(Qt::PointingHandCursor);
    m_eraseBtn->setStyleSheet(
        QStringLiteral(
            "QPushButton { background-color: #2b1616; color: #e74c3c; border: 2px solid #7f2b2b; border-radius: 6px; font-weight: bold; }"
            "QPushButton:hover { background-color: #4a1e1e; border-color: #e74c3c; }"
            )
        );
    connect(m_eraseBtn, &QPushButton::clicked, this, [this]() {
        if (m_selectedSlot < 1) return;
        if (!m_confirmErase) {
            m_confirmErase = true;
            m_eraseBtn->setText(QStringLiteral("CONFIRM ERASE?"));
        } else {
            SaveManager::deleteSlot(m_selectedSlot);
            m_confirmErase = false;
            refreshSlots(true);
        }
    });

    m_loadBtn = new QPushButton(QStringLiteral("LOAD SAVE ▶"), this);
    m_loadBtn->setFocusPolicy(Qt::NoFocus);
    m_loadBtn->setCursor(Qt::PointingHandCursor);
    m_loadBtn->setStyleSheet(
        QStringLiteral(
            "QPushButton { background-color: #234d34; color: #ffde12; border: 2px solid #ffde12; border-radius: 6px; font-weight: bold; }"
            "QPushButton:hover { background-color: #2f6645; }"
            )
        );
    connect(m_loadBtn, &QPushButton::clicked, this, [this]() {
        if (m_selectedSlot < 1) return;
        SaveSlotData d = SaveManager::loadSlot(m_selectedSlot);
        if (!d.exists) {
            d.exists = true;
            SaveManager::saveSlot(d);
        }
        m_slotData[m_selectedSlot - 1] = d;
        emit slotSelected(m_selectedSlot);
    });

    refreshSlots(true);
    updateLayout();
}

void SaveSelectWidget::paintEvent(QPaintEvent*)
{
    QPainter p(this);
    p.fillRect(rect(), QColor(8, 12, 10, 145));
}

void SaveSelectWidget::refreshSlots(bool reloadFromDisk)
{
    if (reloadFromDisk) {
        for (int i = 0; i < 3; ++i) {
            const int slotIdx = i + 1;
            m_slotData[i] = SaveManager::loadSlot(slotIdx);
            const SaveSlotData& data = m_slotData[i];

            m_cards[i].mainBtn->selected = (slotIdx == m_selectedSlot);
            m_cards[i].mainBtn->update();

            if (!data.exists) {
                m_cards[i].detailLbl->setText(QStringLiteral("NEW ADVENTURE\n\nLevels Cleared: 0 / 5\nClues Found: 0"));
            } else {
                int clearedCount = 0;
                for (bool c : data.levelCleared) if (c) ++clearedCount;
                m_cards[i].detailLbl->setText(
                    QStringLiteral("CONTINUE\n\nLevels Cleared: %1 / 5\nUnlocked: Chamber %2\nClues Found: %3")
                        .arg(clearedCount).arg(data.highestUnlocked).arg(data.totalClues)
                    );
            }
        }
    }

    const bool hasSelected = (m_selectedSlot >= 1 && m_selectedSlot <= 3);
    const SaveSlotData selData = hasSelected ? m_slotData[m_selectedSlot - 1] : SaveSlotData();

    m_eraseBtn->setVisible(hasSelected && selData.exists);
    if (!m_confirmErase) {
        m_eraseBtn->setText(QStringLiteral("ERASE FILE"));
    }
    m_loadBtn->setVisible(hasSelected);
    m_loadBtn->setText(selData.exists ? QStringLiteral("LOAD SAVE ▶") : QStringLiteral("NEW GAME ▶"));
}

void SaveSelectWidget::resizeEvent(QResizeEvent* event)
{
    QWidget::resizeEvent(event);
    updateLayout();
}

void SaveSelectWidget::updateLayout()
{
    const double s = qBound(1.0, double(width()) / 1080.0, 1.75);

    const int gap = qRound(24 * s);
    const int cardW = qRound(310 * s);
    const int cardH = qRound(310 * s);
    const int totalCardsW = cardW * 3 + gap * 2;
    const int startX = (width() - totalCardsW) / 2;

    const int headerH = qRound(44 * s);
    const int headerGap = qRound(26 * s);
    const int btnRowGap = qRound(26 * s);
    const int btnH = qRound(42 * s);

    const int totalBlockH = headerH + headerGap + cardH + btnRowGap + btnH;
    const int blockTop = qMax(qRound(24 * s), (height() - totalBlockH) / 2);

    if (m_headerLbl) {
        QFont hf = m_headerLbl->font();
        hf.setPointSize(qRound(18 * s));
        m_headerLbl->setFont(hf);
        m_headerLbl->setGeometry(0, blockTop, width(), headerH);
    }

    const int cardsY = blockTop + headerH + headerGap;
    for (int i = 0; i < 3; ++i) {
        auto& c = m_cards[i];
        if (!c.mainBtn) continue;

        c.mainBtn->setGeometry(startX + i * (cardW + gap), cardsY, cardW, cardH);

        if (c.titleLbl) {
            QFont tf = c.titleLbl->font();
            tf.setPointSize(qRound(13 * s));
            c.titleLbl->setFont(tf);
            c.titleLbl->setGeometry(qRound(16 * s), qRound(28 * s),
                                    cardW - qRound(32 * s), qRound(32 * s));
        }
        if (c.detailLbl) {
            QFont df = c.detailLbl->font();
            df.setPointSize(qRound(9 * s));
            c.detailLbl->setFont(df);
            c.detailLbl->setGeometry(qRound(24 * s), qRound(76 * s),
                                     cardW - qRound(48 * s), cardH - qRound(100 * s));
        }
    }

    const int btnY = cardsY + cardH + btnRowGap;
    const int sideBtnW = qRound(225 * s);
    const int eraseBtnW = qRound(205 * s);

    auto styleBtn = [s](QPushButton* btn) {
        if (!btn) return;
        QFont bf = btn->font();
        bf.setPointSize(qRound(10 * s));
        btn->setFont(bf);
    };

    if (m_backBtn) {
        styleBtn(m_backBtn);
        m_backBtn->setGeometry(startX, btnY, sideBtnW, btnH);
    }
    if (m_eraseBtn) {
        styleBtn(m_eraseBtn);
        m_eraseBtn->setGeometry((width() - eraseBtnW) / 2, btnY, eraseBtnW, btnH);
    }
    if (m_loadBtn) {
        styleBtn(m_loadBtn);
        m_loadBtn->setGeometry(startX + totalCardsW - sideBtnW, btnY, sideBtnW, btnH);
    }
}