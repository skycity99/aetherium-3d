#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif

#include <windows.h>
#include <windowsx.h>
#include <dwmapi.h>
#include <shellapi.h>
#include <cstdint>
#include <cstdio>
#include <cwctype>
#include <string>
#include <vector>

#include "engine.h"

namespace {

enum class RunMode {
    NormalWindow,
    ScreensaverFull,
    ScreensaverPreview,
    ScreensaverConfig,
    SmokeTest
};

struct AppState {
    RunMode mode = RunMode::NormalWindow;
    HWND hwnd = nullptr;
    HWND previewParent = nullptr;
    EffectsEngine engine;
    bool engineReady = false;

    bool running = true;
    bool fullscreen = false;
    bool vsync = true;
    WINDOWPLACEMENT savedPlacement{sizeof(WINDOWPLACEMENT)};

    // Mouse tracking
    bool lmbDown = false;
    bool rmbDown = false;
    bool rmbDraggingGravity = false;
    POINT lastMouse{0, 0};
    POINT rmbDownPos{0, 0};
    ULONGLONG rmbDownTickMs = 0;
    POINT scrStartMouse{-1, -1};
    ULONGLONG startTickMs = 0;
};

static AppState* gApp = nullptr;

void EnableDpiAwareness() {
    HMODULE user32 = GetModuleHandleW(L"user32.dll");
    if (!user32) return;
    using SetDpiCtxFn = BOOL(WINAPI*)(DPI_AWARENESS_CONTEXT);
    auto fn = reinterpret_cast<SetDpiCtxFn>(GetProcAddress(user32, "SetProcessDpiAwarenessContext"));
    if (fn) {
        fn(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2);
    }
}

void ApplyDarkTitleBar(HWND hwnd) {
    BOOL dark = TRUE;
    // DWMWA_USE_IMMERSIVE_DARK_MODE = 20 (Win10 2004+ & Win11)
    DwmSetWindowAttribute(hwnd, 20, &dark, sizeof(dark));
}

void ToggleBorderlessFullscreen(AppState& app) {
    if (app.mode != RunMode::NormalWindow) return;
    DWORD style = GetWindowLongW(app.hwnd, GWL_STYLE);
    if (!app.fullscreen) {
        MONITORINFO mi{sizeof(mi)};
        if (GetWindowPlacement(app.hwnd, &app.savedPlacement) &&
            GetMonitorInfoW(MonitorFromWindow(app.hwnd, MONITOR_DEFAULTTOPRIMARY), &mi)) {
            SetWindowLongW(app.hwnd, GWL_STYLE, style & ~WS_OVERLAPPEDWINDOW);
            SetWindowPos(app.hwnd, HWND_TOP,
                         mi.rcMonitor.left, mi.rcMonitor.top,
                         mi.rcMonitor.right - mi.rcMonitor.left,
                         mi.rcMonitor.bottom - mi.rcMonitor.top,
                         SWP_NOOWNERZORDER | SWP_FRAMECHANGED);
            app.fullscreen = true;
        }
    } else {
        SetWindowLongW(app.hwnd, GWL_STYLE, style | WS_OVERLAPPEDWINDOW);
        SetWindowPlacement(app.hwnd, &app.savedPlacement);
        SetWindowPos(app.hwnd, nullptr, 0, 0, 0, 0,
                     SWP_NOMOVE | SWP_NOSIZE | SWP_NOZORDER | SWP_NOOWNERZORDER | SWP_FRAMECHANGED);
        app.fullscreen = false;
    }
}

void UpdateMouseGravityFromClientPos(AppState& app, int x, int y) {
    RECT rc{};
    GetClientRect(app.hwnd, &rc);
    int w = (rc.right - rc.left) > 1 ? (rc.right - rc.left) : 1;
    int h = (rc.bottom - rc.top) > 1 ? (rc.bottom - rc.top) : 1;
    float nx = (static_cast<float>(x) / static_cast<float>(w)) * 2.0f - 1.0f;
    float ny = 1.0f - (static_cast<float>(y) / static_cast<float>(h)) * 2.0f;
    bool repulse = (GetKeyState(VK_SHIFT) & 0x8000) != 0;
    app.engine.OnMouseGravity(app.rmbDown, repulse, nx, ny);
}

void ShowContextMenu(AppState& app, POINT screenPt) {
    HMENU root = CreatePopupMenu();
    if (!root) return;

    static const wchar_t* kThemeLabels[EffectsEngine::kThemeCount] = {
        L"[1] Time Machine Stream (小叮當時間機)",
        L"[2] Milky Way Galaxy (璀璨銀河系)",
        L"[3] Deep Space Nebula (夢幻宇宙星雲)",
        L"[4] 3D Physics: N-Body & EM (重力電磁場)",
        L"[5] Quantum Aurora Fluid (量子極光流體)",
        L"[6] Hyper-Chaos Attractors (混沌奇異吸引子)",
        L"[7] Sacred Mandala & DNA (曼陀羅雙螺旋)",
        L"[8] Supernova Plasma Storm (超新星爆裂)",
        L"[9] Hyper Tetris AI (全螢幕 3D 多方塊 AI 俄羅斯方塊)",
        L"[0] Quantum Electrons (高壓量子電子風暴)",
        L"[F1] Cyberpunk Neon City (賽博霓虹摩天城飛行)",
        L"[F2] 3D Boids Neon Flocking (立體霓虹魚群模擬)",
        L"[F3] 3D Matrix Digital Rain (立體駭客任務程式碼)",
        L"[F4] Audio Synthwave Canyon (音樂連動合成波音浪峽谷)",
        L"[F5] 3D Neon Fireworks (3D 華麗霓虹煙火盛會)",
        L"[F6] 3D AI Snake Battle (全螢幕 3D 霓虹貪食蛇大亂鬥)",
        L"[F7] Gargantua Black Hole (星際效應重力透鏡黑洞)",
        L"[F8] Cyber Neon Aquarium (電子魚超美水族箱)",
        L"[F9] Dream Kaleidoscope (千奇百怪夢幻萬花筒)",
        L"[F10] Blooming Garden (百花齊放夢幻花園)"
    };

    int curTheme = app.engine.GetCurrentTheme();
    for (int i = 0; i < EffectsEngine::kThemeCount; ++i) {
        UINT flags = MF_STRING | ((i == curTheme) ? MF_CHECKED : MF_UNCHECKED);
        AppendMenuW(root, flags, 1001 + i, kThemeLabels[i]);
    }
    AppendMenuW(root, MF_SEPARATOR, 0, nullptr);
    AppendMenuW(root, MF_STRING | (!app.engine.IsAutoSwitchTheme() ? MF_CHECKED : MF_UNCHECKED),
                4001, L"鎖定目前主題（不自動切換主題）  [A]");
    AppendMenuW(root, MF_STRING | (app.engine.IsAudioReactive() ? MF_CHECKED : MF_UNCHECKED),
                4006, app.engine.IsLiveAudioDetected()
                    ? L"音樂即時連動 WASAPI (偵測到系統音訊 LIVE)"
                    : L"音樂即時連動 WASAPI (待命中/自動節奏)");

    // Submenu: Auto Camera Director
    HMENU camMenu = CreatePopupMenu();
    CameraAutoMode cMode = app.engine.GetCameraAutoMode();
    AppendMenuW(camMenu, MF_STRING | ((cMode == CameraAutoMode::Off) ? MF_CHECKED : MF_UNCHECKED),
                2900, L"運鏡模式: 關閉 / 手動固定視角 (Off / Manual)");
    AppendMenuW(camMenu, MF_STRING | ((cMode == CameraAutoMode::Cinematic) ? MF_CHECKED : MF_UNCHECKED),
                2901, L"運鏡模式: 柔和電影運鏡 (Cinematic 預設)");
    AppendMenuW(camMenu, MF_STRING | ((cMode == CameraAutoMode::Dynamic) ? MF_CHECKED : MF_UNCHECKED),
                2902, L"運鏡模式: 動感沉浸穿梭 (Dynamic Showcase)");
    AppendMenuW(camMenu, MF_SEPARATOR, 0, nullptr);
    CameraAutoSpeed cSpd = app.engine.GetCameraAutoSpeed();
    AppendMenuW(camMenu, MF_STRING | ((cSpd == CameraAutoSpeed::Slow) ? MF_CHECKED : MF_UNCHECKED),
                2905, L"運鏡速度: 悠緩滑行 (Slow 0.6x)");
    AppendMenuW(camMenu, MF_STRING | ((cSpd == CameraAutoSpeed::Normal) ? MF_CHECKED : MF_UNCHECKED),
                2906, L"運鏡速度: 標準電影節奏 (Normal 1.0x 預設)");
    AppendMenuW(camMenu, MF_STRING | ((cSpd == CameraAutoSpeed::Fast) ? MF_CHECKED : MF_UNCHECKED),
                2907, L"運鏡速度: 活潑動感 (Fast 1.5x)");
    AppendMenuW(camMenu, MF_SEPARATOR, 0, nullptr);
    CameraAutoScope cScope = app.engine.GetCameraAutoScope();
    AppendMenuW(camMenu, MF_STRING | ((cScope == CameraAutoScope::AllThemes) ? MF_CHECKED : MF_UNCHECKED),
                2910, L"套用範圍: 全部 20 個主題 (All Themes 預設)");
    AppendMenuW(camMenu, MF_STRING | ((cScope == CameraAutoScope::Scenic3D) ? MF_CHECKED : MF_UNCHECKED),
                2911, L"套用範圍: 精選 3D 場景 (煙火/水族箱/花園/黑洞/城/峽谷/宇宙/駭客/電子)");
    AppendMenuW(camMenu, MF_STRING | ((cScope == CameraAutoScope::CoreThree) ? MF_CHECKED : MF_UNCHECKED),
                2912, L"套用範圍: 僅煙火 + 水族箱 + 花園");
    AppendMenuW(camMenu, MF_SEPARATOR, 0, nullptr);
    AppendMenuW(camMenu, MF_STRING, 2915, L"立即切換下一個電影機位 (Next Shot Now)");
    AppendMenuW(camMenu, MF_STRING, 2916, L"重置滑鼠手動偏移 (Reset Camera Offset)");
    AppendMenuW(root, MF_POPUP, reinterpret_cast<UINT_PTR>(camMenu), L"鏡頭自動運鏡設定 (Auto Camera Director)  [K]");

    AppendMenuW(root, MF_SEPARATOR, 0, nullptr);

    // Submenu: Hyper Tetris AI Settings
    HMENU tetrisMenu = CreatePopupMenu();
    int curPieces = app.engine.GetTetrisConcurrentPieces();
    for (int cnt = 3; cnt <= 8; ++cnt) {
        wchar_t buf[64];
        std::swprintf(buf, 64, L"同時掉落方塊數: %d 個%s", cnt, (cnt == 6) ? L" (預設)" : L"");
        AppendMenuW(tetrisMenu, MF_STRING | ((cnt == curPieces) ? MF_CHECKED : MF_UNCHECKED), 2000 + cnt, buf);
    }
    AppendMenuW(tetrisMenu, MF_SEPARATOR, 0, nullptr);
    TetrisColorMode cm = app.engine.GetTetrisColorMode();
    AppendMenuW(tetrisMenu, MF_STRING | ((cm == TetrisColorMode::HybridBlend) ? MF_CHECKED : MF_UNCHECKED),
                2102, L"方塊配色: 混合炫彩 (經典霓虹 + 調色盤連動)");
    AppendMenuW(tetrisMenu, MF_STRING | ((cm == TetrisColorMode::ClassicNeon) ? MF_CHECKED : MF_UNCHECKED),
                2100, L"方塊配色: 經典七彩霓虹");
    AppendMenuW(tetrisMenu, MF_STRING | ((cm == TetrisColorMode::PaletteSync) ? MF_CHECKED : MF_UNCHECKED),
                2101, L"方塊配色: 調色盤同步漸變");
    AppendMenuW(tetrisMenu, MF_SEPARATOR, 0, nullptr);
    TetrisClearFxLevel tfx = app.engine.GetTetrisClearFxLevel();
    AppendMenuW(tetrisMenu, MF_STRING | ((tfx == TetrisClearFxLevel::Classic) ? MF_CHECKED : MF_UNCHECKED),
                2150, L"消行震動與特效: 原先經典效果 (Classic 預設)");
    AppendMenuW(tetrisMenu, MF_STRING | ((tfx == TetrisClearFxLevel::Enhanced) ? MF_CHECKED : MF_UNCHECKED),
                2151, L"消行震動與特效: 適度加強震動 (Enhanced)");
    AppendMenuW(tetrisMenu, MF_STRING | ((tfx == TetrisClearFxLevel::Strong) ? MF_CHECKED : MF_UNCHECKED),
                2152, L"消行震動與特效: 強烈震撼爆破 (Strong)");
    AppendMenuW(tetrisMenu, MF_STRING | ((tfx == TetrisClearFxLevel::Overdrive) ? MF_CHECKED : MF_UNCHECKED),
                2153, L"消行震動與特效: 極致狂暴震動 (Overdrive)");
    AppendMenuW(tetrisMenu, MF_SEPARATOR, 0, nullptr);
    AppendMenuW(tetrisMenu, MF_STRING, 2200, L"觸發 Overdrive 雷射爆破清場");
    AppendMenuW(root, MF_POPUP, reinterpret_cast<UINT_PTR>(tetrisMenu), L"Hyper Tetris AI 設定");

    // Submenu: 3D AI Snake Battle Settings
    HMENU snakeMenu = CreatePopupMenu();
    int curSnakes = app.engine.GetSnakeCount();
    for (int cnt = 2; cnt <= 8; ++cnt) {
        wchar_t buf[64];
        std::swprintf(buf, 64, L"同時出戰 AI 蛇數: %d 條%s", cnt, (cnt == 6) ? L" (預設)" : L"");
        AppendMenuW(snakeMenu, MF_STRING | ((cnt == curSnakes) ? MF_CHECKED : MF_UNCHECKED), 2300 + cnt, buf);
    }
    AppendMenuW(snakeMenu, MF_SEPARATOR, 0, nullptr);
    TetrisColorMode scm = app.engine.GetSnakeColorMode();
    AppendMenuW(snakeMenu, MF_STRING | ((scm == TetrisColorMode::HybridBlend) ? MF_CHECKED : MF_UNCHECKED),
                2402, L"蛇身配色: 混合炫彩 (經典霓虹 + 調色盤連動)");
    AppendMenuW(snakeMenu, MF_STRING | ((scm == TetrisColorMode::ClassicNeon) ? MF_CHECKED : MF_UNCHECKED),
                2400, L"蛇身配色: 經典七彩霓虹");
    AppendMenuW(snakeMenu, MF_STRING | ((scm == TetrisColorMode::PaletteSync) ? MF_CHECKED : MF_UNCHECKED),
                2401, L"蛇身配色: 調色盤同步漸變");
    AppendMenuW(snakeMenu, MF_SEPARATOR, 0, nullptr);
    AppendMenuW(snakeMenu, MF_STRING, 2500, L"觸發蛇王水晶爆破");
    AppendMenuW(root, MF_POPUP, reinterpret_cast<UINT_PTR>(snakeMenu), L"3D 貪食蛇大亂鬥設定 (AI Snake)");

    // Submenu: Cyber Neon Aquarium Settings
    HMENU aqMenu = CreatePopupMenu();
    bool aqNight = app.engine.IsAquariumNightMode();
    AppendMenuW(aqMenu, MF_STRING | (aqNight ? MF_CHECKED : MF_UNCHECKED),
                2625, L"海洋背景: 夜間純黑深海 (Night 預設 突顯發光魚群)");
    AppendMenuW(aqMenu, MF_STRING | (!aqNight ? MF_CHECKED : MF_UNCHECKED),
                2626, L"海洋背景: 日間湛藍海洋 (Day Sunlit Ocean)");
    AppendMenuW(aqMenu, MF_SEPARATOR, 0, nullptr);
    AquariumDensity aqd = app.engine.GetAquariumDensity();
    AppendMenuW(aqMenu, MF_STRING | ((aqd == AquariumDensity::Calm) ? MF_CHECKED : MF_UNCHECKED),
                2600, L"魚群密度: 靜謐深海 (Calm)");
    AppendMenuW(aqMenu, MF_STRING | ((aqd == AquariumDensity::Rich) ? MF_CHECKED : MF_UNCHECKED),
                2601, L"魚群密度: 豐富生態 (Rich 預設)");
    AppendMenuW(aqMenu, MF_STRING | ((aqd == AquariumDensity::Packed) ? MF_CHECKED : MF_UNCHECKED),
                2602, L"魚群密度: 滿屏熱鬧魚群 (Packed)");
    AppendMenuW(aqMenu, MF_SEPARATOR, 0, nullptr);
    int curPreds = app.engine.GetAquariumPredatorCount();
    for (int cnt = 2; cnt <= 8; ++cnt) {
        wchar_t buf[64];
        std::swprintf(buf, 64, L"大魚數量 (鯊魚+鬼蝠魟): %d 隻%s", cnt, (cnt == 5) ? L" (預設)" : L"");
        AppendMenuW(aqMenu, MF_STRING | ((cnt == curPreds) ? MF_CHECKED : MF_UNCHECKED), 2610 + cnt, buf);
    }
    AppendMenuW(aqMenu, MF_STRING | (app.engine.IsAquariumPredationEnabled() ? MF_CHECKED : MF_UNCHECKED),
                2620, L"大魚追捕吃小魚 (Predation)");
    AppendMenuW(aqMenu, MF_SEPARATOR, 0, nullptr);
    TetrisColorMode acm = app.engine.GetAquariumColorMode();
    AppendMenuW(aqMenu, MF_STRING | ((acm == TetrisColorMode::HybridBlend) ? MF_CHECKED : MF_UNCHECKED),
                2623, L"魚群配色: 混合炫彩 (經典霓虹 + 調色盤連動)");
    AppendMenuW(aqMenu, MF_STRING | ((acm == TetrisColorMode::ClassicNeon) ? MF_CHECKED : MF_UNCHECKED),
                2621, L"魚群配色: 經典海洋螢光");
    AppendMenuW(aqMenu, MF_STRING | ((acm == TetrisColorMode::PaletteSync) ? MF_CHECKED : MF_UNCHECKED),
                2622, L"魚群配色: 調色盤同步漸變");
    AppendMenuW(aqMenu, MF_SEPARATOR, 0, nullptr);
    AppendMenuW(aqMenu, MF_STRING, 2630, L"撒下發光飼料 (Feed Frenzy)");
    AppendMenuW(root, MF_POPUP, reinterpret_cast<UINT_PTR>(aqMenu), L"電子魚水族箱設定 (Cyber Aquarium)");

    // Submenu: Dream Kaleidoscope Settings (Theme 19)
    HMENU kalMenu = CreatePopupMenu();
    KaleidoscopeStyle kStyle = app.engine.GetKaleidoscopeStyle();
    AppendMenuW(kalMenu, MF_STRING | ((kStyle == KaleidoscopeStyle::AutoMorph) ? MF_CHECKED : MF_UNCHECKED),
                2700, L"花樣模式: 無限自動變幻 (Auto-Morph 永不重複)");
    AppendMenuW(kalMenu, MF_STRING | ((kStyle == KaleidoscopeStyle::StainedGlass) ? MF_CHECKED : MF_UNCHECKED),
                2701, L"花樣模式: 彩繪玻璃玫瑰窗 (Stained Glass)");
    AppendMenuW(kalMenu, MF_STRING | ((kStyle == KaleidoscopeStyle::SacredLotus) ? MF_CHECKED : MF_UNCHECKED),
                2702, L"花樣模式: 夢幻蓮花曼陀羅 (Sacred Lotus)");
    AppendMenuW(kalMenu, MF_STRING | ((kStyle == KaleidoscopeStyle::MobiusFractal) ? MF_CHECKED : MF_UNCHECKED),
                2703, L"花樣模式: 莫比烏斯碎形夢境 (Mobius Fractal)");
    AppendMenuW(kalMenu, MF_STRING | ((kStyle == KaleidoscopeStyle::ButterflyLace) ? MF_CHECKED : MF_UNCHECKED),
                2704, L"花樣模式: 幻夢蝶翼羽織 (Butterfly & Peacock)");
    AppendMenuW(kalMenu, MF_STRING | ((kStyle == KaleidoscopeStyle::CrystalPrism3D) ? MF_CHECKED : MF_UNCHECKED),
                2705, L"花樣模式: 3D 水晶萬花筒深淵 (Crystal Prism)");
    AppendMenuW(kalMenu, MF_STRING | ((kStyle == KaleidoscopeStyle::OpalSilk) ? MF_CHECKED : MF_UNCHECKED),
                2706, L"花樣模式: 星雲蛋白石絲綢 (Opal Aurora Silk)");
    AppendMenuW(kalMenu, MF_SEPARATOR, 0, nullptr);
    int kFolds = app.engine.GetKaleidoscopeFolds();
    AppendMenuW(kalMenu, MF_STRING | ((kFolds == 0) ? MF_CHECKED : MF_UNCHECKED),
                2710, L"對稱瓣數: 自動流變 (Auto 5~16 瓣)");
    static const int kFoldChoices[5] = { 6, 8, 10, 12, 16 };
    for (int i = 0; i < 5; ++i) {
        wchar_t buf[48];
        std::swprintf(buf, 48, L"對稱瓣數: %d 瓣對稱", kFoldChoices[i]);
        AppendMenuW(kalMenu, MF_STRING | ((kFolds == kFoldChoices[i]) ? MF_CHECKED : MF_UNCHECKED), 2711 + i, buf);
    }
    AppendMenuW(kalMenu, MF_SEPARATOR, 0, nullptr);
    KaleidoscopePace kPace = app.engine.GetKaleidoscopePace();
    AppendMenuW(kalMenu, MF_STRING | ((kPace == KaleidoscopePace::Dreamy) ? MF_CHECKED : MF_UNCHECKED),
                2720, L"變幻速度: 夢境悠緩 (Dreamy)");
    AppendMenuW(kalMenu, MF_STRING | ((kPace == KaleidoscopePace::Flow) ? MF_CHECKED : MF_UNCHECKED),
                2721, L"變幻速度: 優雅流轉 (Flow 預設)");
    AppendMenuW(kalMenu, MF_STRING | ((kPace == KaleidoscopePace::VividFast) ? MF_CHECKED : MF_UNCHECKED),
                2722, L"變幻速度: 萬象狂想 (Vivid Fast)");
    AppendMenuW(kalMenu, MF_SEPARATOR, 0, nullptr);
    KaleidoscopeColorMode kColor = app.engine.GetKaleidoscopeColorMode();
    AppendMenuW(kalMenu, MF_STRING | ((kColor == KaleidoscopeColorMode::IridescentDream) ? MF_CHECKED : MF_UNCHECKED),
                2725, L"色彩風格: 幻彩虹光夢境 (Iridescent 預設)");
    AppendMenuW(kalMenu, MF_STRING | ((kColor == KaleidoscopeColorMode::PaletteSync) ? MF_CHECKED : MF_UNCHECKED),
                2726, L"色彩風格: 調色盤純粹連動 (Palette Sync)");
    AppendMenuW(kalMenu, MF_STRING | ((kColor == KaleidoscopeColorMode::JewelGlass) ? MF_CHECKED : MF_UNCHECKED),
                2727, L"色彩風格: 瑰麗寶石彩玻 (Jewel Glass)");
    AppendMenuW(kalMenu, MF_SEPARATOR, 0, nullptr);
    AppendMenuW(kalMenu, MF_STRING, 2730, L"立即變幻全新夢幻花樣 (New Dream Pattern Now!)");
    AppendMenuW(root, MF_POPUP, reinterpret_cast<UINT_PTR>(kalMenu), L"夢幻萬花筒設定 (Dream Kaleidoscope)");

    // Submenu: Blooming Garden Settings (Theme 20)
    HMENU gdMenu = CreatePopupMenu();
    GardenAtmosphere gAtmo = app.engine.GetGardenAtmosphere();
    AppendMenuW(gdMenu, MF_STRING | ((gAtmo == GardenAtmosphere::SpringDay) ? MF_CHECKED : MF_UNCHECKED),
                2800, L"花園氛圍: 明媚春日花園 (Spring Morning 預設)");
    AppendMenuW(gdMenu, MF_STRING | ((gAtmo == GardenAtmosphere::NightContrast) ? MF_CHECKED : MF_UNCHECKED),
                2801, L"花園氛圍: 深黑高對比星夜 (Enchanted Night)");
    AppendMenuW(gdMenu, MF_STRING | ((gAtmo == GardenAtmosphere::Twilight) ? MF_CHECKED : MF_UNCHECKED),
                2802, L"花園氛圍: 夢幻暮光花園 (Twilight Sunset)");
    AppendMenuW(gdMenu, MF_SEPARATOR, 0, nullptr);
    GardenDensity gDen = app.engine.GetGardenDensity();
    AppendMenuW(gdMenu, MF_STRING | ((gDen == GardenDensity::Calm) ? MF_CHECKED : MF_UNCHECKED),
                2805, L"花海密度: 清雅小園 (Calm)");
    AppendMenuW(gdMenu, MF_STRING | ((gDen == GardenDensity::Rich) ? MF_CHECKED : MF_UNCHECKED),
                2806, L"花海密度: 百花爭豔 (Rich 預設)");
    AppendMenuW(gdMenu, MF_STRING | ((gDen == GardenDensity::Lush) ? MF_CHECKED : MF_UNCHECKED),
                2807, L"花海密度: 滿屏花海蝶舞 (Lush)");
    AppendMenuW(gdMenu, MF_SEPARATOR, 0, nullptr);
    GardenWindLevel gWind = app.engine.GetGardenWindLevel();
    AppendMenuW(gdMenu, MF_STRING | ((gWind == GardenWindLevel::Gentle) ? MF_CHECKED : MF_UNCHECKED),
                2810, L"風勢大小: 輕柔微風 (Gentle)");
    AppendMenuW(gdMenu, MF_STRING | ((gWind == GardenWindLevel::Breezy) ? MF_CHECKED : MF_UNCHECKED),
                2811, L"風勢大小: 陣風花浪 (Breezy 預設)");
    AppendMenuW(gdMenu, MF_STRING | ((gWind == GardenWindLevel::Gusty) ? MF_CHECKED : MF_UNCHECKED),
                2812, L"風勢大小: 落英繽紛狂風 (Gusty)");
    AppendMenuW(gdMenu, MF_SEPARATOR, 0, nullptr);
    TetrisColorMode gCol = app.engine.GetGardenColorMode();
    AppendMenuW(gdMenu, MF_STRING | ((gCol == TetrisColorMode::ClassicNeon) ? MF_CHECKED : MF_UNCHECKED),
                2815, L"花蝶配色: 自然鮮豔花彩 (Natural Vivid 預設)");
    AppendMenuW(gdMenu, MF_STRING | ((gCol == TetrisColorMode::HybridBlend) ? MF_CHECKED : MF_UNCHECKED),
                2816, L"花蝶配色: 混合炫彩 (Hybrid Blend)");
    AppendMenuW(gdMenu, MF_STRING | ((gCol == TetrisColorMode::PaletteSync) ? MF_CHECKED : MF_UNCHECKED),
                2817, L"花蝶配色: 調色盤同步漸變 (Palette Sync)");
    AppendMenuW(gdMenu, MF_SEPARATOR, 0, nullptr);
    AppendMenuW(gdMenu, MF_STRING, 2820, L"陣風花瓣雨 + 隨機重綻百花 (Gust & Randomize!)");
    AppendMenuW(root, MF_POPUP, reinterpret_cast<UINT_PTR>(gdMenu), L"百花齊放花園設定 (Blooming Garden)");

    // Submenu: 3D Neon Fireworks Settings (Theme 15)
    HMENU fwMenu = CreatePopupMenu();
    FireworksStyleMode fwStyle = app.engine.GetFireworksStyleMode();
    AppendMenuW(fwMenu, MF_STRING | ((fwStyle == FireworksStyleMode::AllMix) ? MF_CHECKED : MF_UNCHECKED),
                2920, L"煙火樣式: 12 種華麗全餐輪番施放 (All 12 Mix 預設)");
    AppendMenuW(fwMenu, MF_STRING | ((fwStyle == FireworksStyleMode::PinwheelShow) ? MF_CHECKED : MF_UNCHECKED),
                2921, L"煙火樣式: 旋轉風火輪專場 (Spinning Pinwheel)");
    AppendMenuW(fwMenu, MF_STRING | ((fwStyle == FireworksStyleMode::SilverBlossomShow) ? MF_CHECKED : MF_UNCHECKED),
                2922, L"煙火樣式: 銀火開花專場 (Silver Blossom)");
    AppendMenuW(fwMenu, MF_STRING | ((fwStyle == FireworksStyleMode::StarlightShow) ? MF_CHECKED : MF_UNCHECKED),
                2923, L"煙火樣式: 星光閃亮專場 (Starlight Twinkle)");
    AppendMenuW(fwMenu, MF_STRING | ((fwStyle == FireworksStyleMode::ChrysanthemumWillow) ? MF_CHECKED : MF_UNCHECKED),
                2924, L"煙火樣式: 菊花 + 垂柳 + 椰子樹盛會 (Chrys/Willow/Palm)");
    AppendMenuW(fwMenu, MF_STRING | ((fwStyle == FireworksStyleMode::RomanticShapes) ? MF_CHECKED : MF_UNCHECKED),
                2925, L"煙火樣式: 愛心 + 蝴蝶 + 土星雙環 (Heart/Butterfly/Saturn)");
    AppendMenuW(fwMenu, MF_STRING | ((fwStyle == FireworksStyleMode::FinaleSpecials) ? MF_CHECKED : MF_UNCHECKED),
                2926, L"煙火樣式: 雙段爆裂 + 雙螺旋 + 錦冠 (Crossette/Helix/Crown)");
    AppendMenuW(fwMenu, MF_SEPARATOR, 0, nullptr);
    FireworksDensity fwDen = app.engine.GetFireworksDensity();
    AppendMenuW(fwMenu, MF_STRING | ((fwDen == FireworksDensity::Standard) ? MF_CHECKED : MF_UNCHECKED),
                2930, L"煙火數量: 經典盛會 (28 發同場)");
    AppendMenuW(fwMenu, MF_STRING | ((fwDen == FireworksDensity::Festival) ? MF_CHECKED : MF_UNCHECKED),
                2931, L"煙火數量: 萬發慶典 (44 發同場 預設)");
    AppendMenuW(fwMenu, MF_STRING | ((fwDen == FireworksDensity::GrandFinale) ? MF_CHECKED : MF_UNCHECKED),
                2932, L"煙火數量: 壓軸大滿屏狂歡 (68 發同時綻放)");
    AppendMenuW(fwMenu, MF_SEPARATOR, 0, nullptr);
    FireworksTempo fwTmp = app.engine.GetFireworksTempo();
    AppendMenuW(fwMenu, MF_STRING | ((fwTmp == FireworksTempo::Slow) ? MF_CHECKED : MF_UNCHECKED),
                2935, L"施放節奏: 優雅餘韻 (Slow 0.75x)");
    AppendMenuW(fwMenu, MF_STRING | ((fwTmp == FireworksTempo::Normal) ? MF_CHECKED : MF_UNCHECKED),
                2936, L"施放節奏: 慶典節拍 (Normal 1.0x 預設)");
    AppendMenuW(fwMenu, MF_STRING | ((fwTmp == FireworksTempo::Rapid) ? MF_CHECKED : MF_UNCHECKED),
                2937, L"施放節奏: 連珠狂放 (Rapid 1.35x)");
    AppendMenuW(fwMenu, MF_SEPARATOR, 0, nullptr);
    FireworksColorMode fwCol = app.engine.GetFireworksColorMode();
    AppendMenuW(fwMenu, MF_STRING | ((fwCol == FireworksColorMode::RainbowVivid) ? MF_CHECKED : MF_UNCHECKED),
                2940, L"煙火色彩: 繽紛七彩霓虹 (Rainbow Vivid 預設)");
    AppendMenuW(fwMenu, MF_STRING | ((fwCol == FireworksColorMode::GoldSilverGala) ? MF_CHECKED : MF_UNCHECKED),
                2941, L"煙火色彩: 金銀花火輝煌 (Gold & Silver Gala)");
    AppendMenuW(fwMenu, MF_STRING | ((fwCol == FireworksColorMode::PaletteSync) ? MF_CHECKED : MF_UNCHECKED),
                2942, L"煙火色彩: 調色盤同步漸變 (Palette Sync)");
    AppendMenuW(fwMenu, MF_SEPARATOR, 0, nullptr);
    FireworksSparkle fwSpk = app.engine.GetFireworksSparkle();
    AppendMenuW(fwMenu, MF_STRING | ((fwSpk == FireworksSparkle::Soft) ? MF_CHECKED : MF_UNCHECKED),
                2945, L"星光閃爍: 柔和微閃 (Soft)");
    AppendMenuW(fwMenu, MF_STRING | ((fwSpk == FireworksSparkle::Bright) ? MF_CHECKED : MF_UNCHECKED),
                2946, L"星光閃爍: 明亮鑽光 (Bright 預設)");
    AppendMenuW(fwMenu, MF_STRING | ((fwSpk == FireworksSparkle::HyperDiamond) ? MF_CHECKED : MF_UNCHECKED),
                2947, L"星光閃爍: 極致爆閃星雨 (Hyper Diamond)");
    AppendMenuW(fwMenu, MF_SEPARATOR, 0, nullptr);
    AppendMenuW(fwMenu, MF_STRING, 2950, L"立即施放壓軸大齊發！(Grand Finale Salvo!)");
    AppendMenuW(root, MF_POPUP, reinterpret_cast<UINT_PTR>(fwMenu), L"3D 霓虹煙火盛會設定 (Fireworks Show)");

    // Submenu: Color Palettes
    HMENU palMenu = CreatePopupMenu();
    AppendMenuW(palMenu, MF_STRING | (app.engine.IsAutoCyclePalette() ? MF_CHECKED : MF_UNCHECKED),
                4005, L"自動變換調色盤 (Auto Palette)");
    AppendMenuW(palMenu, MF_SEPARATOR, 0, nullptr);
    int curPal = app.engine.GetCurrentPalette();
    for (int i = 0; i < app.engine.GetPaletteCount(); ++i) {
        const char* pname = app.engine.GetPaletteName(i);
        std::wstring wpname(pname, pname + std::strlen(pname));
        AppendMenuW(palMenu, MF_STRING | ((i == curPal) ? MF_CHECKED : MF_UNCHECKED), 3000 + i, wpname.c_str());
    }
    AppendMenuW(root, MF_POPUP, reinterpret_cast<UINT_PTR>(palMenu), L"色彩調色盤 (Color Palette)");

    // Submenu: Visual & Particle Settings
    HMENU fxMenu = CreatePopupMenu();
    AppendMenuW(fxMenu, MF_STRING | (app.engine.IsAutoSwitchTheme() ? MF_CHECKED : MF_UNCHECKED), 4001, L"自動切換主題 (Auto-Switch Theme)  [A]");
    AppendMenuW(fxMenu, MF_STRING | (app.engine.IsHudVisible() ? MF_CHECKED : MF_UNCHECKED), 4002, L"顯示狀態列 (Show HUD)  [H]");
    AppendMenuW(fxMenu, MF_STRING | (app.engine.IsPaused() ? MF_CHECKED : MF_UNCHECKED), 4003, L"暫停模擬 (Pause)  [P]");
    AppendMenuW(fxMenu, MF_STRING, 4004, L"隨機突變參數 (Mutate Seed)  [R]");
    AppendMenuW(fxMenu, MF_SEPARATOR, 0, nullptr);

    static const uint32_t kPtsPresets[5] = {40000, 80000, 140000, 220000, 300000};
    uint32_t curPts = app.engine.GetParticleCount();
    for (int i = 0; i < 5; ++i) {
        wchar_t buf[48];
        std::swprintf(buf, 48, L"粒子數: %uK", kPtsPresets[i] / 1000u);
        AppendMenuW(fxMenu, MF_STRING | ((curPts == kPtsPresets[i]) ? MF_CHECKED : MF_UNCHECKED), 4100 + i, buf);
    }
    AppendMenuW(fxMenu, MF_SEPARATOR, 0, nullptr);
    int curTrail = app.engine.GetTrailLevel();
    for (int i = 0; i < 4; ++i) {
        wchar_t buf[48];
        std::swprintf(buf, 48, L"殘影拖尾強度: Level %d", i + 1);
        AppendMenuW(fxMenu, MF_STRING | ((curTrail == i) ? MF_CHECKED : MF_UNCHECKED), 4200 + i, buf);
    }
    AppendMenuW(fxMenu, MF_SEPARATOR, 0, nullptr);
    static const wchar_t* kBloomLabels[3] = {L"Bloom 泛光: 柔和 (Subtle)", L"Bloom 泛光: 鮮豔 (Vivid)", L"Bloom 泛光: 超耀眼 (Hyper)"};
    int curBloom = app.engine.GetBloomLevel();
    for (int i = 0; i < 3; ++i) {
        AppendMenuW(fxMenu, MF_STRING | ((curBloom == i) ? MF_CHECKED : MF_UNCHECKED), 4300 + i, kBloomLabels[i]);
    }
    AppendMenuW(fxMenu, MF_SEPARATOR, 0, nullptr);
    AppendMenuW(fxMenu, MF_STRING | (app.vsync ? MF_CHECKED : MF_UNCHECKED), 4400, L"垂直同步 (VSync)  [V]");
    AppendMenuW(root, MF_POPUP, reinterpret_cast<UINT_PTR>(fxMenu), L"特效與粒子設定 (FX Settings)");

    // Submenu: Performance & Render Scale
    HMENU perfMenu = CreatePopupMenu();
    PerfProfile curProf = app.engine.GetPerfProfile();
    AppendMenuW(perfMenu, MF_STRING | ((curProf == PerfProfile::Eco) ? MF_CHECKED : MF_UNCHECKED),
                4500, L"效能模式: Eco 省電順跑 (40K 粒子 + 降步進)");
    AppendMenuW(perfMenu, MF_STRING | ((curProf == PerfProfile::Balanced) ? MF_CHECKED : MF_UNCHECKED),
                4501, L"效能模式: Balanced 均衡流暢 (預設 80K 粒子)");
    AppendMenuW(perfMenu, MF_STRING | ((curProf == PerfProfile::Ultra) ? MF_CHECKED : MF_UNCHECKED),
                4502, L"效能模式: Ultra 極致畫質 (160K 粒子 + 滿步進)");
    AppendMenuW(perfMenu, MF_SEPARATOR, 0, nullptr);
    int curScale = app.engine.GetRenderScaleMode();
    static const int kScaleModes[5] = {0, 50, 67, 75, 100};
    static const wchar_t* kScaleLabels[5] = {
        L"渲染解析度: Auto 動態 (全螢幕67% / 視窗75%)",
        L"渲染解析度: 50% (極限流暢 / 降GPU負載)",
        L"渲染解析度: 67% (全螢幕推薦黃金比例)",
        L"渲染解析度: 75% (高畫質省負載)",
        L"渲染解析度: 100% (原生滿解析度)"
    };
    for (int i = 0; i < 5; ++i) {
        AppendMenuW(perfMenu, MF_STRING | ((curScale == kScaleModes[i]) ? MF_CHECKED : MF_UNCHECKED),
                    4510 + i, kScaleLabels[i]);
    }
    AppendMenuW(root, MF_POPUP, reinterpret_cast<UINT_PTR>(perfMenu), L"效能與渲染解析度 (GPU Performance)");

    AppendMenuW(root, MF_SEPARATOR, 0, nullptr);
    AppendMenuW(root, MF_STRING | (app.fullscreen ? MF_CHECKED : MF_UNCHECKED), 5001, L"切換全螢幕 (Fullscreen)  [F11]");
    AppendMenuW(root, MF_STRING, 5002, L"離開 (Exit)  [Esc]");

    SetForegroundWindow(app.hwnd);
    BOOL cmd = TrackPopupMenuEx(root, TPM_LEFTALIGN | TPM_TOPALIGN | TPM_RETURNCMD | TPM_RIGHTBUTTON,
                                screenPt.x, screenPt.y, app.hwnd, nullptr);
    DestroyMenu(root);

    if (cmd >= 1001 && cmd < 1001 + EffectsEngine::kThemeCount) {
        app.engine.SetTheme(cmd - 1001);
    } else if (cmd >= 2003 && cmd <= 2008) {
        app.engine.SetTetrisConcurrentPieces(cmd - 2000);
    } else if (cmd >= 2100 && cmd <= 2102) {
        app.engine.SetTetrisColorMode(static_cast<TetrisColorMode>(cmd - 2100));
    } else if (cmd >= 2150 && cmd <= 2153) {
        app.engine.SetTetrisClearFxLevel(static_cast<TetrisClearFxLevel>(cmd - 2150));
    } else if (cmd == 2200) {
        app.engine.SetTheme(8);
        app.engine.TriggerTetrisOverdrive();
    } else if (cmd >= 2302 && cmd <= 2308) {
        app.engine.SetSnakeCount(cmd - 2300);
    } else if (cmd >= 2400 && cmd <= 2402) {
        app.engine.SetSnakeColorMode(static_cast<TetrisColorMode>(cmd - 2400));
    } else if (cmd == 2500) {
        app.engine.SetTheme(15);
        app.engine.TriggerSnakeBurst();
    } else if (cmd >= 2600 && cmd <= 2602) {
        app.engine.SetAquariumDensity(static_cast<AquariumDensity>(cmd - 2600));
    } else if (cmd >= 2612 && cmd <= 2618) {
        app.engine.SetAquariumPredatorCount(cmd - 2610);
    } else if (cmd == 2620) {
        app.engine.ToggleAquariumPredation();
    } else if (cmd >= 2621 && cmd <= 2623) {
        app.engine.SetAquariumColorMode(static_cast<TetrisColorMode>(cmd - 2621));
    } else if (cmd == 2630) {
        app.engine.SetTheme(17);
        app.engine.TriggerAquariumFeed();
    } else if (cmd == 2625) {
        app.engine.SetAquariumNightMode(true);
    } else if (cmd == 2626) {
        app.engine.SetAquariumNightMode(false);
    } else if (cmd >= 2700 && cmd <= 2706) {
        app.engine.SetKaleidoscopeStyle(static_cast<KaleidoscopeStyle>(cmd - 2701));
    } else if (cmd == 2710) {
        app.engine.SetKaleidoscopeFolds(0);
    } else if (cmd >= 2711 && cmd <= 2715) {
        static const int kFoldPick[5] = { 6, 8, 10, 12, 16 };
        app.engine.SetKaleidoscopeFolds(kFoldPick[cmd - 2711]);
    } else if (cmd >= 2720 && cmd <= 2722) {
        app.engine.SetKaleidoscopePace(static_cast<KaleidoscopePace>(cmd - 2720));
    } else if (cmd >= 2725 && cmd <= 2727) {
        app.engine.SetKaleidoscopeColorMode(static_cast<KaleidoscopeColorMode>(cmd - 2725));
    } else if (cmd == 2730) {
        app.engine.SetTheme(18);
        app.engine.TriggerKaleidoscopeMorph();
    } else if (cmd >= 2800 && cmd <= 2802) {
        app.engine.SetGardenAtmosphere(static_cast<GardenAtmosphere>(cmd - 2800));
    } else if (cmd >= 2805 && cmd <= 2807) {
        app.engine.SetGardenDensity(static_cast<GardenDensity>(cmd - 2805));
    } else if (cmd >= 2810 && cmd <= 2812) {
        app.engine.SetGardenWindLevel(static_cast<GardenWindLevel>(cmd - 2810));
    } else if (cmd >= 2815 && cmd <= 2817) {
        static const TetrisColorMode kGCols[3] = { TetrisColorMode::ClassicNeon, TetrisColorMode::HybridBlend, TetrisColorMode::PaletteSync };
        app.engine.SetGardenColorMode(kGCols[cmd - 2815]);
    } else if (cmd == 2820) {
        app.engine.SetTheme(19);
        app.engine.MutateParameters();
        app.engine.TriggerGardenGust();
    } else if (cmd >= 2900 && cmd <= 2902) {
        app.engine.SetCameraAutoMode(static_cast<CameraAutoMode>(cmd - 2900));
    } else if (cmd >= 2905 && cmd <= 2907) {
        app.engine.SetCameraAutoSpeed(static_cast<CameraAutoSpeed>(cmd - 2905));
    } else if (cmd >= 2910 && cmd <= 2912) {
        app.engine.SetCameraAutoScope(static_cast<CameraAutoScope>(cmd - 2910));
    } else if (cmd == 2915) {
        app.engine.NextCameraShot();
    } else if (cmd == 2916) {
        app.engine.ResetUserCameraOffset();
    } else if (cmd >= 2920 && cmd <= 2926) {
        app.engine.SetFireworksStyleMode(static_cast<FireworksStyleMode>(cmd - 2920));
    } else if (cmd >= 2930 && cmd <= 2932) {
        app.engine.SetFireworksDensity(static_cast<FireworksDensity>(cmd - 2930));
    } else if (cmd >= 2935 && cmd <= 2937) {
        app.engine.SetFireworksTempo(static_cast<FireworksTempo>(cmd - 2935));
    } else if (cmd >= 2940 && cmd <= 2942) {
        app.engine.SetFireworksColorMode(static_cast<FireworksColorMode>(cmd - 2940));
    } else if (cmd >= 2945 && cmd <= 2947) {
        app.engine.SetFireworksSparkle(static_cast<FireworksSparkle>(cmd - 2945));
    } else if (cmd == 2950) {
        app.engine.SetTheme(14);
        app.engine.TriggerFireworksFinale();
    } else if (cmd >= 3000 && cmd < 3000 + app.engine.GetPaletteCount()) {
        app.engine.SetPalette(cmd - 3000);
    } else if (cmd == 4001) {
        app.engine.ToggleAutoSwitchTheme();
    } else if (cmd == 4005) {
        app.engine.ToggleAutoCyclePalette();
    } else if (cmd == 4006) {
        app.engine.ToggleAudioReactive();
    } else if (cmd == 4002) {
        app.engine.ToggleHud();
    } else if (cmd == 4003) {
        app.engine.TogglePaused();
    } else if (cmd == 4004) {
        app.engine.MutateParameters();
    } else if (cmd >= 4100 && cmd <= 4104) {
        app.engine.SetParticleCount(kPtsPresets[cmd - 4100]);
    } else if (cmd >= 4200 && cmd <= 4203) {
        app.engine.SetTrailLevel(cmd - 4200);
    } else if (cmd >= 4300 && cmd <= 4302) {
        app.engine.SetBloomLevel(cmd - 4300);
    } else if (cmd == 4400) {
        app.vsync = !app.vsync;
        app.engine.SetVSync(app.vsync);
    } else if (cmd >= 4500 && cmd <= 4502) {
        app.engine.SetPerfProfile(static_cast<PerfProfile>(cmd - 4500));
    } else if (cmd >= 4510 && cmd <= 4514) {
        app.engine.SetRenderScaleMode(kScaleModes[cmd - 4510]);
    } else if (cmd == 5001) {
        ToggleBorderlessFullscreen(app);
    } else if (cmd == 5002) {
        app.running = false;
        PostMessageW(app.hwnd, WM_CLOSE, 0, 0);
    }
}

LRESULT CALLBACK WndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    AppState* app = gApp;
    switch (msg) {
        case WM_CLOSE:
            if (app) app->running = false;
            DestroyWindow(hwnd);
            return 0;

        case WM_DESTROY:
            if (app) app->running = false;
            PostQuitMessage(0);
            return 0;

        case WM_SIZE:
            if (app && app->engineReady) {
                int w = LOWORD(lParam);
                int h = HIWORD(lParam);
                if (w > 0 && h > 0) app->engine.Resize(w, h);
            }
            return 0;

        case WM_SETCURSOR:
            if (app && app->mode == RunMode::ScreensaverFull && LOWORD(lParam) == HTCLIENT) {
                SetCursor(nullptr);
                return TRUE;
            }
            break;

        case WM_KEYDOWN:
        case WM_SYSKEYDOWN: {
            if (!app) break;
            if (app->mode == RunMode::ScreensaverFull) {
                if (GetTickCount64() - app->startTickMs > 400) {
                    app->running = false;
                    PostMessageW(hwnd, WM_CLOSE, 0, 0);
                }
                return 0;
            }
            if (app->mode != RunMode::NormalWindow) break;

            if (wParam == VK_ESCAPE) {
                app->running = false;
                PostMessageW(hwnd, WM_CLOSE, 0, 0);
                return 0;
            }
            if (wParam == VK_F11 || (wParam == VK_RETURN && (GetKeyState(VK_MENU) & 0x8000))) {
                ToggleBorderlessFullscreen(*app);
                return 0;
            }
            if (wParam >= '1' && wParam <= '9') {
                app->engine.SetTheme(static_cast<int>(wParam - '1'));
                return 0;
            }
            if (wParam == '0') {
                app->engine.SetTheme(9);
                return 0;
            }
            if (wParam >= VK_F1 && wParam <= VK_F10) {
                app->engine.SetTheme(10 + static_cast<int>(wParam - VK_F1));
                return 0;
            }
            if (wParam == VK_SPACE || wParam == VK_TAB) {
                bool shift = (GetKeyState(VK_SHIFT) & 0x8000) != 0;
                app->engine.NextTheme(shift ? -1 : 1);
                return 0;
            }
            switch (wParam) {
                case 'C': app->engine.NextPalette(1); return 0;
                case 'R': app->engine.MutateParameters(); return 0;
                case 'A': app->engine.ToggleAutoCycle(); return 0;
                case 'K': app->engine.CycleCameraAutoMode(); return 0;
                case 'P': app->engine.TogglePaused(); return 0;
                case 'H': app->engine.ToggleHud(); return 0;
                case 'T': app->engine.CycleTrailLevel(); return 0;
                case 'B': app->engine.CycleBloomLevel(); return 0;
                case 'V':
                    app->vsync = !app->vsync;
                    app->engine.SetVSync(app->vsync);
                    return 0;
                case VK_OEM_PLUS:
                case VK_ADD:
                    app->engine.AdjustParticleCount(+20000);
                    return 0;
                case VK_OEM_MINUS:
                case VK_SUBTRACT:
                    app->engine.AdjustParticleCount(-20000);
                    return 0;
                default:
                    break;
            }
            break;
        }

        case WM_LBUTTONDOWN:
            if (app && app->mode == RunMode::ScreensaverFull) {
                app->running = false;
                PostMessageW(hwnd, WM_CLOSE, 0, 0);
                return 0;
            }
            if (app && app->mode == RunMode::NormalWindow) {
                app->lmbDown = true;
                app->lastMouse = {GET_X_LPARAM(lParam), GET_Y_LPARAM(lParam)};
                SetCapture(hwnd);
            }
            return 0;

        case WM_LBUTTONUP:
            if (app) {
                app->lmbDown = false;
                if (!app->rmbDown) ReleaseCapture();
            }
            return 0;

        case WM_RBUTTONDOWN:
            if (app && app->mode == RunMode::ScreensaverFull) {
                app->running = false;
                PostMessageW(hwnd, WM_CLOSE, 0, 0);
                return 0;
            }
            if (app && app->mode == RunMode::NormalWindow) {
                app->rmbDown = true;
                app->rmbDraggingGravity = false;
                app->rmbDownPos = {GET_X_LPARAM(lParam), GET_Y_LPARAM(lParam)};
                app->rmbDownTickMs = GetTickCount64();
                SetCapture(hwnd);
            }
            return 0;

        case WM_RBUTTONUP:
            if (app) {
                bool wasDragging = app->rmbDraggingGravity;
                ULONGLONG elapsed = GetTickCount64() - app->rmbDownTickMs;
                app->rmbDown = false;
                app->rmbDraggingGravity = false;
                app->engine.OnMouseGravity(false, false, 0.0f, 0.0f);
                if (!app->lmbDown) ReleaseCapture();

                if (app->mode == RunMode::NormalWindow && !wasDragging && elapsed < 350) {
                    POINT screenPt{GET_X_LPARAM(lParam), GET_Y_LPARAM(lParam)};
                    ClientToScreen(hwnd, &screenPt);
                    ShowContextMenu(*app, screenPt);
                }
            }
            return 0;

        case WM_MOUSEMOVE: {
            if (!app) break;
            POINT pt{GET_X_LPARAM(lParam), GET_Y_LPARAM(lParam)};
            if (app->mode == RunMode::ScreensaverFull) {
                if (GetTickCount64() - app->startTickMs > 600) {
                    if (app->scrStartMouse.x < 0) {
                        app->scrStartMouse = pt;
                    } else {
                        int dx = pt.x - app->scrStartMouse.x;
                        int dy = pt.y - app->scrStartMouse.y;
                        if (dx * dx + dy * dy > 144) {
                            app->running = false;
                            PostMessageW(hwnd, WM_CLOSE, 0, 0);
                        }
                    }
                }
                return 0;
            }
            if (app->mode == RunMode::NormalWindow) {
                if (app->lmbDown) {
                    float dx = static_cast<float>(pt.x - app->lastMouse.x);
                    float dy = static_cast<float>(pt.y - app->lastMouse.y);
                    app->engine.OnOrbitDrag(dx, dy);
                    app->lastMouse = pt;
                }
                if (app->rmbDown) {
                    int dx = pt.x - app->rmbDownPos.x;
                    int dy = pt.y - app->rmbDownPos.y;
                    if (dx * dx + dy * dy >= 36 || (GetTickCount64() - app->rmbDownTickMs) >= 250) {
                        app->rmbDraggingGravity = true;
                    }
                    if (app->rmbDraggingGravity) {
                        UpdateMouseGravityFromClientPos(*app, pt.x, pt.y);
                    }
                }
            }
            return 0;
        }

        case WM_MOUSEWHEEL:
            if (app && app->mode == RunMode::NormalWindow) {
                float delta = static_cast<float>(GET_WHEEL_DELTA_WPARAM(wParam)) / static_cast<float>(WHEEL_DELTA);
                app->engine.OnZoom(delta);
            }
            return 0;
    }
    return DefWindowProcW(hwnd, msg, wParam, lParam);
}

