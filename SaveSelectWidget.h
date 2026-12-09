#ifndef SAVESELECTWIDGET_H
#define SAVESELECTWIDGET_H

#include <QWidget>
#include <QPushButton>
#include <QLabel>
#include <array>
#include "SaveManager.h"

class SaveSelectWidget : public QWidget
{
    Q_OBJECT

public:
    explicit SaveSelectWidget(QWidget* parent = nullptr);
    void refreshSlots();

signals:
    void slotSelected(int slotIndex);
    void backRequested();

private:
    struct SlotCardUI {
        QPushButton* mainBtn   = nullptr;
        QPushButton* deleteBtn = nullptr;
        QLabel*      titleLbl  = nullptr;
        QLabel*      detailLbl = nullptr;
    };

    std::array<SlotCardUI, 3> m_cards;
    QPushButton* m_backBtn = nullptr;
};

#endif // SAVESELECTWIDGET_H