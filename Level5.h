#pragma once

#include <QObject>
#include <QGraphicsScene>
#include <QGraphicsPixmapItem>
#include <QGraphicsLineItem>
#include <QGraphicsSimpleTextItem>
#include <QGraphicsRectItem>
#include <QGraphicsEllipseItem>
#include <QList>
#include <QPoint>
#include <QPointF>
#include <QRectF>
#include <QStringList>

class Explorer;
class TileMap;

class Level5 : public QObject
{
    Q_OBJECT
public:
    enum class Phase {
        StudyPortal,      // Phase 1: Wizard Study + G-O-L-D pillars + Wormhole
        DistortionRift,   // Phase 2: Inverted controls + Reality-flip + Giratina Cutscene
        GiratinaCapture,  // Phase 3: Static front-facing Master Ball throw
        CollapsingEscape  // Phase 4: Crumbling islands dash back to Return Rift
    };

    struct Pillar {
        QPoint cell;
        int targetIndex = 0;
        bool locked = false;
        QGraphicsPixmapItem* item = nullptr;
    };

    struct Barrier {
        QPoint cell;
        bool isShadow = true;
        bool active = true;
        QGraphicsPixmapItem* item = nullptr;
    };

    struct PhaseBridge {
        QPoint cell;
        bool isAstral = true;
        QGraphicsPixmapItem* item = nullptr;
    };

    struct Beacon {
        QPoint cell;
        bool lit = false;
        QGraphicsPixmapItem* item = nullptr;
        QGraphicsEllipseItem* halo = nullptr;
    };

    struct VoidTendril {
        QPoint cell;
        int phaseOffsetMs = 0;
        QGraphicsPixmapItem* item = nullptr;
    };

    struct CollapsingTile {
        QPoint cell;
        int state = 0;      // 0 = intact, 1 = cracking, 2 = crumbling, 3 = void
        int timerMs = 0;    // time since crack started
        int triggerCol = 0; // column wave index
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

    // Debug jump to Phase 1..4 (triggered by F6..F9 or 1..4 in Level 5)
    void debugJumpToPhase(int phaseNumber);

    // Abilities: Trainer A (Espeon) = [E], Trainer B (Umbreon) = [Enter]
    void onEspeonAbility();
    void onUmbreonAbility();

    // Mouse input for Phase 3 static Master Ball throw (scene coordinates)
    void onMousePress(const QPointF& scenePos);
    void onMouseMove(const QPointF& scenePos);
    void onMouseRelease(const QPointF& scenePos);

    QList<QRectF> solidRects(bool entranceOpen = false, bool gateCleared = false) const;
    bool areControlsInverted() const { return m_phase == Phase::DistortionRift; }
    bool isMovementLocked() const {
        return m_phase == Phase::GiratinaCapture || m_p2CutsceneActive || m_p4CutsceneActive;
    }
    Phase currentPhase() const { return m_phase; }
    int mapPixelWidth() const;
    int mapPixelHeight() const;
    bool hasCameraOverride() const { return m_p2CutsceneActive || m_p4CutsceneActive; }
    QPointF cameraOverrideTarget() const {
        return m_p4CutsceneActive ? m_p4CameraTarget : m_p2CameraTarget;
    }

signals:
    void sigilLocked(int index, char letter);
    void portalOpened();
    void phaseChanged(Phase newPhase);
    void hazardDamaged(int amount);
    void dialogueRequested(const QString& speaker, const QString& text);
    void levelCompleted();

private:
    void clearPhaseObjects();
    void spawnAbilityVfx(const QString& sheetPath, const QPointF& pos);
    QPixmap buildMasterBallPixmap(int size) const;

    // Phase 1: Creepy Wizard Tower Study
    void enterPhase1();
    void updatePhase1(int dtMs);
    void updatePhase1Visuals();
    bool isPhase1CellBlocked(const QPoint& cell) const;

    // Phase 2: Distortion World
    void enterPhase2();
    void updatePhase2(int dtMs);
    void updatePhase2Visuals();
    void updatePhase2CutsceneOverlay();
    void shiftRealityState(bool toAstral);
    bool isPhase2CellSolidFloor(const QPoint& cell) const;

    // Phase 3: Static Front-Facing Giratina Capture
    void enterPhase3();
    void updatePhase3(int dtMs);
    void updatePhase3AimLine();
    void resetPhase3Ball();

    // Phase 4: Collapsing Rift Escape
    void enterPhase4();
    void updatePhase4(int dtMs);
    void updatePhase4Cutscene();
    void updatePhase4Visuals();
    bool isPhase4CellSolidFloor(const QPoint& cell) const;
    void shiftPhase4Reality(bool toAstral);

