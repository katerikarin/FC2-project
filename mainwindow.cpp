#include "mainwindow.h"
#include "ui_mainwindow.h"
#include <QVBoxLayout>

namespace {
bool isMovementKey(int key) {
    return key == Qt::Key_W || key == Qt::Key_A || key == Qt::Key_S || key == Qt::Key_D
        || key == Qt::Key_Up || key == Qt::Key_Left || key == Qt::Key_Down || key == Qt::Key_Right;
}

// M2 TODO: replace with names read from the level definition (data-driven bonus).
QString levelTitle(int n) {
    return n == 1 ? QStringLiteral("Level 1: Mossy Cave")
                  : QStringLiteral("Level %1").arg(n);
}
}

// ========================================================================
//  1. CONSTRUCTION & UI SETUP
//     Everything that is built exactly once lives here.
//     M2 TODO: setupMenus() (Title menu, Level Select, Replay dialog)
// ========================================================================

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
    , ui(new Ui::MainWindow) {
    ui->setupUi(this);
    if (ui->menubar) ui->menubar->hide();
    if (ui->statusbar) ui->statusbar->hide();

    resize(Config::WindowW, Config::WindowH);
    resize(Config::WindowW, Config::WindowH);
    setWindowTitle("Ruins of the Unown - Level 1");

    setupScene();
    setupHud();
    setupOverlayBanner();
    setupDialogueBox();
    titleScreen = new TitleScreen(scene, view, level, this);
    connect(titleScreen, &TitleScreen::startRequested, this, [this]() {
        if (state == GameState::Title) {
            setState(GameState::SaveSelect);
        }
    });
    saveSelectWidget = new SaveSelectWidget(this);
    connect(saveSelectWidget, &SaveSelectWidget::slotSelected, this, [this](int slotIndex) {
        activeSaveSlot = slotIndex;
        setState(GameState::LevelSelect);
    });
    connect(saveSelectWidget, &SaveSelectWidget::backRequested, this, [this]() {
        setState(GameState::Title);
    });

    levelSelectWidget = new LevelSelectWidget(this);
    connect(levelSelectWidget, &LevelSelectWidget::levelConfirmed, this, [this](int levelNumber) {
        startLevel(levelNumber);
    });
    connect(levelSelectWidget, &LevelSelectWidget::backRequested, this, [this]() {
        setState(GameState::SaveSelect);
    });

    setupTimers();
    updateOverlayLayout();
    setState(GameState::Title);
}

MainWindow::~MainWindow() {
    delete ui;
}

void MainWindow::setupScene() {
    scene = new QGraphicsScene(0, 0, Config::LogicalViewW, 32 * Config::TilePx, this);
    scene->setBackgroundBrush(Qt::black);

    view = new QGraphicsView(scene, this);
    view->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    view->setVerticalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    view->setFrameShape(QFrame::NoFrame);
    view->setAlignment(Qt::AlignCenter);
    view->setRenderHint(QPainter::Antialiasing, false);
    view->setRenderHint(QPainter::SmoothPixmapTransform, false);
    view->setFocusPolicy(Qt::NoFocus);
    view->setAttribute(Qt::WA_TransparentForMouseEvents);

    QVBoxLayout* layout = new QVBoxLayout(ui->centralwidget);
    layout->setContentsMargins(0, Config::HudHeight, 0, 0);
    layout->setSpacing(0);
    layout->addWidget(view);
    view->setSceneRect(scene->sceneRect());
    view->viewport()->installEventFilter(this);

    level = new Level(scene, this);
    connect(level, &Level::clueCollected, this, &MainWindow::onClueCollected);
    connect(level, &Level::dialogueRequested, this, &MainWindow::onDialogueRequested);
}

void MainWindow::setupHud() {
    hud = new HUDWidget(this);
}

void MainWindow::setupOverlayBanner() {
    overlayBanner = new QLabel(this);
    overlayBanner->setAlignment(Qt::AlignCenter);
    overlayBanner->setWordWrap(true);
    // Mouse-transparent on purpose: the click passes through to MainWindow.
    // M2: real QPushButton menus must NOT live in this label.
    overlayBanner->setAttribute(Qt::WA_TransparentForMouseEvents);
    overlayBanner->setStyleSheet(
        "background-color: rgba(12, 18, 15, 220);"
        "color: #ecf0f1;"
        "font-size: 24px;"
        "font-weight: bold;"
        "border: 2px solid #4e6e58;"
        "border-radius: 10px;"
        "padding: 24px;"
    );
}

