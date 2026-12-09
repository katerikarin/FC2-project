#ifndef LEVELCOMPLETEWIDGET_H
#define LEVELCOMPLETEWIDGET_H

#include <QWidget>
#include <QPushButton>
#include <QLabel>

class PixelActionButton;

class LevelCompleteWidget : public QWidget
{
    Q_OBJECT

public:
    explicit LevelCompleteWidget(QWidget* parent = nullptr);
    void showResults(int levelNumber, int timeSec, int cluesCollected, bool nextLevelAvailable);

signals:
    void saveRequested();
    void nextLevelRequested();
    void levelMenuRequested();
    void mainMenuRequested();

public slots:
    void markSaved();

protected:
    void paintEvent(QPaintEvent* event) override;

private:
    QLabel*            m_titleLbl   = nullptr;
    QLabel*            m_statsLbl   = nullptr;
    QLabel*            m_saveStatus = nullptr;
    PixelActionButton* m_saveBtn    = nullptr;
    PixelActionButton* m_nextBtn    = nullptr;
    PixelActionButton* m_mapBtn     = nullptr;
    PixelActionButton* m_menuBtn    = nullptr;
};

#endif // LEVELCOMPLETEWIDGET_H