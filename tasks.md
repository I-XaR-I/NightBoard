# NightBoard — Tasks & Milestone Checklist

## Milestone 0: Discovery, Setup & Architecture (Prompt #1)
- [x] Initialize local Git repository on `main` branch
- [x] Create `.gitignore` for C++/CMake/macOS/Linux builds
- [x] Evaluate lightweight tech stacks for Linux Mint x86_64 (X11/Wayland + older hardware)
- [x] Define Prototype v1 architecture, palm-rejection design, and directory structure
- [x] Initialize `tasks.md` and `work.md` (Entry #1)
- [ ] Configure GitHub remote (`origin`) and push initial commit
- [ ] Review and approve tech stack and architecture plan

## Milestone 1: Project Scaffolding & Build Verification
- [ ] Create `CMakeLists.txt` (C++20, GTK 4 + Cairo, optional headless core tests)
- [ ] Scaffold `src/core/`, `src/render/`, `src/ui/`, and `tests/` directories
- [ ] Implement minimal fullscreen/windowed dark blackboard shell (`GtkApplication` + `GtkDrawingArea`)
- [ ] Verify headless core unit test build on macOS ARM64 (`clang++`)
- [ ] Verify native x86_64 build and launch on Linux Mint (VMware)

## Milestone 2: Core Data Model & Rendering Engine
- [ ] Implement `src/core/types.hpp`, `stroke`, `document`, and `viewport`
- [ ] Implement stroke smoothing (lightweight noise filter + quadratic midpoint / Catmull-Rom interpolation)
- [ ] Implement `CanvasRenderer` with offscreen Cairo backing buffer and dirty-rectangle incremental drawing
- [ ] Implement isolated translucent compositing for Highlighter strokes (uniform alpha without self-darkening)
- [ ] Write core unit tests for geometry, AABB culling, and viewport coordinate transforms

## Milestone 3: Input Router & Palm Rejection (X11 + Wayland)
- [ ] Implement `InputRouter` state machine in `src/core/input_router`
  - [ ] Device-source classification (`StylusPen`, `StylusEraser`, `Touch`, `Mouse`)
  - [ ] Stylus proximity lockout and post-lift grace cooldown timer
  - [ ] Stray-touch rollback window (cancels brief palm touch arriving immediately before pen contact)
  - [ ] Hardware eraser-tip auto-switch (`GDK_DEVICE_TOOL_TYPE_ERASER`)
  - [ ] Configurable input modes (Smart Stylus+Touch, Stylus-Only Draw, Touch+Pen Draw)
- [ ] Implement `GtkGestureStylus` (with `get_backlog()` high-frequency sampling) and `GtkEventControllerLegacy` adapter
- [ ] Write unit tests for palm rejection state transitions and edge cases

## Milestone 4: Prototype v1 Tools
- [ ] **Pen tool:** Multiple stroke widths and high-contrast blackboard color presets, optional pressure modulation
- [ ] **Highlighter tool:** Wide translucent chisel/round strokes with uniform alpha blending
- [ ] **Eraser tool:** Fast AABB-accelerated stroke/segment erasing with partial backing-surface redraw
- [ ] **Hand tool:** Smooth low-CPU canvas panning (tool mode + temporary Spacebar / touch pan)

## Milestone 5: Minimal Aesthetic UI & Geometric Iconography
- [ ] Implement `IconRenderer` drawing crisp geometric Cairo vector icons (strictly no emojis or novelty icons)
- [ ] Build floating distraction-free `GtkOverlay` toolbar with flat dark slate CSS (`style.css`)
- [ ] Add compact inline popovers for color swatches, stroke widths, and palm-rejection lock toggle
- [ ] Wire keyboard shortcuts (tool switching, Spacebar pan, fullscreen toggle)

## Milestone 6: Linux Mint Hardware Testing & Optimization
- [ ] Profile RAM, CPU, and frame latency on Linux Mint x86_64 VMware (X11 and software renderer fallback)
- [ ] Test stylus, touch, palm rejection, and eraser-tip flip on physical Linux Mint x86_64 touchscreen device
- [ ] Verify clean behavior under both X11 (Cinnamon default) and Wayland sessions
- [ ] Document Linux Mint build/run instructions and `--software-render` option
