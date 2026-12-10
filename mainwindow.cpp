#include "mainwindow.h"
#include "ui_mainwindow.h"
#include <QVBoxLayout>
#include <QFile>

namespace {
bool isMovementKey(int key) {
    return key == Qt::Key_W || key == Qt::Key_A || key == Qt::Key_S || key == Qt::Key_D
        || key == Qt::Key_Up || key == Qt::Key_Left || key == Qt::Key_Down || key == Qt::Key_Right;
}

QString levelTitle(int n) {
    if (n == 1)
        return QStringLiteral("Level 1: Mossy Cave");
    if (n == 2)
        return QStringLiteral("Level 2: Overgrown Forest");
    if (n == 3)
        return QStringLiteral("Level 3: Flooded Route");
    return QStringLiteral("Level %1").arg(n);
}
}

// ========================================================================
//  1. CONSTRUCTION & UI SETUP
// ========================================================================

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
    , ui(new Ui::MainWindow) {
    ui->setupUi(this);
    if (ui->menubar) ui->menubar->hide();
    if (ui->statusbar) ui->statusbar->hide();

    resize(Config::WindowW, Config::WindowH);
    setWindowTitle("Ruins of the Unown - Level 1");

    setupScene();
    if (view && view->viewport())
        view->viewport()->installEventFilter(this);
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
        activeSaveData = SaveManager::loadSlot(slotIndex);
        persistentClues.clear();
        for (int i = 0; i < 5; ++i) {
            if (activeSaveData.levelCleared[i]) {
                persistentClues.insert(i + 1);
            }
        }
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

    levelCompleteWidget = new LevelCompleteWidget(this);
    connect(levelCompleteWidget, &LevelCompleteWidget::saveRequested, this, [this]() {
        SaveManager::recordLevelClear(
            activeSaveSlot,
            currentLevelNumber,
            static_cast<int>(levelElapsedSec),
            persistentClues.size()
        );
        activeSaveData = SaveManager::loadSlot(activeSaveSlot);
        levelCompleteWidget->markSaved();
    });
    connect(levelCompleteWidget, &LevelCompleteWidget::nextLevelRequested, this, [this]() {
        levelCompleteWidget->hide();
        startLevel(currentLevelNumber + 1);
    });
    connect(levelCompleteWidget, &LevelCompleteWidget::levelMenuRequested, this, [this]() {
        levelCompleteWidget->hide();
        setState(GameState::LevelSelect);
    });
    connect(levelCompleteWidget, &LevelCompleteWidget::mainMenuRequested, this, [this]() {
        levelCompleteWidget->hide();
        setState(GameState::Title);
    });

    creditsWidget = new CreditsWidget(this);
    connect(creditsWidget, &CreditsWidget::finished, this, [this]() {
        setState(GameState::Title);
    });

    setupTimers();
    updateOverlayLayout();

    saveSelectWidget->show();
    saveSelectWidget->hide();
    levelSelectWidget->show();
    levelSelectWidget->hide();

    setState(GameState::Title);
}

MainWindow::~MainWindow() {
    delete level;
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

    QVBoxLayout* layout = new QVBoxLayout(ui->centralwidget);
    layout->setContentsMargins(0, Config::HudHeight, 0, 0);
    layout->setSpacing(0);
    layout->addWidget(view);
    view->setSceneRect(scene->sceneRect());
    view->viewport()->installEventFilter(this);

    level = new Level(scene, this);
    connect(level, &Level::clueCollected, this, &MainWindow::onClueCollected);
    connect(level, &Level::dialogueRequested, this, &MainWindow::onDialogueRequested);
    connect(level, &Level::level5Completed, this, [this]() {
        onClueCollected(5);
        level5CompletedFlag = true;
    });

    connect(level, &Level::level5Completed, this, [this]() {
        onClueCollected(5);
        level5CompletedFlag = true;
        SaveManager::recordLevelClear(
            activeSaveSlot,
            5,
            static_cast<int>(levelElapsedSec),
            persistentClues.size() + currentLevelClues.size()
            );
        activeSaveData = SaveManager::loadSlot(activeSaveSlot);
        setState(GameState::Credits);
    });
}

