# NightBoard — Engineering Work Log

> Append-only chronological record of project decisions, file changes, and outcomes.
> Previous entries must never be modified or deleted.

---

## Entry #1 — 2026-12-13 — Repository Initialization, Tech Stack Evaluation & Architecture Proposal

### Summary
Initialized the NightBoard workspace and Git repository, created project tracking documents (`tasks.md`, `work.md`), evaluated candidate lightweight tech stacks for older x86_64 Linux Mint hardware, and drafted the Prototype v1 architecture and directory plan. No application source code was written yet, pending architectural approval.

### Files Created
- `.gitignore` — Ignores CMake/Ninja build trees, compiled binaries/objects, editor metadata, and OS files.
- `tasks.md` — Initial milestone breakdown (Milestones 0 through 6) for Prototype v1.
- `work.md` — Append-only historical log (this file).

### Local Environment Observations (macOS ARM64)
- Git initialized on branch `main`; no GitHub remote (`origin`) is configured yet.
- Apple Command Line Tools (`/usr/bin/clang++`, `git`) are present; Homebrew, CMake, and Rust are not currently installed on this macOS host.
- Global Git `user.name` and `user.email` are not yet set in `~/.gitconfig`.

### Tech Stack Evaluation & Recommendation
**Top Recommendation:** **C++20 + GTK 4 (direct C API) + Cairo**, built with **CMake + Ninja + pkg-config**, targeting the **GTK 4.6 baseline API** (compatible with both Linux Mint 21.x / Ubuntu 22.04 and Linux Mint 22.x / Ubuntu 24.04).

**Evaluation Summary:**
1. **C++20 + GTK 4 + Cairo (Recommended):**
   - *Footprint:* ~30–50 MB idle RSS; near-zero CPU when idle and low single-core CPU while drawing via offscreen Cairo surface caching + dirty-rectangle incremental updates. Graceful fallback to software compositing (`GSK_RENDERER=cairo`) on older GPUs or VMware without hardware 3D acceleration.
   - *Linux Mint Stylus / Touch / Palm Rejection:* Native GDK4 support for both XInput2 (X11 Cinnamon default) and Wayland (`zwp_tablet_v2` / `wl_touch`). Exposes `GdkInputSource`, `GdkDeviceTool` (pen vs. eraser tip), pressure/tilt axes, touch sequences, and `GtkGestureStylus::get_backlog()` for high-frequency sub-frame sampling.
   - *Build Workflow:* Single `apt install build-essential cmake ninja-build pkg-config libgtk-4-dev` on Linux Mint; compiles in seconds with zero vendored bloat. Pure C++20 core (`src/core/`) has zero GUI dependencies, allowing immediate unit-test compilation on macOS ARM64 with `/usr/bin/clang++` (and optional full GUI builds via Homebrew `gtk4`).
   - *Rendering Smoothness:* Tiled/backing-surface Cairo rendering with incremental Bezier/Catmull-Rom segment rasterization ($O(1)$ per motion sample) and isolated group compositing for uniform-alpha highlighter strokes.
2. **C++20 + GTK 3 + Cairo (Close Runner-Up):**
   - Slightly lower baseline RAM (~20–35 MB) and zero OpenGL dependency; battle-tested on Cinnamon (e.g., Xournal++). Rejected as primary because GTK 3 is in maintenance mode and lacks GTK 4's `GtkGestureStylus` / `get_backlog()` and modern Wayland support. Remains a clean fallback only if target hardware predates OpenGL 3.0 and `GSK_RENDERER=cairo` proves insufficient.
3. **C++ + Qt 6 Widgets / QPainter (Runner-Up):**
   - Strong `QTabletEvent`/`QTouchEvent` support and software-friendly `QPainter`, but heavier runtime/dependency footprint and less native visual integration with Linux Mint's GTK-based Cinnamon desktop.
4. **C++ + SDL2 + Skia (Not Recommended):**
   - SDL2 lacks native Linux XInput2 stylus pressure/tool/proximity support (SDL3 is not packaged in Linux Mint LTS apt repos), and Skia brings massive build/binary overhead unsuitable for fast native builds on older hardware.
5. **Rust + `egui`/`iced` or `gtk4-rs` (Not Recommended):**
   - `winit`-based crates (`egui`/`iced`) lack mature X11+Wayland stylus/palm-rejection discrimination and rely heavily on GPU rendering; `gtk4-rs` adds Rust toolchain setup and slower, RAM-heavy compilation on older Linux Mint test machines.

### Architecture Proposal (Prototype v1)
- **Strict 3-Layer Separation:**
  - `src/core/` (Pure C++20, zero GUI dependencies): stroke data model, smoothing, document with AABB spatial culling and segment-splitting eraser, viewport world/screen transforms, and deterministic `InputRouter` palm-rejection state machine.
  - `src/render/` (Pure Cairo): offscreen backing surface with dirty-rect incremental stroke rendering, isolated alpha-group highlighter compositing, fast shift-blit panning, and programmatic geometric Cairo vector icons (`IconRenderer`).
  - `src/ui/` (Thin GTK 4 shell): `GtkApplicationWindow`, `GtkOverlay` floating minimal toolbar, `GtkDrawingArea` canvas wired to `GtkGestureStylus` + `GtkEventControllerLegacy`, flat dark slate CSS.
- **Palm Rejection Strategy:**
  - Layered software defense atop libinput/XI2: device-source filtering (`StylusPen`/`StylusEraser` vs. `Touch`), stylus proximity lockout, configurable post-lift cooldown window (default 400 ms), stray-touch rollback buffer (~80 ms), hardware eraser-tip auto-override, and selectable Stylus-Only Draw mode.
- **Visual Design:**
  - Full-bleed dark matte slate board (`#161A1E`) with high-contrast chalk/ink palette, minimal floating geometric pill toolbar, strictly zero emojis and zero novelty or inconsistent theme icons.

### Next Steps
- Await user confirmation of the recommended tech stack and architecture plan.
- Receive GitHub repository URL to link `origin` and push commits.
- Proceed to Milestone 1 scaffolding in Prompt #2.
