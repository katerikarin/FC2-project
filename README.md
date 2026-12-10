<div align="center">

<img src="assets/sprites/title_logo.png" alt="Ruins of the Unown" width="620">

### A two-player pixel-art puzzle adventure built with C++17 and Qt 6

**Explore ancient ruins. Solve cooperative puzzles. Collect the four Unown clues. Uncover the mystery.**

<img src="assets/sprites/trainer1.png" alt="Trainer 1 sprite sheet" height="96">
<img src="assets/sprites/trainer2.png" alt="Trainer 2 sprite sheet" height="96">

[Gameplay](#gameplay) · [Features](#features) · [Controls](#controls) · [Build](#building-and-running) · [Architecture](#architecture) · [Team](#team-and-contributions)

</div>

---

## About the game

*Ruins of the Unown* is a cooperative, top-down puzzle adventure developed for **CSCE 1102 – Fundamentals of Computing II** at **The American University in Cairo (Fall 2026)**.

Two trainers explore a series of increasingly elaborate environments. Progress depends on coordination: players navigate tile-based maps, avoid hazards, activate mechanisms, combine abilities, and use clues collected in earlier areas to solve later puzzles.

The game is designed around two-player cooperation on **one keyboard**. Each trainer has independent movement and health, while several puzzles require both players to act together.

## Features

- **Five playable level experiences**, including the four-phase final encounter.
- **Two-player cooperative controls** on one keyboard.
- **Tile-based worlds** loaded from text maps and rendered with reusable tilesets.
- **Multiple puzzle systems:** stepping stones, pressure plates, letter dials, forest mechanisms, water/pump puzzles, mirror beams, dark paths, boulder pushing, and the final Unown lock.
- **Environmental hazards**, including spikes, poison, patrol hazards, tidal hazards, and collapsing terrain.
- **Trainer abilities and visual effects**, with level-specific interactions.
- **Health, damage feedback, death and restart behavior.**
- **Dialogue, contextual hints, HUD, title presentation, save-slot selection, level selection, level-completion screens, and an animated credits finale.**
- **Persistent save slots** with unlocked-level progress, completion records, clue totals, and best times.
- **Pixel-art presentation**, custom sprites, tilesets, effects, and an in-game pixel font.

### A glimpse of the game's art

<div align="center">
<table>
<tr>
<td align="center"><img src="assets/sprites/Giratina.png" alt="Giratina artwork" width="150"><br><sub>Final encounter</sub></td>
<td align="center"><img src="assets/sprites/sigil_light.png" alt="Sigil collectible" width="100"><br><sub>Sigil clues</sub></td>
<td align="center"><img src="assets/sprites/distortion_portal.png" alt="Distortion portal" width="120"><br><sub>Distortion rift</sub></td>
<td align="center"><img src="assets/sprites/master_ball.png" alt="Master Ball" width="100"><br><sub>Master Ball</sub></td>
</tr>
</table>
</div>

> **Screenshots:** Add real gameplay screenshots to `docs/screenshots/` and embed them here before submission. Suggested shots: title screen, one representative puzzle from Levels 1–4, Level 5's distortion world, the capture sequence, and the credits finale. Do not use sprite sheets as substitutes for gameplay screenshots.

## Gameplay

The overall progression is built around collecting sigils and applying their clues in later areas.

| Level | Environment / central mechanics | What the players do |
|---|---|---|
| **1 – Mossy Ruins** | Stepping-stone sequence, Unown rune plates, hazards, and a gated exit | Coordinate movement, reveal and activate the correct sequence, collect the first sigil, and open the exit. |
| **2 – Overgrown Forest** | Forest spring/root mechanism, letter dial, patrols, and hazards | Combine the trainers' abilities to open the route, solve the dial using the earlier clue, and collect the next sigil. |
| **3 – Flooded Route** | Pump/basin mechanism and tidal crossing | Operate the water-related puzzle systems, time movement around the changing hazards, and use the accumulated clue sequence. |
| **4 – Ruined Tower** | Mirror-beam hall, dark corridor, linked letter dials, and boulder/Strength room | Redirect a beam, navigate a temporarily revealed safe path, form the required clue word, and push boulders into their sockets. |
| **5 – The Unown's Secret** | Four-phase finale: wizard study, distortion rift, Giratina capture, and collapsing escape | Use the collected clue letters to unlock the final mechanism, traverse the distortion world, complete the capture interaction, and escape. |

The final-level implementation is represented by `Level5`, which owns its phase-specific state and visuals while `Level` and `MainWindow` coordinate it with the rest of the game.

## Controls

The game uses two control groups so both players can play simultaneously.

| Action | Trainer 1 | Trainer 2 |
|---|---|---|
| Move | `W` `A` `S` `D` | Arrow keys |
| Main ability / interaction | `E` | `Enter` |
| Contextual clue / hint | `H` | `H` |
| Pause / resume | `Esc` | `Esc` |
| Advance dialogue | `Space`, `Enter`, `E`, or click (depending on prompt) | Same |

Some puzzles use additional mouse interaction. In the Level 5 capture phase, the Master Ball interaction is performed with the mouse. The final phase also changes the environment and may invert movement controls as part of the level mechanic.

**Development shortcuts:** The current source also contains debug shortcuts (including function-key level jumps and a credits shortcut). These are useful during development and should not be confused with the intended player-facing controls. Remove or disable them for a production release if required by the course rubric.

## Building and running

### Requirements

- **Qt 6.10 recommended** (Qt Widgets)
- **C++17-compatible compiler**
- **qmake**
- Qt Creator is recommended for the supplied project configuration.

> **Compatibility note:** `TileMap.cpp` currently calls `QImage::flipped`, which requires Qt 6.9 or newer. Use Qt 6.10 (the project archive includes a Qt 6.10.1 MinGW build directory) or replace that call with a compatible mirroring operation if your target Qt version is older.

### Qt Creator

1. Open `RuinsOfTheUnown.pro` in Qt Creator.
2. Select an installed Desktop Qt 6 kit with a C++17 compiler.
3. Run **Build → Run qmake**.
4. Build the project.
5. Run the application.

### Command line

From the project root:

```bash
qmake RuinsOfTheUnown.pro
make
./RuinsOfTheUnown
```

On Windows with MinGW, use the Qt kit's `qmake.exe` and `mingw32-make.exe` from the matching Qt/MinGW installation.

The project uses `resources.qrc` to bundle maps, sprites, tilesets, visual effects, and the pixel font into Qt resources. Runtime assets are referenced through resource paths such as `:/sprites/...`, `:/tiles/...`, `:/maps/...`, and `:/fx/...`.

### Optional per-level spawn and health configuration

The project contains an optional JSON configuration loader (`SpawnHealthSettings`). If a `config/levelN.json` file exists beside the executable, the corresponding level can load custom trainer spawn positions and maximum health values. Missing or invalid configuration falls back to the level's defaults. See `config/level1.example.json` and `docs/ahmed_m2_spawn_health.md` for the format and validation behavior.

## How the application starts

1. `main.cpp` creates the Qt application, loads the application icon and bundled pixel font, and constructs `MainWindow`.
2. `MainWindow` creates the graphics scene/view, game `Level` controller, HUD, title presentation, save selection, level selection, completion UI, dialogue box, pause UI, and credits widget.
3. The title screen presents an animated showcase. The player proceeds to a save slot, then selects an unlocked level.
4. `MainWindow::startLevel()` asks `Level` to load the requested level, updates the scene dimensions and camera, resets the trainers and level state, and enters `Playing`.
5. A timer drives the game loop at approximately 60 updates per second. During each playing tick, the level updates movement, puzzles, hazards, effects, and dialogue triggers; the HUD is refreshed from the trainers' health.
6. Death is checked before level completion. If either trainer dies, the current level is reset. A level is completed when its required clue/condition is satisfied and both trainers reach the exit; Level 5 has its own completion signal.
7. The completion UI can save progress, move to the next level, return to level selection, or return to the title. Completing the final encounter launches the credits finale.

## Architecture

The project separates application flow and interface widgets from the level simulation and reusable gameplay systems.

- **`MainWindow`** coordinates the Qt application window, game states, timer, camera, input routing, UI widgets, save flow, and level lifecycle.
- **`Level`** loads the selected map, owns the active trainers and level objects, routes abilities, updates puzzle/hazard systems, and handles level-specific progression.
- **`Level5`** encapsulates the final level's four phases, including its phase transitions, special movement rules, cutscenes, capture interaction, and collapsing escape.
- **`TileMap`** reads a text map, renders the corresponding tileset, and exposes map markers and collision geometry.
- **`Explorer`** represents a trainer, including grid movement, animation, facing, health, damage feedback, and reset behavior.
- **`Puzzle`** is an abstract QObject base class. Concrete puzzle types implement their own update and reset behavior and signal completion.
- **`Hazard`** provides shared damage/cooldown behavior, with specialized static and animated hazards.
- **`Sigil`** represents a collectible clue and communicates collection through Qt signals.
- **`SaveManager`** reads and writes the three save-slot files.
- **UI widgets** (`HUDWidget`, `DialogueBox`, `TitleScreen`, `SaveSelectWidget`, `LevelSelectWidget`, `LevelCompleteWidget`, and `CreditsWidget`) keep presentation responsibilities separate from the level logic.

### Mermaid class diagram

```mermaid
classDiagram
    direction TB

    class MainWindow {
      -GameState state
      -Level* level
      -HUDWidget* hud
      -DialogueBox* dialogueBox
      -SaveSlotData activeSaveData
      +startLevel(int)
      +onGameTick()
      +restartCurrentLevel()
      +onClueCollected(int)
    }

    class Level {
      -Explorer* explorerA
      -Explorer* explorerB
      -TileMap* tileMap
      -Level5* level5
      -QList~Puzzle*~ puzzles
      -QList~Hazard*~ hazards
      +loadLevel(int)
      +update(double)
      +reset()
      +triggerFlash()
      +triggerWaterCannon()
      +bothAtExit() bool
    }

    class Level5 {
      -Phase m_phase
      -bool m_portalOpen
      +start()
      +update(int)
      +requestClue()
      +onEspeonAbility()
      +onUmbreonAbility()
    }

    class Explorer {
      -QPoint currentCell
      -int health
      -int maxHealth
      +startStepTo(int,int)
      +updateStep(double)
      +takeDamage(int)
      +reset()
    }

    class TileMap {
      +load map and tileset
      +solidRects()
      +cellsWith(char)
      +startPosA()
      +startPosB()
    }

    class Puzzle {
      <<abstract>>
      #bool solvedFlag
      +update(Explorer*,Explorer*)*
      +reset()*
      +solved()
    }

    class Hazard {
      <<base class>>
      -int damage
      +update(Explorer*,Explorer*)
      +reset()
    }

    class Sigil {
      -int clueId
      -bool taken
      +appear()
      +reset()
      +collected(int)
    }

    class SaveManager {
      +loadSlot(int)
      +saveSlot(SaveSlotData)
      +deleteSlot(int)
      +recordLevelClear(...)
    }

    class HUDWidget
    class DialogueBox
    class TitleScreen
    class SaveSelectWidget
    class LevelSelectWidget
    class LevelCompleteWidget
    class CreditsWidget

    class SteppingStonePuzzle
    class PressurePlatePuzzle
    class ForestSpringPuzzle
    class LetterDialPuzzle
    class BasinPuzzle
    class TideCrossingPuzzle
    class MirrorBeamPuzzle
    class DarkPathPuzzle
    class StrengthPuzzle
    class PatrolHazard
    class TideHazard
    class TileSpikeHazard
    class TilePoisonHazard

    MainWindow *-- Level
    MainWindow *-- HUDWidget
    MainWindow *-- DialogueBox
    MainWindow *-- TitleScreen
    MainWindow *-- SaveSelectWidget
    MainWindow *-- LevelSelectWidget
    MainWindow *-- LevelCompleteWidget
    MainWindow *-- CreditsWidget
    MainWindow ..> SaveManager : persists progress

    Level *-- Explorer : two trainers
    Level *-- TileMap
    Level *-- Sigil
    Level *-- Level5 : final level
    Level o-- Puzzle : active puzzle objects
    Level o-- Hazard : active hazards

    Puzzle <|-- SteppingStonePuzzle
    Puzzle <|-- PressurePlatePuzzle
    Puzzle <|-- ForestSpringPuzzle
    Puzzle <|-- LetterDialPuzzle
    Puzzle <|-- BasinPuzzle
    Puzzle <|-- TideCrossingPuzzle
    Puzzle <|-- MirrorBeamPuzzle
    Puzzle <|-- DarkPathPuzzle
    Puzzle <|-- StrengthPuzzle

    Hazard <|-- PatrolHazard
    Hazard <|-- TideHazard
    Hazard <|-- TileSpikeHazard
    Hazard <|-- TilePoisonHazard

    Puzzle ..> Explorer : checks positions
    Hazard ..> Explorer : applies damage
    Sigil ..> Explorer : collection overlap
```

### Game-loop sequence

```mermaid
sequenceDiagram
    participant App as Qt Application
    participant MW as MainWindow
    participant L as Level
    participant E as Explorers
    participant P as Puzzles
    participant H as Hazards
    participant HUD as HUDWidget

    App->>MW: Construct window
    MW->>L: Construct level controller
    MW->>MW: Create widgets and timers
    MW->>MW: Show title screen
    MW->>L: loadLevel(selectedLevel)
    L->>E: Create / position both trainers
    L->>P: Create level-specific puzzles
    L->>H: Create level-specific hazards
    loop Approximately every 16 ms while Playing
        MW->>L: update(dt)
        L->>E: Update movement and animation
        L->>P: Update puzzle state
        L->>H: Update hazards and collisions
        L-->>MW: Clue / dialogue / completion signals
        MW->>HUD: Refresh health and clue display
        MW->>MW: Check death, then completion
    end
```

## Project layout

```text
RuinsOfTheUnown/
├── assets/
│   ├── fonts/              # Bundled pixel font
│   ├── fx/                 # Ability and distortion effects
│   ├── maps/               # Text-based maps for Levels 1–5 and epilogue
│   ├── sprites/            # Trainers, collectibles, UI, characters, objects
│   └── tiles/              # Tilesets and tile metadata
├── config/                 # Optional spawn/health JSON examples
├── docs/                   # Implementation notes and project documentation
├── tests/                  # Qt test targets for gameplay systems
├── *.h / *.cpp             # Gameplay, puzzle, hazard, and UI classes
├── main.cpp                # Application entry point
├── mainwindow.ui           # Qt Designer form
├── resources.qrc           # Embedded game resources
└── RuinsOfTheUnown.pro     # qmake project
```

## Team and contributions

The table below reflects the team's stated primary ownership areas in the project documentation. It describes areas of responsibility, not an exclusive list of every commit or line written.

| Team member | Primary responsibilities |
|---|---|
| **Adham** | Game flow and state transitions, HUD integration, level completion and restart flow, integration, and UML/architecture documentation. |
| **Ahmed** | Player input and movement, trainer animation, health/damage feedback, and character-art integration. Also documented the Level 2 forest implementation and optional spawn/health configuration. |
| **Malek** | World/map foundations, collision handling, hazards, Level 1 layout, and level reset behavior. |
| **Ali** | Puzzle framework and mechanics, cooperative puzzle interactions, clue/sigil logic, Level 1 puzzle systems, and hints. |

## Tests and verification

The repository includes Qt test projects under `tests/`, covering areas such as movement, input, health, animation, art, the forest milestone, spawn/health configuration, and trainer feedback.

The presence of a test target does not by itself mean it has been run against the final submitted build. Before submission:

1. Build the main application from a clean build directory.
2. Run the test targets that are compatible with the final code and Qt kit.
3. Manually play through each level, including death/restart and save/load behavior.
4. Verify the final-level transitions and credits sequence.
5. Capture screenshots from the same build that will be submitted.

## Known implementation notes to check before release

These are source-level observations from the submitted archive, not claims that the application has been fully playtested on every machine:

- `Level::buildLevel2Puzzles()` appears to construct the same `LetterDialPuzzle` twice. Remove the duplicate construction and signal connections, then test Level 2 reset and puzzle completion.
- `mainwindow.cpp` connects `Level::level5Completed` twice. Consolidate the handlers so clue registration, save recording, and the credits transition occur in one clear path.
- `TileMap.cpp` uses `QImage::flipped`, so the build requires Qt 6.9+ unless that call is replaced with an older-compatible mirror operation.
- The legacy `World`, `AltarPuzzle`, and `LetterTrailPuzzle` code remains in the project. The default map-based path is used when `useLegacyWorld` is false, but the old implementation still adds maintenance noise and should be removed only after confirming no required legacy path depends on it.
- Debug shortcuts are still present. Confirm whether the course demonstration expects them; otherwise disable them in the submission build.
- The older README contained milestone-planning text that no longer matched the source tree. This README describes the current code organization, but actual runtime behavior should always be confirmed with a final clean build and playthrough.

## Credits and course context

Developed as a team project for **CSCE 1102 – Fundamentals of Computing II**, The American University in Cairo, Fall 2026.

The project uses Qt 6 and C++17. Sprite, tileset, font, and effect credits are documented in `assets/sprites/CREDITS.md`; retain that file with the submitted project and follow its attribution terms.
