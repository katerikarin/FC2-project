#include "CreditsWidget.h"

#include <QFile>
#include <QFontMetrics>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QPainter>
#include <QTransform>
#include <QtMath>
#include <algorithm>
#include <cmath>

// ============================================================================================
//  Tuning knobs - everything you might want to tweak lives here
// ============================================================================================
namespace {

constexpr int    TilePx           = 24;
constexpr int    MaxLogicalWidth  = 480;     // = map width (20 tiles); the view is never wider
constexpr double IntroFadeSec     = 1.8;     // black -> picture at the start
constexpr double TextSpeedPerUnit = 11.0;    // credits speed in screen px/s per scale unit
constexpr double TextDoneAt       = 0.90;    // pan progress at which the last credit line leaves
constexpr double DarkStart        = 0.86;    // pan progress where the fade to black begins
constexpr double BlackHoldSec     = 1.1;
constexpr double EndFadeInSec     = 2.2;
constexpr double EndAutoReturnSec = 14.0;    // title screen comes back on its own after this
constexpr double FastForwardMul   = 4.0;
constexpr double WaterFrameSec    = 0.30;
constexpr double HeartPeriodSec   = 2.7;     // a heart pops up this often above each Pokemon
constexpr double HeartLifeSec     = 1.5;

// The sprites for Pikachu / Giratina face away from their trainers in the PNGs, so mirror them.
constexpr bool   MirrorPikachu    = true;
constexpr bool   MirrorGiratina   = true;
constexpr int    PikachuFrameW    = 24;
constexpr int    GiratinaFrameW   = 30;      // mini_giratina_sheet.png is 60x25 = 2 frames

const QColor ColHeader(255, 222, 18);
const QColor ColRole(150, 232, 255);
const QColor ColName(255, 255, 255);
const QColor ColOutline(8, 14, 12, 235);

double smoothstep(double a, double b, double x)
{
    const double t = qBound(0.0, (x - a) / (b - a), 1.0);
    return t * t * (3.0 - 2.0 * t);
}

uint cellHash(int r, int c)
{
    uint h = uint(r) * 73856093u ^ uint(c) * 19349663u;
    h ^= h >> 13;
    h *= 0x5bd1e995u;
    h ^= h >> 15;
    return h;
}

QList<QPixmap> splitFrames(const QPixmap& sheet, int frameW, bool mirror)
{
    QList<QPixmap> out;
    if (sheet.isNull() || frameW <= 0)
        return out;
    for (int x = 0; x + frameW <= sheet.width(); x += frameW) {
        QPixmap f = sheet.copy(x, 0, frameW, sheet.height());
        if (mirror)
            f = QPixmap::fromImage(f.toImage().transformed(QTransform().scale(-1, 1)));
        out.append(f);
    }
    return out;
}

QPixmap tinted(const QPixmap& src, const QColor& rgb, double alphaMul)
{
    QImage img = src.toImage().convertToFormat(QImage::Format_ARGB32);
    for (int y = 0; y < img.height(); ++y) {
        QRgb* line = reinterpret_cast<QRgb*>(img.scanLine(y));
        for (int x = 0; x < img.width(); ++x)
            line[x] = qRgba(rgb.red(), rgb.green(), rgb.blue(), int(qAlpha(line[x]) * alphaMul));
    }
    return QPixmap::fromImage(img);
}

void drawOutlinedText(QPainter& p, const QRect& r, int flags, const QString& s, const QColor& fill, int o)
{
    static const int d[8][2] = {{-1,-1},{0,-1},{1,-1},{-1,0},{1,0},{-1,1},{0,1},{1,1}};
    p.setPen(ColOutline);
    for (const auto& v : d)
        p.drawText(r.translated(v[0] * o, v[1] * o), flags, s);
    p.setPen(fill);
    p.drawText(r, flags, s);
}

struct CloudDef  { bool big; double x0, y, speed; };
struct BirdDef   { double y, speed, x0, phase; int dir; };
struct ButterDef { double cx, cy, rx, ry, w, ph; };

const CloudDef kClouds[] = {
    {true,  40,  24, 5.0}, {false, 300, 150, 3.5}, {true, 120, 270, 4.2},
    {false, 380, 390, 6.0}, {true,  20, 520, 3.0}, {false, 250, 650, 4.8},
    };
const BirdDef kBirds[] = {
    {44, 24, 40, 0.0, +1}, {104, 18, 320, 1.3, -1}, {160, 27, 120, 2.1, +1}, {338, 21, 220, 0.6, -1},
    };
const ButterDef kButterflies[] = {
    {190, 575, 46, 20, 0.9, 0.0}, {330, 630, 36, 16, 1.2, 2.0},
    {110, 700, 40, 18, 1.0, 4.0}, {270, 320, 50, 22, 0.8, 1.0},
    };

} // namespace