std::wstring ToLower(const std::wstring& s) {
    std::wstring r = s;
    for (wchar_t& c : r) c = static_cast<wchar_t>(std::towlower(c));
    return r;
}

void ParseCommandLine(RunMode& outMode, HWND& outPreviewParent) {
    outMode = RunMode::NormalWindow;
    outPreviewParent = nullptr;

    int argc = 0;
    LPWSTR* argv = CommandLineToArgvW(GetCommandLineW(), &argc);
    if (!argv) return;

    for (int i = 1; i < argc; ++i) {
        std::wstring arg = ToLower(argv[i]);
        if (arg == L"--smoke-test") {
            outMode = RunMode::SmokeTest;
            break;
        }
        if (arg == L"/s" || arg == L"-s") {
            outMode = RunMode::ScreensaverFull;
            break;
        }
        if (arg == L"/c" || arg == L"-c" || arg.rfind(L"/c:", 0) == 0 || arg.rfind(L"-c:", 0) == 0) {
            outMode = RunMode::ScreensaverConfig;
            if (arg.size() > 3 && arg[2] == L':') {
                uintptr_t val = static_cast<uintptr_t>(_wcstoui64(arg.c_str() + 3, nullptr, 10));
                outPreviewParent = reinterpret_cast<HWND>(val);
            }
            break;
        }
        if (arg == L"/p" || arg == L"-p" || arg.rfind(L"/p:", 0) == 0 || arg.rfind(L"-p:", 0) == 0) {
            outMode = RunMode::ScreensaverPreview;
            if (arg.size() > 3 && arg[2] == L':') {
                uintptr_t val = static_cast<uintptr_t>(_wcstoui64(arg.c_str() + 3, nullptr, 10));
                outPreviewParent = reinterpret_cast<HWND>(val);
            } else if (i + 1 < argc) {
                uintptr_t val = static_cast<uintptr_t>(_wcstoui64(argv[i + 1], nullptr, 10));
                outPreviewParent = reinterpret_cast<HWND>(val);
            }
            break;
        }
    }
    LocalFree(argv);
}

