# Instructions for AI coding assistants

Before writing or changing code in this repository, read:
- `docs/conventions.md` — naming, documentation, ECS and engine rules, performance rules (binding).
- `docs/architecture.md` — entities, components, systems, update order, Box2D/SDL boundaries.
- `docs/game-design.md` — the game rules the code implements.

Git workflow:
- Before editing any tracked file or adding project files, check `git status --short --branch`.
  Start each new task on its own work branch from `main`. Continue an existing task on its work branch.
- Keep `main` for integration only. If work is already in progress on `main`, create a work branch
  from the current checkout so the uncommitted changes come with it, then continue there.
- Merge completed work into `main` through a pull request after the checks in `docs/conventions.md` §9.

Key rules:
- Never modify `engine/bagel.h` or anything under `external/`.
- Components are trivially copyable plain data; logic lives only in systems; entities are created
  only in `src/entities/` and destroyed only through `DestroyRequest` + CleanupSystem.
- No globals; game constants live in `constexpr` tables in `src/data/`.
- Full, descriptive camelCase names; a header comment on every component, system and factory.
- Record any design decision in `docs/decisions.md`.
