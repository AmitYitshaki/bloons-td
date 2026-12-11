# Vendored third-party sources

Copied as plain sources (no `.git`, no submodules), as the assignment requires (docs/decisions.md D03).
Do not edit files here; to upgrade, replace the whole folder with another release tag and update this table.

| Folder | Project | Release tag | Commit | License |
|---|---|---|---|---|
| `SDL/` | https://github.com/libsdl-org/SDL | `release-3.4.22` | `4efb4a0d95e8187a77f2574d197e6843e483c5bf` | zlib |
| `SDL_image/` | https://github.com/libsdl-org/SDL_image | `release-3.4.10` | `9c8724d8d375b5576571ab1da7dd4ae384406308` | zlib |
| `box2d/` | https://github.com/erincatto/box2d | `v3.2.0` | `178495ba35695aefe9c321e569d2277f06db3b90` | MIT |

The course engine is in `engine/bagel.h`, copied from the lecturer's repository
(`moshesu/bagel27`, commit `fe2afa1`, 2026-12-11 "Update bagel.h", after lecture 7), unmodified.
