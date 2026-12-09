#include "SaveSelectWidget.h"
#include <QVBoxLayout>
#include <QHBoxLayout>

SaveSelectWidget::SaveSelectWidget(QWidget* parent)
    : QWidget(parent)
{
    hide();
    setStyleSheet(QStringLiteral("background-color: rgba(8, 12, 10, 215);"));

    auto* root = new QVBoxLayout(this);
    root->setContentsMargins(48, 32, 48, 32);
    root->setSpacing(18);

    auto* header = new QLabel(QStringLiteral("SELECT SAVE FILE"), this);
    header->setAlignment(Qt::AlignCenter);
    header->setStyleSheet(
        QStringLiteral(
            "background: transparent;"
            "color: #ffde12;"
            "font-size: 26px;"
            "font-weight: bold;"
            "letter-spacing: 2px;"
            )
        );
    root->addWidget(header);

    auto* cardsRow = new QHBoxLayout();
    cardsRow->setSpacing(20);

    for (int i = 0; i < 3; ++i) {
        const int slotIdx = i + 1;

        auto* cardCol = new QVBoxLayout();
        cardCol->setSpacing(8);

        auto* btn = new QPushButton(this);
        btn->setMinimumSize(210, 220);
        btn->setCursor(Qt::PointingHandCursor);
        btn->setStyleSheet(
            QStringLiteral(
                "QPushButton {"
                "  background-color: #16221c;"
                "  border: 3px solid #4e6e58;"
                "  border-radius: 10px;"
                "  padding: 16px;"
                "}"
                "QPushButton:hover {"
                "  background-color: #1f3329;"
                "  border: 3px solid #ffde12;"
                "}"
                )
            );

        auto* btnLayout = new QVBoxLayout(btn);
        btnLayout->setSpacing(12);

        auto* titleLbl = new QLabel(QStringLiteral("FILE %1").arg(slotIdx), btn);
        titleLbl->setAlignment(Qt::AlignCenter);
        titleLbl->setAttribute(Qt::WA_TransparentForMouseEvents);
        titleLbl->setStyleSheet(QStringLiteral("background: transparent; color: #ecf0f1; font-size: 20px; font-weight: bold;"));

        auto* detailLbl = new QLabel(btn);
        detailLbl->setAlignment(Qt::AlignCenter);
        detailLbl->setWordWrap(true);
        detailLbl->setAttribute(Qt::WA_TransparentForMouseEvents);
        detailLbl->setStyleSheet(QStringLiteral("background: transparent; color: #bdc3c7; font-size: 14px;"));

        btnLayout->addWidget(titleLbl);
        btnLayout->addStretch();
        btnLayout->addWidget(detailLbl);
        btnLayout->addStretch();

        auto* delBtn = new QPushButton(QStringLiteral("ERASE FILE"), this);
        delBtn->setCursor(Qt::PointingHandCursor);
        delBtn->setStyleSheet(
            QStringLiteral(
                "QPushButton {"
                "  background-color: #2b1616;"
                "  color: #e74c3c;"
                "  border: 2px solid #7f2b2b;"
                "  border-radius: 6px;"
                "  padding: 6px 12px;"
                "  font-weight: bold;"
                "}"
                "QPushButton:hover {"
                "  background-color: #4a1e1e;"
                "  border-color: #e74c3c;"
                "}"
                )
            );

        connect(btn, &QPushButton::clicked, this, [this, slotIdx]() {
            SaveSlotData d = SaveManager::loadSlot(slotIdx);
            if (!d.exists) {
                d.exists = true;
                SaveManager::saveSlot(d);
            }
            emit slotSelected(slotIdx);
        });

        connect(delBtn, &QPushButton::clicked, this, [this, slotIdx]() {
            SaveManager::deleteSlot(slotIdx);
            refreshSlots();
        });

        cardCol->addWidget(btn, 1);
        cardCol->addWidget(delBtn, 0, Qt::AlignCenter);
        cardsRow->addLayout(cardCol);

        m_cards[i] = {btn, delBtn, titleLbl, detailLbl};
    }

    root->addLayout(cardsRow, 1);

    m_backBtn = new QPushButton(QStringLiteral("← BACK TO TITLE"), this);
    m_backBtn->setCursor(Qt::PointingHandCursor);
    m_backBtn->setStyleSheet(
        QStringLiteral(
            "QPushButton {"
            "  background-color: #16221c;"
            "  color: #ecf0f1;"
            "  border: 2px solid #4e6e58;"
            "  border-radius: 6px;"
            "  padding: 8px 20px;"
            "  font-size: 14px;"
            "  font-weight: bold;"
            "}"
            "QPushButton:hover {"
            "  border-color: #ffde12;"
            "  color: #ffde12;"
            "}"
            )
        );
    connect(m_backBtn, &QPushButton::clicked, this, &SaveSelectWidget::backRequested);
    root->addWidget(m_backBtn, 0, Qt::AlignLeft);

    refreshSlots();
}

void SaveSelectWidget::refreshSlots()
{
    for (int i = 0; i < 3; ++i) {
        const SaveSlotData data = SaveManager::loadSlot(i + 1);
        if (!data.exists) {
            m_cards[i].detailLbl->setText(QStringLiteral("NEW ADVENTURE\n\nLevels Cleared: 0 / 5\nClues Found: 0"));
            m_cards[i].deleteBtn->setEnabled(false);
        } else {
            int clearedCount = 0;
            for (bool c : data.levelCleared) {
                if (c) ++clearedCount;
            }
            m_cards[i].detailLbl->setText(
                QStringLiteral("CONTINUE\n\nLevels Cleared: %1 / 5\nUnlocked: Chamber %2\nClues Found: %3")
                    .arg(clearedCount)
                    .arg(data.highestUnlocked)
                    .arg(data.totalClues)
                );
            m_cards[i].deleteBtn->setEnabled(true);
        }
    }
}