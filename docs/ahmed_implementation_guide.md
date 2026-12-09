# Ahmed's Milestone 2 implementation and defense guide

## Starting point and build

The supplied Ahmed_M2_Implementation/apply_m2.py generated the Level 2 and trainer feedback branches from efafd57. Both use the team's qmake project, Qt Widgets and C++17. Open each worktree's RuinsOfTheUnown.pro in Qt Creator and choose the installed Desktop Qt 6.12.0 MinGW 64-bit kit. Command-line builds use C:/Qt/6.12.0/mingw_64/bin/qmake.exe and C:/Qt/Tools/mingw1310_64/bin/mingw32-make.exe in a separate build directory.

The two mandatory branches start independently from the team baseline. The optional spawn/health branch also starts there. Adham can integrate the three with merge commits after review. The level branch uses the current Explorer API, so it works with the trainer feedback branch.

## Level 2

Level owns two puzzles. ForestSpringPuzzle inherits Puzzle and overrides update and reset. It stores the seal and root cells, a boolean lit state and two scene-owned rectangles. Pressing E calls useFlash. Trainer 1 must be stationary on the seal. Enter sends Trainer 2's Water Cannon ray through the existing Level logic. A ray reaching J calls useWater. If Trainer 1 is still holding the lit seal, markSolved emits the inherited solved signal and Level opens the divider. An unlit root deals 10 HP damage to Trainer 2. Leaving the seal clears lit on the next update.

The second puzzle reuses Ali's LetterDialPuzzle with Sigil::letterFor(1). The shared clue catalogue currently returns G. The dial starts at A and advances through ADGLOU when a trainer steps onto it. Both trainers confirm on separate golden plates. A wrong letter costs 15 HP and resets the dial. Correct confirmation reveals Sigil 2, whose letter is O. Collection updates Adham's HUD and weakens the exit. Trainer 2 then clears the northern gate with Water Cannon. Both trainers must occupy the exit.

The 15 by 37 map includes two PatrolHazard actors, poison, spikes and solid tree cells. TileMap applies a green palette to the existing cave art and draws tree crowns. The original team tiles and trainer sheets are reused. The map remains embedded by resources.qrc. Malek's hazard and collision classes supply the damage and movement behavior.

Level::unloadLevel deletes puzzle QObjects and clears the scene before rebuilding. The added forestPuzzle pointer is cleared with the other puzzle pointers. Reset restores both trainers, puzzles, patrollers and gates. MainWindow checks death before completion and retains earlier clues.

## Trainer animation and hit feedback

Explorer already owns the sprite sheet, facing, frame and grid step. startStepTo now selects the first walk pose immediately. placeAt clears frame and animation time after puzzle teleportation. Real grid movement still advances the existing three-column directional sheet.

Each Explorer has its own hitFlash boolean and QElapsedTimer. Damage uses the existing 750 ms protection. updateDamageFeedback changes hitFlash in 100 ms intervals. paint calls drawHitFeedback after drawing the sprite, including the fallback drawing path. The helper saves painter state, draws a red body outline, and restores state. Opacity stays at 1.0, keeping the trainer and companion visible. Reset clears protection and the red outline.

There are no new per-frame allocations or independent timers. Explorer value members clean up normally. Level's scene owns graphics items. QObject parenting owns puzzle objects. Virtual Puzzle updates and Explorer painting demonstrate polymorphism. Private state, constructors, small member functions and signal/slot communication demonstrate encapsulation and collaboration between objects.

## Verification and limits

The provided forestAndReward and walkingAndDamage behavioral tests passed. Added tests check moving hazards and contact damage, a reset after spring success, Levels 1/4/2 unloading and reloading, both trainers' four facings and walk/idle/hit pixels, and the existing MainWindow completion and restart path. The window test uses a controlled Level 1 reward fixture to establish a prior clue. It then verifies transition into the forest, full HP on death, loss of Sigil 2 and retention of Sigil 1. It does not claim a full keyboard playthrough of every team level.

Rendered images were inspected for the full forest, the actual Level 2 game window and 24 trainer poses. Their local copies and test/build logs are under development/build/m2. The whole-game requirement audit is in development/docs/ahmed_m2_report.md in the outer Project folder.

## Likely evaluation questions

- Why can one trainer not solve the spring alone? Only Trainer 1 supplies Flash on the seal, and Trainer 2 must fire the water ray at the root while that light stays active.
- How is the old clue used? The dial's answer comes from Sigil::letterFor(1), and the in-game hint directs players to read the first HUD sigil.
- How does death restart puzzles? MainWindow calls Level::reset, which invokes reset on every Puzzle through the base-class interface.
- Why reset the pose in placeAt? Puzzle teleportation stops the grid step immediately, so a leftover walk frame would show motion while stationary.
- Why save and restore the painter? The red outline uses a different pen and brush. Restoring prevents those settings from affecting other graphics.
- Where are HP and hit immunity stored? In each Explorer. HUD reads the current values and does not own a second health total.
- Who destroys the added rectangles? The graphics scene. ForestSpringPuzzle keeps references while the level is loaded.

Codex applied the prepared package, extended verification, corrected filename case for fresh-clone portability, and prepared these explanations. Retain this chat with the required AI interaction submission.
