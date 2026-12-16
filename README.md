# Aetherium 3D

[繁體中文](README.md) | [English](README.en.md) | [日本語](README.ja.md)

**Aetherium 3D** 是一款專為 Windows 打造的原生雙後端（**DirectX 11** + **OpenGL 4.3**）即時 3D 粒子特效與螢幕保護程式（`.scr`）引擎，支援 Compute Shader 驅動 3 萬至 30 萬顆 GPU 粒子、HDR 顯示輸出、音訊連動（Audio-Reactive）、電影級自動運鏡與互動式 3D 操控。

---

## 📸 畫面預覽

| Time Machine Stream（時光機粒子流） | Quantum Aurora Fluid（量子極光流體） | Hyper Tetris AI（超維俄羅斯方塊 AI） |
| :---: | :---: | :---: |
| ![Time Machine Stream](snap/2026-12-16_144206.png) | ![Quantum Aurora Fluid](snap/2026-12-16_144300.png) | ![Hyper Tetris AI](snap/2026-12-16_144359.png) |
| **3D Matrix Digital Rain（3D 矩陣數位雨）** | **Audio Synthwave Canyon（合成波峽谷）** | **3D Neon Fireworks（3D 霓虹煙火秀）** |
| ![3D Matrix Digital Rain](snap/2026-12-16_144440.png) | ![Audio Synthwave Canyon](snap/2026-12-16_144456.png) | ![3D Neon Fireworks](snap/2026-12-16_144537.png) |
| **3D AI Snake Battle（3D AI 貪食蛇對戰）** | **Cyber Neon Aquarium（電子水族箱）** | **3D Hyper Breakout（3D 超維打磚塊）** |
| ![3D AI Snake Battle](snap/2026-12-16_144558.png) | ![Cyber Neon Aquarium](snap/2026-12-16_144614.png) | ![3D Hyper Breakout](snap/2026-12-16_144631.png) |

---

## ✨ 主要特色

- **原生雙繪圖後端**：完整支援 **DirectX 11**（HLSL）與 **OpenGL 4.3**（GLSL），可自由編譯為獨立執行檔（`.exe`）或 Windows 螢幕保護程式（`.scr`）。
- **22 種即時 3D 主題**：涵蓋宇宙天體、物理模擬、碎形萬花筒、賽博龐克、節慶場景與 AI 自動對戰／遊戲模擬。
- **GPU Compute Shader 粒子引擎**：支援 30,000 – 300,000 顆即時粒子運算與動態軌跡殘影、Bloom 輝光後製。
- **8 組動態色彩主題（Palettes）**：支援平滑漸變切換，並可透過隨機種子突變（Mutate Seed）產生無限變化。
- **HDR 顯示支援**：提供 `Off` / `Vivid` / `Hyper` 三段式 HDR 色彩與亮度模式。
- **音訊連動（Audio-Reactive）**：即時擷取系統音訊頻譜，驅動粒子律動與場景特效。
- **電影級自動運鏡（Cinematic Auto-Camera）**：支援 `Off` / `Cinematic` / `Dynamic` 模式，自動切換多角度運鏡。
- **右鍵互動選單與滑鼠操控**：支援滑鼠左鍵旋轉視角、滾輪縮放、按住右鍵產生 3D 重力井，以及支援滾輪捲動的右鍵設定選單。

---

## 🎨 22 種內建 3D 主題

| 編號 | 主題名稱 | 編號 | 主題名稱 |
| :--- | :--- | :--- | :--- |
| 1 | Time Machine Stream（時光機粒子流） | 12 | 3D Boids Neon Flocking（3D 霓虹群聚模擬） |
| 2 | Milky Way Galaxy（銀河系） | 13 | 3D Matrix Digital Rain（3D 駭客矩陣數位雨） |
| 3 | Deep Space Nebula（深空星雲） | 14 | Audio Synthwave Canyon（音訊合成波峽谷） |
| 4 | Physics: N-Body & EM（N 體重力與電磁物理） | 15 | 3D Neon Fireworks（3D 霓虹煙火秀） |
| 5 | Quantum Aurora Fluid（量子極光流體） | 16 | 3D AI Snake Battle（3D AI 貪食蛇對戰） |
| 6 | Hyper-Chaos Attractors（超混沌吸引子） | 17 | Gargantua Black Hole（巨人黑洞） |
| 7 | Sacred Mandala & DNA（神聖曼陀羅與 DNA） | 18 | Cyber Neon Aquarium（賽博霓虹電子水族箱） |
| 8 | Supernova Plasma Storm（超新星電漿風暴） | 19 | Dream Kaleidoscope（夢幻萬花筒） |
| 9 | Hyper Tetris AI（超維俄羅斯方塊 AI） | 20 | Blooming Garden（百花齊放花園） |
| 10 | Quantum Electrons（量子電子軌域） | 21 | Merry Max（聖誕夜主題） |
| 11 | Cyberpunk Neon City（賽博龐克霓虹都市） | 22 | 3D Hyper Breakout（3D 超維打磚塊） |

---

## 🎮 操作說明

- **右鍵點擊**：開啟主題與設定選單（支援滑鼠滾輪捲動）
- **左鍵拖曳**：旋轉 3D 攝影機視角
- **滑鼠滾輪**：縮放視角距離
- **按住右鍵拖曳**：在 3D 空間產生重力井吸引粒子
- **`1`–`9`, `0`, `F1`–`F10`, `F12` / `Space`**：切換主題
- **`C`**：切換色彩主題（Palette）
- **`D`**：切換 HDR 模式（Off / Vivid / Hyper）
- **`R`**：突變隨機種子（Mutate Seed）
- **`A`**：開關主題自動輪播（Auto-Cycle）
- **`+` / `-`**：調整粒子數量（30K – 300K）
- **`T` / `B`**：調整粒子軌跡長度 / Bloom 輝光強度
- **`H`**：顯示 / 隱藏 HUD 資訊
- **`F11` / `Esc`**：切換全螢幕 / 離開程式

---

## 🛠️ 建置方式（Windows）

需要 **Visual Studio / MSVC Build Tools** 與 **Windows SDK**。於專案根目錄執行 `build.bat`：

```bat
:: 建置 DirectX 11 Release 版
build.bat dx11-release

:: 建置 OpenGL 4.3 Release 版
build.bat gl-release

:: 建置 Windows 螢幕保護程式 (.scr)
build.bat dx11-scr
build.bat gl-scr

:: 建置全部目標
build.bat all
```
