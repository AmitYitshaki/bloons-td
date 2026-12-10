# Bloons TD — ECS

A one-level Bloons Tower Defense demo in C++20, built on the course ECS engine (`bagel.h`)
with SDL3, SDL3_image and Box2D v3. Course project (assignment 3), Advanced Topics in
Programming (ECS).

## Status
Design phase: the documents below are the agreed specification. The code skeleton is next.

## Documents
| Document | Contents |
|---|---|
| [docs/game-design.md](docs/game-design.md) | Game rules: bloons, towers, rounds, economy, UI |
| [docs/architecture.md](docs/architecture.md) | ECS entities, components, systems, Box2D integration, code tree |
| [docs/decisions.md](docs/decisions.md) | Decision log: what we chose, the alternatives, and why |
| [docs/conventions.md](docs/conventions.md) | Coding conventions |
| [docs/assets-guide.md](docs/assets-guide.md) | Art specification and AI prompts |

## Building
To be added with the code skeleton: CMake presets for VS Code and CLion (bundled MinGW + Ninja).

## Third-party code
- `engine/bagel.h` — course engine by the lecturer, unmodified (source commit recorded here once copied).
- `external/` — vendored release sources of SDL3, SDL3_image and Box2D; versions in `external/VERSIONS.md`.
