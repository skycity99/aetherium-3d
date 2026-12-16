# Aetherium 3D

[繁體中文](README.md) | [English](README.en.md) | [日本語](README.ja.md)

**Aetherium 3D** is a native Windows dual-backend (**DirectX 11** + **OpenGL 4.3**) real-time 3D particle effects and screensaver (`.scr`) engine. It drives 30,000 to 300,000 GPU particles via Compute Shaders, featuring HDR output, audio-reactive visuals, cinematic auto-camera, and interactive 3D controls.

---

## 📸 Screenshots

| Time Machine Stream | Quantum Aurora Fluid | Hyper Tetris AI |
| :---: | :---: | :---: |
| ![Time Machine Stream](snap/2026-12-16_144206.png) | ![Quantum Aurora Fluid](snap/2026-12-16_144300.png) | ![Hyper Tetris AI](snap/2026-12-16_144359.png) |
| **3D Matrix Digital Rain** | **Audio Synthwave Canyon** | **3D Neon Fireworks** |
| ![3D Matrix Digital Rain](snap/2026-12-16_144440.png) | ![Audio Synthwave Canyon](snap/2026-12-16_144456.png) | ![3D Neon Fireworks](snap/2026-12-16_144537.png) |
| **3D AI Snake Battle** | **Cyber Neon Aquarium** | **3D Hyper Breakout** |
| ![3D AI Snake Battle](snap/2026-12-16_144558.png) | ![Cyber Neon Aquarium](snap/2026-12-16_144614.png) | ![3D Hyper Breakout](snap/2026-12-16_144631.png) |

---

## ✨ Key Features

- **Dual Native Graphics Backends**: Full **DirectX 11** (HLSL) and **OpenGL 4.3** (GLSL) implementations, buildable as standalone executables (`.exe`) or Windows screensavers (`.scr`).
- **22 Real-Time 3D Themes**: Spanning cosmic phenomena, physics simulations, fractals & kaleidoscopes, cyberpunk cities, seasonal scenes, and AI-driven game simulations.
- **GPU Compute Shader Particle Engine**: Simulates 30,000 – 300,000 particles in real time with dynamic motion trails and Bloom post-processing.
- **8 Dynamic Color Palettes**: Smooth transitions between palettes plus infinite procedural variations via seed mutation.
- **HDR Display Support**: Three selectable HDR modes (`Off`, `Vivid`, `Hyper`).
- **Audio-Reactive Mode**: Captures live system audio to drive particle dynamics and visual effects.
- **Cinematic Auto-Camera**: Supports `Off`, `Cinematic`, and `Dynamic` camera automation across scenes.
- **Interactive Controls & Popup Menu**: Orbit/zoom camera, hold RMB for a 3D gravity well, and a scrollable right-click configuration menu.

---

## 🎨 22 Built-in 3D Themes

| # | Theme Name | # | Theme Name |
| :--- | :--- | :--- | :--- |
| 1 | Time Machine Stream | 12 | 3D Boids Neon Flocking |
| 2 | Milky Way Galaxy | 13 | 3D Matrix Digital Rain |
| 3 | Deep Space Nebula | 14 | Audio Synthwave Canyon |
| 4 | Physics: N-Body & EM | 15 | 3D Neon Fireworks |
| 5 | Quantum Aurora Fluid | 16 | 3D AI Snake Battle |
| 6 | Hyper-Chaos Attractors | 17 | Gargantua Black Hole |
| 7 | Sacred Mandala & DNA | 18 | Cyber Neon Aquarium |
| 8 | Supernova Plasma Storm | 19 | Dream Kaleidoscope |
| 9 | Hyper Tetris AI | 20 | Blooming Garden |
| 10 | Quantum Electrons | 21 | Merry Max |
| 11 | Cyberpunk Neon City | 22 | 3D Hyper Breakout |

---

## 🎮 Controls

- **Right-Click**: Open the scrollable theme & settings popup menu
- **Left-Click Drag**: Orbit 3D camera
- **Mouse Wheel**: Zoom camera
- **Hold Right-Click**: Create a 3D gravity well
- **`1`–`9`, `0`, `F1`–`F10`, `F12` / `Space`**: Switch themes
- **`C`**: Cycle color palettes
- **`D`**: Cycle HDR mode (`Off` / `Vivid` / `Hyper`)
- **`R`**: Mutate procedural seed
- **`A`**: Toggle theme auto-cycle
- **`+` / `-`**: Adjust particle count (30K – 300K)
- **`T` / `B`**: Adjust trail length / Bloom intensity
- **`H`**: Toggle HUD overlay
- **`F11` / `Esc`**: Toggle fullscreen / Exit

---

## 🛠️ Building (Windows)

Requires **Visual Studio / MSVC Build Tools** and **Windows SDK**. Run `build.bat` from the repository root:

```bat
:: Build DirectX 11 Release
build.bat dx11-release

:: Build OpenGL 4.3 Release
build.bat gl-release

:: Build Windows Screensaver (.scr)
build.bat dx11-scr
build.bat gl-scr

:: Build all targets
build.bat all
```
