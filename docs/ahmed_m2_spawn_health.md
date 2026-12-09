# Optional spawn and health configuration

This independent branch extends the current team baseline. Each level optionally reads config/levelN.json beside the executable. Missing files use the map's A/B spawns and the team's default HP. A malformed existing file produces a Qt diagnostic and uses the complete default configuration.

Copy config/level1.example.json from this branch into the executable's config directory as level1.json. Each file requires exactly spawnA, spawnB, maxHealthA and maxHealthB. Spawn values are zero-based [column,row] integer pairs. Health is a whole number from 1 to 1000. The sample sets A to 80 HP and B to 120 HP.

SpawnHealthSettings parses at most 4096 bytes with Qt JSON. It rejects invalid JSON, missing or unknown fields, wrong types, fractional or out-of-range values, shared spawn cells, unsafe tile markers, positions beyond the shared camera and positions unreachable from the map's original start while gates are closed. The destination must be plain floor or a start marker. Validation uses a temporary candidate object, then copies it into the result only after all checks pass. Level constructs the Explorers with those validated positions and health maxima. Existing reset behavior therefore returns each trainer to the configured spawn at configured full HP.

The optional third constructor argument is a config directory, used by tests with QTemporaryDir. Existing callers use the executable-relative default automatically. The standard Level(scene,parent) interface stays valid.

The test target tests/spawn_health_m2.pro exercises valid files, missing files, invalid syntax, unknown fields, wrong types, invalid coordinates, blocked and shared cells, closed-gate reachability, HP bounds, atomic rejection, configured restart and malformed-file fallback. The loader uses ordinary member functions, if statements, QList traversal and a QSet of visited cells. The queue search visits only map cells that can be walked on.

The current constants allow a 13-column and 8-row gap, matching the team's 15 by 10 viewport with a two-cell margin. Update those limits if the team changes its viewport dimensions. File format and the 1..1000 HP range are implementation decisions for this bonus.