void MainWindow::setupHud() {
    hud = new HUDWidget(this);
    connect(hud, &HUDWidget::clueButtonClicked, this, [this]() {
        if (state == GameState::Playing && level) {
            if (dialogueBox && dialogueBox->isActive()) {
                dialogueBox->advance();
            } else {
                level->requestClue();
            }
        }
    });
}
void MainWindow::setupOverlayBanner() {
    overlayBanner = new QLabel(this);
    overlayBanner->setAlignment(Qt::AlignCenter);
    overlayBanner->setWordWrap(true);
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
// ========================================================================

bool MainWindow::eventFilter(QObject* object, QEvent* event) {
    if (view && object == view->viewport() && state == GameState::Playing && level) {
        if (event->type() == QEvent::MouseButtonPress) {
            auto* me = static_cast<QMouseEvent*>(event);
            if (me->button() == Qt::LeftButton) {
                level->onMousePress(view->mapToScene(me->pos()));
                return true;
            }
        } else if (event->type() == QEvent::MouseMove) {
            auto* me = static_cast<QMouseEvent*>(event);
            level->onMouseMove(view->mapToScene(me->pos()));
            return true;
        } else if (event->type() == QEvent::MouseButtonRelease) {
            auto* me = static_cast<QMouseEvent*>(event);
            if (me->button() == Qt::LeftButton) {
                level->onMouseRelease(view->mapToScene(me->pos()));
                return true;
            }
        }
    }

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

    const bool isShowcaseBg = (state == GameState::Title
                               || state == GameState::SaveSelect
                               || state == GameState::LevelSelect);
    const double zoom = isShowcaseBg ? TitleScreen::ShowcaseZoom : 1.0;
    const double finalScale = intScale * zoom;
    view->setTransform(QTransform::fromScale(finalScale, finalScale));
}

void MainWindow::updateCamera() {
    if (!view || !scene || !level) return;
    Explorer* a = level->getExplorerA();
    Explorer* b = level->getExplorerB();
    if (!a || !b) return;

    QPointF target = (a->bodyRect().center() + b->bodyRect().center()) / 2.0;
    if (level->hasCameraOverride()) {
        target = level->cameraOverrideTarget();
    }

    const auto clampAxis = [](double val, double mapSize, double viewSize) {
        if (mapSize <= viewSize) return mapSize / 2.0;
        return qBound(viewSize / 2.0, val, mapSize - viewSize / 2.0);
    };
    view->centerOn(clampAxis(target.x(), scene->width(), Config::LogicalViewW),
                   clampAxis(target.y(), scene->height(), Config::LogicalViewH));
}

void MainWindow::resizeEvent(QResizeEvent* event) {
    QMainWindow::resizeEvent(event);
    updateOverlayLayout();
}

void MainWindow::updateOverlayLayout() {
    const double hudScale = qMax(1.0, double(width()) / double(Config::WindowW));
    const int scaledHudH = qRound(Config::HudHeight * hudScale);

    if (ui->centralwidget && ui->centralwidget->layout()) {
        ui->centralwidget->layout()->setContentsMargins(0, scaledHudH, 0, 0);
    }

    if (creditsWidget)       creditsWidget->setGeometry(rect());

    hud->setGeometry(0, 0, width(), scaledHudH);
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
    if (titleScreen)         titleScreen->syncLayout(fullRect);
    if (saveSelectWidget)    saveSelectWidget->setGeometry(fullRect);
    if (levelSelectWidget)   levelSelectWidget->setGeometry(fullRect);
    if (levelCompleteWidget) levelCompleteWidget->setGeometry(fullRect);
}

void MainWindow::showBanner(const QString& text) {
    overlayBanner->setText(text);
    overlayBanner->show();
    overlayBanner->raise();
}

// ========================================================================
//  3. GAME STATE MACHINE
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
    case GameState::Credits:        enterCredits();         break;
    }
}

void MainWindow::enterTitle() {
    if (creditsWidget) creditsWidget->stopCredits();
    transitionTimer->stop();
    overlayBanner->hide();
    hud->hide();
    saveSelectWidget->hide();
    levelSelectWidget->hide();
    levelCompleteWidget->hide();

    titleScreen->setOverlayVisible(true);
    titleScreen->startShowcase();

    updateViewportScale();
    frameClock.restart();
    gameLoopTimer->start(Config::TickMs);
}

void MainWindow::enterSaveSelect() {
    titleScreen->setOverlayVisible(false);
    levelSelectWidget->hide();
    levelCompleteWidget->hide();
    hud->hide();

    saveSelectWidget->refreshSlots(true);
    saveSelectWidget->show();
    saveSelectWidget->raise();
}

void MainWindow::enterLevelSelect() {
    titleScreen->setOverlayVisible(false);
    saveSelectWidget->hide();
    levelCompleteWidget->hide();
    hud->hide();

    levelSelectWidget->loadProgress(activeSaveData);
    levelSelectWidget->show();
    levelSelectWidget->raise();
}

