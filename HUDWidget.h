#pragma once

#include <QWidget>
#include <QPushButton>
#include <QPixmap>
#include <QString>
#include <array>

struct ClueMetadata {
    int id;
    const char* shortCode;
    const char* name;
    const char* description;
};

class HUDWidget : public QWidget {
    Q_OBJECT

public:
    static constexpr int SigilCount = 5;
    static constexpr int BaseDesignW = 1080;
    static constexpr int BaseDesignH = 52;
    static const ClueMetadata& clueInfo(int id);

    explicit HUDWidget(QWidget *parent = nullptr);

signals:
    void clueButtonClicked();

public slots:
    void setPlayerHealth(int playerId, int current, int max);
    void setSigilCollected(int sigilIndex, bool collected);
    void setLevelText(const QString& text);
    void resetCurrentLevelHUD(int maxHpA = 100, int maxHpB = 100);

protected:
    void paintEvent(QPaintEvent* event) override;
    void resizeEvent(QResizeEvent* event) override;

private:
    double uiScale() const;
    QRect hpRectA() const;
    QRect hpRectB() const;
    QRect clueBtnRect() const;
    QRect plaqueRect() const;
    QRect relicRect(int index) const;
    void drawTrainerBar(QPainter& p, const QRect& r, const QPixmap& portrait,
                        const QString& tag, int hp, int maxHp, const QColor& baseColor);

    QPixmap m_hpFramePix;
    QPixmap m_plaquePix;
    QPixmap m_relicEmptyPix;
    QPixmap m_relicFullPix;
    QPixmap m_clueBtnPix;
    QPixmap m_sigilSheetPix;
    QPixmap m_portraitA;
    QPixmap m_portraitB;

    QPushButton* m_clueClickTarget = nullptr;

    int m_hpA = 100;
    int m_maxHpA = 100;
    int m_hpB = 100;
    int m_maxHpB = 100;
    QString m_levelText = QStringLiteral("Level 1: Mossy Cave");
    std::array<bool, SigilCount> m_collected = {false, false, false, false, false};
};