    QGraphicsScene* m_scene = nullptr;
    Explorer* m_trainerA = nullptr;
    Explorer* m_trainerB = nullptr;
    TileMap* m_map = nullptr;

    Phase m_phase = Phase::StudyPortal;
    int m_animMs = 0;
    int m_damageCooldownMs = 0;
    int m_mapCols = 15;
    int m_mapRows = 11;

    // --- Phase 1 State ---
    QPoint m_wormholeCell{7, 5};
    QGraphicsPixmapItem* m_wormholeItem = nullptr;

    QList<QPoint> m_socketCells;
    QList<QGraphicsPixmapItem*> m_socketItems;
    QList<Pillar> m_pillars;
    QList<Barrier> m_barriers;

    QList<QPoint> m_emberCells;
    QList<QGraphicsPixmapItem*> m_emberItems;
    QList<QPoint> m_hexCells;
    QList<QGraphicsPixmapItem*> m_hexItems;

    QList<QGraphicsItem*> m_phaseItems;

    int m_nextExpectedSigil = 0;
    bool m_portalOpen = false;
    int m_emberCycleMs = 0;
    bool m_transitioningToPhase2 = false;
    bool m_phase1IntroShown = false;

    // --- Phase 2 State ---
    QStringList m_p2Grid;
    bool m_realityIsAstral = true;
    QList<PhaseBridge> m_p2Bridges;
    QList<Beacon> m_p2Beacons;
    QList<VoidTendril> m_p2Tendrils;
    QGraphicsLineItem* m_tetherLine = nullptr;

    QPoint m_safeAnchorA{16, 11};
    QPoint m_safeAnchorB{16, 12};
    QPoint m_giratinaCell{3, 6};
    QPixmap m_giratinaFullPix;
    QGraphicsPixmapItem* m_summitRiftItem = nullptr;

    bool m_p2CutsceneActive = false;
    int m_p2CutsceneMs = 0;
    QPointF m_p2CameraStart;
    QPointF m_p2CameraTarget;
    QGraphicsPixmapItem* m_worldGiratinaItem = nullptr;
    QGraphicsRectItem* m_cutsceneBox = nullptr;
    QGraphicsPixmapItem* m_cutsceneGiratina = nullptr;
    QGraphicsPixmapItem* m_cutscenePortal = nullptr;
    QGraphicsSimpleTextItem* m_cutsceneCaption = nullptr;

    bool m_p2PortalActive = false;
    bool m_phase2IntroShown = false;
    bool m_transitioningToPhase3 = false;

    // --- Phase 3 State (Static Master Ball Capture) ---
    bool m_phase3IntroShown = false;
    QGraphicsPixmapItem* m_p3RiftItem = nullptr;
    QGraphicsPixmapItem* m_p3GiratinaItem = nullptr;
    QGraphicsEllipseItem* m_p3ShieldRing = nullptr;
    QGraphicsPixmapItem* m_p3BallItem = nullptr;
    QGraphicsLineItem* m_p3AimLine = nullptr;
    QGraphicsSimpleTextItem* m_p3StatusText = nullptr;

    QPointF m_p3GiratinaBasePos{180.0, 62.0};
    bool m_p3GiratinaPhased = false;
    QPointF m_p3BallStartPos{180.0, 212.0};
    QPointF m_p3BallPos{180.0, 212.0};
    QPointF m_p3BallVel{0.0, 0.0};
    bool m_p3Aiming = false;
    QPointF m_p3DragCurrent{180.0, 212.0};
    bool m_p3BallThrown = false;
    int m_p3FlightMs = 0;

    bool m_p3Shaking = false;
    int m_p3ShakeMs = 0;
    bool m_p3Caught = false;

    // --- Phase 4 State (Collapsing Rift Escape) ---
    QStringList m_p4Grid;
    QList<CollapsingTile> m_p4Tiles;
    QList<PhaseBridge> m_p4Bridges;
    bool m_p4RealityIsAstral = true;
    QPoint m_p4ReturnRiftCell{23, 8};
    QGraphicsPixmapItem* m_p4ReturnRiftItem = nullptr;
    QGraphicsLineItem* m_p4TetherLine = nullptr;

    bool m_p4CutsceneActive = false;
    int m_p4CutsceneMs = 0;
    QPointF m_p4CameraStart;
    QPointF m_p4CameraTarget;
    int m_p4CollapseWaveMs = 0;
    int m_p4CurrentCollapseCol = 3;
    bool m_p4Escaped = false;
};