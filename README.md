# Super Mario Pros 3 — PlayStation 1 port

A source port of the C++ / DirectX 10 clone of *Super Mario Bros. 3* by
[sontungexpt/mario3](https://github.com/sontungexpt/mario3) (**"Super Mario
Pros 3"**) to the original **Sony PlayStation (PS1)**, built with
[PSn00bSDK](https://github.com/Lameguy64/PSn00bSDK) and intended to run on
[DuckStation](https://github.com/stenzek/duckstation) (or any other compatible
PS1 emulator / console).

> **Note:** this replaces an earlier, much simpler port made from a different
> upstream clone. The game code here comes from the newer
> `sontungexpt/mario3` project.

This is a personal study project. **No original game resources are included
in this repository** — the texture sheets and scene/object setting files are
kept outside git (see [Requirements](#requirements)).

## Current state

- Title / intro screen with the 1 / 2 player menu.
- World map (World 1) with path movement, stage doors and HUD.
- Stage 1 (and the identical World 1-2…1-7 slots), with:
  - tile platforms, bricks, question bricks and breakable bricks
  - pipes (normal, enterable and winding pipes) with plants
  - Goombas, flying Goombas, Koopas, flying Koopas, Hammer Bros and plants
  - coins, mushrooms, leaves, cards, score pop-ups and life-ups
  - small / big / tail Mario (flying, holding and kicking Koopas)
- Hidden bonus maps (black-background coin rooms reached through pipes).
- Pause screen, scene fade transitions, death and return to the world map,
  lives / score / coins / timer / cards persistence across scenes.
- All asset data is packed into a single archive on the CD image; the whole
  archive is cached in RAM at boot for fast file access, and the game runs at
  about 50–60 FPS (emulator refresh rate) during gameplay.

## Controls (DuckStation keyboard mapping)

| Action | Key |
|---|---|
| D-pad — move / select | `W` `A` `S` `D` |
| Cross — jump / confirm / enter door | `Numpad 0` |
| Square / Circle — run, hold / throw, tail attack | `Numpad 1` / `Numpad 3` |
| Start — start game / pause toggle | `Numpad Enter` |
| Select — pause toggle | `Numpad ,` |

Study / debug shortcuts kept from the upstream project (mapped to the
shoulder buttons): `L2` = small Mario, `R2` = big Mario, `L1` = tail Mario,
`R1` = bypass door-order rule, `L3` = jump to world map, `R3` = jump to hidden
map. They are only needed for testing.

## Requirements

- [PSn00bSDK 0.24](https://github.com/Lameguy64/PSn00bSDK) prebuilt Linux
  package (toolchain + SDK libraries + CMake helpers).
- CMake ≥ 3.21 and Ninja.
- Python 3 with `Pillow` and `numpy` (asset compiler).
- The resource files of the upstream `sontungexpt/mario3` project:
  its `src/settings/` folder and `src/assets/textures/` folder placed under
  `assets_src/src/` (i.e. `assets_src/src/settings/...` and
  `assets_src/src/assets/textures/...`). They are intentionally **not**
  versioned here.

## Building

```bash
export PSN00BSDK_TC="$HOME/psn00bsdk/PSn00bSDK-0.24-Linux"

# 1. Compile the upstream resources into build/assets.bin
python3 tools/build_assets.py

# 2. Configure and build the PS1 executable + CD image
cmake -S . -B build -G Ninja \
  -DCMAKE_TOOLCHAIN_FILE="$PSN00BSDK_TC/lib/libpsn00b/cmake/sdk.cmake" \
  -DPSN00BSDK_TC="$PSN00BSDK_TC" \
  -DCMAKE_BUILD_TYPE=Release
ninja -C build
```

The build produces `build/mario3.bin` + `build/mario3.cue`. Boot the `.cue` in
DuckStation with fast boot enabled.

## Repository layout

| Path | Contents |
|---|---|
| `src/` | Ported game code (scenes, objects, components, configs, game data) |
| `src/compat/` | PS1 layer: Win32/D3D shims, RTTI-free `dynamic_cast`, mini-STL, size-class allocator, GPU drawing, CD asset archive |
| `tools/build_assets.py` | Asset compiler: texture page packer + settings text archive |
| `iso/` | `mkpsxiso` project (`iso.xml`) and `system.cnf` |
| `CMakeLists.txt` | PSn00bSDK CMake build |

## Port notes

- **Windows / Direct3D 10 shims**: the game code was written for Direct3D 10
  sprites and DirectInput. `src/compat/` provides minimal shims, the
  `CGame::Draw` overlay path (fades, pause dimming) and a native PS1 sprite
  renderer (`POLY_FT4`, 256×240 double-buffered framebuffer, 8bpp CLUT
  texture pages). `dynamic_cast` is replaced by a small RTTI-free mechanism
  using a `GetPsxType()` virtual plus a parent table.
- **No C++ standard library** in PSn00bSDK: `src/compat/mini_std.h` provides
  a minimal `std::string`, `std::vector`, `std::unordered_map`, `std::random`
  helpers and an `ifstream` backed by the CD archive, without exceptions or
  RTTI.
- **Assets**: `tools/build_assets.py` reads the sprites referenced by all
  settings files, packs the used rectangles into 256×256 8bpp pages (255×255
  usable area because PS1 UVs are 8 bits), builds one 256-colour CLUT per page
  (median-cut only when a page has more than 255 colours) and stores a
  per-texture rectangle table. The whole `assets.bin` archive is read into a
  static RAM buffer once at boot, so text/scene loading never touches the CD.
- **Memory / speed**: the PS1 has 2 MB of RAM and no FPU (soft-float). The
  port adds:
  - a size-class `new`/`delete` allocator (`src/compat/psx_alloc.cpp`) to
    avoid fragmenting PSn00bSDK's first-fit malloc;
  - a cached integer AABB broad-phase in `CCollision::Scan` that skips
    far-away or motionless objects before the swept AABB test;
  - bounding-box caching invalidated by position/state changes;
  - camera culling for platform tiles and off-screen scene objects;
  - single-rectangle drawing for solid black backgrounds and overlays.
- **Fixes relative to upstream** (found while porting):
  - removed double-ownership deletes on scene unload (`CMario` no longer
    deletes its scene-owned pipe / held Koopa, `CPipe` no longer deletes its
    scene-owned plant, `CMarioLevelMap` no longer deletes its scene-owned
    door, `CLevelMapScene::Unload` no longer deletes a scene-owned effect);
  - `CAnimation` now frees its frames;
  - a case-sensitive include (`MushRoom.h` → `Mushroom.h`) was corrected.

## Credits

- Upstream clone and game code: **sontungexpt (TRAN VO SON TUNG)** —
  <https://github.com/sontungexpt/mario3>.
- Original game *Super Mario Bros. 3* and all related characters, names,
  graphics and music: **Nintendo**. All trademarks and intellectual property
  belong to their respective owners; this project is not affiliated with or
  endorsed by them.
- SDK and toolchain: **PSn00bSDK** — <https://github.com/Lameguy64/PSn00bSDK>.
- Emulator used for development and testing: **DuckStation** —
  <https://github.com/stenzek/duckstation>.

## Notice of use

Personal, non-commercial study project. Not intended for sale, resale or
commercial distribution. No original game assets are distributed in this
repository; users must supply the upstream resource files locally.

## AI usage

Parts of this project were created, reviewed or documented with the aid of AI
tools, including **OpenCode**.
