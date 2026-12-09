#pragma once

#include <QObject>
#include <QGraphicsScene>
#include <QGraphicsPixmapItem>
#include <QList>
#include <QPoint>
#include <QPointF>
#include <QRectF>

class Explorer;
class TileMap;

class Level5 : public QObject
{
    Q_OBJECT
public:
    enum class Phase {
        StudyPortal,      // Phase 1: Wizard Study + G-O-L-D pillars + Wormhole
        DistortionRift,   // Phase 2: Inverted controls + Reality-flip + Tether
        GiratinaCapture,  // Phase 3: Static front-facing Master Ball throw
        CollapsingEscape  // Phase 4: Crumbling islands dash back to Return Rift
    };

    struct Pillar {
        QPoint cell;
        int targetIndex = 0; // 0=G, 1=O, 2=L, 3=D
        bool locked = false;
        QGraphicsPixmapItem* item = nullptr;
    };

    struct Barrier {
        QPoint cell;
        bool isShadow = true; // true = Umbreon clears [Enter], false = Espeon clears [E]
        bool active = true;
        QGraphicsPixmapItem* item = nullptr;
    };

    explicit Level5(QGraphicsScene* scene,
                    Explorer* trainerA,
                    Explorer* trainerB,
                    QObject* parent = nullptr);
    ~Level5() override;

    void start();
    void update(int dtMs);
    void requestClue();

    // Abilities: Trainer A (Espeon) = [E], Trainer B (Umbreon) = [Enter]
    void onEspeonAbility();
    void onUmbreonAbility();

    // Mouse input for Phase 3 static Master Ball throw
    void onMousePress(const QPointF& viewportPos);
    void onMouseMove(const QPointF& viewportPos);
    void onMouseRelease(const QPointF& viewportPos);

    // Collision & movement queries for GameWidget / Explorer
    QList<QRectF> solidRects(bool entranceOpen = false, bool gateCleared = false) const;
    bool areControlsInverted() const { return m_phase == Phase::DistortionRift; }
    Phase currentPhase() const { return m_phase; }

signals:
    void sigilLocked(int index, char letter);
    void portalOpened();
    void phaseChanged(Phase newPhase);
    void hazardDamaged(int amount);
    void dialogueRequested(const QString& speaker, const QString& text);
    void levelCompleted();

private:
    void clearPhaseObjects();

    // Phase 1: Creepy Wizard Tower Study
    void enterPhase1();
    void updatePhase1(int dtMs);
    void updatePhase1Visuals();
    bool isPhase1CellBlocked(const QPoint& cell) const;
    void spawnAbilityVfx(const QString& sheetPath, const QPointF& pos);

    // Phase 2: Distortion World (implemented next)
    void enterPhase2();
    void updatePhase2(int dtMs);

    // Phase 3: Static Giratina Capture (implemented in step 3)
    void enterPhase3();
    void updatePhase3(int dtMs);

    // Phase 4: Collapsing Rift Escape (implemented in step 4)
    void enterPhase4();
    void updatePhase4(int dtMs);

    QGraphicsScene* m_scene = nullptr;
    Explorer* m_trainerA = nullptr; // Espeon
    Explorer* m_trainerB = nullptr; // Umbreon
    TileMap* m_map = nullptr;

    Phase m_phase = Phase::StudyPortal;
    int m_animMs = 0;
    int m_damageCooldownMs = 0;

    // --- Phase 1 State ---
    QPoint m_wormholeCell{10, 7};
    QGraphicsPixmapItem* m_wormholeItem = nullptr;

    QList<QPoint> m_socketCells;
    QList<QGraphicsPixmapItem*> m_socketItems;
    QList<Pillar> m_pillars;
    QList<Barrier> m_barriers;

    QList<QPoint> m_emberCells;
    QList<QGraphicsPixmapItem*> m_emberItems;
    QList<QPoint> m_hexCells;
    QList<QGraphicsPixmapItem*> m_hexItems;

    QList<QGraphicsItem*> m_phaseItems; // Tracks furniture, books & props for clean phase switch

    int m_nextExpectedSigil = 0; // Must lock G (0) -> O (1) -> L (2) -> D (3)
    bool m_portalOpen = false;
    int m_emberCycleMs = 0;
    bool m_transitioningToPhase2 = false;
    bool m_phase1IntroShown = false;
};