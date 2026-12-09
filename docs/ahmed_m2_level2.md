# Milestone 2 — Overgrown Forest

## Features
- Two players use existing WASD/arrow controls and abilities.
- Forest Spring: Trainer 1 stands on E, presses E and stays. Trainer 2 faces JET within 3 tiles and fires Enter. If the root is not lit, the shooter loses 10 HP (subject to existing protection). Correct play opens the divider.
- Forest Dial: change the dial to the first sigil letter (G in the current clue catalogue), then stand on both gold plates. Wrong word invokes the existing 15-HP mistake handler and resets the dial. Correct answer reveals Sigil 2 (O). Collect it, water-cannon the northern gate, and bring both trainers into the exit.
- Map includes two patrollers, static hazards and solid trees; forest palette reuses existing licensed/credited base art. No external assets or libraries.

## Implementation
`ForestSpringPuzzle` inherits `Puzzle`, overrides `update` and `reset`, and uses the inherited `solved` signal. `Level` calls the two ability methods; the base game owns transitions and damage. `LetterDialPuzzle` and `PatrolHazard` are reused. The level map uses F for the seal, J for the root, T for solid trees, K for the dial, P for patrollers, X/Y for confirm plates.

## Manual verification before merge
1. Build using the team's Qt 6 kit. Start Level 1, earn Sigil 1 normally, then enter Level 2. Verify both trainers visible and the title.
2. In the forest try shooting JET before Flash: Trainer 2 should lose 10 HP. Stand on E and press E, then leave: glow must go out. Stay on the seal and shoot from two squares to the left: divider opens.
3. Walk both through the divider. Confirm the wrong letter: both take damage and dial resets. Change to G, then stand on distinct plates: Sigil 2 appears. Pick it up, verify O, shoot the northern gate and put both trainers inside.
4. Die before and after collecting Sigil 2. Verify map, root, dial, hazards and trainer HP reset; the earlier earned Sigil 1 remains.
5. Check moving hazard collision and walls, repeated clue button, both trainers visible, Level 1/4 regressions, and level unloading/reloading.

Run `tests/forest_m2.pro` in Qt Creator for the new behavioral test. The map has passed static reachability checks; a Qt compile and runtime verification are still required.