void ShowConfigDialog(HWND parent) {
    const wchar_t* msg =
        L"Aetherium 3D - Windows Native OpenGL 4.3 Screensaver & Effects Engine\n\n"
        L"17 Real-Time 3D Themes:\n"
        L"  1-9, 0 : Time Machine / Milky Way / Nebula / Physics / Aurora /\n"
        L"           Chaos / Mandala / Supernova / Hyper Tetris AI / Electrons\n"
        L"  F1-F7  : Cyberpunk City / 3D Boids / 3D Matrix / Audio Synthwave /\n"
        L"           3D Fireworks / 3D AI Snake Battle / Gargantua Black Hole\n\n"
        L"Controls (in Window / Fullscreen mode):\n"
        L"  Right-Click : Theme & Settings UI Menu (切換17主題 / 鎖定主題 / 音樂連動 / Tetris與蛇數)\n"
        L"  [1-9,0,F1-F7] / [Space] : Switch Theme\n"
        L"  [C] : Cycle Color Palette    [R] : Mutate Seed (Infinite Variations)\n"
        L"  [A] : Toggle Auto-Cycle      [+/-] : Particle Count (40K - 300K)\n"
        L"  [T] : Trail Length           [B] : Bloom Intensity\n"
        L"  [H] : Toggle HUD             [F11] : Fullscreen   [Esc] : Exit\n"
        L"  LMB Drag: Orbit  |  Wheel: Zoom  |  Hold RMB: 3D Gravity Well";
    MessageBoxW(parent, msg, L"Aetherium 3D Settings", MB_OK | MB_ICONINFORMATION);
}