void MainWindow::enterPlaying() {
    if (creditsWidget) creditsWidget->stopCredits();
    titleScreen->stopShowcase();
    saveSelectWidget->hide();
    levelSelectWidget->hide();
    transitionTimer->stop();
    overlayBanner->hide();
    hud->show();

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
    transitionTimer->stop();
    overlayBanner->hide();

    persistentClues.unite(currentLevelClues);
    currentLevelClues.clear();

    const int nextLvl = currentLevelNumber + 1;
    const bool nextAvailable = (nextLvl == 5)
                                   ? QFile::exists(QStringLiteral(":/maps/level5_phase1.txt"))
                                   : QFile::exists(QStringLiteral(":/maps/level%1.txt").arg(nextLvl));

    levelCompleteWidget->showResults(
        currentLevelNumber,
        static_cast<int>(levelElapsedSec),
        persistentClues.size(),
        nextAvailable
    );
}

void MainWindow::enterNextLevelStub() {
    gameLoopTimer->stop();
    hud->setLevelText(levelTitle(currentLevelNumber + 1) + " (Milestone 2 Stub)");
    refreshClueHud();
    showBanner("LEVEL 2 — COMING SOON\n\n(Milestone 1 Complete)");
}

void MainWindow::onTransitionTimerTimeout() {
    if (state == GameState::LevelComplete) {
        setState(GameState::NextLevelStub);
    }
}

// ========================================================================
//  4. INPUT HANDLING
// ========================================================================

void MainWindow::mousePressEvent(QMouseEvent* event) {
    QMainWindow::mousePressEvent(event);
}

bool MainWindow::event(QEvent* event) {
    if (level && (event->type() == QEvent::WindowDeactivate || event->type() == QEvent::FocusOut))
        level->clearHeldKeys();
    return QMainWindow::event(event);
}

