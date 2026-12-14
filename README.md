# NightBoard

A lightweight, low-latency blackboard application for teachers targeting **Linux Mint (x86_64)** on older hardware, with full stylus/touch input and layered software palm rejection across X11 (Cinnamon default) and Wayland.

## Prototype v1 Features
- **Pen tool:** Multiple stroke widths and high-contrast chalk/ink colors, subtle pressure-sensitive sizing for active styluses, and smoothed quadratic midpoint Bezier rendering.
- **Highlighter tool:** Wide translucent strokes rendered with isolated group compositing for uniform translucency without self-overlap darkening.
- **Eraser tool:** Fast AABB-culled segment-splitting vector eraser, plus automatic activation when flipping a hardware stylus eraser tip.
- **Hand tool:** Smooth cached-surface canvas panning (also accessible temporarily via `Space` + drag or touch pan in Stylus-Only / Smart mode).
- **Layered Palm Rejection:** Stylus proximity lockout, ~80 ms stray-touch rollback, 400 ms post-lift grace cooldown, and 3 selectable input modes (*Smart Stylus + Touch*, *Stylus-Only Draw*, *Touch + Pen Draw*).
- **Minimalist Aesthetic UI:** Matte dark charcoal board (`#161A1E`) with a distraction-free floating toolbar and crisp geometric Cairo vector icons.

---

## Option A: Install Pre-Built `.deb` on Linux Mint (Recommended)

Every push to `main` builds a fresh `nightboard_amd64.deb` package via GitHub Actions on **Ubuntu 22.04** (`glibc 2.35` + `GTK 4.6`), compatible with both **Linux Mint 21.x** and **Linux Mint 22.x**.

1. Open the repository's **Actions** tab on GitHub and select the latest **Build Linux Mint amd64 .deb** workflow run.
2. Under **Artifacts**, download **`nightboard_amd64.deb`** and unzip it to extract `nightboard_amd64.deb`.
3. Install it with `apt` (automatically resolves `libgtk-4-1` and `libcairo2`):
   ```bash
   sudo apt update && sudo apt install -y ./nightboard_amd64.deb
   ```
4. Launch **NightBoard** from the Linux Mint Cinnamon menu (**Education** or **Graphics**), or from a terminal:
   ```bash
   nightboard
   ```
   For VMware without 3D acceleration or older GPUs where `llvmpipe` is slow, use the software Cairo renderer (also available via right-click on the NightBoard menu entry -> **Launch with Software Renderer**):
   ```bash
   nightboard --software-render
   ```

To uninstall cleanly at any time:
```bash
sudo apt remove nightboard
```

---

## Option B: Build from Source on Linux Mint (x86_64)

Works on both **Linux Mint 21.x** (GTK 4.6) and **Linux Mint 22.x** (GTK 4.14).

### 1. Install dependencies (one-time)
```bash
sudo apt update && sudo apt install -y git build-essential cmake ninja-build pkg-config libgtk-4-dev dpkg-dev
```

### 2. Clone / pull and build
```bash
cmake -B build -G Ninja -DCMAKE_BUILD_TYPE=Release -DCMAKE_INSTALL_PREFIX=/usr && cmake --build build
```

### 3. Run unit tests
```bash
ctest --test-dir build --output-on-failure
```

### 4. Launch directly or build a local `.deb`
```bash
# Run locally from build directory:
./build/nightboard
./build/nightboard --software-render

# Or generate nightboard_amd64.deb locally:
(cd build && cpack -G DEB)
```

---

## Keyboard Shortcuts
- `1` — Pen tool
- `2` — Highlighter tool
- `3` — Eraser tool
- `4` — Hand tool (pan)
- `Space` (hold) — Temporary Hand pan
- `F11` — Toggle fullscreen
- `Ctrl+Q` — Quit

---

## macOS (ARM64) — Headless Core Tests
Core logic (`src/core/`) has zero GTK/Cairo dependencies and runs directly with Apple Clang:
```bash
clang++ -std=c++20 -O2 -Wall -Wextra -Isrc \
  src/core/*.cpp tests/*.cpp -o /tmp/nightboard_tests && /tmp/nightboard_tests
```
If Homebrew + CMake + GTK 4 are installed (`brew install cmake ninja pkg-config gtk4`), the same `cmake -B build -G Ninja && cmake --build build` workflow builds both the tests and the macOS GUI binary.