// ============================================================================================
//  Construction / assets
// ============================================================================================
CreditsWidget::CreditsWidget(QWidget* parent)
    : QWidget(parent)
{
    hide();
    setFocusPolicy(Qt::StrongFocus);
    setAttribute(Qt::WA_OpaquePaintEvent);

    loadAssets();
    m_ready = loadMap();
    if (m_ready)
        buildBaseLayers();

    m_skipBtn = new QPushButton(QStringLiteral("RETURN TO TITLE ▶"), this);
    m_skipBtn->setFocusPolicy(Qt::NoFocus);
    m_skipBtn->setCursor(Qt::PointingHandCursor);
    m_skipBtn->setStyleSheet(QStringLiteral(
        "QPushButton {"
        "  background-color: rgba(20, 42, 28, 225);"
        "  color: #ffde12;"
        "  border: 2px solid #ffde12;"
        "  border-radius: 6px;"
        "  padding: 8px 16px;"
        "  font-weight: bold;"
        "}"
        "QPushButton:hover {"
        "  background-color: #2f6645;"
        "  color: #ffffff;"
        "}"));
    connect(m_skipBtn, &QPushButton::clicked, this, [this]() {
        stopCredits();
        emit finished();
    });
}

void CreditsWidget::loadAssets()
{
    m_tileset.load(QStringLiteral(":/tiles/epilogue_tileset.png"));
    QFile jf(QStringLiteral(":/tiles/epilogue_tileset.json"));
    if (jf.open(QIODevice::ReadOnly)) {
        const QJsonObject tiles = QJsonDocument::fromJson(jf.readAll()).object().value(QStringLiteral("tiles")).toObject();
        for (auto it = tiles.begin(); it != tiles.end(); ++it) {
            const QJsonArray a = it.value().toArray();
            if (a.size() >= 2)
                m_tileCoords.insert(it.key(), QPoint(a[0].toInt(), a[1].toInt()));
        }
    }

    m_treeBig.load(QStringLiteral(":/sprites/epi_tree_big.png"));
    m_treePine.load(QStringLiteral(":/sprites/epi_tree_pine.png"));
    m_treeSmall.load(QStringLiteral(":/sprites/epi_tree_small.png"));
    m_bush.load(QStringLiteral(":/sprites/epi_bush.png"));
    m_rock.load(QStringLiteral(":/sprites/epi_rock.png"));
    m_seaRock.load(QStringLiteral(":/sprites/epi_sea_rock.png"));
    m_cloudA.load(QStringLiteral(":/sprites/epi_cloud_a.png"));
    m_cloudB.load(QStringLiteral(":/sprites/epi_cloud_b.png"));
    if (!m_cloudA.isNull()) m_cloudShadowA = tinted(m_cloudA, QColor(18, 48, 30), 0.30);
    if (!m_cloudB.isNull()) m_cloudShadowB = tinted(m_cloudB, QColor(18, 48, 30), 0.30);

    m_t1Frames   = splitFrames(QPixmap(QStringLiteral(":/sprites/trainer1_petting.png")), 24, false);
    m_t2Frames   = splitFrames(QPixmap(QStringLiteral(":/sprites/trainer2_playing.png")), 24, false);
    m_pikaFrames = splitFrames(QPixmap(QStringLiteral(":/sprites/mini_pikachu.png")), PikachuFrameW, MirrorPikachu);
    m_giraFrames = splitFrames(QPixmap(QStringLiteral(":/sprites/mini_giratina_sheet.png")), GiratinaFrameW, MirrorGiratina);

    m_heartFrames     = splitFrames(QPixmap(QStringLiteral(":/sprites/epi_heart_emote.png")), 16, false);
    m_wingFramesR     = splitFrames(QPixmap(QStringLiteral(":/sprites/epi_wingull.png")), 24, false);
    m_wingFramesL     = splitFrames(QPixmap(QStringLiteral(":/sprites/epi_wingull.png")), 24, true);
    m_butterflyFrames = splitFrames(QPixmap(QStringLiteral(":/sprites/epi_butterfly.png")), 12, false);

    m_logoPix.load(QStringLiteral(":/sprites/title_logo.png"));
}

bool CreditsWidget::loadMap()
{
    QFile f(QStringLiteral(":/maps/epilogue.txt"));
    if (!f.open(QIODevice::ReadOnly | QIODevice::Text) || m_tileset.isNull())
        return false;

    QStringList rows;
    while (!f.atEnd()) {
        QString line = QString::fromUtf8(f.readLine());
        line.remove(QLatin1Char('\r'));
        line.remove(QLatin1Char('\n'));
        if (line.startsWith(QLatin1Char('#')) || line.trimmed().isEmpty())
            continue;
        rows << line;
    }
    if (rows.isEmpty())
        return false;

    m_rows = rows.size();
    m_cols = 0;
    for (const QString& r : rows)
        m_cols = qMax(m_cols, int(r.size()));
    for (QString& r : rows)
        while (r.size() < m_cols)
            r.append(QLatin1Char('.'));

    const QString terrainChars = QStringLiteral(".,g~Hrs");
    const QString objectChars  = QStringLiteral("TpobkzP12G");

    m_terrain = rows;
    m_objects.clear();
    m_hasCell1 = m_hasCell2 = m_hasCellP = m_hasCellG = false;

    for (int r = 0; r < m_rows; ++r) {
        for (int c = 0; c < m_cols; ++c) {
            const QChar ch = rows[r][c];
            if (!objectChars.contains(ch))
                continue;

            // the ground under an object = the nearest terrain character around it
            QChar ground = QLatin1Char('.');
            if (ch == QLatin1Char('z')) {
                ground = QLatin1Char('~');
            } else {
                bool found = false;
                for (int d = 1; d <= 4 && !found; ++d) {
                    const int dr[4] = {0, 0, -d, d};
                    const int dc[4] = {-d, d, 0, 0};
                    for (int k = 0; k < 4 && !found; ++k) {
                        const int rr = r + dr[k], cc = c + dc[k];
                        if (rr < 0 || cc < 0 || rr >= m_rows || cc >= m_cols)
                            continue;
                        if (terrainChars.contains(rows[rr][cc])) {
                            ground = rows[rr][cc];
                            found = true;
                        }
                    }
                }
            }
            m_terrain[r][c] = ground;

            switch (ch.toLatin1()) {
            case '1': m_cell1 = QPoint(c, r); m_hasCell1 = true; break;
            case '2': m_cell2 = QPoint(c, r); m_hasCell2 = true; break;
            case 'P': m_cellP = QPoint(c, r); m_hasCellP = true; break;
            case 'G': m_cellG = QPoint(c, r); m_hasCellG = true; break;
            default:  m_objects.append({ch, r, c}); break;
            }
        }
    }
    return true;
}