int RunApplication() {
    EnableDpiAwareness();

    AppState app;
    gApp = &app;
    ParseCommandLine(app.mode, app.previewParent);

    if (app.mode == RunMode::ScreensaverConfig) {
        ShowConfigDialog(app.previewParent);
        return 0;
    }

    HINSTANCE hInst = GetModuleHandleW(nullptr);
    const wchar_t* className = L"Aetherium3DWindowClass";

    WNDCLASSEXW wc{};
    wc.cbSize = sizeof(wc);
    wc.style = CS_OWNDC | CS_HREDRAW | CS_VREDRAW;
    wc.lpfnWndProc = WndProc;
    wc.hInstance = hInst;
    wc.hCursor = LoadCursorW(nullptr, IDC_ARROW);
    wc.lpszClassName = className;
    if (!RegisterClassExW(&wc)) {
        MessageBoxW(nullptr, L"RegisterClassExW failed.", L"Aetherium 3D", MB_OK | MB_ICONERROR);
        return 1;
    }

    int initW = 1280;
    int initH = 720;
    DWORD style = WS_OVERLAPPEDWINDOW | WS_VISIBLE;
    DWORD exStyle = WS_EX_APPWINDOW;
    int posX = CW_USEDEFAULT;
    int posY = CW_USEDEFAULT;
    HWND parent = nullptr;

    if (app.mode == RunMode::ScreensaverFull) {
        initW = GetSystemMetrics(SM_CXSCREEN);
        initH = GetSystemMetrics(SM_CYSCREEN);
        style = WS_POPUP | WS_VISIBLE;
        exStyle = WS_EX_TOPMOST;
        posX = 0;
        posY = 0;
    } else if (app.mode == RunMode::ScreensaverPreview && app.previewParent && IsWindow(app.previewParent)) {
        RECT prc{};
        GetClientRect(app.previewParent, &prc);
        initW = (prc.right - prc.left) > 32 ? (prc.right - prc.left) : 160;
        initH = (prc.bottom - prc.top) > 32 ? (prc.bottom - prc.top) : 120;
        style = WS_CHILD | WS_VISIBLE;
        exStyle = 0;
        posX = 0;
        posY = 0;
        parent = app.previewParent;
    } else if (app.mode == RunMode::SmokeTest) {
        initW = 640;
        initH = 360;
        style = WS_OVERLAPPEDWINDOW;
        exStyle = 0;
    } else {
        RECT wr{0, 0, initW, initH};
        AdjustWindowRectEx(&wr, style, FALSE, exStyle);
        initW = wr.right - wr.left;
        initH = wr.bottom - wr.top;
    }

    app.hwnd = CreateWindowExW(
        exStyle, className,
        L"Aetherium 3D - Native 3D Particle & Time Machine Engine",
        style, posX, posY, initW, initH, parent, nullptr, hInst, nullptr);

    if (!app.hwnd) {
        MessageBoxW(nullptr, L"CreateWindowExW failed.", L"Aetherium 3D", MB_OK | MB_ICONERROR);
        return 1;
    }

    if (app.mode == RunMode::NormalWindow) {
        ApplyDarkTitleBar(app.hwnd);
    }

#ifdef _DEBUG
    constexpr bool kDebugGfx = true;
#else
    constexpr bool kDebugGfx = false;
#endif

    RECT clientRc{};
    GetClientRect(app.hwnd, &clientRc);
    int cw = (clientRc.right - clientRc.left) > 1 ? (clientRc.right - clientRc.left) : 640;
    int ch = (clientRc.bottom - clientRc.top) > 1 ? (clientRc.bottom - clientRc.top) : 360;

    std::string engErr;
    if (!app.engine.Init(app.hwnd, cw, ch, kDebugGfx, app.mode != RunMode::SmokeTest, engErr)) {
        std::fprintf(stderr, "[Engine Init Error] %s\n", engErr.c_str());
        if (app.mode != RunMode::SmokeTest) {
            std::wstring werr(engErr.begin(), engErr.end());
            MessageBoxW(app.hwnd, werr.c_str(), L"Graphics / Engine Initialization Failed", MB_OK | MB_ICONERROR);
        }
        DestroyWindow(app.hwnd);
        return 1;
    }
    app.engineReady = true;

    if (app.mode == RunMode::NormalWindow) {
        const char* bname = app.engine.GetBackendName();
        std::wstring wb(bname, bname + std::strlen(bname));
        std::wstring title = L"Aetherium 3D [" + wb + L"] - Native Particle & Time Machine Engine";
        SetWindowTextW(app.hwnd, title.c_str());
    }

    if (app.mode == RunMode::ScreensaverFull || app.mode == RunMode::ScreensaverPreview) {
        app.engine.SetHudVisible(false);
    }

    if (app.mode == RunMode::SmokeTest) {
        int gfxErrors = 0;
        bool ok = app.engine.RunSmokeTest(gfxErrors);
        std::printf("[SmokeTest][%s] Result: %s (errors=%d)\n",
                    app.engine.GetBackendName(), ok ? "PASS" : "FAIL", gfxErrors);
        app.engineReady = false;
        app.engine.Shutdown();
        DestroyWindow(app.hwnd);
        return ok ? 0 : 2;
    }

    app.engine.SetVSync(app.vsync);
    app.startTickMs = GetTickCount64();

    if (app.mode == RunMode::ScreensaverFull) {
        ShowCursor(FALSE);
    }

    LARGE_INTEGER freq{}, prevTime{};
    QueryPerformanceFrequency(&freq);
    QueryPerformanceCounter(&prevTime);

    MSG msg{};
    while (app.running) {
        while (PeekMessageW(&msg, nullptr, 0, 0, PM_REMOVE)) {
            if (msg.message == WM_QUIT) {
                app.running = false;
                break;
            }
            TranslateMessage(&msg);
            DispatchMessageW(&msg);
        }
        if (!app.running) break;

        if (app.mode == RunMode::ScreensaverPreview && app.previewParent && !IsWindow(app.previewParent)) {
            break;
        }

        LARGE_INTEGER now{};
        QueryPerformanceCounter(&now);
        float dt = static_cast<float>(now.QuadPart - prevTime.QuadPart) / static_cast<float>(freq.QuadPart);
        prevTime = now;

        app.engine.Update(dt);
        app.engine.Render();
        app.engine.Present();
    }

    if (app.mode == RunMode::ScreensaverFull) {
        ShowCursor(TRUE);
    }

    app.engineReady = false;
    app.engine.Shutdown();
    if (IsWindow(app.hwnd)) DestroyWindow(app.hwnd);
    UnregisterClassW(className, hInst);
    return 0;
}

} // namespace

#ifdef _CONSOLE
int main() {
    return RunApplication();
}
#else
int WINAPI wWinMain(HINSTANCE, HINSTANCE, PWSTR, int) {
    return RunApplication();
}
#endif
