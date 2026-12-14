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
- [x] Verify headless core unit test build and pass all 13 tests on macOS ARM64 (`clang++`)
- [x] Fix GTK 4.6 CI compile errors (`GDK_SOURCE_ERASER` removal & `G_CALLBACK` macro-comma lambdas)
- [ ] Verify green GitHub Actions `.deb` build and CTest run on `ubuntu-22.04`

## Milestone 2: Core Data Model & Rendering Engine
- [x] Implement `src/core/types.hpp`, `stroke`, `document`, `viewport`, and `app_state`
- [x] Implement stroke smoothing (exponential filter + distance decimation + quadratic midpoint Bezier segments)
- [x] Implement `CanvasRenderer` with offscreen Cairo backing buffer, incremental active overlay, dirty-rect repaints, and shift-blit panning
- [x] Implement isolated translucent compositing for Highlighter strokes (uniform alpha without self-darkening)
- [x] Write and pass core unit tests for geometry, AABB culling, segment-splitting eraser, smoothing, and viewport transforms

## Milestone 3: Input Router & Palm Rejection (X11 + Wayland)
- [x] Implement `InputRouter` state machine in `src/core/input_router`
  - [x] Device-source classification (`StylusPen`, `StylusEraser`, `Touch`, `Mouse`)
  - [x] Stylus proximity lockout and post-lift grace cooldown timer (400 ms)
  - [x] Stray-touch rollback window (~80 ms active + committed palm dot cancellation)
  - [x] Hardware eraser-tip auto-switch (`GDK_DEVICE_TOOL_TYPE_ERASER`)
  - [x] Configurable input modes (Smart Stylus+Touch, Stylus-Only Draw, Touch+Pen Draw)
- [x] Implement `GtkGestureStylus` (with `get_backlog()` high-frequency sampling) and `GtkEventControllerLegacy` adapter
- [x] Write and pass unit tests for palm rejection state transitions and edge cases

## Milestone 4: Prototype v1 Tools
- [x] **Pen tool:** Multiple stroke widths and high-contrast blackboard color presets, subtle pressure modulation for active stylus
- [x] **Highlighter tool:** Wide translucent strokes with uniform alpha blending
- [x] **Eraser tool:** Fast AABB-accelerated segment-splitting vector erasing with partial backing-surface redraw
- [x] **Hand tool:** Smooth shift-blit canvas panning (tool mode + temporary Spacebar + middle-mouse + smart touch pan)

## Milestone 5: Minimal Aesthetic UI & Geometric Iconography
- [x] Implement `IconRenderer` drawing crisp geometric Cairo vector icons (strictly no emojis or novelty icons)
- [x] Build floating distraction-free `GtkOverlay` toolbar with flat dark slate CSS (`style.css`)
- [x] Add compact inline popover for color swatches, stroke widths, eraser sizes, and palm-rejection mode cycle button
- [x] Wire keyboard shortcuts (`1`–`4` tools, `Space` pan, `F11` fullscreen, `Ctrl+Q` quit)

## Milestone 6: Desktop Integration, `.deb` Packaging & CI/CD
- [x] Create minimal geometric SVG app icon (`packaging/nightboard.svg`)
- [x] Create Cinnamon-ready desktop entry (`packaging/nightboard.desktop` with Education/Graphics categories & software-render action)
- [x] Add FHS install rules and CPack `amd64` `.deb` configuration (`libgtk-4-1 (>= 4.6)`, `libcairo2`, `dpkg-shlibdeps`) to `CMakeLists.txt`
- [x] Update `main_window.cpp` to resolve `/usr/share/nightboard/style.css` alongside local dev paths and embedded fallback
- [x] Add GitHub Actions workflow (`.github/workflows/build-deb.yml` on `ubuntu-22.04`) building, testing, verifying, and uploading `nightboard_amd64.deb`
- [x] Update `README.md` with `.deb` download and `apt install` instructions

## Milestone 7: Linux Mint Hardware Testing & Optimization
- [ ] Install `nightboard_amd64.deb` on Linux Mint VMware VM and verify launch (standard & `--software-render`)
- [ ] Profile RAM, CPU, and frame latency on Linux Mint x86_64 VMware
- [ ] Test stylus, touch, palm rejection, and eraser-tip flip on physical Linux Mint x86_64 touchscreen device
- [ ] Verify clean behavior under both X11 (Cinnamon default) and Wayland sessions