void MainWindow::setupTimers() {
    gameLoopTimer = new QTimer(this);
    connect(gameLoopTimer, &QTimer::timeout, this, &MainWindow::onGameTick);

    transitionTimer = new QTimer(this);
    transitionTimer->setSingleShot(true);
    connect(transitionTimer, &QTimer::timeout, this, &MainWindow::onTransitionTimerTimeout);
}

// ========================================================================
//  2. OVERLAY LAYOUT & BANNER HELPERS
//     HUD (top strip) + centred banner. Re-run on every resize.
// ========================================================================

bool MainWindow::eventFilter(QObject* object, QEvent* event) {
    if (event->type() == QEvent::Resize && view && object == view->viewport()) {
        updateViewportScale();
        updateCamera();
    }
    return QMainWindow::eventFilter(object, event);
}

void MainWindow::updateViewportScale() {
    if (!view) return;
    const int availW = view->viewport()->width();
    const int availH = view->viewport()->height();
    const int scaleX = availW / Config::LogicalViewW;
    const int scaleY = availH / Config::LogicalViewH;
    const int intScale = qMax(1, qMin(scaleX, scaleY));
    view->setTransform(QTransform::fromScale(intScale, intScale));

    const double zoom = (state == GameState::Title) ? TitleScreen::ShowcaseZoom : 1.0;
    const double finalScale = intScale * zoom;
    view->setTransform(QTransform::fromScale(finalScale, finalScale));
}

void MainWindow::updateCamera() {
    if (!view || !scene || !level) return;
    Explorer* a = level->getExplorerA();
    Explorer* b = level->getExplorerB();
    if (!a || !b) return;

    // Follow the midpoint so BOTH trainers stay visible.
    const QPointF mid = (a->bodyRect().center() + b->bodyRect().center()) / 2.0;

    // Clamp on both axes; maps smaller than the view stay centred.
    const auto clampAxis = [](double target, double mapSize, double viewSize) {
        if (mapSize <= viewSize) return mapSize / 2.0;
        return qBound(viewSize / 2.0, target, mapSize - viewSize / 2.0);
    };
    view->centerOn(clampAxis(mid.x(), scene->width(), Config::LogicalViewW),
                   clampAxis(mid.y(), scene->height(), Config::LogicalViewH));
}

void MainWindow::resizeEvent(QResizeEvent* event) {
    QMainWindow::resizeEvent(event);
    updateOverlayLayout();   // was duplicated here and in updateOverlayLayout()
}

void MainWindow::updateOverlayLayout() {
    hud->setGeometry(0, 0, width(), Config::HudHeight);
    hud->raise();

    const int bannerW = (width() * 3) / 5;
    const int bannerH = height() / 3;
    overlayBanner->setGeometry((width() - bannerW) / 2, (height() - bannerH) / 2, bannerW, bannerH);
    overlayBanner->raise();

    if (dialogueBox) {
        const int marginX = 24;
        const int boxH = 132;
        dialogueBox->setGeometry(marginX, height() - boxH - 16, width() - marginX * 2, boxH);
        dialogueBox->raise();
    }
    const QRect fullRect(0, 0, width(), height());
    if (titleScreen)       titleScreen->syncLayout(fullRect);
    if (saveSelectWidget)  saveSelectWidget->setGeometry(fullRect);
    if (levelSelectWidget) levelSelectWidget->setGeometry(fullRect);


}

void MainWindow::showBanner(const QString& text) {
    overlayBanner->setText(text);
    overlayBanner->show();
    overlayBanner->raise();
}

// ========================================================================
//  3. GAME STATE MACHINE
//     Title -> Playing -> LevelComplete -> NextLevelStub
//     One enterX() per state keeps setState() a readable switch.
//     M2 TODO: add states for menus / level select / replay / game won.
// ========================================================================

void MainWindow::setState(GameState newState) {
    if (newState != GameState::Playing)
        level->clearHeldKeys();
    state = newState;

    switch (state) {
    case GameState::Title:          enterTitle();           break;
    case GameState::SaveSelect:     enterSaveSelect();      break;
    case GameState::LevelSelect:    enterLevelSelect();     break;
    case GameState::Playing:        enterPlaying();         break;
    case GameState::LevelComplete:  enterLevelComplete();   break;
    case GameState::NextLevelStub:
    case GameState::Victory:        enterNextLevelStub();   break;
    }
}