// ============================================================================================
//  Tile selection (auto-tiling) and the pre-rendered map
// ============================================================================================
QChar CreditsWidget::terrainAt(int row, int col) const
{
    row = qBound(0, row, m_rows - 1);
    col = qBound(0, col, m_cols - 1);
    return m_terrain[row][col];
}

QString CreditsWidget::tileNameFor(int r, int c, int waterFrame) const
{
    const QChar t = terrainAt(r, c);

    if (t == QLatin1Char('~'))
        return QStringLiteral("water_%1").arg(waterFrame);

    if (t == QLatin1Char('H')) {
        const bool n = terrainAt(r - 1, c) != QLatin1Char('H');
        const bool s = terrainAt(r + 1, c) != QLatin1Char('H');
        const bool w = terrainAt(r, c - 1) != QLatin1Char('H');
        const bool e = terrainAt(r, c + 1) != QLatin1Char('H');
        if (s)
            return w ? QStringLiteral("hill_cliff_w") : (e ? QStringLiteral("hill_cliff_e") : QStringLiteral("hill_cliff"));
        if (n && w) return QStringLiteral("hill_nw");
        if (n && e) return QStringLiteral("hill_ne");
        if (n)      return QStringLiteral("hill_n");
        if (w)      return QStringLiteral("hill_w");
        if (e)      return QStringLiteral("hill_e");
        return QStringLiteral("hill_fill");
    }

    if (t == QLatin1Char('r')) {
        int mask = 0;
        if (terrainAt(r - 1, c) == QLatin1Char('r')) mask |= 1;   // N
        if (terrainAt(r, c + 1) == QLatin1Char('r')) mask |= 2;   // E
        if (terrainAt(r + 1, c) == QLatin1Char('r')) mask |= 4;   // S
        if (terrainAt(r, c - 1) == QLatin1Char('r')) mask |= 8;   // W
        if (mask == 0) mask = 10;
        return QStringLiteral("road_%1").arg(mask);
    }

    // ---- land: right under a cliff, next to the sea, or plain ground ----
    if (terrainAt(r - 1, c) == QLatin1Char('H'))
        return QStringLiteral("hill_shadow");

    const bool wn = terrainAt(r - 1, c) == QLatin1Char('~');
    const bool ws = terrainAt(r + 1, c) == QLatin1Char('~');
    const bool we = terrainAt(r, c + 1) == QLatin1Char('~');
    const bool ww = terrainAt(r, c - 1) == QLatin1Char('~');
    const int edges = int(wn) + int(ws) + int(we) + int(ww);
    if (edges == 1) {
        if (wn) return QStringLiteral("shore_N");
        if (ws) return QStringLiteral("shore_S");
        if (we) return QStringLiteral("shore_E");
        return QStringLiteral("shore_W");
    }
    if (edges >= 2) {
        if (wn && ww) return QStringLiteral("shore_NW");
        if (wn && we) return QStringLiteral("shore_NE");
        if (ws && ww) return QStringLiteral("shore_SW");
        if (ws && we) return QStringLiteral("shore_SE");
        // unsupported shapes (opposite sides / 3 sides): fall back to a single edge
        if (wn) return QStringLiteral("shore_N");
        if (ws) return QStringLiteral("shore_S");
        return we ? QStringLiteral("shore_E") : QStringLiteral("shore_W");
    }
    if (terrainAt(r - 1, c - 1) == QLatin1Char('~')) return QStringLiteral("shore_in_NW");
    if (terrainAt(r - 1, c + 1) == QLatin1Char('~')) return QStringLiteral("shore_in_NE");
    if (terrainAt(r + 1, c - 1) == QLatin1Char('~')) return QStringLiteral("shore_in_SW");
    if (terrainAt(r + 1, c + 1) == QLatin1Char('~')) return QStringLiteral("shore_in_SE");

    if (t == QLatin1Char('s')) return QStringLiteral("sand");
    if (t == QLatin1Char('g')) return QStringLiteral("tall_grass");
    if (t == QLatin1Char(',')) return QStringLiteral("grass_flowers");
    const uint v = cellHash(r, c) % 100;
    if (v < 58) return QStringLiteral("grass_a");
    if (v < 80) return QStringLiteral("grass_b");
    if (v < 96) return QStringLiteral("grass_c");
    return QStringLiteral("grass_flowers");
}

