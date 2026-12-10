#include "Level5.h"
#include "Explorer.h"
#include "TileMap.h"

#include <QBrush>
#include <QFile>
#include <QFont>
#include <QGraphicsView>
#include <QPainter>
#include <QPen>
#include <QPixmap>
#include <QTextStream>
#include <QTimer>
#include <QtMath>

namespace {
constexpr int kTile = TileMap::TileSize; // 24 px
}

Level5::Level5(QGraphicsScene* scene,
               Explorer* trainerA,
               Explorer* trainerB,
               QObject* parent)
    : QObject(parent)
    , m_scene(scene)
    , m_trainerA(trainerA)
    , m_trainerB(trainerB)
{
}

Level5::~Level5()
{
    clearPhaseObjects();
}

int Level5::mapPixelWidth() const
{
    return m_mapCols * kTile;
}

int Level5::mapPixelHeight() const
{
    return m_mapRows * kTile;
}

void Level5::start()
{
    if (m_trainerA)
        m_trainerA->setSpriteSheet(QStringLiteral(":/sprites/trainer1_lvl5.png"));
    if (m_trainerB)
        m_trainerB->setSpriteSheet(QStringLiteral(":/sprites/trainer2_lvl5.png"));

    enterPhase1();
}

void Level5::debugJumpToPhase(int phaseNumber)
{
    switch (phaseNumber) {
    case 1:
        enterPhase1();
        break;
    case 2:
        enterPhase2();
        break;
    case 3:
        enterPhase3();
        break;
    case 4:
        enterPhase4();
        break;
    default:
        break;
    }
}

void Level5::clearPhaseObjects()
{
    for (QGraphicsItem* item : m_phaseItems) {
        if (item && m_scene)
            m_scene->removeItem(item);
        delete item;
    }
    m_phaseItems.clear();

    m_wormholeItem = nullptr;
    m_socketCells.clear();
    m_socketItems.clear();
    m_pillars.clear();
    m_barriers.clear();
    m_emberCells.clear();
    m_emberItems.clear();
    m_hexCells.clear();
    m_hexItems.clear();

    m_p2Grid.clear();
    m_p2Bridges.clear();
    m_p2Beacons.clear();
    m_p2Tendrils.clear();
    m_tetherLine = nullptr;
    m_summitRiftItem = nullptr;
    m_worldGiratinaItem = nullptr;

    m_p3RiftItem = nullptr;
    m_p3GiratinaItem = nullptr;
    m_p3ShieldRing = nullptr;
    m_p3BallItem = nullptr;
    m_p3AimLine = nullptr;
    m_p3StatusText = nullptr;

    delete m_map;
    m_map = nullptr;

    m_p4Grid.clear();
    m_p4Tiles.clear();
    m_p4Bridges.clear();
    m_p4ReturnRiftItem = nullptr;
    m_p4TetherLine = nullptr;
    m_p4CutsceneActive = false;
    m_p4Escaped = false;
}

void Level5::update(int dtMs)
{
    m_animMs += dtMs;
    if (m_damageCooldownMs > 0)
        m_damageCooldownMs = qMax(0, m_damageCooldownMs - dtMs);

    switch (m_phase) {
    case Phase::StudyPortal:
        updatePhase1(dtMs);
        break;
    case Phase::DistortionRift:
        updatePhase2(dtMs);
        break;
    case Phase::GiratinaCapture:
        updatePhase3(dtMs);
        break;
    case Phase::CollapsingEscape:
        updatePhase4(dtMs);
        break;
    }
}

QList<QRectF> Level5::solidRects(bool entranceOpen, bool gateCleared) const
{
    QList<QRectF> rects;

    if (m_phase == Phase::StudyPortal) {
        if (m_map)
            rects = m_map->solidRects(entranceOpen, gateCleared);

        rects.append(QRectF(1 * kTile, 1 * kTile, 3 * kTile, 2 * kTile));
        rects.append(QRectF(12 * kTile, 2 * kTile, 2 * kTile, 3 * kTile));

        for (const auto& b : m_barriers) {
            if (b.active)
                rects.append(QRectF(b.cell.x() * kTile, b.cell.y() * kTile, kTile, kTile));
        }

        for (const auto& p : m_pillars) {
            if (!p.locked)
                rects.append(QRectF(p.cell.x() * kTile, p.cell.y() * kTile, kTile, kTile));
        }
        return rects;
    }

    if (m_phase == Phase::DistortionRift) {
        for (int r = 0; r < m_mapRows; ++r) {
            for (int c = 0; c < m_mapCols; ++c) {
                if (!isPhase2CellSolidFloor(QPoint(c, r))) {
                    rects.append(QRectF(c * kTile, r * kTile, kTile, kTile));
                }
            }
        }
        return rects;
    }

    if (m_phase == Phase::GiratinaCapture) {
        // Lock trainers inside the Phase 3 arena (no walking out of map)
        rects.append(QRectF(-kTile, -kTile, mapPixelWidth() + 2 * kTile, kTile));
        rects.append(QRectF(-kTile, mapPixelHeight(), mapPixelWidth() + 2 * kTile, kTile));
        rects.append(QRectF(-kTile, 0, kTile, mapPixelHeight()));
        rects.append(QRectF(mapPixelWidth(), 0, kTile, mapPixelHeight()));
        return rects;
    }

    if (m_phase == Phase::CollapsingEscape) {
        for (int r = 0; r < m_mapRows; ++r) {
            for (int c = 0; c < m_mapCols; ++c) {
                if (!isPhase4CellSolidFloor(QPoint(c, r))) {
                    rects.append(QRectF(c * kTile, r * kTile, kTile, kTile));
                }
            }
        }
        return rects;
    }

    return rects;
}

void Level5::spawnAbilityVfx(const QString& sheetPath, const QPointF& pos)
{
    if (!m_scene)
        return;

    const QPixmap sheet(sheetPath);
    if (sheet.isNull())
        return;

    const int frameW = qMin(kTile, sheet.width());
    const int frameH = qMin(kTile, sheet.height());
    const int frameCount = qMax(1, sheet.width() / qMax(1, frameW));

    auto* fxItem = m_scene->addPixmap(sheet.copy(0, 0, frameW, frameH));
    fxItem->setPos(pos);
    fxItem->setZValue(9);
    m_phaseItems.append(fxItem);

    for (int f = 1; f < qMin(4, frameCount); ++f) {
        QTimer::singleShot(f * 75, this, [this, fxItem, sheet, f, frameW, frameH]() {
            if (m_phaseItems.contains(fxItem))
                fxItem->setPixmap(sheet.copy(f * frameW, 0, frameW, frameH));
        });
    }
    QTimer::singleShot(320, this, [this, fxItem]() {
        if (!m_phaseItems.removeOne(fxItem))
            return;                 // a phase change already deleted it
        m_scene->removeItem(fxItem);
        delete fxItem;
    });
}

QPixmap Level5::buildMasterBallPixmap(int size) const
{
    QPixmap pm(size, size);
    pm.fill(Qt::transparent);
    QPainter p(&pm);
    p.setRenderHint(QPainter::Antialiasing, true);

    const QRectF r(1.5, 1.5, size - 3.0, size - 3.0);
    // Bottom white hemisphere
    p.setPen(QPen(QColor("#1a1a2e"), 1.5));
    p.setBrush(QColor("#f8f9fa"));
    p.drawEllipse(r);

    // Top Master Ball purple hemisphere
    p.setBrush(QColor("#6c3483"));
    p.drawChord(r, 0, 180 * 16);

    // Two iconic magenta shoulder bumps
    p.setPen(Qt::NoPen);
    p.setBrush(QColor("#e84393"));
    p.drawEllipse(QRectF(size * 0.16, size * 0.18, size * 0.22, size * 0.18));
    p.drawEllipse(QRectF(size * 0.62, size * 0.18, size * 0.22, size * 0.18));

    // White 'M' emblem on top
    p.setPen(QPen(Qt::white, qMax(1.2, size * 0.08)));
    const qreal midX = size * 0.5;
    const qreal topY = size * 0.20;
    const qreal botY = size * 0.38;
    p.drawLine(QPointF(midX - size * 0.13, botY), QPointF(midX - size * 0.13, topY));
    p.drawLine(QPointF(midX - size * 0.13, topY), QPointF(midX, botY - 1.0));
    p.drawLine(QPointF(midX, botY - 1.0), QPointF(midX + size * 0.13, topY));
    p.drawLine(QPointF(midX + size * 0.13, topY), QPointF(midX + size * 0.13, botY));

    // Center black band & release button
    p.setPen(QPen(QColor("#111111"), qMax(1.8, size * 0.11)));
    p.drawLine(QPointF(2.0, size * 0.5), QPointF(size - 2.0, size * 0.5));

    const qreal btnR = size * 0.16;
    p.setPen(QPen(QColor("#111111"), 1.5));
    p.setBrush(Qt::white);
    p.drawEllipse(QPointF(midX, size * 0.5), btnR, btnR);
    p.end();
    return pm;
}