void MainWindow::keyPressEvent(QKeyEvent* event) {
    // Debug quick-jump: F1..F5 loads Level 1..5 immediately (with earlier sigils populated)
    if (!event->isAutoRepeat() && event->key() >= Qt::Key_F1 && event->key() <= Qt::Key_F5) {
        const int targetLevel = (event->key() - Qt::Key_F1) + 1;
        const bool mapExists = (targetLevel == 5)
                                   ? QFile::exists(QStringLiteral(":/maps/level5_phase1.txt"))
                                   : QFile::exists(QStringLiteral(":/maps/level%1.txt").arg(targetLevel));
        if (mapExists) {
            if (dialogueBox) dialogueBox->clear();
            if (levelCompleteWidget) levelCompleteWidget->hide();
            if (saveSelectWidget) saveSelectWidget->hide();
            if (levelSelectWidget) levelSelectWidget->hide();
            level->clearHeldKeys();
            persistentClues.clear();
            for (int i = 1; i < targetLevel; ++i)
                persistentClues.insert(i);
            startLevel(targetLevel);
            event->accept();
            return;
        }
    }

    if (!event->isAutoRepeat() && event->key() == Qt::Key_F10) {
        if (dialogueBox) dialogueBox->clear();
        if (pauseMenuWidget) {
            isPaused = false;
            pauseMenuWidget->hide();
        }
        level->clearHeldKeys();
        setState(GameState::Credits);
        event->accept();
        return;
    }

    if (!event->isAutoRepeat() && event->key() == Qt::Key_Escape && state == GameState::Playing) {
        if (isPaused) {
            // Resume
            isPaused = false;
            if (pauseMenuWidget) pauseMenuWidget->hide();
            frameClock.restart();
            gameLoopTimer->start(Config::TickMs);
            this->setFocus(Qt::OtherFocusReason);
        } else {
            // Open pause popup
            isPaused = true;
            level->clearHeldKeys();
            gameLoopTimer->stop();
            if (!pauseMenuWidget) {
                pauseMenuWidget = new QWidget(this);
                pauseMenuWidget->setStyleSheet(
                    "background-color: rgba(10, 14, 18, 215);"
                    );
                auto* box = new QWidget(pauseMenuWidget);
                box->setFixedSize(320, 230);
                box->setStyleSheet(
                    "background-color: #16201c; border: 3px solid #7fa88c; border-radius: 10px;"
                    );
                auto* vlay = new QVBoxLayout(box);
                vlay->setContentsMargins(24, 20, 24, 20);
                vlay->setSpacing(12);

                auto* title = new QLabel("PAUSED", box);
                title->setAlignment(Qt::AlignCenter);
                title->setStyleSheet("color: #ffde12; font-size: 20px; font-weight: bold; border: none; background: transparent;");

                auto* status = new QLabel("", box);
                status->setAlignment(Qt::AlignCenter);
                status->setStyleSheet("color: #9be7b4; font-size: 12px; border: none; background: transparent;");

                auto* resumeBtn = new QPushButton("RESUME", box);
                auto* settingsBtn = new QPushButton("SETTINGS (COMING SOON)", box);
                auto* exitBtn = new QPushButton("EXIT TO MAIN MENU", box);

                const QString btnStyle =
                    "QPushButton { background-color: #234d34; color: #ecf0f1; border: 2px solid #7fa88c;"
                    " border-radius: 6px; padding: 8px; font-weight: bold; }"
                    "QPushButton:hover { border-color: #ffde12; color: #ffde12; }";
                resumeBtn->setStyleSheet(btnStyle);
                settingsBtn->setStyleSheet(btnStyle);
                exitBtn->setStyleSheet(btnStyle);

                vlay->addWidget(title);
                vlay->addWidget(resumeBtn);
                vlay->addWidget(settingsBtn);
                vlay->addWidget(exitBtn);
                vlay->addWidget(status);

                auto* outer = new QVBoxLayout(pauseMenuWidget);
                outer->addWidget(box, 0, Qt::AlignCenter);

                connect(resumeBtn, &QPushButton::clicked, this, [this, status]() {
                    status->clear();
                    isPaused = false;
                    pauseMenuWidget->hide();
                    frameClock.restart();
                    gameLoopTimer->start(Config::TickMs);
                    this->setFocus(Qt::OtherFocusReason);
                });
                connect(settingsBtn, &QPushButton::clicked, this, [status]() {
                    status->setText("Settings menu coming soon.");
                });
                connect(exitBtn, &QPushButton::clicked, this, [this, status]() {
                    status->clear();
                    isPaused = false;
                    pauseMenuWidget->hide();
                    setState(GameState::Title);
                });
            }
            pauseMenuWidget->setGeometry(rect());
            pauseMenuWidget->show();
            pauseMenuWidget->raise();
        }
        event->accept();
        return;
    }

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

        if (currentLevelNumber == 5 && level && !event->isAutoRepeat()) {
            if (event->key() == Qt::Key_F6 || event->key() == Qt::Key_1) {
                level->debugJumpLevel5Phase(1);
                event->accept();
                return;
            }
            if (event->key() == Qt::Key_F7 || event->key() == Qt::Key_2) {
                level->debugJumpLevel5Phase(2);
                event->accept();
                return;
            }
            if (event->key() == Qt::Key_F8 || event->key() == Qt::Key_3) {
                level->debugJumpLevel5Phase(3);
                event->accept();
                return;
            }
            if (event->key() == Qt::Key_F9 || event->key() == Qt::Key_4) {
                level->debugJumpLevel5Phase(4);
                event->accept();
                return;
            }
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

        if ((event->key() == Qt::Key_C || event->key() == Qt::Key_H) && !event->isAutoRepeat()) {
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
//  5. GAME LOOP
// ========================================================================

void MainWindow::onGameTick() {
    const double dt = frameClock.restart() / 1000.0;
    if (state == GameState::Title
        || state == GameState::SaveSelect
        || state == GameState::LevelSelect) {
        titleScreen->update(dt);
        return;
    }

    if (state == GameState::Credits) {
        if (creditsWidget) creditsWidget->update(dt);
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

    if (isEitherExplorerDead()) {
        restartCurrentLevel();
        return;
    }

    if (isLevelWon()) {
        setState(GameState::LevelComplete);
    }
}

bool MainWindow::isEitherExplorerDead() const {
    return level->getExplorerA()->isDead() || level->getExplorerB()->isDead();
}

bool MainWindow::areBothExplorersAtExit() const {
    return level->bothAtExit();
}

bool MainWindow::isLevelWon() const {
    if (currentLevelNumber == 5)
        return level5CompletedFlag;
    return hasClue(currentLevelNumber) && areBothExplorersAtExit();
}

// ========================================================================
//  6. LEVEL LIFECYCLE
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
    restartCurrentLevel();
    updateCamera();
    setState(GameState::Playing);
}

void MainWindow::restartCurrentLevel() {
    currentLevelClues.clear();
    level5CompletedFlag = false;

    level->reset();
    hud->resetCurrentLevelHUD(level->getExplorerA()->getMaxHealth(), level->getExplorerB()->getMaxHealth());
    refreshClueHud();

    frameClock.restart();
}

// ========================================================================
//  7. CLUE STORAGE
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

void MainWindow::enterCredits() {
    titleScreen->stopShowcase();
    transitionTimer->stop();
    overlayBanner->hide();
    hud->hide();
    saveSelectWidget->hide();
    levelSelectWidget->hide();
    levelCompleteWidget->hide();
    if (dialogueBox) dialogueBox->clear();

    persistentClues.unite(currentLevelClues);
    currentLevelClues.clear();

    int clearedCount = 0;
    for (bool c : activeSaveData.levelCleared) {
        if (c) ++clearedCount;
    }
    if (clearedCount == 0 && level5CompletedFlag)
        clearedCount = 5;

    creditsWidget->startCredits(clearedCount, qMax(persistentClues.size(), clearedCount));
    frameClock.restart();
    gameLoopTimer->start(Config::TickMs);
}