void CreditsWidget::drawTile(QPainter& p, const QString& name, int x, int y) const
{
    const auto it = m_tileCoords.constFind(name);
    if (it == m_tileCoords.constEnd()) {
        p.fillRect(x, y, TilePx, TilePx, QColor(255, 0, 255));   // missing tile = magenta
        return;
    }
    p.drawPixmap(x, y, m_tileset, it->x() * TilePx, it->y() * TilePx, TilePx, TilePx);
}

const QPixmap* CreditsWidget::objectPixmap(QChar kind) const
{
    switch (kind.toLatin1()) {
    case 'T': return &m_treeBig;
    case 'p': return &m_treePine;
    case 'o': return &m_treeSmall;
    case 'b': return &m_bush;
    case 'k': return &m_rock;
    case 'z': return &m_seaRock;
    default:  return nullptr;
    }
}

void CreditsWidget::drawMapObjects(QPainter& p) const
{
    QList<MapObject> sorted = m_objects;
    std::stable_sort(sorted.begin(), sorted.end(), [this](const MapObject& a, const MapObject& b) {
        const QPixmap* pa = objectPixmap(a.kind);
        const QPixmap* pb = objectPixmap(b.kind);
        return a.row * TilePx + (pa ? pa->height() : 0) < b.row * TilePx + (pb ? pb->height() : 0);
    });
    for (const MapObject& o : sorted) {
        const QPixmap* pix = objectPixmap(o.kind);
        if (pix && !pix->isNull())
            p.drawPixmap(o.col * TilePx, o.row * TilePx, *pix);
    }
}

void CreditsWidget::buildBaseLayers()
{
    for (int f = 0; f < 4; ++f) {
        m_base[f] = QPixmap(m_cols * TilePx, m_rows * TilePx);
        m_base[f].fill(Qt::black);
        QPainter p(&m_base[f]);
        for (int r = 0; r < m_rows; ++r)
            for (int c = 0; c < m_cols; ++c)
                drawTile(p, tileNameFor(r, c, f), c * TilePx, r * TilePx);
        drawMapObjects(p);
    }
}

// ============================================================================================
//  Credits text
// ============================================================================================
void CreditsWidget::buildCreditLines(int clearedCount, int totalClues)
{
    m_entries.clear();
    auto add = [this](CreditEntry::Style st, const QString& txt = QString()) {
        m_entries.append({txt, st});
    };
    const auto H = CreditEntry::Header;
    const auto R = CreditEntry::Role;
    const auto N = CreditEntry::Name;
    const auto S = CreditEntry::Spacer;

    add(CreditEntry::Logo);
    add(R, QStringLiteral("THE DISTORTION EXPEDITION"));
    add(S); add(S); add(S);

    add(H, QStringLiteral("EXPEDITION RECORD"));
    add(N, QStringLiteral("CHAMBERS CLEARED: %1 / 5").arg(clearedCount));
    add(N, QStringLiteral("UNOWN SIGILS DECIPHERED: %1 / 5").arg(totalClues));
    add(N, QStringLiteral("GIRATINA: NOW A VERY GOOD FRIEND"));
    add(S); add(S);

    // ---------------- PLACEHOLDER CREDITS (swap in the real names later) ----------------
    add(H, QStringLiteral("DIRECTED BY"));
    add(N, QStringLiteral("ADHAM KHATER"));
    add(S);
    add(H, QStringLiteral("PRODUCED BY"));
    add(N, QStringLiteral("ADHAM KHATER - ALI AHMED"));
    add(N, QStringLiteral("MALEK ELSAYED - AHMED TAIA"));
    add(S); add(S);

    add(R, QStringLiteral("LEAD PROGRAMMER"));
    add(N, QStringLiteral("ADHAM KHATER"));
    add(S);
    add(R, QStringLiteral("PUZZLE & LEVEL DESIGN"));
    add(N, QStringLiteral("ALI AHMED & MALEK ELSAYED - LEVEL 1"));
    add(N, QStringLiteral("AHMED TAIA - LEVEL 2"));
    add(N, QStringLiteral("MALEK ELSAYED - LEVEL 3"));
    add(N, QStringLiteral("ALI AHMED - LEVEL 4"));
    add(N, QStringLiteral("ADHAM KHATER - LEVEL 5"));
    add(S);
    add(R, QStringLiteral("PIXEL ART & ANIMATION"));
    add(N, QStringLiteral("ADHAM KHATER"));
    add(N, QStringLiteral("ALI AHMED"));
    add(S);
    add(R, QStringLiteral("MUSIC & SOUND"));
    add(N, QStringLiteral("NO ONE (THERE WAS NO TIME FOR MUSIC)"));
    add(S);
    add(R, QStringLiteral("DIALOGUE & STORY"));
    add(N, QStringLiteral("ADHAM KHATER"));
    add(S);
    add(R, QStringLiteral("QUALITY ASSURANCE"));
    add(N, QStringLiteral("A VERY BRAVE WARTORTLE"));
    add(S); add(S);

    add(H, QStringLiteral("THE FIVE CHAMBERS"));
    add(N, QStringLiteral("I - MOSSY CAVE"));
    add(N, QStringLiteral("II - OVERGROWN FOREST"));
    add(N, QStringLiteral("III - FLOODED ROUTE"));
    add(N, QStringLiteral("IV - RUINED TOWER"));
    add(N, QStringLiteral("V - DISTORTION RIFT"));
    add(S); add(S);

    add(H, QStringLiteral("PARTNER POKEMON"));
    add(N, QStringLiteral("ESPEON - FLASH & PSYCHIC"));
    add(N, QStringLiteral("UMBREON - DARK PULSE"));
    add(N, QStringLiteral("WARTORTLE - WATER CANNON"));
    add(N, QStringLiteral("MACHOP - STRENGTH"));
    add(N, QStringLiteral("GIRATINA - BEING PETTED"));
    add(N, QStringLiteral("PIKACHU - ALSO BEING PETTED"));
    add(S); add(S);

    add(H, QStringLiteral("SPECIAL THANKS"));
    add(N, QStringLiteral("MOM"));
    add(N, QStringLiteral("THE ONE BUG WE CALLED A FEATURE"));
    add(N, QStringLiteral("COFFEE"));
    add(N, QStringLiteral("YOU"));
    add(S); add(S);

    add(H, QStringLiteral("BUILT WITH C++ & QT6"));
    add(N, QStringLiteral("THANK YOU FOR PLAYING!"));
    add(S); add(S);
}

