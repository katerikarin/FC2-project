#ifndef SAVESELECTWIDGET_H
#define SAVESELECTWIDGET_H

#include <QWidget>
#include <QPushButton>
#include <QLabel>
#include <array>
#include "SaveManager.h"

class SaveCardButton;

class SaveSelectWidget : public QWidget
{
    Q_OBJECT

public:
    explicit SaveSelectWidget(QWidget* parent = nullptr);
    void refreshSlots(bool reloadFromDisk = true);

signals:
    void slotSelected(int slotIndex);
    void backRequested();

protected:
    void paintEvent(QPaintEvent* event) override;
    void resizeEvent(QResizeEvent* event) override;

private:
    void updateLayout();

    struct SlotCardUI {
        SaveCardButton* mainBtn   = nullptr;
        QLabel*         titleLbl  = nullptr;
        QLabel*         detailLbl = nullptr;
    };

    QLabel*                     m_headerLbl = nullptr;
    std::array<SlotCardUI, 3>   m_cards;
    std::array<SaveSlotData, 3> m_slotData;
    int  m_selectedSlot = 0;
    bool m_confirmErase = false;

    QPushButton* m_backBtn  = nullptr;
    QPushButton* m_eraseBtn = nullptr;
    QPushButton* m_loadBtn  = nullptr;
};

#endif // SAVESELECTWIDGET_H