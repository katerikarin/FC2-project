#ifndef LEVELSELECTWIDGET_H
#define LEVELSELECTWIDGET_H

#include <QWidget>
#include <QPushButton>
#include <QLabel>
#include <QPixmap>
#include <QPointF>
#include <QVariantAnimation>
#include <array>
#include "SaveManager.h"

class LevelSelectWidget : public QWidget
{
    Q_OBJECT

public:
    explicit LevelSelectWidget(QWidget* parent = nullptr);
    void loadProgress(const SaveSlotData& slotData);

signals:
    void levelConfirmed(int levelNumber);
    void backRequested();

protected:
    void paintEvent(QPaintEvent* event) override;
    void resizeEvent(QResizeEvent* event) override;

private:
    void updateNodePositions();
    void selectNode(int levelNumber, bool animateWalk);
    bool isMapImplemented(int levelNumber) const;
    QPointF nodeCenter(int index) const;

    SaveSlotData m_saveData;
    int m_selectedLevel = 1;

    std::array<QPushButton*, 5> m_nodeBtns = {nullptr, nullptr, nullptr, nullptr, nullptr};
    QLabel*      m_headerLbl  = nullptr;
    QLabel*      m_infoLbl    = nullptr;
    QPushButton* m_enterBtn   = nullptr;
    QPushButton* m_backBtn    = nullptr;

    QPixmap m_explorerAPix;
    QPixmap m_explorerBPix;
    QPointF m_trainerPos;
    QPointF m_walkStart;
    QPointF m_walkEnd;
    QVariantAnimation* m_walkAnim = nullptr;
    std::array<QPixmap, 5> m_nodeIcons;

};

#endif // LEVELSELECTWIDGET_H