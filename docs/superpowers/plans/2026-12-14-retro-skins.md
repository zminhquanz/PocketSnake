# Retro skins implementation plan

> Use Superpowers executing-plans for the two tasks below.

**Goal** · Redraw all six 2D snakes in the mascot's pixel style.
**Architecture** · Generate four tiles per skin in the atlas. Select them in material -20, preserving -21.
**Tech stack** · Node, Wasm C++17, GLSL and WGSL.
**Spec** · [Retro skins](../specs/2026-12-14-retro-skins-design.md)

## Global constraints

Keep 3D, prices, saves, gameplay and control layout intact.

## Review focus

Check the default skin, leftward flips, small Arena bodies, smooth bends and unchanged glossy 3D.

### Task 1 · Sprites

- [x] Add tests/skins.mjs for 24 tiles at (512,448), four per skin, 16 px each. Confirm failure on the existing atlas.
- [x] Create scripts/skins.mjs and invoke it from scripts/art.mjs. Run node scripts/art.mjs and node tests/skins.mjs.

### Task 2 · Rendering

- [x] Exercise 2D Pocket and mirrored heads in tests/options.mjs and tests/vfx.mjs using the real atlas. Verify failures first.
- [x] Update core/paint.hpp and core/solids.hpp for both modes and the shop. Route -20 through the atlas in web/scene.frag and web/scene.wgsl.
- [x] Run scripts/core.ps1, all Node suites and the native smoke check. Compare screenshots in 2D and 3D. Rebuild and verify Web, Windows, Android and source bundles.
