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

## Linux Mint (x86_64) — Build & Run

Works on both **Linux Mint 21.x** (GTK 4.6) and **Linux Mint 22.x** (GTK 4.14).

### 1. Install dependencies (one-time)
```bash
sudo apt update && sudo apt install -y build-essential cmake ninja-build pkg-config libgtk-4-dev
```

### 2. Clone / pull and build (one-liner)
```bash
cmake -B build -G Ninja -DCMAKE_BUILD_TYPE=Release && cmake --build build
```

### 3. Run unit tests
```bash
ctest --test-dir build --output-on-failure
```

### 4. Launch NightBoard
- **Standard launch (hardware OpenGL when available):**
  ```bash
  ./build/nightboard
  ```
- **Software rendering mode (recommended for VMware without 3D acceleration or older GPUs with slow `llvmpipe`):**
  ```bash
  ./build/nightboard --software-render
  ```
  *(Internally sets `GSK_RENDERER=cairo` before GTK initializes.)*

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