int CreditsWidget::computeScale() const
{
    return qMax(1, int(std::ceil(width() / double(MaxLogicalWidth))));
}

void CreditsWidget::layoutCredits()
{
    m_scale = computeScale();
    const int S = m_scale;

    m_textW = qMax(220.0, width() * 0.54);
    m_entryY.clear();
    m_entryH.clear();

    QFont fh = font(); fh.setPixelSize(7 * S);              fh.setStyleStrategy(QFont::NoAntialias);
    QFont fr = font(); fr.setPixelSize(qRound(4.6 * S));    fr.setStyleStrategy(QFont::NoAntialias);
    QFont fn = font(); fn.setPixelSize(qRound(5.6 * S));    fn.setStyleStrategy(QFont::NoAntialias);
    const int wrap = Qt::AlignCenter | Qt::TextWordWrap;

    double y = 0.0;
    for (const CreditEntry& e : std::as_const(m_entries)) {
        double h = 0.0;
        switch (e.style) {
        case CreditEntry::Spacer: h = 7.0 * S; break;
        case CreditEntry::Logo:
            if (!m_logoPix.isNull()) {
                const double lw = qMin(m_textW, width() * 0.46);
                h = lw * m_logoPix.height() / m_logoPix.width() + 6.0 * S;
            }
            break;
        case CreditEntry::Header:
            h = QFontMetrics(fh).boundingRect(QRect(0, 0, int(m_textW), 10000), wrap, e.text).height() + 4.0 * S;
            break;
        case CreditEntry::Role:
            h = QFontMetrics(fr).boundingRect(QRect(0, 0, int(m_textW), 10000), wrap, e.text).height() + 2.5 * S;
            break;
        case CreditEntry::Name:
            h = QFontMetrics(fn).boundingRect(QRect(0, 0, int(m_textW), 10000), wrap, e.text).height() + 3.0 * S;
            break;
        }
        m_entryY.append(y);
        m_entryH.append(h);
        y += h;
    }
    m_textH = y;

    // total time = long enough for the text to cross the screen at a calm reading speed
    const double speed = TextSpeedPerUnit * S;
    m_duration = qMax(25.0, (height() + m_textH) / (TextDoneAt * speed));
}

// ============================================================================================
//  Lifecycle / input
// ============================================================================================
void CreditsWidget::startCredits(int clearedCount, int totalClues)
{
    buildCreditLines(clearedCount, totalClues);
    m_active = true;
    m_fast = false;
    m_phase = Phase::Pan;
    m_progress = 0.0;
    m_phaseT = 0.0;
    m_time = 0.0;

    layoutCredits();
    show();
    raise();
    setFocus(Qt::OtherFocusReason);
    QWidget::update();
}

void CreditsWidget::stopCredits()
{
    m_active = false;
    m_fast = false;
    hide();
}

void CreditsWidget::seekForPreview(double progress, double animSeconds)
{
    if (m_entries.isEmpty()) {
        buildCreditLines(5, 5);
        layoutCredits();
    }
    m_active = true;
    m_phase = Phase::Pan;
    m_progress = qBound(0.0, progress, 1.0);
    m_time = animSeconds;
    QWidget::update();
}

void CreditsWidget::resizeEvent(QResizeEvent* event)
{
    QWidget::resizeEvent(event);
    if (m_skipBtn) {
        m_skipBtn->adjustSize();
        m_skipBtn->move(width() - m_skipBtn->width() - 24, height() - m_skipBtn->height() - 20);
    }
    if (!m_entries.isEmpty())
        layoutCredits();
}