// =============================================================================
// PHASE 1: CREEPY WIZARD TOWER STUDY & WORMHOLE SUMMONING PUZZLE
// =============================================================================
void Level5::enterPhase1()
{
    clearPhaseObjects();
    m_phase = Phase::StudyPortal;
    m_mapCols = 15;
    m_mapRows = 11;
    m_nextExpectedSigil = 0;
    m_portalOpen = false;
    m_emberCycleMs = 0;
    m_transitioningToPhase2 = false;
    m_phase1IntroShown = false;

    if (m_scene) {
        m_scene->setBackgroundBrush(Qt::black);
        m_scene->setSceneRect(0, 0, mapPixelWidth(), mapPixelHeight());
    }

    if (m_trainerA) {
        m_trainerA->setSpriteSheet(QStringLiteral(":/sprites/trainer1_lvl5.png"));
        m_trainerA->setGridPosition(5, 8);
        m_trainerA->setFacing(Explorer::Up);
    }
    if (m_trainerB) {
        m_trainerB->setSpriteSheet(QStringLiteral(":/sprites/trainer2_lvl5.png"));
        m_trainerB->setGridPosition(9, 8);
        m_trainerB->setFacing(Explorer::Up);
    }

    m_map = new TileMap(m_scene,
                        QStringLiteral(":/maps/level5_phase1.txt"),
                        QStringLiteral("wizard_"));

    auto addProp = [this](const QPixmap& pix, qreal x, qreal y, qreal z) -> QGraphicsPixmapItem* {
        auto* item = m_scene->addPixmap(pix);
        item->setPos(x, y);
        item->setZValue(z);
        m_phaseItems.append(item);
        return item;
    };

    addProp(QPixmap(QStringLiteral(":/sprites/wizard_bookcase.png")), 1 * kTile, 1 * kTile, 3);
    addProp(QPixmap(QStringLiteral(":/sprites/wizard_desk.png")), 12 * kTile, 2 * kTile, 3);

    const QPixmap booksSheet(QStringLiteral(":/sprites/floor_books.png"));
    struct BookSpot { int col; int row; int variant; };
    const QList<BookSpot> bookSpots = {
                                        {2, 3, 2}, {3, 3, 3}, {1, 4, 0}, {4, 2, 1}, {11, 5, 1}, {12, 6, 3},
                                        };
    for (const auto& bs : bookSpots) {
        addProp(booksSheet.copy(bs.variant * kTile, 0, kTile, kTile),
                bs.col * kTile, bs.row * kTile, 1);
    }

    m_wormholeCell = QPoint(7, 5);
    const QPixmap portalSheet(QStringLiteral(":/sprites/distortion_portal.png"));
    m_wormholeItem = addProp(portalSheet.copy(0, 0, 48, 48),
                             m_wormholeCell.x() * kTile - 12,
                             m_wormholeCell.y() * kTile - 12,
                             2);

    m_socketCells = { QPoint(7, 3), QPoint(9, 5), QPoint(7, 7), QPoint(5, 5) };
    static constexpr char kLetters[4] = {'G', 'O', 'L', 'D'};
    for (int i = 0; i < 4; ++i) {
        auto* ring = m_scene->addEllipse(2, 2, kTile - 4, kTile - 4,
                                         QPen(QColor("#f1c40f"), 2, Qt::DashLine),
                                         QBrush(QColor(241, 196, 15, 35)));
        ring->setPos(m_socketCells[i].x() * kTile, m_socketCells[i].y() * kTile);
        ring->setZValue(1);
        m_phaseItems.append(ring);

        auto* sockLbl = m_scene->addSimpleText(QString(QChar(kLetters[i])));
        QFont sf = sockLbl->font();
        sf.setBold(true);
        sf.setPixelSize(10);
        sockLbl->setFont(sf);
        sockLbl->setBrush(QBrush(QColor(241, 196, 15, 160)));
        sockLbl->setParentItem(ring);
        const QRectF sb = sockLbl->boundingRect();
        sockLbl->setPos((kTile - sb.width()) / 2.0, (kTile - sb.height()) / 2.0 - 1.0);
    }

    const QList<QPoint> initialPillars = {
        QPoint(6, 2), QPoint(10, 4), QPoint(8, 8), QPoint(4, 6),
    };
    const QPixmap pillarSheet(QStringLiteral(":/sprites/astral_pillar.png"));
    for (int i = 0; i < 4; ++i) {
        Pillar p;
        p.cell = initialPillars[i];
        p.targetIndex = i;
        p.item = addProp(pillarSheet.copy(0, 0, kTile, kTile),
                         p.cell.x() * kTile, p.cell.y() * kTile, 4);

        auto* lbl = m_scene->addSimpleText(QString(QChar(kLetters[i])));
        QFont f = lbl->font();
        f.setBold(true);
        f.setPixelSize(11);
        lbl->setFont(f);
        lbl->setBrush(QBrush(QColor("#ffde12")));
        lbl->setParentItem(p.item);
        const QRectF b = lbl->boundingRect();
        lbl->setPos((kTile - b.width()) / 2.0, (kTile - b.height()) / 2.0 - 2.0);

        m_pillars.append(p);
    }

    const QPixmap barrierSheet(QStringLiteral(":/sprites/rift_barriers.png"));
    const QList<QPoint> shadowCells = { QPoint(10, 5), QPoint(7, 7) };
    const QList<QPoint> astralCells = { QPoint(4, 5),  QPoint(7, 3) };

    for (const QPoint& c : shadowCells) {
        Barrier b;
        b.cell = c;
        b.isShadow = true;
        b.item = addProp(barrierSheet.copy(0, 0, kTile, kTile),
                         c.x() * kTile, c.y() * kTile, 3);
        m_barriers.append(b);
    }
    for (const QPoint& c : astralCells) {
        Barrier b;
        b.cell = c;
        b.isShadow = false;
        b.item = addProp(barrierSheet.copy(2 * kTile, 0, kTile, kTile),
                         c.x() * kTile, c.y() * kTile, 3);
        m_barriers.append(b);
    }

    m_emberCells = { QPoint(5, 3), QPoint(9, 7) };
    const QPixmap emberSheet(QStringLiteral(":/sprites/rune_trap_fire.png"));
    for (const QPoint& c : m_emberCells) {
        m_emberItems.append(addProp(emberSheet.copy(0, 0, kTile, kTile),
                                    c.x() * kTile, c.y() * kTile, 1));
    }

    m_hexCells = { QPoint(9, 3), QPoint(5, 7) };
    const QPixmap hexSheet(QStringLiteral(":/sprites/rune_trap_curse.png"));
    for (int i = 0; i < m_hexCells.size(); ++i) {
        const int variantOffset = (i % 2) * 2;
        m_hexItems.append(addProp(hexSheet.copy(variantOffset * kTile, 0, kTile, kTile),
                                  m_hexCells[i].x() * kTile, m_hexCells[i].y() * kTile, 1));
    }

    emit phaseChanged(m_phase);
}

bool Level5::isPhase1CellBlocked(const QPoint& cell) const
{
    if (cell.x() <= 0 || cell.x() >= 14 || cell.y() <= 0 || cell.y() >= 10)
        return true;

    if (cell.x() >= 1 && cell.x() <= 3 && cell.y() >= 1 && cell.y() <= 2)
        return true;
    if (cell.x() >= 12 && cell.x() <= 13 && cell.y() >= 2 && cell.y() <= 4)
        return true;

    if (cell == m_wormholeCell)
        return true;

    for (int i = 0; i < m_socketCells.size(); ++i) {
        if (cell == m_socketCells[i] && i != m_nextExpectedSigil)
            return true;
    }

    for (const auto& b : m_barriers) {
        if (b.active && b.cell == cell)
            return true;
    }
    for (const auto& p : m_pillars) {
        if (p.cell == cell)
            return true;
    }
    return false;
}

void Level5::onEspeonAbility()
{
    if (!m_trainerA)
        return;

    const QPointF pos = m_trainerA->pos();
    spawnAbilityVfx(QStringLiteral(":/fx/espeon_psychic_fx.png"), pos);

    if (m_phase == Phase::StudyPortal) {
        const QPoint origin = m_trainerA->gridCell();
        const QPoint otherCell = m_trainerB ? m_trainerB->gridCell() : QPoint(-1, -1);

        for (auto& b : m_barriers) {
            if (b.active && !b.isShadow && (b.cell - origin).manhattanLength() <= 2) {
                b.active = false;
                b.item->setVisible(false);
            }
        }

        static constexpr char kLetters[4] = {'G', 'O', 'L', 'D'};
        for (auto& p : m_pillars) {
            if (p.locked)
                continue;

            const QPoint delta = p.cell - origin;
            if (delta.manhattanLength() <= 2 && (delta.x() == 0 || delta.y() == 0) && delta != QPoint(0, 0)) {
                const QPoint dir(delta.x() == 0 ? 0 : (delta.x() > 0 ? 1 : -1),
                                 delta.y() == 0 ? 0 : (delta.y() > 0 ? 1 : -1));
                const QPoint pushCell = p.cell + dir;
                const QPoint pullCell = p.cell - dir;
                QPoint nextCell = p.cell;
                bool swapWithEspeon = false;

                if (!isPhase1CellBlocked(pushCell) && pushCell != otherCell) {
                    nextCell = pushCell;
                } else if (pullCell != origin && pullCell != otherCell && !isPhase1CellBlocked(pullCell)) {
                    nextCell = pullCell;
                } else if (pullCell == origin) {
                    nextCell = origin;
                    swapWithEspeon = true;
                } else {
                    continue;
                }

                if (m_nextExpectedSigil < m_socketCells.size() &&
                    nextCell == m_socketCells[m_nextExpectedSigil] &&
                    p.targetIndex != m_nextExpectedSigil) {
                    emit dialogueRequested(
                        QStringLiteral("UNOWN INSCRIPTION"),
                        QStringLiteral("The socket rejects Pillar %1! Lock Pillar %2 first (Order: G → O → L → D).")
                            .arg(QChar(kLetters[p.targetIndex]))
                            .arg(QChar(kLetters[m_nextExpectedSigil])));
                    break;
                }

                const QPoint oldPillarCell = p.cell;
                p.cell = nextCell;
                p.item->setPos(p.cell.x() * kTile, p.cell.y() * kTile);

                if (swapWithEspeon)
                    m_trainerA->placeAt(oldPillarCell.x(), oldPillarCell.y());

                if (p.targetIndex == m_nextExpectedSigil &&
                    m_nextExpectedSigil < m_socketCells.size() &&
                    p.cell == m_socketCells[m_nextExpectedSigil]) {
                    p.locked = true;

                    for (QGraphicsItem* child : p.item->childItems()) {
                        if (auto* txt = qgraphicsitem_cast<QGraphicsSimpleTextItem*>(child))
                            txt->setBrush(QBrush(QColor("#2ecc71")));
                    }

                    emit sigilLocked(m_nextExpectedSigil, kLetters[m_nextExpectedSigil]);
                    ++m_nextExpectedSigil;

                    if (m_nextExpectedSigil >= 4 && !m_portalOpen) {
                        m_portalOpen = true;
                        emit portalOpened();
                        emit dialogueRequested(
                            QStringLiteral("DIMENSIONAL RIFT"),
                            QStringLiteral("All four Unown Sigils resonate! The Wormhole to the Distortion World has torn open—step inside together!"));
                    }
                }
                break;
            }
        }
        return;
    }

    if (m_phase == Phase::DistortionRift && !m_p2CutsceneActive) {
        spawnAbilityVfx(QStringLiteral(":/fx/distortion_wave_fx.png"), pos);
        shiftRealityState(true);

        const QPoint origin = m_trainerA->gridCell(); // (m_trainerB in onUmbreonAbility)
        bool anyNewLit = false;
        int litNow = 0;
        for (auto& beacon : m_p2Beacons) {
            if (!beacon.lit && (beacon.cell - origin).manhattanLength() <= 1) {
                beacon.lit = true;
                anyNewLit = true;
            }
            if (beacon.lit)
                ++litNow;
        }
        updatePhase2Visuals();
        if (anyNewLit && litNow < m_p2Beacons.size()) {
            emit dialogueRequested(
                QStringLiteral("DIMENSIONAL BEACON"),
                QStringLiteral("Beacon ignited (%1/%2)!").arg(litNow).arg(m_p2Beacons.size()));
        }
    }

    if (m_phase == Phase::CollapsingEscape && !m_p4CutsceneActive) {
        spawnAbilityVfx(QStringLiteral(":/fx/distortion_wave_fx.png"), pos);
        shiftPhase4Reality(true);
    }
}

