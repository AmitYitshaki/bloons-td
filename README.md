# Bloons TD — ECS

A one-level Bloons Tower Defense demo in C++20, built on the course ECS engine (`bagel.h`)
with SDL3, SDL3_image and Box2D v3. Course project (assignment 3), Advanced Topics in
Programming (ECS).

Repository: https://github.com/AmitYitshaki/bloons-td (private; shared with the partner and the lecturer).

Ten rounds of bloons (red, blue, yellow, black, white; every hit pops one layer and heavier
bloons split), eight towers (dart monkey, bomb cannon, monkey boat and cannon boat, each in a
regular and a fast version), money, lives, a shop with placement preview, victory, defeat and
restart.

Tested on Windows 11 (CLion's bundled MinGW, GCC 15.2) and Linux (GCC 13).

## Building

Everything needed is in the repository: the engine (`engine/`), the libraries as source
(`external/`) and the assets (`assets/`, copied next to the executable by the build).

### CLion
Open the folder. CLion reads `CMakePresets.json`; choose the **Debug** or **Release** profile
and run the `bloons_td` target. The bundled MinGW toolchain is used.

### VS Code
1. Install the recommended extensions (CMake Tools, C/C++).
2. Use the same compiler as CLion: copy `CMakeUserPresets.example.json` to
   `CMakeUserPresets.json`, replace `<VERSION>` with your CLion folder name (see CLion →
   Settings → Build, Execution, Deployment → Toolchains), and select the `my-debug` preset.
   `CMakeUserPresets.json` is personal and is not committed.
3. CMake: Build, then run `bloons_td`.

### Command line
```
cmake --preset debug
cmake --build --preset debug
build/debug/bloons_td
```
The first build compiles SDL, SDL_image and Box2D and takes a few minutes.

### Tests
```
cmake --preset tests
cmake --build --preset tests
ctest --preset tests                       # simulation_test: rules, physics, full games
build/tests/render_smoke <folder>          # offscreen screenshots of a scripted session
```

## Running the game

From the repository root, use the following steps for the Windows Release build in `build/clion-release/`.
If you built with a different preset, use that build's executable and the `game.cfg` beside it.

### Normal play

Set `mode = normal` in `build/clion-release/game.cfg`. This is the default. Warnings and errors appear in
the console.

```powershell
.\build\clion-release\bloons_td.exe
```

### Development mode

Set `mode = development` in `build/clion-release/game.cfg`, then launch the game with the same command.
Close the game first if it is already running, because it reads the configuration at startup.

```powershell
.\build\clion-release\bloons_td.exe
```

Development mode writes `game.log` and `performance.csv` to `build/clion-release/logs/`. Each development
run replaces the previous files. The build seeds `game.cfg` from `config/game.cfg` and preserves your
local settings across rebuilds.

## Controls
- Click a tower in the shop, move over the map (green ring = valid spot), click to place.
- Right click or Escape cancels placing.
- The green play button starts the next round.
- After victory or defeat, the orange button starts a new game.
- The "?" button at the top of the panel opens the instructions (they also open when the game starts).
- The small restart button at the top of the panel restarts at any time (it asks first during a game).
- F1 shows the Box2D shapes over the game (path, water, forests, towers, bloons, projectiles); F1 again hides them.

## Performance log

The replay and render smoke test always select development mode so they can record diagnostics. An invalid
setting produces a warning and falls back to normal mode.

The CSV samples startup, round transitions, restart, quit and every 300 frames between events. It includes the renderer, process
memory in bytes, entity counts, fixed-step counts, and CPU time in microseconds for simulation and draw
submission. Timings cover the interval ending at each sample. Draw timing ends before `present()` and excludes
the VSync wait. The simulation maximum is for the work in one frame, which can include multiple steps. The `round` column is the round shown in
the HUD, so a `round_end` row shows the upcoming round. A memory value of `-1` means the platform did not
provide that metric. Windows reports the working set, private committed memory and the process-lifetime
peak working set. Linux reports the resident set and its peak. These columns describe process RAM. VRAM is a separate metric.

### Repeatable full-game replay

On Windows, run this from the repository root after configuring the Release build:

```powershell
.\tools\run_performance_replay.ps1
```

The script builds the replay target, opens the game with the normal renderer, then plays all ten rounds and
closes the window. It submits the same purchases through the shop and renders once per four fixed simulation
steps during each wave, with VSync disabled when available. Use `-Offscreen` to run with the software renderer
without a window. Compare runs made with the same renderer and mode. Each run saves `performance.csv` and
`game.log` under its own directory in `build/clion-release/replay/runs/`, alongside the build's regular game logs.

## Documents
| Document | Contents |
|---|---|
| [docs/game-design.md](docs/game-design.md) | Game rules: bloons, towers, rounds, economy, UI |
| [docs/architecture.md](docs/architecture.md) | ECS entities, components, systems, Box2D integration, code tree |
| [docs/decisions.md](docs/decisions.md) | Decision log: what we chose, the alternatives, and why |
| [docs/conventions.md](docs/conventions.md) | Coding conventions |
| [docs/assets-guide.md](docs/assets-guide.md) | Art conventions: sizes, names, orientation, transparency |
| [docs/asset-prompts.md](docs/asset-prompts.md) | Ready AI prompts for every asset: required, optional improvements, future |
| [docs/gaps.md](docs/gaps.md) | What was tested, known limitations and possible improvements |
| [docs/assignment.md](docs/assignment.md) | The assignment instructions (transcribed) and how the repository meets them |
| [docs/ecs-design.pdf](docs/ecs-design.pdf) | The submitted ECS design document (components, entities, systems) |

## Third-party code
- `engine/bagel.h` — course engine by the lecturer (`moshesu/bagel27`, commit `3ad497b`, lecture 8), unmodified.
- `external/` — vendored release sources: SDL `release-3.4.22`, SDL_image `release-3.4.10`,
  Box2D `v3.2.0`; details in `external/VERSIONS.md`.
- `assets/` — our own art: the base sprites were generated by `tools/make_placeholder_assets.py`
  from the assignment-2 mock-up sprites, and the interface images (shop cards, instructions,
  dialogs) by `tools/asset_tool.py`, which also fits new images to the game's sizes and checks
  the folder. `docs/asset-prompts.md` holds AI prompts for replacing the art in the future.