void CreditsWidget::update(double dt)
{
    if (!m_active)
        return;

    dt = qBound(0.0, dt, 0.1);
    m_time += dt;

    switch (m_phase) {
    case Phase::Pan:
        m_progress += dt * (m_fast ? FastForwardMul : 1.0) / m_duration;
        if (m_progress >= 1.0) {
            m_progress = 1.0;
            m_phase = Phase::BlackHold;
            m_phaseT = 0.0;
        }
        break;
    case Phase::BlackHold:
        m_phaseT += dt;
        if (m_phaseT >= BlackHoldSec) {
            m_phase = Phase::TheEnd;
            m_phaseT = 0.0;
        }
        break;
    case Phase::TheEnd:
        m_phaseT += dt;
        if (m_phaseT >= EndAutoReturnSec) {
            stopCredits();
            emit finished();
            return;
        }
        break;
    }
    QWidget::update();
}

void CreditsWidget::keyPressEvent(QKeyEvent* event)
{
    if (!m_active) {
        QWidget::keyPressEvent(event);
        return;
    }

    const int k = event->key();
    const bool ff = (k == Qt::Key_Space || k == Qt::Key_Down || k == Qt::Key_Return || k == Qt::Key_Enter);

    if (k == Qt::Key_Escape || (m_phase == Phase::TheEnd && ff)) {
        stopCredits();
        emit finished();
        event->accept();
        return;
    }
    if (ff) {
        m_fast = true;
        event->accept();
        return;
    }
    QWidget::keyPressEvent(event);
}

void CreditsWidget::keyReleaseEvent(QKeyEvent* event)
{
    const int k = event->key();
    if (k == Qt::Key_Space || k == Qt::Key_Down || k == Qt::Key_Return || k == Qt::Key_Enter) {
        m_fast = false;
        event->accept();
        return;
    }
    QWidget::keyReleaseEvent(event);
}

void CreditsWidget::mousePressEvent(QMouseEvent* event)
{
    if (m_active && event->button() == Qt::LeftButton) {
        if (m_phase == Phase::TheEnd) {
            stopCredits();
            emit finished();
        } else {
            m_fast = true;
        }
        event->accept();
        return;
    }
    QWidget::mousePressEvent(event);
}

void CreditsWidget::mouseReleaseEvent(QMouseEvent* event)
{
    if (event->button() == Qt::LeftButton) {
        m_fast = false;
        event->accept();
        return;
    }
    QWidget::mouseReleaseEvent(event);
}

// ============================================================================================
//  World drawing (done at pixel-art resolution into m_buffer, then scaled up)
// ============================================================================================
double CreditsWidget::currentCamY(double viewH) const
{
    const double mapH = m_rows * TilePx;
    const double maxCam = qMax(0.0, mapH - viewH);
    const double eased = 0.5 - 0.5 * std::cos(M_PI * m_progress);    // ease in / out
    return eased * maxCam;
}

void CreditsWidget::drawHeart(QPainter& p, int x, int y, double heartT) const
{
    if (heartT >= HeartLifeSec || m_heartFrames.isEmpty())
        return;
    const double rise = heartT / HeartLifeSec * 14.0;
    const double fade = heartT < 1.05 ? 1.0 : 1.0 - (heartT - 1.05) / (HeartLifeSec - 1.05);
    const int frame = int(heartT / 0.22) % m_heartFrames.size();
    p.setOpacity(qBound(0.0, fade, 1.0));
    p.drawPixmap(x, qRound(y - rise), m_heartFrames[frame]);
    p.setOpacity(1.0);
}

void CreditsWidget::drawActors(QPainter& p) const
{
    const double t = m_time;
    auto shadow = [&p](double cx, double cy, double w, double h, int a) {
        p.setPen(Qt::NoPen);
        p.setBrush(QColor(20, 60, 30, a));
        p.drawEllipse(QPointF(cx, cy), w / 2.0, h / 2.0);
    };
    auto pick = [](const QList<QPixmap>& fr, double idx) -> const QPixmap* {
        return fr.isEmpty() ? nullptr : &fr[int(idx) % fr.size()];
    };

    // ---- Trainer 1 petting Pikachu (left side) ----
    if (m_hasCell1) {
        const double ht = std::fmod(t + 1.3, HeartPeriodSec);
        const QPoint tp(m_cell1.x() * TilePx, m_cell1.y() * TilePx);
        shadow(tp.x() + 12, tp.y() + 22, 16, 5, 75);
        if (const QPixmap* f = pick(m_t1Frames, t / 0.38))
            p.drawPixmap(tp, *f);

        if (m_hasCellP) {
            const double hop = ht < 0.30 ? -std::abs(std::sin(ht / 0.30 * M_PI)) * 4.0 : 0.0;
            const QPoint pp(m_cellP.x() * TilePx - 5, m_cellP.y() * TilePx);
            shadow(pp.x() + 12, pp.y() + 22, 12 - hop * 0.6, 4, 75);
            if (const QPixmap* f = pick(m_pikaFrames, t / 0.5))
                p.drawPixmap(pp.x(), qRound(pp.y() + hop), *f);
            drawHeart(p, pp.x() + 4, pp.y() - 13, ht);
        }
    }

    // ---- Trainer 2 petting Giratina (right side) ----
    if (m_hasCell2) {
        const double ht = std::fmod(t, HeartPeriodSec);
        const QPoint tp(m_cell2.x() * TilePx + 2, m_cell2.y() * TilePx);
        shadow(tp.x() + 12, tp.y() + 22, 16, 5, 75);
        if (const QPixmap* f = pick(m_t2Frames, t / 0.38))
            p.drawPixmap(tp, *f);

        if (m_hasCellG) {
            const double bob = std::sin(t * 2.3) * 2.0;
            const double lift = 3.0;                                   // it hovers a little
            const QPoint gp(m_cellG.x() * TilePx - 3, m_cellG.y() * TilePx - 1);
            shadow(gp.x() + 15, gp.y() + 27, 20 - bob * 0.8, 5, 70);
            if (const QPixmap* f = pick(m_giraFrames, t / 0.5))
                p.drawPixmap(gp.x(), qRound(gp.y() - lift + bob), *f);
            drawHeart(p, gp.x() + 14, gp.y() - 14, ht);
        }
    }
}