void Level5::onUmbreonAbility()
{
    if (!m_trainerB)
        return;

    const QPointF pos = m_trainerB->pos();
    spawnAbilityVfx(QStringLiteral(":/fx/umbreon_darkpulse_fx.png"), pos);

    if (m_phase == Phase::StudyPortal) {
        const QPoint origin = m_trainerB->gridCell();
        for (auto& b : m_barriers) {
            if (b.active && b.isShadow && (b.cell - origin).manhattanLength() <= 2) {
                b.active = false;
                b.item->setVisible(false);
            }
        }
        return;
    }

    if (m_phase == Phase::DistortionRift && !m_p2CutsceneActive) {
        spawnAbilityVfx(QStringLiteral(":/fx/distortion_wave_fx.png"), pos);
        shiftRealityState(false);

        const QPoint origin = m_trainerB->gridCell();
        bool anyNewLit = false;
        int litNow = 0;
        for (auto& beacon : m_p2Beacons) {
            if (!beacon.lit && (beacon.cell - origin).manhattanLength() <= 1) {
                beacon.lit = true;
                anyNewLit = true;
            }
            if (beacon.lit)
                ++litNow;
        }
        updatePhase2Visuals();
        if (anyNewLit && litNow < m_p2Beacons.size()) {
            emit dialogueRequested(
                QStringLiteral("DIMENSIONAL BEACON"),
                QStringLiteral("Beacon ignited (%1/%2)!").arg(litNow).arg(m_p2Beacons.size()));
        }
    }

    if (m_phase == Phase::CollapsingEscape && !m_p4CutsceneActive) {
        spawnAbilityVfx(QStringLiteral(":/fx/distortion_wave_fx.png"), pos);
        shiftPhase4Reality(false);
    }
}

void Level5::updatePhase1(int dtMs)
{
    if (!m_phase1IntroShown) {
        m_phase1IntroShown = true;
        emit dialogueRequested(
            QStringLiteral("UNOWN INSCRIPTION"),
            QStringLiteral("Chamber V: The Arcane Study.\nUmbreon [Enter] dispels Shadow wards; Espeon [E] dispels Gold wards and moves Astral Pillars.\nSlot the pillars into G → O → L → D in order to open the rift!"));
        return;
    }

    m_emberCycleMs = (m_emberCycleMs + dtMs) % 3600;
    updatePhase1Visuals();

    if (!m_trainerA || !m_trainerB || m_transitioningToPhase2)
        return;

    const QPoint cellA = m_trainerA->gridCell();
    const QPoint cellB = m_trainerB->gridCell();

    const bool emberBursting = (m_emberCycleMs >= 2600);
    if (m_damageCooldownMs == 0) {
        const bool hitHex = m_hexCells.contains(cellA) || m_hexCells.contains(cellB);
        const bool hitEmber = emberBursting && (m_emberCells.contains(cellA) || m_emberCells.contains(cellB));
        if (hitHex || hitEmber) {
            m_damageCooldownMs = 1100;
            emit hazardDamaged(10);
        }
    }

    if (m_portalOpen &&
        (cellA - m_wormholeCell).manhattanLength() <= 1 &&
        (cellB - m_wormholeCell).manhattanLength() <= 1) {
        m_transitioningToPhase2 = true;
        enterPhase2();
    }
}

void Level5::updatePhase1Visuals()
{
    const int animFrame = m_animMs / 180;

    if (m_wormholeItem) {
        const QPixmap portalSheet(QStringLiteral(":/sprites/distortion_portal.png"));
        const int f = m_portalOpen ? (1 + (animFrame % 3)) : 0;
        m_wormholeItem->setPixmap(portalSheet.copy(f * 48, 0, 48, 48));
    }

    const QPixmap barrierSheet(QStringLiteral(":/sprites/rift_barriers.png"));
    for (const auto& b : m_barriers) {
        if (!b.active || !b.item)
            continue;
        const int base = b.isShadow ? 0 : 2;
        b.item->setPixmap(barrierSheet.copy((base + (animFrame % 2)) * kTile, 0, kTile, kTile));
    }

    const int emberFrame = (m_emberCycleMs < 1800) ? 0 : (m_emberCycleMs < 2600 ? 1 : 2);
    const QPixmap emberSheet(QStringLiteral(":/sprites/rune_trap_fire.png"));
    for (auto* item : m_emberItems) {
        if (item)
            item->setPixmap(emberSheet.copy(emberFrame * kTile, 0, kTile, kTile));
    }

    const QPixmap hexSheet(QStringLiteral(":/sprites/rune_trap_curse.png"));
    for (int i = 0; i < m_hexItems.size(); ++i) {
        if (m_hexItems[i]) {
            const int f = (i % 2) * 2 + (animFrame % 2);
            m_hexItems[i]->setPixmap(hexSheet.copy(f * kTile, 0, kTile, kTile));
        }
    }
}

