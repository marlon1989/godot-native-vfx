# godot-native-vfx

A 2D/3D VFX editor built with **C99 + raylib 6.2** (OpenGL 3.3 desktop and WebGL2 via WebAssembly) featuring **100% native Godot 4 export** (`.tscn`, `GDScript`, `.gdshader`, `RibbonTrailMesh`) — **no .NET required** — and **`.tscn` prefab import** back into the editor.

**[Try the live web demo](https://marlon1989.github.io/godot-native-vfx/)**

## Key features

- **Deterministic simulation** driven by `seed` and `frame`, with verified parity between the native desktop binary and the WebAssembly build.
- **Linear HDR pipeline** (`R16G16B16A16`) with glow and post-processing validated against Godot 4.7.2 captures.
- **Native Godot 4 export:** generates a ready-to-use `.zip` containing a `.tscn` scene, `GDScript` helpers, `.gdshader` shaders, and trails (`RibbonTrailMesh`), with no C# runtime.
- **Godot import:** loads `.tscn` scenes and prefabs for editing and comparison in the browser.
- **Live browser editing:** lightweight Python stdlib local server with safe saves (`ETag`/`If-Match`) and auto-reload via SSE.

## Preview quality

The desktop and web previews default to 1280 × 720. In the web editor, **prévia** also offers 360p, 1080p and an automatic mode that follows the canvas size and device pixel ratio within those limits. **720p · SSAA 2×2** renders at 2560 × 1440 and averages four samples per output pixel. It uses more GPU memory. **Pixel art** keeps sharp nearest-neighbor scaling for 2D effects at 360p.

Preview settings stay local to the editor. The 2D coordinate system, quick strips and comparison captures remain at 640 × 360. Glow uses the preset's original level weights at the active resolution, so its apparent radius can change with resolution. Use **Econômica** to compare with the 360p Godot reference captures.

## Included effects (`vfx/`)

- `fogos_artificio_3d.json` — two rockets with sparkling trails, a golden willow and a cyan burst with pink stars (default in the web demo)
- `impacto_brilho_3d.json` — golden flash with radial streaks, a widening shockwave and a cooling impact mark
- `cura_verde_3d.json` — a pulsing healing cross above a flower with counter-rotating arcs, rising leaves and gold sparks
- `escudo_energia_3d.json` — looping cyan shield with a translucent backing, pulsing rim, independent crest and a procedural hex grid with per-cell highlights and traveling waves
- `bola_de_fogo_3d.json` — fireball with a counter-rotating core and corona, a curved flame front and a trail of smoke, sparks and embers
- `corte_de_espada_3d.json` — rising sword slash with a traveling glint, blue afterimages and a shower of golden sparks
- `explosao_de_gelo_3d.json` — a burst of 3D crystals that fracture from the center outward, leaving falling shards and snow
- `portal_arcano_3d.json` — a gold runic seal with eight cyan gems around a recessed vortex that draws stars inward
- `area_arcana_3d.json` and `area_de_fogo_3d.json` — a collapsing column followed by a blue energy dome or a fire burst with rising smoke
- `projetil_solar_3d.json` and `projetil_eletrico_3d.json` — complete shots with a muzzle flash, moving core, twin ribbons and a stationary impact
- `disparo_solar_3d.json` and `disparo_eletrico_3d.json` — the two muzzle flashes in close-up
- `impacto_solar_3d.json` and `impacto_eletrico_3d.json` — the two impacts in close-up
- `faiscas_continuas_3d.json` and `faiscas_rajada_3d.json` — a stream and a repeating burst of sparks that bounce off the floor
- `fogos_artificio.json`
- `projetil.json`
- `impacto.json`
- `aura.json`
- `teste.json` (local test fixture)

The healing, shield, portal and spark emitters start with particles already in flight. Set `prewarm` on a `particles3d` layer to simulate 0–120 frames before its first visible frame (default 0). Godot export converts frames to seconds at 60 fps using `GPUParticles3D.preprocess`.

For a seamless particle loop in the editor, use a stationary emitter with no turbulence, `start: 0`, no `end`, and `one_shot: false`. Set `prewarm` to one full `life` and choose a duration divisible by that lifetime. The editor repeats the emission sequence so the last frame flows into frame zero even when seeking. The shield uses two 45-frame spark cycles in 90 frames. Godot keeps emitting continuously and individual spark positions can differ.

### Effects based on the Godot demo

The area spells, projectiles, muzzle flashes, impacts and sparks use the particle timing and motion curves from the scenes in `sprites/demo`. Their meshes and textures come from [generate_cast_masks.py](tools/generate_cast_masks.py) and the existing preset library. The ten presets work in the public demo without the reference project or its trail plugin.

| Reference | What to look for at 60 fps |
| --- | --- |
| `AoE01` and `AoE02` | The column narrows as sparks converge. The flash starts at frame 30. The dome, five tilted rings and ground wave start at 33. The ground marks fade within the 150-frame shot. |
| `vfx_Projectile01` and `vfx_Projectile02` | The solar shot leaves strands of plasma. The electric shot leaves a branching arc. Both travel 8.4 units along −Z at 14 units/s. |
| `_Muzzle` and `_Impact` | Each flash and impact is also a standalone preset. Its camera faces the effect. The combined shots angle the mark toward the side camera. |
| `VFX_Sparks01` and `VFX_Sparks02` | Both emit 40 velocity-aligned sparks per 30 frames. `explosiveness` changes from 0 to 1. The collision plane is at Y = −0.9. |

The projectile timeline uses a fixed hit at frame 36. To move the hit, change the flight layers’ `end`, the impact layers’ `start`, and the impact positions together. Keep `follow` off for both the muzzle and the impact. The exported scenes play the same timeline. A game can trigger the standalone effects at its own firing and collision points.

The scrolling masks and both ribbons read the red channel. Speeds are in UV repeats per second. The editor uses the frame clock and Godot uses `TIME`, so the texture phase can differ on replay. The export uses `RibbonTrailMesh` with the particle trail shader enabled. The editor recognizes these ribbons by their `vfx_trail` metadata when reimporting a scene.

### Animated masks

`godot_phase_mask` samples the alpha channel of a PNG in `material.uniforms.PhaseMask`. Use transparent edges for rotation. Particle age drives both controls, so scrubbing or restarting the effect also resets the animation. Both controls default to zero.

- `Turns` sets the number of rotations per particle lifetime (−2 to 2, clockwise positive). The portal seal rotates a quarter turn in 120 frames. Its eight identical sectors line up again at the loop boundary.
- `Reveal` sets the fraction of the lifetime spent revealing the mask from left to right (0 to 1). Zero shows the entire mask immediately. The sword's leading edge takes about six frames to appear.

### Arcane portal

The portal loops every 120 frames (two seconds). Its rim lies in the local XY plane, facing +Z. The center of `portal.obj` sits 1.1 units behind the rim at the preset's scale. Orbit the camera to see the depth. Only the drifting gold sparks face the camera.

Keep `Abismo`, `Sigilo` and `Gemas` at the same scale and `Turns` (0.25) to align the dark backing, runes and gems. `Vortice` and `Espiral` make one full turn in opposite directions on the same curved surface. Every second, a new group of stars in `Travessia` starts moving along −Z. Each group shrinks and fades before its rotation resets. The [mask generator](tools/generate_preset_masks.py) builds the mesh and six alpha masks.

### Fireball

The 72-frame shot travels along +X at 10 units/s. The core and corona spin in opposite directions for 44 frames. Keep the scale curve and `Turns` of `Manto` in sync with `Nucleo` to preserve the red outline on bright backgrounds. The curved front (`Frente`) lies in the XY plane so it stays aligned with the flight path as the camera orbits.

The head uses local coordinates to follow `motion.velocity`. The flame emitter starts at frame 5. Once emitted, flames, smoke, sparks and embers move independently in world space. Their colors and opacity change with particle age. The [mask generator](tools/generate_preset_masks.py) produces the six fire textures. The preset also shares the spark and streak textures with the fireworks.

Exported scenes store the editor duration in frames and seed in the root metadata (`vfx_duration`, `vfx_seed`) so the editor can restore timing, motion and emitter attachment on reimport.

### Sword slash

The 38-frame shot sweeps from lower left to upper right. The edge appears over six frames. A glint starts at frame 2 and travels along the edge as the blade turns. The blue filaments curl inward after the blade fades. Golden sparks and blue fragments follow their velocity as gravity pulls them down.

The five arc masks share an inclined plane. Keep their transforms and quad sizes together, with local coordinates enabled and billboarding disabled. `Lamina`, `Rastro` and `Sombra` rotate at 3° per frame. When editing their lifetimes, set `Turns` to `life / 120` to keep the edge and its dark backing aligned. The [mask generator](tools/generate_preset_masks.py) also draws the blue fragment used by `Lascas`.

### Ice burst

The 60-frame burst starts with a flash and a broken circular wave. A highlight travels along 27 spikes as they grow. The crystal cluster breaks apart from the center toward the tips. The last snowflakes fade before the next shot.

Keep billboarding off on `Cristais` so the mesh turns with the scene. The [generator](tools/generate_preset_masks.py) builds `ice_burst.obj` and the matching `ice_burst.png` atlas together. Its RGB channels store linear facet colors. Alpha sets the order in which pieces disappear, with lower values breaking first. Keep this texture in linear space when editing the Godot material.

Both controls in [godot_ice.fs](shaders/godot_ice.fs) use normalized particle age (`u_phase` in the editor and `INSTANCE_CUSTOM.y` in Godot). Both default to zero.

- `BreakStart` sets the fraction of the 29-frame crystal lifetime before the fracture starts. The preset uses 0.4. Zero starts the sweep immediately and one keeps the mesh intact until it fades.
- `EdgeGlow` scales the moving highlight and the light along fresh breaks from 0 to 2 in linear HDR. The preset uses 1.42. Zero leaves only the facet colors.

### Fireworks

The rockets launch at frames 0 and 14. They reach the centers of the bursts at frames 22 and 34. Each flash gives way to expanding filaments, short streaks and falling sparks. The last sparks fade before the 90-frame shot repeats.

The streaks follow the course's `VFX_Sparks` setup. Their Y axis follows velocity, with billboarding disabled. Separate X and Y scale curves control width and length. The [mask generator](tools/generate_preset_masks.py) creates the comet, streak and both burst patterns. The editor and the exported Godot scene use the same PNGs and lifetime curves. Individual sparks can land in different places.

The `paridade_fogos` desktop test compares the illuminated area, centroid and mean RGB against Godot 4.7.2 Forward+ at 640 × 360. It covers frames 12, 28, 42 and 58 across 24 seeds.

### Golden impact

The 60-frame impact uses the timing and layer contrast of the course's `vfx_Projectile01_Impact` as a reference. The flash peaks at frame 2. By frame 7 the rays and streaks extend beyond the wave. The hot mark cools against a dark backing while the last embers rise. All layers fade before the next shot.

To adjust the mark, keep `MarcaEscura` behind `MarcaQuente` and scale both together. Their shared outline faces the camera. The seven textures come from [generate_preset_masks.py](tools/generate_preset_masks.py). The editor and Godot use the same masks and lifetime curves. Individual sparks and embers can land in different places.

### Green healing loop

The healing effect runs for 90 frames (1.5 seconds). Its ground layers lie in the XZ plane. The two arcs share a fourfold symmetric mask, so `Turns` values of +0.25 and −0.25 bring each arc back to an equivalent pose. Use multiples of 0.25 to keep the loop seamless. The rays stay upright as the camera orbits. Keep the scale curves of `Contorno` and `Cruz` in sync to preserve the outline against bright backgrounds.

All emitters start at frame zero with a full lifetime of prewarm. Gold sparks run twice per loop. Leaves and sparks can occupy different positions during continuous playback in Godot. The original masks are generated by [generate_preset_masks.py](tools/generate_preset_masks.py).

### Procedural energy shield

The `Brasao` particle uses `shaders/godot_shield.fs` and its exported Godot spatial equivalent. The outline and waves use distance to the fixed shield boundary. Only the hex lattice scrolls. The clock is normalized particle age (`u_phase` in the editor, `INSTANCE_CUSTOM.y` in Godot). One cycle is 90 frames at 60 fps in this preset. The two rates round to whole periods so the pattern meets itself at the loop boundary.

Edit `layers[0].material.uniforms` or use the controls under `Brasao` in the web editor. Missing controls default to zero. Light gains multiply linear HDR color before glow.

| Control | Preset | Range and units |
| --- | --- | --- |
| `GridScroll` | 1 | −4 to 4 vertical lattice repeats per cycle, positive moves up |
| `GridIntensity` | 0.32 | 0–1 grid line gain |
| `CellIntensity` | 0.55 | 0–2 gain of individual pulses and the selected cell |
| `HitX`, `HitY` | 0, 0 | −1 to 1 in shield space, right and down positive. The origin sits behind the crest. Try (0.48, 0) with scroll stopped. The highlight fades at cell edges. |
| `WaveWidth` | 0.012 | 0–0.06 Gaussian width in shield space, independent of travel distance |
| `WaveSpeed` | 2 | 0–6 outward waves per cycle |
| `WaveIntensity` | 0.44 | 0–2 wave gain |

The quad spans 2.64 local units. Wave width, speed or gain set to zero disables the wave. The independent backing, crest and sparks keep their original textures. To compare the procedural pass alone, keep only `Brasao` and disable glow.

## Requirements

- **CMake** 3.25+ and **Ninja**
- C99 compiler (GCC or Clang)
- **Python** 3.12+ with `pillow` and `numpy` (for the local server and parity comparators)
- **Node.js** 22+ (for JS tests and WASM parity)
- **Emscripten SDK** (`EMSDK`), to build the web target
- **Optional:** `VFX_RAYLIB_SOURCE_DIR` pointing to a local raylib 6.2 checkout. When unset, CMake downloads and verifies **raylib 6.2** automatically via `FetchContent`.

## Build and run

### Desktop (build + tests)

```bash
cmake --workflow --preset desktop
```

### Web (WebAssembly + desktop × WASM parity)

```bash
cmake --workflow --preset web
python server/serve.py --port 8765
```

Open `http://localhost:8765` in your browser.

### Static web demo (GitHub Pages)

```bash
python tools/build_demo.py
python tools/check_demo.py
```

`build_demo.py` produces a self-contained static bundle in `build/demo/` (no Python backend required). `check_demo.py` runs a headless Chromium smoke check and writes a screenshot to `build/demo_check.png`.

### Full local gate (Windows / PowerShell)

```powershell
pwsh -NoProfile -File tools/verify.ps1
```

## Project layout

| Path | Description |
| --- | --- |
| `src/` | C99 core (2D/3D particles, trails, HDR glow, GLSL shaders, JSON, camera) |
| `web/` | Web editor JS, inspector panels, timeline, Godot importer and exporter |
| `server/` | Local HTTP server with `ETag`/`If-Match` saves and SSE reload |
| `shaders/` | GLSL effect shaders (`aura`, `aberracao`, `onda_choque`, `godot_scroll`, `godot_dissolve`, `godot_phase_mask`, `godot_shield`, `godot_ice`) |
| `vfx/` | Sample JSON effects |
| `tests/` | C, JS, and Python tests, fixtures, and Godot 4.7.2 comparators |
| `tools/` | Verification scripts (`verify.ps1`, `check_rules.py`, `verify_stop.py`), demo tools, and Godot probes |

## Continuous Integration

- [`.github/workflows/ci.yml`](.github/workflows/ci.yml) builds and tests a clean Ubuntu clone (fetching raylib 6.2 via `FetchContent` with `SHA256` verification), runs portable desktop tests and web parity (`wasm_paridade`, `wasm_estresse`), and skips heavy builds on docs-only PRs. The 3 GPU/baseline tests (`baseline6g`, `linear_post`, `material3d`) run as informational diagnostics under Mesa `llvmpipe` and remain mandatory in local `tools/verify.ps1`.
- [`.github/workflows/demo-pages.yml`](.github/workflows/demo-pages.yml) builds the static demo, runs the headless browser smoke check with a screenshot artifact on PRs, and deploys to GitHub Pages on pushes to `master`.

## License and credits

- This project is licensed under the [MIT License](LICENSE).
- `third_party/cJSON/` — MIT License (see [`third_party/cJSON/LICENSE`](third_party/cJSON/LICENSE)).
- `sprites/demo/GPUTrail-main/` — MIT License, Copyright (c) 2023 celyk (see [`sprites/demo/GPUTrail-main/LICENSE`](sprites/demo/GPUTrail-main/LICENSE)).
- The 3D presets use original MIT-licensed masks and meshes in [`sprites/presets/`](sprites/presets/). Regenerate them with `python tools/generate_preset_masks.py` and `python tools/generate_cast_masks.py`.
- The repository contains no verified redistribution license for `sprites/demo/Textures/`. The public demo excludes the entire `sprites/demo/` fixture tree. The local web build retains these files for prefab import and parity tests. Verify the original terms before sharing assets from imported fixtures.