void CreditsWidget::drawButterflies(QPainter& p) const
{
    if (m_butterflyFrames.isEmpty())
        return;
    for (const ButterDef& b : kButterflies) {
        const double x = b.cx + b.rx * std::sin(b.w * m_time + b.ph);
        const double y = b.cy + b.ry * std::sin(2.0 * b.w * m_time + b.ph * 1.7);
        const int fr = int(m_time * 8.0 + b.ph) % m_butterflyFrames.size();
        p.drawPixmap(qRound(x) - 6, qRound(y) - 6, m_butterflyFrames[fr]);
    }
}

void CreditsWidget::drawWingulls(QPainter& p) const
{
    if (m_wingFramesR.isEmpty())
        return;
    const double span = m_cols * TilePx + 96.0;
    for (const BirdDef& b : kBirds) {
        double x = std::fmod(b.x0 + b.dir * b.speed * m_time, span);
        if (x < 0) x += span;
        x -= 48.0;
        const double y = b.y + std::sin(m_time * 1.3 + b.phase) * 6.0;
        const int fr = int(m_time * 4.0 + b.phase) % m_wingFramesR.size();
        p.setPen(Qt::NoPen);
        p.setBrush(QColor(10, 40, 70, 45));
        p.drawEllipse(QPointF(x + 12, y + 26), 7, 2.2);                // little shadow on the ground/sea
        p.drawPixmap(qRound(x), qRound(y), (b.dir > 0 ? m_wingFramesR : m_wingFramesL)[fr]);
    }
}

void CreditsWidget::drawCloudShadows(QPainter& p) const
{
    const double mapW = m_cols * TilePx;
    for (const CloudDef& c : kClouds) {
        const QPixmap& sh = c.big ? m_cloudShadowA : m_cloudShadowB;
        if (sh.isNull()) continue;
        const double span = mapW + sh.width() + 40.0;
        const double x = std::fmod(c.x0 + c.speed * m_time, span) - sh.width();
        p.drawPixmap(qRound(x) + 10, qRound(c.y) + 28, sh);
    }
}

void CreditsWidget::drawClouds(QPainter& p) const
{
    const double mapW = m_cols * TilePx;
    for (const CloudDef& c : kClouds) {
        const QPixmap& cl = c.big ? m_cloudA : m_cloudB;
        if (cl.isNull()) continue;
        const double span = mapW + cl.width() + 40.0;
        const double x = std::fmod(c.x0 + c.speed * m_time, span) - cl.width();
        p.drawPixmap(qRound(x), qRound(c.y), cl);
    }
}

void CreditsWidget::drawWorld(QPainter& screen)
{
    const int S = m_scale;
    const int vw = int(std::ceil(width() / double(S)));
    const int vh = int(std::ceil(height() / double(S))) + 1;           // +1 row for sub-pixel scrolling
    if (m_buffer.size() != QSize(vw, vh))
        m_buffer = QImage(vw, vh, QImage::Format_ARGB32_Premultiplied);

    const double viewH = height() / double(S);
    const double camY = currentCamY(viewH);
    const int camYi = int(std::floor(camY));
    const double frac = camY - camYi;
    const int camX = (m_cols * TilePx - vw) / 2;

    const int waterFrame = int(m_time / WaterFrameSec) % 4;

    QPainter p(&m_buffer);
    p.fillRect(m_buffer.rect(), Qt::black);
    p.drawPixmap(0, 0, m_base[waterFrame], camX, camYi, vw, vh);
    p.translate(-camX, -camYi);

    drawCloudShadows(p);
    drawActors(p);
    drawButterflies(p);
    drawWingulls(p);
    drawClouds(p);
    p.end();

    screen.drawImage(QRect(0, -qRound(frac * S), vw * S, vh * S), m_buffer);
}