// =============================================================================
// PHASE 2: DISTORTION WORLD (FLOATING ISLANDS + CENTERED GIRATINA CUTSCENE)
// =============================================================================
void Level5::enterPhase2()
{
    clearPhaseObjects();
    m_phase = Phase::DistortionRift;
    m_realityIsAstral = true;
    m_p2PortalActive = false;
    m_phase2IntroShown = false;
    m_transitioningToPhase3 = false;

    QFile file(QStringLiteral(":/maps/level5_phase2.txt"));
    if (file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        QTextStream in(&file);
        while (!in.atEnd()) {
            const QString line = in.readLine().trimmed();
            if (!line.isEmpty())
                m_p2Grid.append(line);
        }
    }
    if (m_p2Grid.isEmpty())
        return;

    m_mapRows = m_p2Grid.size();
    m_mapCols = m_p2Grid[0].size();

    if (m_scene) {
        m_scene->setBackgroundBrush(Qt::black);
        m_scene->setSceneRect(0, 0, mapPixelWidth(), mapPixelHeight());
        for (QGraphicsView* v : m_scene->views()) {
            v->setSceneRect(m_scene->sceneRect());
        }
    }

    QPixmap distTiles(QStringLiteral(":/sprites/distortion_tiles.png"));
    if (distTiles.isNull())
        distTiles.load(QStringLiteral(":/tiles/distortion_tiles.png"));

    QPixmap islandCanvas(mapPixelWidth(), mapPixelHeight());
    islandCanvas.fill(Qt::black);
    QPainter painter(&islandCanvas);

    for (int r = 0; r < m_mapRows; ++r) {
        for (int c = 0; c < m_mapCols; ++c) {
            const char ch = (c < m_p2Grid[r].size()) ? m_p2Grid[r][c].toLatin1() : '.';
            const int px = c * kTile;
            const int py = r * kTile;

            if (ch == '.') {
                if ((r * 17 + c * 11) % 9 == 0) {
                    painter.setPen(QColor(135, 115, 200, 120));
                    painter.drawPoint(px + ((c * 7) % 18) + 3, py + ((r * 13) % 18) + 3);
                }
                continue;
            }

            const QPoint cell(c, r);
            if (ch == 'A') {
                m_safeAnchorA = cell;
            } else if (ch == 'B') {
                m_safeAnchorB = cell;
            } else if (ch == 'b') {
                PhaseBridge br;
                br.cell = cell;
                br.isAstral = (r >= 8);
                m_p2Bridges.append(br);
            } else if (ch == '1' || ch == '2' || ch == 'X' || ch == 'K' || ch == 'C' || ch == 'L') {
                Beacon bc;
                bc.cell = cell;
                m_p2Beacons.append(bc);
            } else if (ch == 'T' || ch == 'P' || ch == 'H') {
                VoidTendril vt;
                vt.cell = cell;
                vt.phaseOffsetMs = (c * 310 + r * 170) % 2400;
                m_p2Tendrils.append(vt);
            } else if (ch == 'R') {
                m_giratinaCell = cell;
            }

            if (ch != 'b') {
                if (!distTiles.isNull() && distTiles.width() >= kTile && distTiles.height() >= kTile) {
                    const int cleanCols = qBound(1, distTiles.width() / kTile, 3);
                    const int tileIdx = (r + c) % cleanCols;
                    painter.drawPixmap(px, py, distTiles.copy(tileIdx * kTile, 0, kTile, kTile));
                } else {
                    painter.fillRect(px, py, kTile, kTile, QColor("#181426"));
                    painter.setPen(QPen(QColor("#3d3163"), 1));
                    painter.drawRect(px, py, kTile - 1, kTile - 1);
                }
            }
        }
    }
    painter.end();

    auto* bgItem = m_scene->addPixmap(islandCanvas);
    bgItem->setPos(0, 0);
    bgItem->setZValue(0);
    m_phaseItems.append(bgItem);

    auto addProp = [this](const QPixmap& pix, qreal x, qreal y, qreal z) -> QGraphicsPixmapItem* {
        auto* item = m_scene->addPixmap(pix);
        item->setPos(x, y);
        item->setZValue(z);
        m_phaseItems.append(item);
        return item;
    };

    const QPixmap bridgeSheet(QStringLiteral(":/sprites/astral_bridge.png"));
    for (auto& br : m_p2Bridges) {
        QPixmap pix(kTile, kTile);
        if (!bridgeSheet.isNull() && bridgeSheet.width() >= kTile && bridgeSheet.height() >= kTile) {
            const int cols = qMax(1, bridgeSheet.width() / kTile);
            const int idx = br.isAstral ? 0 : qMin(2, cols - 1);
            pix = bridgeSheet.copy(idx * kTile, 0, kTile, kTile);
        } else {
            pix.fill(br.isAstral ? QColor("#d4ac0d") : QColor("#7d3c98"));
        }
        br.item = addProp(pix, br.cell.x() * kTile, br.cell.y() * kTile, 1.5);
    }

    const QPixmap beaconSheet(QStringLiteral(":/sprites/dimensional_beacon.png"));
    for (auto& bc : m_p2Beacons) {
        bc.halo = m_scene->addEllipse(-3, -3, kTile + 6, kTile + 6,
                                      QPen(QColor("#00f5d4"), 2),
                                      QBrush(QColor(0, 245, 212, 45)));
        bc.halo->setPos(bc.cell.x() * kTile, bc.cell.y() * kTile);
        bc.halo->setZValue(2.0);
        m_phaseItems.append(bc.halo);

        QPixmap pix(kTile, kTile);
        if (!beaconSheet.isNull() && beaconSheet.width() >= kTile && beaconSheet.height() >= kTile)
            pix = beaconSheet.copy(0, 0, kTile, kTile);
        else
            pix.fill(QColor("#00bbf9"));
        bc.item = addProp(pix, bc.cell.x() * kTile, bc.cell.y() * kTile, 2.5);
    }

    const QPixmap tendrilSheet(QStringLiteral(":/sprites/void_tendril.png"));
    for (auto& vt : m_p2Tendrils) {
        QPixmap pix(kTile, kTile);
        if (!tendrilSheet.isNull() && tendrilSheet.width() >= kTile && tendrilSheet.height() >= kTile)
            pix = tendrilSheet.copy(0, 0, kTile, kTile);
        else
            pix.fill(QColor("#c0392b"));
        vt.item = addProp(pix, vt.cell.x() * kTile, vt.cell.y() * kTile, 2.5);
    }

    // Rift Portal at 'R' on West island (appears after Giratina summons it)
    // Preload full Giratina sprite BEFORE creating m_worldGiratinaItem
    QPixmap rawGiratina(QStringLiteral(":/sprites/Giratina.png"));
    if (!rawGiratina.isNull()) {
        if (rawGiratina.width() >= rawGiratina.height() * 2) {
            rawGiratina = rawGiratina.copy(0, 0, rawGiratina.height(), rawGiratina.height());
        }
        m_giratinaFullPix = rawGiratina.scaled(84, 84, Qt::KeepAspectRatio, Qt::SmoothTransformation);
    }

    // Rift Portal at 'R' on West island (appears after Giratina summons it)
    const QPixmap summitPortalSheet(QStringLiteral(":/sprites/rift_portal.png"));
    if (!summitPortalSheet.isNull()) {
        const int pw = qMin(48, summitPortalSheet.width());
        const int ph = qMin(48, summitPortalSheet.height());
        m_summitRiftItem = addProp(summitPortalSheet.copy(0, 0, pw, ph),
                                   m_giratinaCell.x() * kTile + (kTile - pw) / 2.0,
                                   m_giratinaCell.y() * kTile + (kTile - ph) / 2.0,
                                   3.0);
        m_summitRiftItem->setVisible(false);
    }

    if (!m_giratinaFullPix.isNull() && m_scene) {
        m_worldGiratinaItem = m_scene->addPixmap(m_giratinaFullPix);
        m_worldGiratinaItem->setPos(
            m_giratinaCell.x() * kTile + (kTile - m_giratinaFullPix.width()) / 2.0,
            m_giratinaCell.y() * kTile - m_giratinaFullPix.height() + 14.0);
        m_worldGiratinaItem->setZValue(6.0);
        m_worldGiratinaItem->setTransformOriginPoint(m_giratinaFullPix.width() / 2.0,
                                                     m_giratinaFullPix.height() / 2.0);
        m_worldGiratinaItem->setVisible(false);
        m_phaseItems.append(m_worldGiratinaItem);
    }

    // Preload full Giratina sprite for the animated cutscene & Phase 3


    // Centered Animated Cutscene Frame (positioned over the active camera view when triggered!)
    m_cutsceneBox = m_scene->addRect(0, 0, 260, 145,
                                     QPen(QColor("#a55eea"), 2),
                                     QBrush(QColor(10, 8, 22, 240)));
    m_cutsceneBox->setZValue(30);
    m_cutsceneBox->setVisible(false);
    m_phaseItems.append(m_cutsceneBox);

    if (!summitPortalSheet.isNull()) {
        m_cutscenePortal = m_scene->addPixmap(summitPortalSheet.copy(0, 0, 48, 48));
        m_cutscenePortal->setParentItem(m_cutsceneBox);
        m_cutscenePortal->setPos(106, 48);
        m_cutscenePortal->setVisible(false);
    }

    if (!m_giratinaFullPix.isNull()) {
        m_cutsceneGiratina = m_scene->addPixmap(m_giratinaFullPix);
        m_cutsceneGiratina->setParentItem(m_cutsceneBox);
        m_cutsceneGiratina->setPos((260 - m_giratinaFullPix.width()) / 2.0, 18);
    }

    m_cutsceneCaption = m_scene->addSimpleText(QString());
    QFont cf = m_cutsceneCaption->font();
    cf.setPixelSize(10);
    cf.setBold(true);
    m_cutsceneCaption->setFont(cf);
    m_cutsceneCaption->setBrush(QBrush(QColor("#ffde59")));
    m_cutsceneCaption->setParentItem(m_cutsceneBox);
    m_cutsceneCaption->setPos(14, 118);

    m_tetherLine = m_scene->addLine(0, 0, 0, 0, QPen(QColor(155, 89, 182, 110), 1.5, Qt::DotLine));
    m_tetherLine->setZValue(4);
    m_phaseItems.append(m_tetherLine);

    if (m_trainerA) {
        m_trainerA->setSpriteSheet(QStringLiteral(":/sprites/trainer1_lvl5.png"));
        m_trainerA->setGridPosition(m_safeAnchorA.x(), m_safeAnchorA.y());
        m_trainerA->setFacing(Explorer::Left);
    }
    if (m_trainerB) {
        m_trainerB->setSpriteSheet(QStringLiteral(":/sprites/trainer2_lvl5.png"));
        m_trainerB->setGridPosition(m_safeAnchorB.x(), m_safeAnchorB.y());
        m_trainerB->setFacing(Explorer::Left);
    }

    updatePhase2Visuals();
    emit phaseChanged(m_phase);
}

bool Level5::isPhase2CellSolidFloor(const QPoint& cell) const
{
    if (cell.y() < 0 || cell.y() >= m_mapRows || cell.x() < 0 || cell.x() >= m_mapCols)
        return false;

    const char ch = (cell.x() < m_p2Grid[cell.y()].size())
                        ? m_p2Grid[cell.y()][cell.x()].toLatin1()
                        : '.';
    if (ch == '.')
        return false;

    for (const auto& br : m_p2Bridges) {
        if (br.cell == cell)
            return (br.isAstral == m_realityIsAstral);
    }

    return true;
}

void Level5::shiftRealityState(bool toAstral)
{
    if (m_realityIsAstral == toAstral)
        return;

    m_realityIsAstral = toAstral;
    updatePhase2Visuals();

    if (m_trainerA && !isPhase2CellSolidFloor(m_trainerA->gridCell()))
        m_trainerA->placeAt(m_safeAnchorA.x(), m_safeAnchorA.y());
    if (m_trainerB && !isPhase2CellSolidFloor(m_trainerB->gridCell()))
        m_trainerB->placeAt(m_safeAnchorB.x(), m_safeAnchorB.y());
}

