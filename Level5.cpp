#include "Level5.h"
#include "Explorer.h"
#include "TileMap.h"

#include <QPixmap>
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

void Level5::start()
{
    // Swap partner sprites to Espeon & Umbreon for the entirety of Level 5
    if (m_trainerA)
        m_trainerA->setSpriteSheet(QStringLiteral(":/sprites/trainer1_lvl5.png"));
    if (m_trainerB)
        m_trainerB->setSpriteSheet(QStringLiteral(":/sprites/trainer2_lvl5.png"));

    enterPhase1();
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

    delete m_map;
    m_map = nullptr;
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
    if (m_map)
        rects = m_map->solidRects(entranceOpen, gateCleared);

    if (m_phase == Phase::StudyPortal) {
        // Left Bookcase (3x2 tiles at cell 1,1) & Right Wizard Desk (2x3 tiles at cell 12,2)
        rects.append(QRectF(1 * kTile, 1 * kTile, 3 * kTile, 2 * kTile));
        rects.append(QRectF(12 * kTile, 2 * kTile, 2 * kTile, 3 * kTile));

        // Active Shadow & Astral track barriers
        for (const auto& b : m_barriers) {
            if (b.active)
                rects.append(QRectF(b.cell.x() * kTile, b.cell.y() * kTile, kTile, kTile));
        }

        // Unlocked sliding Astral Pillars
        for (const auto& p : m_pillars) {
            if (!p.locked)
                rects.append(QRectF(p.cell.x() * kTile, p.cell.y() * kTile, kTile, kTile));
        }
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

    auto* fxItem = m_scene->addPixmap(sheet.copy(0, 0, kTile, kTile));
    fxItem->setPos(pos);
    fxItem->setZValue(9);
    m_phaseItems.append(fxItem);

    for (int f = 1; f < 4; ++f) {
        QTimer::singleShot(f * 75, this, [fxItem, sheet, f]() {
            if (fxItem && fxItem->scene())
                fxItem->setPixmap(sheet.copy(f * kTile, 0, kTile, kTile));
        });
    }
    QTimer::singleShot(320, this, [this, fxItem]() {
        m_phaseItems.removeOne(fxItem);
        if (m_scene && fxItem && fxItem->scene() == m_scene)
            m_scene->removeItem(fxItem);
        delete fxItem;
    });
}

// =============================================================================
// PHASE 1: CREEPY WIZARD TOWER STUDY & WORMHOLE SUMMONING PUZZLE
// =============================================================================
void Level5::enterPhase1()
{
    clearPhaseObjects();
    m_phase = Phase::StudyPortal;
    m_nextExpectedSigil = 0;
    m_portalOpen = false;
    m_emberCycleMs = 0;
    m_transitioningToPhase2 = false;
    m_phase1IntroShown = false;

    // Ensure Espeon & Umbreon sprites are active (including after a death reset)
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

    // Render static gothic wizard study using tileset.json + wizard_tileset.png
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

    // 1. Left Bookcase (72x48) & Right Wizard Desk (48x72)
    addProp(QPixmap(QStringLiteral(":/sprites/wizard_bookcase.png")), 1 * kTile, 1 * kTile, 3);
    addProp(QPixmap(QStringLiteral(":/sprites/wizard_desk.png")), 12 * kTile, 2 * kTile, 3);

    // 2. Walkable spilled books below the bookcase & scattered across the study floor
    const QPixmap booksSheet(QStringLiteral(":/sprites/floor_books.png"));
    struct BookSpot { int col; int row; int variant; };
    const QList<BookSpot> bookSpots = {
        {2, 3, 2}, // Fallen pile directly under left bookcase
        {3, 3, 3}, // Torn pages beside fallen pile
        {1, 4, 0}, // Closed crimson tome
        {4, 2, 1}, // Open fluttering spellbook
        {11, 5, 1}, // Open tome near wizard's desk
        {12, 6, 3}, // Scattered pages near desk
    };
    for (const auto& bs : bookSpots) {
        addProp(booksSheet.copy(bs.variant * kTile, 0, kTile, kTile),
                bs.col * kTile, bs.row * kTile, 1);
    }

    // 3. Central 48x48 Circular Wormhole Rift at cell (7, 5)
    m_wormholeCell = QPoint(7, 5);
    const QPixmap portalSheet(QStringLiteral(":/sprites/distortion_portal.png"));
    m_wormholeItem = addProp(portalSheet.copy(0, 0, 48, 48),
                             m_wormholeCell.x() * kTile - 12,
                             m_wormholeCell.y() * kTile - 12,
                             2);

    // 4. Four G -> O -> L -> D Sigil Sockets surrounding the wormhole
    m_socketCells = {
        QPoint(7, 3), // G (North)
        QPoint(9, 5), // O (East)
        QPoint(7, 7), // L (South)
        QPoint(5, 5), // D (West)
    };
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

    // 5. Four Sliding Astral Pillars (placed with clear push/pull room around them)
    const QList<QPoint> initialPillars = {
        QPoint(6, 2),  // Pillar G (North-West of G socket)
        QPoint(10, 4), // Pillar O (North-East of O socket)
        QPoint(8, 8),  // Pillar L (South-East of L socket)
        QPoint(4, 6),  // Pillar D (South-West of D socket)
    };
    const QPixmap pillarSheet(QStringLiteral(":/sprites/astral_pillar.png"));
    for (int i = 0; i < 4; ++i) {
        Pillar p;
        p.cell = initialPillars[i];
        p.targetIndex = i;
        p.item = addProp(pillarSheet.copy(0, 0, kTile, kTile),
                         p.cell.x() * kTile, p.cell.y() * kTile, 4);

        // Label each pillar with its Unown letter (G, O, L, D)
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
    // 6. Shadow Barriers (Umbreon [Enter]) & Astral Gold Barriers (Espeon [E])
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

    // 7. Two Engraved Floor-Spell Hazards (Ember Sigils & Hex Circles)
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

    // Bookcase (left: cols 1..3, rows 1..2) & Desk (right: cols 12..13, rows 2..4)
    if (cell.x() >= 1 && cell.x() <= 3 && cell.y() >= 1 && cell.y() <= 2)
        return true;
    if (cell.x() >= 12 && cell.x() <= 13 && cell.y() >= 2 && cell.y() <= 4)
        return true;

    // Center wormhole core
    if (cell == m_wormholeCell)
        return true;

    // Sockets cannot be entered until it is their turn in G -> O -> L -> D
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

    if (m_phase != Phase::StudyPortal)
        return;

    const QPoint origin = m_trainerA->gridCell();
    const QPoint otherCell = m_trainerB ? m_trainerB->gridCell() : QPoint(-1, -1);

    // 1. Dispel nearby Astral (Gold) Barriers
    for (auto& b : m_barriers) {
        if (b.active && !b.isShadow && (b.cell - origin).manhattanLength() <= 2) {
            b.active = false;
            b.item->setVisible(false);
        }
    }

    // 2. Telekinetic Push, Pull, or Swap on an unlocked Astral Pillar (zero wall softlocks)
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
                // Case A: Space behind pillar is open -> push 1 tile away
                nextCell = pushCell;
            } else if (pullCell != origin && pullCell != otherCell && !isPhase1CellBlocked(pullCell)) {
                // Case B: Space behind pillar is blocked, Espeon is 2 tiles away -> pull 1 tile closer
                nextCell = pullCell;
            } else if (pullCell == origin) {
                // Case C: Pillar is pinned against a wall & Espeon is right next to it -> telekinetic swap!
                nextCell = origin;
                swapWithEspeon = true;
            } else {
                continue;
            }

            // Don't let the wrong pillar enter the currently active socket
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

            if (swapWithEspeon) {
                m_trainerA->placeAt(oldPillarCell.x(), oldPillarCell.y());
            }

            // Check if this pillar reached its matching G -> O -> L -> D socket in sequence
            if (p.targetIndex == m_nextExpectedSigil &&
                m_nextExpectedSigil < m_socketCells.size() &&
                p.cell == m_socketCells[m_nextExpectedSigil]) {
                p.locked = true;

                // Turn the pillar's Unown rune bright emerald green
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
}

void Level5::onUmbreonAbility()
{
    if (!m_trainerB)
        return;

    const QPointF pos = m_trainerB->pos();
    spawnAbilityVfx(QStringLiteral(":/fx/umbreon_darkpulse_fx.png"), pos);

    if (m_phase != Phase::StudyPortal)
        return;

    const QPoint origin = m_trainerB->gridCell();

    // Dispel nearby Shadow (Violet) Barriers
    for (auto& b : m_barriers) {
        if (b.active && b.isShadow && (b.cell - origin).manhattanLength() <= 2) {
            b.active = false;
            b.item->setVisible(false);
        }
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

    // Engraved floor-spell hazards
    const bool emberBursting = (m_emberCycleMs >= 2600);
    if (m_damageCooldownMs == 0) {
        const bool hitHex = m_hexCells.contains(cellA) || m_hexCells.contains(cellB);
        const bool hitEmber = emberBursting && (m_emberCells.contains(cellA) || m_emberCells.contains(cellB));
        if (hitHex || hitEmber) {
            m_damageCooldownMs = 1100;
            emit hazardDamaged(10);
        }
    }

    // Both trainers entering the opened circular Wormhole triggers Phase 2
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

    // Circular Wormhole animation
    if (m_wormholeItem) {
        const QPixmap portalSheet(QStringLiteral(":/sprites/distortion_portal.png"));
        const int f = m_portalOpen ? (1 + (animFrame % 3)) : 0;
        m_wormholeItem->setPixmap(portalSheet.copy(f * 48, 0, 48, 48));
    }

    // Barrier shimmer
    const QPixmap barrierSheet(QStringLiteral(":/sprites/rift_barriers.png"));
    for (const auto& b : m_barriers) {
        if (!b.active || !b.item)
            continue;
        const int base = b.isShadow ? 0 : 2;
        b.item->setPixmap(barrierSheet.copy((base + (animFrame % 2)) * kTile, 0, kTile, kTile));
    }

    // Ember Sigil cycle: 0..1800 dormant, 1800..2600 charging, 2600..3600 flame burst
    const int emberFrame = (m_emberCycleMs < 1800) ? 0 : (m_emberCycleMs < 2600 ? 1 : 2);
    const QPixmap emberSheet(QStringLiteral(":/sprites/rune_trap_fire.png"));
    for (auto* item : m_emberItems) {
        if (item)
            item->setPixmap(emberSheet.copy(emberFrame * kTile, 0, kTile, kTile));
    }

    // Hex Circle pulse
    const QPixmap hexSheet(QStringLiteral(":/sprites/rune_trap_curse.png"));
    for (int i = 0; i < m_hexItems.size(); ++i) {
        if (m_hexItems[i]) {
            const int f = (i % 2) * 2 + (animFrame % 2);
            m_hexItems[i]->setPixmap(hexSheet.copy(f * kTile, 0, kTile, kTile));
        }
    }
}

// =============================================================================
// STUBS FOR PHASES 2, 3, AND 4 (NEXT STEPS)
// =============================================================================
void Level5::enterPhase2()
{
    clearPhaseObjects();
    m_phase = Phase::DistortionRift;
    emit phaseChanged(m_phase);
}

void Level5::updatePhase2(int) {}

void Level5::enterPhase3()
{
    m_phase = Phase::GiratinaCapture;
    emit phaseChanged(m_phase);
}

void Level5::updatePhase3(int) {}
void Level5::onMousePress(const QPointF&) {}
void Level5::onMouseMove(const QPointF&) {}
void Level5::onMouseRelease(const QPointF&) {}

void Level5::enterPhase4()
{
    m_phase = Phase::CollapsingEscape;
    emit phaseChanged(m_phase);
}

void Level5::updatePhase4(int) {}

void Level5::requestClue()
{
    static constexpr char kLetters[4] = {'G', 'O', 'L', 'D'};
    if (m_phase == Phase::StudyPortal) {
        const QString nextChar = (m_nextExpectedSigil < 4)
        ? QString(QChar(kLetters[m_nextExpectedSigil]))
        : QStringLiteral("NONE (Step into Wormhole!)");
        emit dialogueRequested(
            QStringLiteral("CLUE — PHASE 1: WIZARD STUDY"),
            QStringLiteral("Next socket to lock: %1 (%2/4 done).\n"
                           "Use [Enter] (Umbreon) on Shadow barriers, [E] (Espeon) on Astral barriers, "
                           "and [E] beside a pillar to push it 1 tile away.")
                .arg(nextChar).arg(m_nextExpectedSigil)
            );
    } else {
        emit dialogueRequested(
            QStringLiteral("CLUE — CHAMBER V"),
            QStringLiteral("Espeon [E] and Umbreon [Enter] are your partner abilities in the Distortion Rift.")
            );
    }
}