# NightBoard — Tasks & Milestone Checklist

## Milestone 0: Discovery, Setup & Architecture (Prompt #1)
- [x] Initialize local Git repository on `main` branch
- [x] Create `.gitignore` for C++/CMake/macOS/Linux builds
- [x] Evaluate lightweight tech stacks for Linux Mint x86_64 (X11/Wayland + older hardware)
- [x] Define Prototype v1 architecture, palm-rejection design, and directory structure
- [x] Initialize `tasks.md` and `work.md` (Entry #1)
- [x] Configure local Git identity (`Aakash` / `aakashdubey9989@gmail.com`) and attach GitHub `origin` remote
- [x] Review and approve tech stack and architecture plan
- [x] Complete initial authenticated `git push -u origin main` to GitHub

## Milestone 1: Project Scaffolding & Build Verification
- [x] Create `CMakeLists.txt` (C++20, GTK 4.6 baseline + Cairo, standalone headless core + test targets)
- [x] Create `README.md` with Linux Mint build/run instructions and `--software-render` flag
- [x] Scaffold `src/core/`, `src/render/`, `src/ui/`, and `tests/` directories
- [x] Implement minimal fullscreen/windowed dark blackboard shell (`GtkApplication` + `GtkDrawingArea`)
- [x] Verify headless core unit test build and pass all tests on macOS ARM64 (`clang++`)
- [x] Fix GTK 4.6 CI compile errors (`GDK_SOURCE_ERASER` removal & `G_CALLBACK` macro-comma lambdas)
- [x] Verify green GitHub Actions `.deb` build, install, and launch on Linux Mint

## Milestone 2: Core Data Model & Rendering Engine
- [x] Implement `src/core/types.hpp`, `stroke`, `document`, `viewport`, `hex_palette`, and `app_state`
- [x] Implement stroke smoothing (exponential filter + distance decimation + quadratic midpoint Bezier segments)
- [x] Implement `CanvasRenderer` with offscreen Cairo backing buffer, incremental active overlay, dirty-rect repaints, and drift-free shift-blit panning
- [x] Implement isolated translucent compositing for Highlighter strokes (uniform alpha without self-darkening)
- [x] Write and pass core unit tests (18/18) covering geometry, AABB culling, multi-pass continuous erasing, infinite canvas pan persistence, smoothing, hex hit-testing, and background themes

## Milestone 3: Input Router & Palm Rejection (X11 + Wayland)
- [x] Implement `InputRouter` state machine in `src/core/input_router`
  - [x] Device-source classification (`StylusPen`, `StylusEraser`, `Touch`, `Mouse`)
  - [x] Stylus proximity lockout and post-lift grace cooldown timer (400 ms)
  - [x] Stray-touch rollback window (~80 ms active + committed palm dot cancellation)
  - [x] Hardware eraser-tip auto-switch (`GDK_DEVICE_TOOL_TYPE_ERASER`)
  - [x] Configurable input modes (Smart Stylus+Touch, Stylus-Only Draw, Touch+Pen Draw)
  - [x] Stale stylus proximity recovery and missed Mouse-Up recovery
- [x] Implement `GtkGestureStylus` (with `get_backlog()` + `cancel` handler) and `GtkEventControllerLegacy` adapter (with `GDK_BUTTON1_MASK` / `GDK_BUTTON2_MASK` sync)
- [x] Write and pass unit tests for palm rejection state transitions and edge cases

## Milestone 4: Prototype v1 Tools & Prototype v2 Critical Fixes
- [x] **Pen tool:** Smooth `GtkScale` width slider + 44-tile hexagonal color picker, subtle pressure modulation for active stylus
- [x] **Highlighter tool:** Smooth `GtkScale` width slider + 44-tile hexagonal color picker with uniform alpha blending
- [x] **Eraser tool:** Exact convex-capsule continuous pixel-style vector erasing across repeated passes + second-click popover with size slider and auto-disarming **Swipe-to-Clear** mode
- [x] **Hand tool:** Drift-free infinite canvas panning with exact `rendered_offset_` tracking and sub-pixel snap on pan completion

## Milestone 5: Minimal Aesthetic UI, Hex Picker & Floating Settings Modal
- [x] Implement `IconRenderer` drawing crisp geometric Cairo vector icons (Pen, Highlighter, Eraser, Hand, Palm modes, Settings, Close, SwipeClear — strictly zero emojis)
- [x] Build floating distraction-free `GtkOverlay` tool dock with flat matte dark slate CSS (`style.css`)
- [x] Implement reusable Cairo Hexagonal Tile Color Picker (`HexPickerWidget`) for ink & background palettes
- [x] Replace discrete size presets with sleek `GtkScale` sliders + live numeric readout + geometric dot preview
- [x] Build floating Settings modal (`SettingsModal`) with initial **Background** category
  - [x] World-anchored infinite **Plain**, **Dot Matrix**, and **Infinite Ruled** styles
  - [x] Independent custom 2-color themes per style with live preview cards and per-style reset
- [x] Wire keyboard shortcuts (`1`–`4` tools, `Space` pan, `Esc` close modal / cancel Swipe-to-Clear, `F11` fullscreen, `Ctrl+Q` quit)

## Milestone 6: Desktop Integration, `.deb` Packaging & CI/CD
- [x] Create minimal geometric SVG app icon (`packaging/nightboard.svg`)
- [x] Create Cinnamon-ready desktop entry (`packaging/nightboard.desktop`)
- [x] Add FHS install rules and CPack `amd64` `.deb` configuration (`libgtk-4-1 (>= 4.6)`, `libcairo2`, `dpkg-shlibdeps`)
- [x] Add GitHub Actions workflow (`.github/workflows/build-deb.yml` on `ubuntu-22.04`)

## Milestone 7: Linux Mint Hardware Testing & Optimization
- [x] Initial `.deb` install and launch verification on Linux Mint VMware VM
- [x] Fix `world_to_screen` braced-init overload ambiguity in `src/render/canvas_renderer.cpp`
- [ ] Re-test Prototype v2 `.deb` on Linux Mint VMware VM (continuous multi-pass eraser, Swipe-to-Clear, infinite panning, hex picker, sliders, Background Settings modal)
- [ ] Profile RAM, CPU, and frame latency on Linux Mint x86_64 VMware
- [ ] Test stylus, touch, palm rejection, and eraser-tip flip on physical Linux Mint x86_64 touchscreen device
- [ ] Verify clean behavior under both X11 (Cinnamon default) and Wayland sessions