void Level5::updatePhase2CutsceneOverlay()
{
    const QPointF islandFocus(m_giratinaCell.x() * kTile + kTile / 2.0,
                              m_giratinaCell.y() * kTile);
    const qreal baseGX = m_giratinaCell.x() * kTile + (kTile - m_giratinaFullPix.width()) / 2.0;
    const qreal baseGY = m_giratinaCell.y() * kTile - m_giratinaFullPix.height() + 14.0;

    auto smoothStep = [](qreal t) {
        t = qBound(0.0, t, 1.0);
        return t * t * (3.0 - 2.0 * t);
    };

    if (m_p2CutsceneMs < 1100) {
        // 1. Pan camera smoothly from players to West island
        const qreal e = smoothStep(m_p2CutsceneMs / 1100.0);
        m_p2CameraTarget = m_p2CameraStart + (islandFocus - m_p2CameraStart) * e;
    } else if (m_p2CutsceneMs < 2500) {
        // 2. Giratina materializes on the West island
        m_p2CameraTarget = islandFocus;
        const qreal e = smoothStep((m_p2CutsceneMs - 1100) / 1400.0);
        if (m_worldGiratinaItem) {
            m_worldGiratinaItem->setVisible(true);
            m_worldGiratinaItem->setOpacity(e);
            m_worldGiratinaItem->setScale(0.35 + 0.65 * e);
            m_worldGiratinaItem->setPos(baseGX, baseGY - 26.0 * (1.0 - e));
        }
    } else if (m_p2CutsceneMs < 3700) {
        // 3. Giratina roars & spawns the Dimensional Rift vortex on the island
        m_p2CameraTarget = islandFocus;
        const qreal shake = qSin(m_p2CutsceneMs * 0.05) * 3.0;
        if (m_worldGiratinaItem) {
            m_worldGiratinaItem->setOpacity(1.0);
            m_worldGiratinaItem->setScale(1.0);
            m_worldGiratinaItem->setPos(baseGX + shake, baseGY);
        }
        if (m_summitRiftItem) {
            m_summitRiftItem->setVisible(true);
            const QPixmap pSheet(QStringLiteral(":/sprites/rift_portal.png"));
            if (!pSheet.isNull()) {
                const int f = (m_p2CutsceneMs / 140) % 4;
                m_summitRiftItem->setPixmap(pSheet.copy(f * 48, 0, 48, 48));
            }
        }
    } else if (m_p2CutsceneMs < 4400) {
        // 4. Giratina dives into the vortex and disappears
        m_p2CameraTarget = islandFocus;
        const qreal t = qBound(0.0, (m_p2CutsceneMs - 3700) / 700.0, 1.0);
        if (m_worldGiratinaItem) {
            m_worldGiratinaItem->setScale(1.0 - 0.85 * t);
            m_worldGiratinaItem->setOpacity(1.0 - t);
            m_worldGiratinaItem->setPos(baseGX, baseGY + 18.0 * t);
        }
    } else if (m_p2CutsceneMs < 5200) {
        // 5. Pan camera smoothly back to the players
        if (m_worldGiratinaItem)
            m_worldGiratinaItem->setVisible(false);
        const qreal e = smoothStep((m_p2CutsceneMs - 4400) / 800.0);
        m_p2CameraTarget = islandFocus + (m_p2CameraStart - islandFocus) * e;
    } else {
        if (m_worldGiratinaItem)
            m_worldGiratinaItem->setVisible(false);
        m_p2CutsceneActive = false;
        m_p2PortalActive = true;
        if (m_summitRiftItem)
            m_summitRiftItem->setVisible(true);
        emit dialogueRequested(
            QStringLiteral("GIRATINA"),
            QStringLiteral("Giratina appeared on the West island, tore open a Dimensional Rift, and vanished inside!\nCross the bridges and step into the vortex together to pursue it!"));
    }
}

void Level5::updatePhase2(int dtMs)
{
    if (!m_phase2IntroShown) {
        m_phase2IntroShown = true;
        emit dialogueRequested(
            QStringLiteral("DISTORTION WORLD"),
            QStringLiteral("Controls are inverted for both Trainers!\n• [E] (Espeon) = Gold bridges | [Enter] (Umbreon) = Violet bridges.\n• Stand next to all 4 glowing Dimensional Beacons and press [E] or [Enter]!"));
        return;
    }



    updatePhase2Visuals();

    if (!m_trainerA || !m_trainerB || m_transitioningToPhase3)
        return;

    if (m_p2CutsceneActive) {
        m_p2CutsceneMs += dtMs;
        updatePhase2CutsceneOverlay();
        return;
    }

    const QPoint cellA = m_trainerA->gridCell();
    const QPoint cellB = m_trainerB->gridCell();

    auto isPermanentIsland = [this](const QPoint& c) {
        if (!isPhase2CellSolidFloor(c))
            return false;
        for (const auto& br : m_p2Bridges) {
            if (br.cell == c)
                return false;
        }
        return true;
    };
    if (!m_trainerA->isMoving() && isPermanentIsland(cellA))
        m_safeAnchorA = cellA;
    if (!m_trainerB->isMoving() && isPermanentIsland(cellB))
        m_safeAnchorB = cellB;

    if (m_tetherLine)
        m_tetherLine->setLine(QLineF(m_trainerA->bodyRect().center(), m_trainerB->bodyRect().center()));

    if (m_damageCooldownMs == 0) {
        for (const auto& vt : m_p2Tendrils) {
            const int cycle = (m_animMs + vt.phaseOffsetMs) % 2600;
            if (cycle >= 1700 && (cellA == vt.cell || cellB == vt.cell)) {
                m_damageCooldownMs = 1200;
                emit hazardDamaged(10);
                break;
            }
        }
    }

    if (!m_p2PortalActive) {
        bool allBeaconsLit = !m_p2Beacons.isEmpty();
        for (const auto& bc : m_p2Beacons) {
            if (!bc.lit) {
                allBeaconsLit = false;
                break;
            }
        }
        if (allBeaconsLit) {
            m_p2CutsceneActive = true;
            m_p2CutsceneMs = 0;
            m_p2CameraStart = (m_trainerA->bodyRect().center() + m_trainerB->bodyRect().center()) / 2.0;
            m_p2CameraTarget = m_p2CameraStart;
            updatePhase2CutsceneOverlay();
            return;
        }
    }

    if (m_p2PortalActive &&
        (cellA - m_giratinaCell).manhattanLength() <= 2 &&
        (cellB - m_giratinaCell).manhattanLength() <= 2) {
        m_transitioningToPhase3 = true;
        enterPhase3();
    }
}

void Level5::updatePhase2Visuals()
{
    const int slowFrame = m_animMs / 400;

    for (const auto& br : m_p2Bridges) {
        if (!br.item)
            continue;
        const bool solid = (br.isAstral == m_realityIsAstral);
        br.item->setOpacity(solid ? 1.0 : 0.22);
    }

    const QPixmap beaconSheet(QStringLiteral(":/sprites/dimensional_beacon.png"));
    const qreal pulse = 0.55 + 0.45 * qSin(m_animMs / 280.0);
    for (const auto& bc : m_p2Beacons) {
        if (bc.halo) {
            bc.halo->setVisible(!bc.lit);
            bc.halo->setOpacity(pulse);
        }
        if (!bc.item)
            continue;
        if (!beaconSheet.isNull() && beaconSheet.width() >= kTile && beaconSheet.height() >= kTile) {
            const int cols = qMax(1, beaconSheet.width() / kTile);
            const int f = bc.lit ? qMin(1 + (slowFrame % qMax(1, cols - 1)), cols - 1) : 0;
            bc.item->setPixmap(beaconSheet.copy(f * kTile, 0, kTile, kTile));
        }
    }

    const QPixmap tendrilSheet(QStringLiteral(":/sprites/void_tendril.png"));
    for (const auto& vt : m_p2Tendrils) {
        if (!vt.item)
            continue;
        const int cycle = (m_animMs + vt.phaseOffsetMs) % 2600;
        const int stage = (cycle < 1100) ? 0 : (cycle < 1700 ? 1 : 2);
        if (!tendrilSheet.isNull() && tendrilSheet.width() >= kTile && tendrilSheet.height() >= kTile) {
            const int cols = qMax(1, tendrilSheet.width() / kTile);
            vt.item->setPixmap(tendrilSheet.copy(qMin(stage, cols - 1) * kTile, 0, kTile, kTile));
        }
    }

    if (m_summitRiftItem && m_summitRiftItem->isVisible()) {
        const QPixmap summitSheet(QStringLiteral(":/sprites/rift_portal.png"));
        if (!summitSheet.isNull()) {
            const int pw = qMin(48, summitSheet.width());
            const int ph = qMin(48, summitSheet.height());
            const int cols = qMax(1, summitSheet.width() / pw);
            m_summitRiftItem->setPixmap(summitSheet.copy(((m_animMs / 220) % cols) * pw, 0, pw, ph));
        }
    }
}

