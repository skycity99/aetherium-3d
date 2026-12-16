# Aetherium 3D

[繁體中文](README.md) | [English](README.en.md) | [日本語](README.ja.md)

**Aetherium 3D** は、Windows 向けのネイティブ・デュアルバックエンド（**DirectX 11** + **OpenGL 4.3**）リアルタイム 3D パーティクルエフェクト＆スクリーンセーバー（`.scr`）エンジンです。Compute Shader による 3万〜30万個の GPU パーティクル制御、HDR 出力、オーディオ連動（Audio-Reactive）、シネマティック自動カメラ、インタラクティブな 3D 操作に対応しています。

---

## 📸 スクリーンショット

| Time Machine Stream | Quantum Aurora Fluid | Hyper Tetris AI |
| :---: | :---: | :---: |
| ![Time Machine Stream](snap/2026-12-16_144206.png) | ![Quantum Aurora Fluid](snap/2026-12-16_144300.png) | ![Hyper Tetris AI](snap/2026-12-16_144359.png) |
| **3D Matrix Digital Rain** | **Audio Synthwave Canyon** | **3D Neon Fireworks** |
| ![3D Matrix Digital Rain](snap/2026-12-16_144440.png) | ![Audio Synthwave Canyon](snap/2026-12-16_144456.png) | ![3D Neon Fireworks](snap/2026-12-16_144537.png) |
| **3D AI Snake Battle** | **Cyber Neon Aquarium** | **3D Hyper Breakout** |
| ![3D AI Snake Battle](snap/2026-12-16_144558.png) | ![Cyber Neon Aquarium](snap/2026-12-16_144614.png) | ![3D Hyper Breakout](snap/2026-12-16_144631.png) |

---

## ✨ 主な特徴

- **ネイティブ・デュアルバックエンド**：**DirectX 11**（HLSL）と **OpenGL 4.3**（GLSL）の両方をサポートし、実行ファイル（`.exe`）または Windows スクリーンセーバー（`.scr`）としてビルド可能。
- **22種類のリアルタイム 3D テーマ**：宇宙・物理シミュレーション・フラクタル万華鏡・サイバーパンク・季節の情景・AI 自動対戦ゲームなどを網羅。
- **GPU Compute Shader パーティクルエンジン**：30,000〜300,000 個のパーティクルをリアルタイム演算し、残像トレイルや Bloom ポストエフェクトを描画。
- **8種類のカラーパレット**：滑らかなカラー遷移に加え、シード変異（Mutate Seed）による無限のバリエーション生成が可能。
- **HDR 表示対応**：`Off` / `Vivid` / `Hyper` の3段階 HDR モードを搭載。
- **オーディオ連動（Audio-Reactive）**：システム音声をリアルタイムに解析し、パーティクルやエフェクトを音楽に同期。
- **シネマティック自動カメラ**：`Off` / `Cinematic` / `Dynamic` の自動カメラワークを搭載。
- **右クリックメニュー＆マウス操作**：左ドラッグで視点回転、ホイールでズーム、右クリック長押しで 3D 重力井戸を生成。

---

## 🎨 収録されている 22 種類の 3D テーマ

| # | テーマ名 | # | テーマ名 |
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

## 🎮 操作方法

- **右クリック**：スクロール対応のテーマ＆設定メニューを開く
- **左ドラッグ**：3D カメラの回転
- **マウスホイール**：ズームイン / ズームアウト
- **右クリック長押し**：3D 空間に重力井戸を生成
- **`1`–`9`, `0`, `F1`–`F10`, `F12` / `Space`**：テーマ切り替え
- **`C`**：カラーパレット切り替え
- **`D`**：HDR モード切り替え（`Off` / `Vivid` / `Hyper`）
- **`R`**：プロシージャルシード変異
- **`A`**：テーマ自動ローテーション ON/OFF
- **`+` / `-`**：パーティクル数調整（30K – 300K）
- **`T` / `B`**：トレイル長 / Bloom 強度の調整
- **`H`**：HUD 表示切り替え
- **`F11` / `Esc`**：フルスクリーン切り替え / 終了

---

## 🛠️ ビルド方法（Windows）

**Visual Studio / MSVC Build Tools** および **Windows SDK** が必要です。ルートディレクトリで `build.bat` を実行してください：

```bat
:: DirectX 11 Release ビルド
build.bat dx11-release

:: OpenGL 4.3 Release ビルド
build.bat gl-release

:: Windows スクリーンセーバー (.scr) ビルド
build.bat dx11-scr
build.bat gl-scr

:: 全ターゲットをビルド
build.bat all
```