// ============================================================================================
//  Text overlays
// ============================================================================================
void CreditsWidget::drawCredits(QPainter& p) const
{
    const int S = m_scale;
    const int H = height();
    const double tp = qMin(1.0, m_progress / TextDoneAt);
    const double top = H - tp * (H + m_textH);
    const double x0 = (width() - m_textW) / 2.0;
    const int o = qMax(1, S / 2);
    const int wrap = Qt::AlignCenter | Qt::TextWordWrap;
    const double edge = H * 0.11;

    QFont fh = font(); fh.setPixelSize(7 * S);           fh.setStyleStrategy(QFont::NoAntialias);
    QFont fr = font(); fr.setPixelSize(qRound(4.6 * S)); fr.setStyleStrategy(QFont::NoAntialias);
    QFont fn = font(); fn.setPixelSize(qRound(5.6 * S)); fn.setStyleStrategy(QFont::NoAntialias);

    for (int i = 0; i < m_entries.size(); ++i) {
        const CreditEntry& e = m_entries[i];
        const double y = top + m_entryY[i];
        const double h = m_entryH[i];
        if (y + h < 0 || y > H || e.style == CreditEntry::Spacer)
            continue;

        const double mid = y + h * 0.5;
        const double a = qBound(0.0, qMin(mid, H - mid) / edge, 1.0);
        p.setOpacity(a);

        if (e.style == CreditEntry::Logo) {
            if (!m_logoPix.isNull()) {
                const int lw = int(qMin(m_textW, width() * 0.46));
                const int lh = lw * m_logoPix.height() / m_logoPix.width();
                p.drawPixmap(QRect(int((width() - lw) / 2.0), int(y), lw, lh), m_logoPix);
            } else {
                // no title_logo.png: fall back to a big text title
                QFont big = font(); big.setPixelSize(12 * S); big.setStyleStrategy(QFont::NoAntialias);
                p.setFont(big);
                drawOutlinedText(p, QRect(int(x0), int(y), int(m_textW), int(h)), wrap,
                                 QStringLiteral("RUINS OF THE UNOWN"), ColHeader, o);
            }
            continue;
        }

        const QRect r(QPoint(qRound(x0), qRound(y)), QSize(qRound(m_textW), qRound(h)));
        if (e.style == CreditEntry::Header) {
            p.setFont(fh);
            drawOutlinedText(p, r, wrap, e.text, ColHeader, o);
        } else if (e.style == CreditEntry::Role) {
            p.setFont(fr);
            drawOutlinedText(p, r, wrap, e.text, ColRole, o);
        } else {
            p.setFont(fn);
            drawOutlinedText(p, r, wrap, e.text, ColName, o);
        }
    }
    p.setOpacity(1.0);
}

void CreditsWidget::drawTheEnd(QPainter& p) const
{
    const int S = m_scale;
    const double a = (m_phase == Phase::TheEnd) ? smoothstep(0.0, EndFadeInSec, m_phaseT) : 0.0;
    if (a <= 0.0)
        return;

    p.setOpacity(a);
    QFont big = font(); big.setPixelSize(16 * S); big.setStyleStrategy(QFont::NoAntialias);
    QFont mid = font(); mid.setPixelSize(qRound(5.6 * S)); mid.setStyleStrategy(QFont::NoAntialias);
    const int o = qMax(1, S / 2);
    const int cy = height() / 2;

    p.setFont(big);
    drawOutlinedText(p, QRect(0, cy - 20 * S, width(), 20 * S), Qt::AlignCenter,
                     QStringLiteral("THE END"), ColHeader, o);
    p.setFont(mid);
    drawOutlinedText(p, QRect(0, cy + 2 * S, width(), 9 * S), Qt::AlignCenter,
                     QStringLiteral("THANK YOU FOR PLAYING!"), ColName, o);

    if (!m_heartFrames.isEmpty()) {
        const int bob = qRound(std::sin(m_time * 3.0) * 1.5);
        const QPixmap& h = m_heartFrames[int(m_time / 0.45) % m_heartFrames.size()];
        const int hs = 16 * S;
        p.drawPixmap(QRect((width() - hs) / 2, cy + 14 * S + bob * S, hs, hs), h);
    }
    p.setOpacity(1.0);
}

void CreditsWidget::drawHint(QPainter& p) const
{
    const int S = m_scale;
    QFont f = font(); f.setPixelSize(qRound(3.6 * S)); f.setStyleStrategy(QFont::NoAntialias);
    p.setFont(f);
    p.setOpacity(0.85);
    const QString msg = (m_phase == Phase::TheEnd)
                            ? QStringLiteral("Press ESC or Enter to return to the title")
                            : QStringLiteral("Hold [SPACE] or click to fast-forward  |  [ESC] skip");
    drawOutlinedText(p, QRect(24, height() - 12 * S - 8, int(width() * 0.6), 12 * S),
                     Qt::AlignVCenter | Qt::AlignLeft, msg, QColor(255, 255, 255), qMax(1, S / 3));
    p.setOpacity(1.0);
}

// ============================================================================================
//  paintEvent
// ============================================================================================
void CreditsWidget::paintEvent(QPaintEvent*)
{
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing, false);
    p.setRenderHint(QPainter::SmoothPixmapTransform, false);
    p.fillRect(rect(), Qt::black);

    if (!m_active)
        return;
    if (m_scale != computeScale())
        layoutCredits();

    if (!m_ready) {
        // map/tiles missing from the resources - never leave the player on a blank screen
        p.fillRect(rect(), QColor(40, 120, 70));
    } else if (m_phase == Phase::Pan) {
        drawWorld(p);
        const double dark = smoothstep(DarkStart, 1.0, m_progress);
        if (dark > 0.0)
            p.fillRect(rect(), QColor(0, 0, 0, int(dark * 255)));
    }

    if (m_phase == Phase::Pan) {
        drawCredits(p);
        const double intro = 1.0 - qBound(0.0, m_time / IntroFadeSec, 1.0);
        if (intro > 0.0)
            p.fillRect(rect(), QColor(0, 0, 0, int(intro * 255)));
    }
    drawTheEnd(p);
    drawHint(p);
}