// =============================================================================
// PHASE 3: STATIC FRONT-FACING GIRATINA MASTER BALL CAPTURE
// =============================================================================
void Level5::enterPhase3()
{
    clearPhaseObjects();
    m_phase = Phase::GiratinaCapture;
    m_mapCols = 15;
    m_mapRows = 11;
    m_phase3IntroShown = false;
    m_p3Aiming = false;
    m_p3BallThrown = false;
    m_p3FlightMs = 0;
    m_p3Shaking = false;
    m_p3ShakeMs = 0;
    m_p3Caught = false;
    m_p3GiratinaPhased = false;

    const int W = mapPixelWidth();  // 360
    const int H = mapPixelHeight(); // 264

    if (m_scene) {
        m_scene->setBackgroundBrush(Qt::black);
        m_scene->setSceneRect(0, 0, W, H);
        for (QGraphicsView* v : m_scene->views()) {
            v->setSceneRect(m_scene->sceneRect());
        }
    }

    // Draw dramatic front-facing Distortion Altar backdrop
    QPixmap arenaBg(W, H);
    arenaBg.fill(QColor("#070510"));
    QPainter p(&arenaBg);
    p.setRenderHint(QPainter::Antialiasing, true);

    // Cosmic starfield
    for (int i = 0; i < 45; ++i) {
        p.setPen(QColor(150, 125, 230, 120 + (i % 4) * 30));
        p.drawPoint((i * 73) % W, (i * 41) % (H - 70));
    }
    // Distant altar platform where Giratina hovers
    p.setPen(QPen(QColor("#7d5fff"), 2));
    p.setBrush(QColor("#1c1533"));
    p.drawEllipse(QRectF(W * 0.24, 96, W * 0.52, 34));

    // Foreground altar ledge where Trainers + Espeon/Umbreon stand
    p.setPen(QPen(QColor("#a55eea"), 2));
    p.setBrush(QColor("#241b42"));
    p.drawEllipse(QRectF(W * 0.14, H - 56, W * 0.72, 46));
    p.end();

    auto* bgItem = m_scene->addPixmap(arenaBg);
    bgItem->setPos(0, 0);
    bgItem->setZValue(0);
    m_phaseItems.append(bgItem);

    // Swirling Rift behind Giratina
    const QPixmap portalSheet(QStringLiteral(":/sprites/rift_portal.png"));
    if (!portalSheet.isNull()) {
        m_p3RiftItem = m_scene->addPixmap(portalSheet.copy(0, 0, 48, 48));
        m_p3RiftItem->setScale(1.8);
        m_p3RiftItem->setPos(W / 2.0 - 43.0, 22.0);
        m_p3RiftItem->setZValue(1);
        m_phaseItems.append(m_p3RiftItem);
    }

    // Full front-facing Giratina
    if (m_giratinaFullPix.isNull()) {
        QPixmap rawG(QStringLiteral(":/sprites/Giratina.png"));
        if (!rawG.isNull()) {
            if (rawG.width() >= rawG.height() * 2)
                rawG = rawG.copy(0, 0, rawG.height(), rawG.height());
            m_giratinaFullPix = rawG.scaled(84, 84, Qt::KeepAspectRatio, Qt::SmoothTransformation);
        }
    }

    m_p3GiratinaBasePos = QPointF(W / 2.0 - m_giratinaFullPix.width() / 2.0, 32.0);
    if (!m_giratinaFullPix.isNull()) {
        m_p3GiratinaItem = m_scene->addPixmap(m_giratinaFullPix);
        m_p3GiratinaItem->setPos(m_p3GiratinaBasePos);
        m_p3GiratinaItem->setZValue(4);
        m_phaseItems.append(m_p3GiratinaItem);
    }

    // Shadow-phase shield indicator around Giratina
    m_p3ShieldRing = m_scene->addEllipse(0, 0, 88, 88,
                                         QPen(QColor("#e84393"), 2, Qt::DashLine),
                                         QBrush(QColor(232, 67, 147, 35)));
    m_p3ShieldRing->setZValue(5);
    m_p3ShieldRing->setVisible(false);
    m_phaseItems.append(m_p3ShieldRing);

    // Place Trainers in foreground facing UP toward Giratina (movement locked)
    if (m_trainerA) {
        m_trainerA->setSpriteSheet(QStringLiteral(":/sprites/trainer1_lvl5.png"));
        m_trainerA->setGridPosition(5, 9);
        m_trainerA->setFacing(Explorer::Up);
    }
    if (m_trainerB) {
        m_trainerB->setSpriteSheet(QStringLiteral(":/sprites/trainer2_lvl5.png"));
        m_trainerB->setGridPosition(9, 9);
        m_trainerB->setFacing(Explorer::Up);
    }

    // Aim trajectory line + Master Ball at bottom center
    m_p3AimLine = m_scene->addLine(0, 0, 0, 0, QPen(QColor("#00f5d4"), 2, Qt::DotLine));
    m_p3AimLine->setZValue(8);
    m_p3AimLine->setVisible(false);
    m_phaseItems.append(m_p3AimLine);

    m_p3BallStartPos = QPointF(W / 2.0 - 11.0, H - 44.0);
    m_p3BallItem = m_scene->addPixmap(buildMasterBallPixmap(22));
    m_p3BallItem->setZValue(9);
    m_phaseItems.append(m_p3BallItem);
    resetPhase3Ball();

    m_p3StatusText = m_scene->addSimpleText(QStringLiteral("Hold & drag the Master Ball with your mouse, then release to throw!"));
    QFont sf = m_p3StatusText->font();
    sf.setPixelSize(9);
    sf.setBold(true);
    m_p3StatusText->setFont(sf);
    m_p3StatusText->setBrush(QBrush(QColor("#ffde59")));
    m_p3StatusText->setPos(14, H - 15);
    m_p3StatusText->setZValue(12);
    m_phaseItems.append(m_p3StatusText);

    emit phaseChanged(m_phase);
}

void Level5::resetPhase3Ball()
{
    m_p3BallPos = m_p3BallStartPos;
    m_p3BallVel = QPointF(0.0, 0.0);
    m_p3BallThrown = false;
    m_p3Aiming = false;
    m_p3FlightMs = 0;
    if (m_p3BallItem) {
        m_p3BallItem->setScale(1.0);
        m_p3BallItem->setRotation(0.0);
        m_p3BallItem->setPos(m_p3BallPos);
        m_p3BallItem->setVisible(true);
    }
    if (m_p3AimLine)
        m_p3AimLine->setVisible(false);
}

void Level5::onMousePress(const QPointF& scenePos)
{
    if (m_phase != Phase::GiratinaCapture || m_p3BallThrown || m_p3Shaking || m_p3Caught)
        return;

    m_p3Aiming = true;
    m_p3DragCurrent = scenePos;
    updatePhase3AimLine();
}

void Level5::onMouseMove(const QPointF& scenePos)
{
    if (m_phase != Phase::GiratinaCapture || !m_p3Aiming)
        return;

    m_p3DragCurrent = scenePos;
    updatePhase3AimLine();
}

void Level5::onMouseRelease(const QPointF& scenePos)
{
    if (m_phase != Phase::GiratinaCapture || !m_p3Aiming || m_p3BallThrown || m_p3Shaking || m_p3Caught)
        return;

    m_p3Aiming = false;
    if (m_p3AimLine)
        m_p3AimLine->setVisible(false);

    const QPointF ballCenter = m_p3BallStartPos + QPointF(11.0, 11.0);
    QPointF aimVec = scenePos - ballCenter;
    // Allow both "aim directly toward Giratina" and "slingshot pull-back" gestures
    if (aimVec.y() > 15.0)
        aimVec = -aimVec;

    const qreal len = qHypot(aimVec.x(), aimVec.y());
    if (len < 12.0) {
        // Quick tap throws straight up at Giratina
        m_p3BallVel = QPointF(0.0, -340.0);
    } else {
        const QPointF dir(aimVec.x() / len, aimVec.y() / len);
        const qreal speed = qBound(260.0, len * 2.8, 460.0);
        m_p3BallVel = QPointF(dir.x() * speed, qMin(-180.0, dir.y() * speed));
    }

    m_p3BallThrown = true;
    m_p3FlightMs = 0;
}

void Level5::updatePhase3AimLine()
{
    if (!m_p3AimLine)
        return;

    const QPointF ballCenter = m_p3BallStartPos + QPointF(11.0, 11.0);
    QPointF aimVec = m_p3DragCurrent - ballCenter;
    if (aimVec.y() > 15.0)
        aimVec = -aimVec;

    const qreal len = qMax(1.0, qHypot(aimVec.x(), aimVec.y()));
    const QPointF target = ballCenter + QPointF((aimVec.x() / len) * 110.0, (aimVec.y() / len) * 110.0);
    m_p3AimLine->setLine(QLineF(ballCenter, target));
    m_p3AimLine->setVisible(true);
}