void MainWindow::enterTitle() {
    transitionTimer->stop();
    overlayBanner->hide();
    hud->hide();
    saveSelectWidget->hide();
    levelSelectWidget->hide();
    titleScreen->startShowcase();
    updateViewportScale();
    frameClock.restart();
    gameLoopTimer->start(Config::TickMs);
}

void MainWindow::enterSaveSelect() {
    titleScreen->stopShowcase();
    levelSelectWidget->hide();
    hud->hide();
    saveSelectWidget->refreshSlots();
    saveSelectWidget->show();
    saveSelectWidget->raise();
}

void MainWindow::enterLevelSelect() {
    titleScreen->stopShowcase();
    saveSelectWidget->hide();
    hud->hide();
    levelSelectWidget->loadProgress(SaveManager::loadSlot(activeSaveSlot));
    levelSelectWidget->show();
    levelSelectWidget->raise();
}

void MainWindow::enterPlaying() {
    titleScreen->stopShowcase();
    saveSelectWidget->hide();
    levelSelectWidget->hide();
    transitionTimer->stop();
    overlayBanner->hide();
    hud->show();

    // Reclaim keyboard focus from QPushButtons so Arrow keys & Enter work in-game
    if (QWidget* focused = QApplication::focusWidget()) {
        focused->clearFocus();
    }
    this->setFocus(Qt::OtherFocusReason);

    updateViewportScale();
    frameClock.restart();
    gameLoopTimer->start(Config::TickMs);
}

void MainWindow::enterLevelComplete() {
    gameLoopTimer->stop();

    // L1-19: clues earned this level become permanent.
    persistentClues.unite(currentLevelClues);
    currentLevelClues.clear();

    showBanner(QString("LEVEL %1 COMPLETE!\nSigil %1 Collected.\n\nProceeding to next area...")
                   .arg(currentLevelNumber));
    transitionTimer->start(Config::CompleteBannerMs);   // L1-18

    SaveManager::recordLevelClear(
        activeSaveSlot,
        currentLevelNumber,
        static_cast<int>(levelElapsedSec), // or static_cast<int>(hud->elapsedMs() / 1000) if HUDWidget uses elapsedMs()
        persistentClues.size()
        );
}

void MainWindow::enterNextLevelStub() {
    gameLoopTimer->stop();
    hud->setLevelText(levelTitle(currentLevelNumber + 1) + " (Milestone 2 Stub)");
    refreshClueHud();   // L1-16: earned clues stay visible
    showBanner("LEVEL 2 — COMING SOON\n\n(Milestone 1 Complete)");
}

void MainWindow::onTransitionTimerTimeout() {
    if (state == GameState::LevelComplete) {
        setState(GameState::NextLevelStub);
    }
}

// ========================================================================
//  4. INPUT HANDLING
//     Mouse: only the Title click is meaningful in M1 (L1-01).
//     Keys: WASD for Explorer A, arrows for Explorer B.
//     M2 TODO: menu navigation moves to QPushButton signals.
// ========================================================================

void MainWindow::mousePressEvent(QMouseEvent* event) {
    if (state == GameState::Title && event->button() == Qt::LeftButton) {
        startLevel(1);   // M2: Level Select / Replay buttons call startLevel(n) instead
    }
    QMainWindow::mousePressEvent(event);
}

bool MainWindow::event(QEvent* event) {
    // A release may go to another window or widget after focus changes.
    if (level && (event->type() == QEvent::WindowDeactivate || event->type() == QEvent::FocusOut))
        level->clearHeldKeys();
    return QMainWindow::event(event);
}

void MainWindow::keyPressEvent(QKeyEvent* event) {
    if (state == GameState::Playing) {
        if (dialogueBox && dialogueBox->isActive()) {
            if (!event->isAutoRepeat() && (event->key() == Qt::Key_Space
                                           || event->key() == Qt::Key_Return
                                           || event->key() == Qt::Key_Enter
                                           || event->key() == Qt::Key_E
                                           || event->key() == Qt::Key_Z)) {
                dialogueBox->advance();
            }
            event->accept();
            return;
        }

        if (isMovementKey(event->key())) {
            if (!event->isAutoRepeat())
                level->keyPressed(event->key());
            event->accept();
            return;
        }
        if (event->key() == Qt::Key_E && !event->isAutoRepeat()) {
            level->triggerFlash();
            event->accept();
            return;
        }
        if ((event->key() == Qt::Key_Return || event->key() == Qt::Key_Enter) && !event->isAutoRepeat()) {
            level->triggerWaterCannon();
            event->accept();
            return;
        }
        if (event->key() == Qt::Key_H && !event->isAutoRepeat()) {
            level->requestClue();
            event->accept();
            return;
        }
    }

    QMainWindow::keyPressEvent(event);
}

