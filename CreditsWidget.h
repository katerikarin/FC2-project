#ifndef CREDITSWIDGET_H
#define CREDITSWIDGET_H

#include <QWidget>
#include <QPushButton>
#include <QPixmap>
#include <QImage>
#include <QHash>
#include <QList>
#include <QPoint>
#include <QString>
#include <QStringList>
#include <QKeyEvent>
#include <QMouseEvent>

// The ending: a tall tile-map (":/maps/epilogue.txt") that the camera pans down while the
// credits scroll over it. Sea + hill at the top, the two trainers petting Giratina / Pikachu in
// the middle, a road at the bottom, then fade to black and "THE END".
//
// Public interface is unchanged from the old widget, so mainwindow.cpp needs no edits.
class CreditsWidget : public QWidget
{
    Q_OBJECT

public:
    explicit CreditsWidget(QWidget* parent = nullptr);

    void startCredits(int clearedCount = 5, int totalClues = 5);
    void stopCredits();
    void update(double dt);

    // Jumps to a moment of the finale (progress 0..1 of the camera pan, animation clock in
    // seconds). Handy for screenshots / tuning; not used by the game itself.
    void seekForPreview(double progress, double animSeconds);

signals:
    void finished();

protected:
    void paintEvent(QPaintEvent* event) override;
    void resizeEvent(QResizeEvent* event) override;
    void keyPressEvent(QKeyEvent* event) override;
    void keyReleaseEvent(QKeyEvent* event) override;
    void mousePressEvent(QMouseEvent* event) override;
    void mouseReleaseEvent(QMouseEvent* event) override;

private:
    enum class Phase { Pan, BlackHold, TheEnd };

    struct CreditEntry {
        enum Style { Logo, Header, Role, Name, Spacer };
        QString text;
        Style style;
    };

    struct MapObject {
        QChar kind;
        int row;
        int col;
    };

    // --- assets / map ---
    void loadAssets();
    bool loadMap();
    void buildBaseLayers();
    QString tileNameFor(int row, int col, int waterFrame) const;
    QChar terrainAt(int row, int col) const;     // clamps to the map, so edges "continue" off-screen
    void drawTile(QPainter& p, const QString& name, int x, int y) const;
    void drawMapObjects(QPainter& p) const;
    const QPixmap* objectPixmap(QChar kind) const;

    // --- credits text ---
    void buildCreditLines(int clearedCount, int totalClues);
    void layoutCredits();
    void drawCredits(QPainter& p) const;
    void drawTheEnd(QPainter& p) const;
    void drawHint(QPainter& p) const;

    // --- world drawing (logical, pixel-art resolution) ---
    void drawWorld(QPainter& p);
    void drawCloudShadows(QPainter& p) const;
    void drawActors(QPainter& p) const;
    void drawButterflies(QPainter& p) const;
    void drawWingulls(QPainter& p) const;
    void drawClouds(QPainter& p) const;
    void drawHeart(QPainter& p, int x, int y, double heartT) const;

    int  computeScale() const;
    double currentCamY(double viewH) const;

    // map
    QStringList m_terrain;
    QList<MapObject> m_objects;
    int m_cols = 0;
    int m_rows = 0;
    bool m_hasCell1 = false, m_hasCell2 = false, m_hasCellP = false, m_hasCellG = false;
    QPoint m_cell1, m_cell2, m_cellP, m_cellG;
    bool m_ready = false;

    // tiles / sprites
    QPixmap m_tileset;
    QHash<QString, QPoint> m_tileCoords;
    QPixmap m_base[4];                // whole map, one per water frame
    QPixmap m_treeBig, m_treePine, m_treeSmall, m_bush, m_rock, m_seaRock;
    QPixmap m_cloudA, m_cloudB, m_cloudShadowA, m_cloudShadowB;
    QList<QPixmap> m_t1Frames, m_t2Frames, m_pikaFrames, m_giraFrames;
    QList<QPixmap> m_heartFrames, m_wingFramesR, m_wingFramesL, m_butterflyFrames;
    QPixmap m_logoPix;

    // credits
    QList<CreditEntry> m_entries;
    QList<double> m_entryY;
    QList<double> m_entryH;
    double m_textH = 0.0;
    double m_textW = 0.0;
    double m_duration = 60.0;
    QPushButton* m_skipBtn = nullptr;

    // state
    bool m_active = false;
    bool m_fast = false;
    Phase m_phase = Phase::Pan;
    double m_progress = 0.0;          // 0..1 over the whole camera pan
    double m_phaseT = 0.0;            // seconds spent in BlackHold / TheEnd
    double m_time = 0.0;              // animation clock
    int m_scale = 3;                  // screen pixels per logical pixel
    QImage m_buffer;
};

#endif // CREDITSWIDGET_H