void Level5::updatePhase3(int dtMs)
{
    if (!m_phase3IntroShown) {
        m_phase3IntroShown = true;
        emit dialogueRequested(
            QStringLiteral("DISTORTION SUMMIT"),
            QStringLiteral("Giratina stands cornered before the Rift!\nAim with your mouse (hold & release) to throw the Master Ball when its pink Shadow Shield drops!"));
        return;
    }

    // Animate background rift
    if (m_p3RiftItem) {
        const QPixmap pSheet(QStringLiteral(":/sprites/rift_portal.png"));
        if (!pSheet.isNull()) {
            const int f = (m_animMs / 200) % 4;
            m_p3RiftItem->setPixmap(pSheet.copy(f * 48, 0, 48, 48));
        }
    }

    // 1. Capture Wobble Sequence (3 shakes -> Caught -> Phase 4!)
    if (m_p3Shaking) {
        m_p3ShakeMs += dtMs;
        if (m_p3BallItem) {
            const qreal wobble = (m_p3ShakeMs < 1800) ? qSin(m_p3ShakeMs * 0.025) * 18.0 : 0.0;
            m_p3BallItem->setRotation(wobble);
        }
        if (m_p3ShakeMs >= 2200 && !m_p3Caught) {
            m_p3Caught = true;
            if (m_p3StatusText) {
                m_p3StatusText->setBrush(QBrush(QColor("#2ecc71")));
                m_p3StatusText->setText(QStringLiteral("GOTCHA! Giratina was caught in the Master Ball!"));
            }
            emit dialogueRequested(
                QStringLiteral("MASTER BALL"),
                QStringLiteral("CLICK! Giratina was captured!\nWait—without Giratina stabilizing it, the Distortion World is collapsing! Run back to the Return Rift!"));
            QTimer::singleShot(900, this, [this]() {
                enterPhase4();
            });
        }
        return;
    }

    // 2. Giratina Hover & Periodic Shadow Shield
    const qreal swayX = qSin(m_animMs / 550.0) * 85.0;
    const qreal hoverY = qCos(m_animMs / 360.0) * 6.0;
    const QPointF gPos(m_p3GiratinaBasePos.x() + swayX, m_p3GiratinaBasePos.y() + hoverY);

    // Every 4.2s, Giratina raises a 1.1s Shadow Force deflection shield
    const int cycle = m_animMs % 4200;
    m_p3GiratinaPhased = (cycle >= 3100);

    if (m_p3GiratinaItem) {
        m_p3GiratinaItem->setPos(gPos);
        m_p3GiratinaItem->setOpacity(m_p3GiratinaPhased ? 0.45 : 1.0);
    }
    if (m_p3ShieldRing) {
        m_p3ShieldRing->setVisible(m_p3GiratinaPhased);
        m_p3ShieldRing->setPos(gPos.x() - 2.0, gPos.y() - 2.0);
    }

    // 3. Master Ball Flight & Hit/Deflect Check
    if (m_p3BallThrown && m_p3BallItem) {
        m_p3FlightMs += dtMs;
        const qreal dtSec = dtMs / 1000.0;
        m_p3BallPos += m_p3BallVel * dtSec;
        const qreal scale = qMax(0.65, 1.0 - (m_p3FlightMs / 1400.0));
        m_p3BallItem->setScale(scale);
        m_p3BallItem->setRotation(m_p3FlightMs * 0.6);
        m_p3BallItem->setPos(m_p3BallPos);

        const QRectF ballBox(m_p3BallPos.x(), m_p3BallPos.y(), 22.0 * scale, 22.0 * scale);
        const QRectF giratinaBox(gPos.x() + 14.0, gPos.y() + 14.0,
                                 m_giratinaFullPix.width() - 28.0,
                                 m_giratinaFullPix.height() - 28.0);

        if (ballBox.intersects(giratinaBox)) {
            if (m_p3GiratinaPhased) {
                // Option A: Deflected by Shadow Shield + Retaliation (-10 HP)
                spawnAbilityVfx(QStringLiteral(":/fx/distortion_wave_fx.png"), gPos + QPointF(24, 24));
                if (m_damageCooldownMs == 0) {
                    m_damageCooldownMs = 1000;
                    emit hazardDamaged(10);
                }
                if (m_p3StatusText)
                    m_p3StatusText->setText(QStringLiteral("DEFLECTED! Wait for Giratina's pink Shadow Shield to fade!"));
                resetPhase3Ball();
            } else {
                // Direct Hit! Pull Giratina inside Master Ball & start 3-shake wobble
                spawnAbilityVfx(QStringLiteral(":/fx/espeon_psychic_fx.png"), gPos + QPointF(24, 24));
                if (m_p3GiratinaItem)
                    m_p3GiratinaItem->setVisible(false);
                m_p3BallThrown = false;
                m_p3Shaking = true;
                m_p3ShakeMs = 0;
                m_p3BallItem->setScale(0.95);
                m_p3BallItem->setPos(gPos.x() + m_giratinaFullPix.width() / 2.0 - 11.0,
                                     gPos.y() + m_giratinaFullPix.height() - 18.0);
                if (m_p3StatusText)
                    m_p3StatusText->setText(QStringLiteral("Master Ball locked onto Giratina..."));
            }
            return;
        }

        // Missed off-screen -> Option A retaliation & return Master Ball
        if (m_p3BallPos.y() < 8.0 || m_p3BallPos.x() < -10.0 || m_p3BallPos.x() > mapPixelWidth() + 10.0) {
            if (m_damageCooldownMs == 0) {
                m_damageCooldownMs = 1000;
                emit hazardDamaged(10);
            }
            if (m_p3StatusText)
                m_p3StatusText->setText(QStringLiteral("Missed! Giratina retaliated with Shadow Force—throw again!"));
            resetPhase3Ball();
        }
    }
}

// =============================================================================
// PHASE 4: COLLAPSING ESCAPE (STUB READY FOR NEXT STEP)
// =============================================================================


void Level5::requestClue()
{
    static constexpr char kLetters[4] = {'G', 'O', 'L', 'D'};
    if (m_phase == Phase::StudyPortal) {
        const QString nextChar = (m_nextExpectedSigil < 4)
        ? QString(QChar(kLetters[m_nextExpectedSigil]))
        : QStringLiteral("NONE (Step into Wormhole!)");
        emit dialogueRequested(
            QStringLiteral("CLUE — PHASE 1: WIZARD STUDY"),
            QStringLiteral("Next socket to lock: %1 (%2/4 done).\nUse [Enter] on Shadow barriers, [E] on Astral barriers, and [E] beside a pillar to move it.")
                .arg(nextChar).arg(m_nextExpectedSigil));
    } else if (m_phase == Phase::DistortionRift) {
        int litCount = 0;
        for (const auto& bc : m_p2Beacons) {
            if (bc.lit)
                ++litCount;
        }
        emit dialogueRequested(
            QStringLiteral("CLUE — PHASE 2: DISTORTION WORLD"),
            QStringLiteral("Controls are inverted! Beacons lit: %1/%2.\n[E] = Gold bridges | [Enter] = Violet bridges | [E]/[Enter] next to glowing Beacons.")
                .arg(litCount).arg(m_p2Beacons.size()));
    } else if (m_phase == Phase::GiratinaCapture) {
        emit dialogueRequested(
            QStringLiteral("CLUE — PHASE 3: MASTER BALL"),
            QStringLiteral("Hold and drag the Master Ball with your mouse, then release when Giratina's pink Shadow Shield is down!"));
    } else {
        emit dialogueRequested(
            QStringLiteral("CLUE — PHASE 4: ESCAPE"),
            QStringLiteral("Dash back to the Return Rift before the islands crumble!"));
    }
}


// =============================================================================
// PHASE 4: COLLAPSING RIFT ESCAPE (3s CAMERA COLLAPSE PAN + DIALOGUE + DASH)
// =============================================================================
void Level5::enterPhase4()
{
    clearPhaseObjects();
    m_phase = Phase::CollapsingEscape;
    m_p4RealityIsAstral = true;
    m_p4CutsceneActive = true;
    m_p4CutsceneMs = 0;
    m_p4CollapseWaveMs = 0;
    m_p4CurrentCollapseCol = 3;
    m_p4Escaped = false;

    QFile file(QStringLiteral(":/maps/level5_phase4.txt"));
    if (file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        QTextStream in(&file);
        while (!in.atEnd()) {
            const QString line = in.readLine().trimmed();
            if (!line.isEmpty())
                m_p4Grid.append(line);
        }
    }
    if (m_p4Grid.isEmpty())
        return;

    m_mapRows = m_p4Grid.size();
    m_mapCols = m_p4Grid[0].size();

    if (m_scene) {
        m_scene->setBackgroundBrush(Qt::black);
        m_scene->setSceneRect(0, 0, mapPixelWidth(), mapPixelHeight());
        for (QGraphicsView* v : m_scene->views()) {
            v->setSceneRect(m_scene->sceneRect());
        }
    }

    // Cosmic void starfield background
    QPixmap voidBg(mapPixelWidth(), mapPixelHeight());
    voidBg.fill(Qt::black);
    QPainter bgP(&voidBg);
    for (int r = 0; r < m_mapRows; ++r) {
        for (int c = 0; c < m_mapCols; ++c) {
            if ((r * 19 + c * 13) % 7 == 0) {
                bgP.setPen(QColor(135, 115, 200, 125));
                bgP.drawPoint(c * kTile + ((c * 7) % 18) + 3,
                              r * kTile + ((r * 11) % 18) + 3);
            }
        }
    }
    bgP.end();

    auto* bgItem = m_scene->addPixmap(voidBg);
    bgItem->setPos(0, 0);
    bgItem->setZValue(0);
    m_phaseItems.append(bgItem);

    const QPixmap distTiles(QStringLiteral(":/tiles/distortion_tiles.png"));
    QPoint startA(6, 4);
    QPoint startB(6, 8);

    for (int r = 0; r < m_mapRows; ++r) {
        for (int c = 0; c < m_mapCols; ++c) {
            const char ch = (c < m_p4Grid[r].size()) ? m_p4Grid[r][c].toLatin1() : '.';
            if (ch == '.')
                continue;

            const QPoint cell(c, r);
            if (ch == 'A')
                startA = cell;
            else if (ch == 'B')
                startB = cell;
            else if (ch == 'R')
                m_p4ReturnRiftCell = cell;

            if (ch == 'b') {
                PhaseBridge br;
                br.cell = cell;
                br.isAstral = (r % 2 == 0);
                const QPixmap bridgeSheet(QStringLiteral(":/sprites/astral_bridge.png"));
                QPixmap bPix(kTile, kTile);
                if (!bridgeSheet.isNull() && bridgeSheet.width() >= kTile) {
                    const int idx = br.isAstral ? 0 : qMin(2, (bridgeSheet.width() / kTile) - 1);
                    bPix = bridgeSheet.copy(idx * kTile, 0, kTile, kTile);
                } else {
                    bPix.fill(br.isAstral ? QColor("#d4ac0d") : QColor("#7d3c98"));
                }
                br.item = m_scene->addPixmap(bPix);
                br.item->setPos(c * kTile, r * kTile);
                br.item->setZValue(1.5);
                m_phaseItems.append(br.item);
                m_p4Bridges.append(br);
                continue;
            }

            // Every solid island tile is tracked so it can visually crack -> crumble -> void
            CollapsingTile ct;
            ct.cell = cell;
            ct.state = 0;
            ct.triggerCol = c;

            QPixmap tilePix(kTile, kTile);
            if (!distTiles.isNull() && distTiles.width() >= kTile) {
                const int cleanCols = qBound(1, distTiles.width() / kTile, 4);
                const int idx = (r + c) % cleanCols;
                tilePix = distTiles.copy(idx * kTile, 0, kTile, kTile);
            } else {
                tilePix.fill(QColor("#1a1728"));
            }

            ct.item = m_scene->addPixmap(tilePix);
            ct.item->setPos(c * kTile, r * kTile);
            ct.item->setZValue(1.0);
            m_phaseItems.append(ct.item);
            m_p4Tiles.append(ct);
        }
    }

    // Return Rift vortex at the far East end ('R')
    const QPixmap portalSheet(QStringLiteral(":/sprites/rift_portal.png"));
    if (!portalSheet.isNull()) {
        m_p4ReturnRiftItem = m_scene->addPixmap(portalSheet.copy(0, 0, 48, 48));
        m_p4ReturnRiftItem->setPos(m_p4ReturnRiftCell.x() * kTile - 12,
                                   m_p4ReturnRiftCell.y() * kTile - 12);
        m_p4ReturnRiftItem->setZValue(3.0);
        m_phaseItems.append(m_p4ReturnRiftItem);
    }

    m_p4TetherLine = m_scene->addLine(0, 0, 0, 0, QPen(QColor(155, 89, 182, 110), 1.5, Qt::DotLine));
    m_p4TetherLine->setZValue(4);
    m_phaseItems.append(m_p4TetherLine);

    if (m_trainerA) {
        m_trainerA->setSpriteSheet(QStringLiteral(":/sprites/trainer1_lvl5.png"));
        m_trainerA->setGridPosition(startA.x(), startA.y());
        m_trainerA->setFacing(Explorer::Left);
    }
    if (m_trainerB) {
        m_trainerB->setSpriteSheet(QStringLiteral(":/sprites/trainer2_lvl5.png"));
        m_trainerB->setGridPosition(startB.x(), startB.y());
        m_trainerB->setFacing(Explorer::Left);
    }

    // Setup 3-second camera pan behind players (cols 3..5) showing the altar collapsing
    m_p4CameraStart = QPointF((startA.x() + 1) * kTile, 6.5 * kTile);
    m_p4CameraTarget = m_p4CameraStart;
    updatePhase4Visuals();

    emit phaseChanged(m_phase);
}

