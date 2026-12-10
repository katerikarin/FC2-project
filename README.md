<div align="center">

<img src="docs/readme/logo.png" alt="Ruins of the Unown" width="556">

**A two-player co-op pixel puzzle adventure in C++17 and Qt 6**

<img src="docs/readme/trainer1.png" width="96" alt="Trainer 1"> <img src="docs/readme/sigil.png" width="64" alt="Sigil"> <img src="docs/readme/boulder.png" width="64" alt="Boulder"> <img src="docs/readme/masterball.png" width="64" alt="Master Ball"> <img src="docs/readme/trainer2.png" width="96" alt="Trainer 2">

[Screenshots](#screenshots) · [Levels](#levels) · [Controls](#controls) · [Build](#build-and-run) · [Architecture](#architecture) · [Team](#team)

</div>

Two trainers share one keyboard to explore five chambers. They avoid hazards, combine abilities, and use the Unown letters collected in earlier levels to solve later puzzles.

## Screenshots

| | |
|---|---|
| ![Title](docs/screenshots/01_title.png) Title screen | ![Level select](docs/screenshots/03_level_select.png) Expedition map |
| ![Level 1](docs/screenshots/06_l1_plates.png) L1: rune plates | ![Level 2](docs/screenshots/07_l2_spring.png) L2: forest spring |
| ![Level 3](docs/screenshots/09_l3_pumps.png) L3: pump hall | ![Level 4](docs/screenshots/11_l4_mirrors.png) L4: mirror hall |
| ![Level 5](docs/screenshots/15_l5_study.png) L5: wizard study | ![Giratina](docs/screenshots/17_l5_giratina.png) L5: the capture |

## Features

- Five levels, the last one in four phases
- Two explorers moving at the same time, each with their own health
- Puzzles: stepping stones, rune plates, letter dials, spring and root, pumps, tide crossing, mirror beams, dark path, boulder pushing
- Static, patrolling, timed and collapsing hazards
- Dialogue and hints, HUD, three save slots with best times, level select, animated credits
- Maps loaded from text files

## Levels

| # | Name | What you do | Clue |
|---|---|---|---|
| 1 | Mossy Cave | Light and walk the stepping stones, solve the rune plates, hold both golden plates | **G** |
| 2 | Overgrown Forest | Flash the seal while the partner waters the root, set the dial | **O** |
| 3 | Flooded Route | Pump and fill the G and O basins, calm the tide and cross | **L** |
| 4 | Ruined Tower | Bend a light beam, cross the dark floor, spell GOL, push boulders | **D** |
| 5 | Unown Core | Wizard study (G-O-L-D pillars), Distortion World, capture, escape | Finale |

## Controls

| Action | Trainer 1 | Trainer 2 |
|---|---|---|
| Move | `W` `A` `S` `D` | Arrow keys |
| Ability | `E` (Flash) | `Enter` (Water Cannon / Strength) |
| Hint | `H` or `C` | `H` or `C` |
| Pause | `Esc` | `Esc` |

Dialogue advances with `Space`, `Enter` or `E`. The Level 5 Master Ball is thrown with the mouse. Some phases of Level 5 change the abilities or invert movement.

<details><summary>Demo shortcuts</summary>

`F1`–`F5` jump to a level, `F10` opens the credits, and in Level 5 `1`–`4` (or `F6`–`F9`) jump to a phase.
</details>

## Build and run

Requires Qt 6 (Widgets), a C++17 compiler and qmake. Developed with Qt 6.10.

**Qt Creator:** open `RuinsOfTheUnown.pro`, pick a Desktop Qt 6 kit, press Run.

**Command line:**
```bash
qmake RuinsOfTheUnown.pro
make                      # mingw32-make on Windows
```

Assets are embedded through `resources.qrc`. Saves are written to `saves/` next to the executable. Optional spawn and health overrides go in `config/levelN.json` (see `config/level1.example.json`).

## How it runs

1. `main.cpp` loads the icon and pixel font and creates `MainWindow`.
2. Click the title screen, pick a save file, then pick a level.
3. `MainWindow::startLevel()` has `Level` build the map, trainers, puzzles and hazards.
4. A 16 ms timer updates movement, hazards and puzzles, then checks death before completion.
5. Death restarts the level. Finishing shows the results screen; finishing Level 5 plays the credits.

## Architecture

```mermaid
classDiagram
    direction TB
    class MainWindow { -GameState state
      +startLevel(int)
      +onGameTick() }
    class Level { +loadLevel(int)
      +update(double)
      +triggerFlash()
      +triggerWaterCannon() }
    class Level5 { +start()
      +update(int) }
    class Puzzle { <<abstract>>
      +update(Explorer, Explorer)*
      +reset()* }
    class Hazard { +update(Explorer, Explorer)
      +reset() }
    class Explorer { -int health
      +takeDamage(int) }
    MainWindow *-- Level
    MainWindow *-- HUDWidget
    MainWindow *-- DialogueBox
    MainWindow *-- TitleScreen
    MainWindow *-- SaveSelectWidget
    MainWindow *-- LevelSelectWidget
    MainWindow *-- LevelCompleteWidget
    MainWindow *-- CreditsWidget
    MainWindow ..> SaveManager
    Level *-- "2" Explorer
    Level *-- TileMap
    Level *-- Sigil
    Level *-- Level5
    Level o-- Puzzle
    Level o-- Hazard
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
    MW->>L: loadLevel(n)
    L->>E: Create trainers
    L->>H: Create hazards
    L->>P: Create puzzles
    loop Every 16 ms while Playing
        MW->>L: update(dt)
        L->>E: Move and animate
        L->>H: Check hazards
        L->>P: Check puzzles
        L-->>MW: Clue and dialogue signals
        MW->>HUD: Refresh health
        MW->>MW: Check death, then completion
    end
```

## Team

| Member | Contributions |
|---|---|
| **Adham Khater** (leader) | Game flow, HUD, Level 1 rebuild, title screen, saves, level select, Level 5, credits, integration, UML |
| **Ali Ahmed** | Explorer, Level and Puzzle foundations, clues, letter dials, patrol hazard, Level 4 |
| **Malek Ahmed** | World and hazard foundations, moving hazards, Level 3 |
| **Ahmed Taia** | Input, movement, animation, health feedback, Level 2, spawn/health config, tests |

---

CSCE 1101, The American University in Cairo, Fall 2026. A non-commercial student fan project; Pokémon names and characters belong to their respective owners.