void MainWindow::keyReleaseEvent(QKeyEvent* event) {
    if (state == GameState::Playing && isMovementKey(event->key())) {
        if (!event->isAutoRepeat())
            level->keyReleased(event->key());
        event->accept();
        return;
    }
    QMainWindow::keyReleaseEvent(event);
}

// ========================================================================
//  5. GAME LOOP  (runs every Config::TickMs while Playing)
//     Integration order (do not reorder - spec criteria depend on it):
//       1) update world  2) death check (L1-10)  3) exit check (L1-17)
// ========================================================================

void MainWindow::onGameTick() {
    const double dt = frameClock.restart() / 1000.0;
    if (state == GameState::Title) {
        titleScreen->update(dt);
        return;
    }

    if (state != GameState::Playing) return;

    levelElapsedSec += dt;

    if (dialogueBox && dialogueBox->isActive()) {
        frameClock.restart();
        return;
    }

    level->update(dt);
    updateCamera();

    Explorer* a = level->getExplorerA();
    Explorer* b = level->getExplorerB();
    hud->setPlayerHealth(1, a->getHealth(), a->getMaxHealth());
    hud->setPlayerHealth(2, b->getHealth(), b->getMaxHealth());

    if (isEitherExplorerDead()) {            // death BEFORE exit
        restartCurrentLevel();
        return;
    }

    if (isLevelWon()) {
        setState(GameState::LevelComplete);
    }
}

// ---- Rule predicates (swap bodies for Explorer/Level queries in A5) ------

bool MainWindow::isEitherExplorerDead() const {
    return level->getExplorerA()->isDead() || level->getExplorerB()->isDead();
}

bool MainWindow::areBothExplorersAtExit() const {
    return level->bothAtExit();
}

bool MainWindow::isLevelWon() const {
    // L1-17: a clue AND both explorers on the exit. Clue id == level number for now.
    return hasClue(currentLevelNumber) && areBothExplorersAtExit();
}

// ========================================================================
//  6. LEVEL LIFECYCLE
//     M2 TODO: loadFromFile(path) for the data-driven bonus.
//     M2 TODO: Replay -> loadProgress() into persistentClues, then startLevel(n).
// ========================================================================

void MainWindow::startLevel(int levelNumber) {
    currentLevelNumber = levelNumber;
    levelElapsedSec = 0.0;
    setWindowTitle(QString("Ruins of the Unown - Level %1").arg(levelNumber));
    hud->setLevelText(levelTitle(levelNumber));

    level->loadLevel(levelNumber);
    scene->setSceneRect(0, 0, level->mapPixelWidth(), level->mapPixelHeight());
    view->setSceneRect(scene->sceneRect());
    updateViewportScale();
    restartCurrentLevel();          // fresh HP / exits / current-level clues, HUD re-synced
    updateCamera();
    setState(GameState::Playing);
}

void MainWindow::restartCurrentLevel() {
    currentLevelClues.clear();   // L1-19: only this level's clues are lost

    level->reset();   // restore the explorers before reading their HP for the HUD
    hud->resetCurrentLevelHUD(level->getExplorerA()->getMaxHealth(), level->getExplorerB()->getMaxHealth());
    refreshClueHud();   // re-light earlier clues, keep this level's slot empty

    frameClock.restart();
}

// ========================================================================
//  7. CLUE STORAGE  (two-tier: persistent vs current level)
//     M2 TODO: saveProgress()/loadProgress() -> save.txt
//              (unlocked_level=3 / clues=1,2) via QFile + QTextStream.
// ========================================================================

bool MainWindow::hasClue(int clueId) const {
    return persistentClues.contains(clueId) || currentLevelClues.contains(clueId);
}

void MainWindow::onClueCollected(int clueId) {
    if (hasClue(clueId)) return;

    currentLevelClues.insert(clueId);
    hud->setSigilCollected(clueId, true);
}

void MainWindow::refreshClueHud() {
    for (int id = 1; id <= HUDWidget::SigilCount; ++id) {
        hud->setSigilCollected(id, hasClue(id));
    }
}

void MainWindow::setupDialogueBox() {
    dialogueBox = new DialogueBox(this);
}

void MainWindow::onDialogueRequested(const QStringList& pages, const QString& speaker) {
    if (!dialogueBox || state != GameState::Playing)
        return;
    level->clearHeldKeys();
    dialogueBox->showMessages(pages, speaker);
}