void Level5::updatePhase4Cutscene()
{
    // Focus behind the players (cols 3..5) so they watch the rear platform collapse
    const QPointF rearFocus(4.2 * kTile, 6.5 * kTile);
    auto smoothStep = [](qreal t) {
        t = qBound(0.0, t, 1.0);
        return t * t * (3.0 - 2.0 * t);
    };

    if (m_p4CutsceneMs < 750) {
        // 0.0s - 0.75s: Pan camera behind the players onto the West altar edge
        const qreal e = smoothStep(m_p4CutsceneMs / 750.0);
        m_p4CameraTarget = m_p4CameraStart + (rearFocus - m_p4CameraStart) * e;
    } else if (m_p4CutsceneMs < 2350) {
        // 0.75s - 2.35s: Hold camera on cols 3..5 while they crack -> crumble -> vanish into void
        const qreal shake = qSin(m_p4CutsceneMs * 0.055) * 2.5;
        m_p4CameraTarget = QPointF(rearFocus.x() + shake, rearFocus.y());

        for (auto& ct : m_p4Tiles) {
            if (ct.cell.x() <= 5) {
                if (m_p4CutsceneMs < 1300)
                    ct.state = 1; // Cracking
                else if (m_p4CutsceneMs < 1850)
                    ct.state = 2; // Crumbling
                else
                    ct.state = 3; // Collapsed void
            }
        }
    } else if (m_p4CutsceneMs < 3000) {
        // 2.35s - 3.00s: Pan smoothly back onto the players (facing East toward escape)
        const qreal e = smoothStep((m_p4CutsceneMs - 2350) / 650.0);
        m_p4CameraTarget = rearFocus + (m_p4CameraStart - rearFocus) * e;
        if (m_trainerA) m_trainerA->setFacing(Explorer::Right);
        if (m_trainerB) m_trainerB->setFacing(Explorer::Right);
    } else {
        // Cutscene finishes at 3.0s -> trigger dialogue & begin the escape chase!
        m_p4CutsceneActive = false;
        m_p4CurrentCollapseCol = 6;
        m_p4CollapseWaveMs = 0;
        emit dialogueRequested(
            QStringLiteral("DIMENSIONAL COLLAPSE"),
            QStringLiteral("The altar behind you just vanished into the void! The entire Distortion World is caving in!\nRun EAST together to the Return Rift before the floor crumbles beneath you!"));
    }
}

bool Level5::isPhase4CellSolidFloor(const QPoint& cell) const
{
    if (cell.y() < 0 || cell.y() >= m_mapRows || cell.x() < 0 || cell.x() >= m_mapCols)
        return false;

    for (const auto& br : m_p4Bridges) {
        if (br.cell == cell)
            return (br.isAstral == m_p4RealityIsAstral);
    }

    for (const auto& ct : m_p4Tiles) {
        if (ct.cell == cell)
            return ct.state < 3; // State 3 = collapsed into void
    }
    return false;
}

void Level5::shiftPhase4Reality(bool toAstral)
{
    if (m_p4RealityIsAstral == toAstral)
        return;
    m_p4RealityIsAstral = toAstral;
    updatePhase4Visuals();
}

void Level5::updatePhase4Visuals()
{
    const QPixmap collapseSheet(QStringLiteral(":/tiles/void_collapse_tiles.png"));
    for (const auto& ct : m_p4Tiles) {
        if (!ct.item || ct.state == 0)
            continue;
        if (!collapseSheet.isNull()) {
            const int frame = qBound(0, ct.state - 1, 2); // 0=cracking, 1=crumbling, 2=void
            ct.item->setPixmap(collapseSheet.copy(frame * kTile, 0, kTile, kTile));
        } else if (ct.state >= 3) {
            ct.item->setVisible(false);
        }
    }

    for (const auto& br : m_p4Bridges) {
        if (!br.item)
            continue;
        const bool solid = (br.isAstral == m_p4RealityIsAstral);
        br.item->setOpacity(solid ? 1.0 : 0.22);
    }

    if (m_p4ReturnRiftItem) {
        const QPixmap portalSheet(QStringLiteral(":/sprites/rift_portal.png"));
        if (!portalSheet.isNull()) {
            const int f = (m_animMs / 160) % 4;
            m_p4ReturnRiftItem->setPixmap(portalSheet.copy(f * 48, 0, 48, 48));
        }
    }
}

void Level5::updatePhase4(int dtMs)
{
    if (m_p4CutsceneActive) {
        m_p4CutsceneMs += dtMs;
        updatePhase4Cutscene();
        updatePhase4Visuals();
        return;
    }

    updatePhase4Visuals();

    if (!m_trainerA || !m_trainerB || m_p4Escaped)
        return;

    if (m_p4TetherLine)
        m_p4TetherLine->setLine(QLineF(m_trainerA->bodyRect().center(), m_trainerB->bodyRect().center()));

    // Advance the West -> East collapse wave (never collapses the final Return Rift island cols >= 20)
    m_p4CollapseWaveMs += dtMs;
    if (m_p4CollapseWaveMs >= 650 && m_p4CurrentCollapseCol <= 19) {
        m_p4CollapseWaveMs = 0;
        for (auto& ct : m_p4Tiles) {
            if (ct.cell.x() == m_p4CurrentCollapseCol && ct.state == 0) {
                ct.state = 1; // Start cracking
                ct.timerMs = 0;
            }
        }
        ++m_p4CurrentCollapseCol;
    }

    // Progress cracking -> crumbling -> void on active tiles
    for (auto& ct : m_p4Tiles) {
        if (ct.state == 1 || ct.state == 2) {
            ct.timerMs += dtMs;
            if (ct.state == 1 && ct.timerMs >= 450) {
                ct.state = 2; // Crumbling
            } else if (ct.state == 2 && ct.timerMs >= 900) {
                ct.state = 3; // Vanished into the void
            }
        }
    }

    // If either trainer falls into a collapsed void tile or inactive bridge, knock them 2 tiles forward & take damage
    auto checkVoidFall = [this](Explorer* tr) {
        if (!tr || tr->isMoving())
            return;
        const QPoint cell = tr->gridCell();
        if (!isPhase4CellSolidFloor(cell)) {
            if (m_damageCooldownMs == 0) {
                m_damageCooldownMs = 900;
                emit hazardDamaged(15);
            }
            // Rescue onto nearest solid floor tile ahead
            for (int dc = 1; dc <= 5; ++dc) {
                for (int dr = -2; dr <= 2; ++dr) {
                    const QPoint safe(cell.x() + dc, cell.y() + dr);
                    if (isPhase4CellSolidFloor(safe)) {
                        tr->placeAt(safe.x(), safe.y());
                        return;
                    }
                }
            }
        }
    };
    checkVoidFall(m_trainerA);
    checkVoidFall(m_trainerB);

    // Check if both trainers reached the Return Rift ('R')
    const QPoint cellA = m_trainerA->gridCell();
    const QPoint cellB = m_trainerB->gridCell();
    if ((cellA - m_p4ReturnRiftCell).manhattanLength() <= 1 &&
        (cellB - m_p4ReturnRiftCell).manhattanLength() <= 1) {
        m_p4Escaped = true;
        emit dialogueRequested(
            QStringLiteral("RETURN RIFT"),
            QStringLiteral("Both Trainers dove into the Return Rift just as the Distortion World collapsed behind you!\nChamber V Complete!"));
        QTimer::singleShot(400, this, [this]() {
            emit levelCompleted();
        });
    }
}