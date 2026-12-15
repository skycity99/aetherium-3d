#pragma once

#include "audio_reactive.h"
#include "hud.h"
#include "math3d.h"
#include "snake_scene.h"
#include "tetris_scene.h"
#include <cstdint>
#include <string>

struct PaletteDef {
    const char* name;
    math3d::Vec3 a;
    math3d::Vec3 b;
    math3d::Vec3 c;
    math3d::Vec3 d;
};

enum class PerfProfile {
    Eco = 0,
    Balanced = 1,
    Ultra = 2
};

struct GfxImpl;

class EffectsEngine {
public:
    static constexpr int kThemeCount = 17;
    static constexpr int kPaletteCount = 8;
    static constexpr uint32_t kMinParticles = 30000;
    static constexpr uint32_t kMaxParticles = 300000;

    ~EffectsEngine();

    bool Init(void* nativeHwnd, int width, int height, bool debugGfx, bool enableLiveAudio, std::string& outError);
    void Shutdown();
    void Resize(int width, int height);

    void Update(float dt);
    void Render();
    void Present();
    void SetVSync(bool enabled);

    // Controls
    void SetTheme(int idx);
    void NextTheme(int delta = 1);
    void SetPalette(int idx);
    void NextPalette(int delta = 1);
    void MutateParameters();
    void ToggleAutoCycle() { mAutoSwitchTheme = !mAutoSwitchTheme; }
    void ToggleAutoSwitchTheme() { mAutoSwitchTheme = !mAutoSwitchTheme; }
    void SetAutoSwitchTheme(bool enabled) { mAutoSwitchTheme = enabled; }
    bool IsAutoSwitchTheme() const { return mAutoSwitchTheme; }
    void ToggleAutoCyclePalette() { mAutoCyclePalette = !mAutoCyclePalette; }
    bool IsAutoCyclePalette() const { return mAutoCyclePalette; }
    void TogglePaused() { mPaused = !mPaused; }
    void ToggleHud() { mShowHud = !mShowHud; }
    void AdjustParticleCount(int delta);
    void SetParticleCount(uint32_t count);
    void CycleTrailLevel();
    void SetTrailLevel(int lvl);
    void CycleBloomLevel();
    void SetBloomLevel(int lvl);
    void SetHudVisible(bool visible) { mShowHud = visible; }

    // Performance Profile & Render Scale
    void SetPerfProfile(PerfProfile p);
    PerfProfile GetPerfProfile() const { return mPerfProfile; }
    const char* GetPerfProfileName() const;
    void SetRenderScaleMode(int pct); // 0=Auto, 50, 67, 75, 100
    int GetRenderScaleMode() const { return mRenderScaleMode; }
    int GetEffectiveRenderScalePct() const;

    // Tetris & Snake AI Settings
    void SetTetrisConcurrentPieces(int count) { mTetris.SetConcurrentPieces(count); }
    int GetTetrisConcurrentPieces() const { return mTetris.GetConcurrentPieces(); }
    void SetTetrisColorMode(TetrisColorMode mode) { mTetris.SetColorMode(mode); }
    TetrisColorMode GetTetrisColorMode() const { return mTetris.GetColorMode(); }
    void TriggerTetrisOverdrive() { mTetris.TriggerOverdriveClear(); }

    void SetSnakeCount(int count) { mSnake.SetSnakeCount(count); }
    int GetSnakeCount() const { return mSnake.GetSnakeCount(); }
    void SetSnakeColorMode(TetrisColorMode mode) { mSnake.SetColorMode(mode); }
    TetrisColorMode GetSnakeColorMode() const { return mSnake.GetColorMode(); }
    void TriggerSnakeBurst() { mSnake.TriggerBurstAll(); }

    // Audio Reactive (WASAPI Loopback)
    void ToggleAudioReactive() { mAudio.SetEnabled(!mAudio.IsEnabled()); }
    bool IsAudioReactive() const { return mAudio.IsEnabled(); }
    bool IsLiveAudioDetected() const { return mAudio.IsLiveDetected(); }

    // Camera & Mouse Interaction
    void OnOrbitDrag(float dx, float dy);
    void OnZoom(float wheelDelta);
    void OnMouseGravity(bool active, bool repulse, float normX, float normY);

    // Info & Verification
    bool RunSmokeTest(int& outErrorCount);
    const char* GetBackendName() const;
    const char* GetThemeName(int idx) const;
    const char* GetPaletteName(int idx) const;
    int GetThemeCount() const { return kThemeCount; }
    int GetCurrentTheme() const { return mTheme; }
    int GetPaletteCount() const { return kPaletteCount; }
    int GetCurrentPalette() const { return mPalette; }
    uint32_t GetParticleCount() const { return mParticleCount; }
    bool IsAutoCycle() const { return mAutoSwitchTheme; }
    bool IsPaused() const { return mPaused; }
    bool IsHudVisible() const { return mShowHud; }
    bool IsVSync() const { return mVSync; }
    int GetTrailLevel() const { return mTrailLevel; }
    int GetBloomLevel() const { return mBloomLevel; }

private:
    void ComputeCamera(math3d::Vec3& outPos, math3d::Vec3& outFwd, math3d::Vec3& outRight,
                       math3d::Vec3& outUp, math3d::Mat4& outViewProj, bool dxNdc = false) const;
    void GetBlendedPalette(math3d::Vec3& a, math3d::Vec3& b, math3d::Vec3& c, math3d::Vec3& d) const;
    void UpdateProceduralParams(float dt);
    float GetQualityFactor() const;
    void ComputeRenderDimensions(int& outW, int& outH) const;

    GfxImpl* mGfx = nullptr;

    int mWidth = 1280;
    int mHeight = 720;
    int mRenderW = 960;
    int mRenderH = 540;

    TetrisScene mTetris;
    SnakeScene mSnake;
    AudioReactive mAudio;
    AudioFrame mLastAudio{};

    // State
    int mTheme = 0;
    int mPrevTheme = 0;
    float mThemeTransition = 1.0f;

    int mPalette = 1; // Time Vortex default
    int mPrevPalette = 1;
    float mPaletteTransition = 1.0f;

    PerfProfile mPerfProfile = PerfProfile::Balanced;
    int mRenderScaleMode = 0; // 0 = Auto (67% fullscreen, 75% windowed)
    uint32_t mParticleCount = 80000;

    bool mAutoSwitchTheme = true;
    bool mAutoCyclePalette = true;
    bool mPaused = false;
    bool mShowHud = true;
    bool mVSync = true;
    int mTrailLevel = 2;
    int mBloomLevel = 1;

    float mTime = 0.0f;
    float mThemeTimer = 0.0f;
    float mPaletteTimer = 0.0f;
    float mFpsSmoothed = 60.0f;

    // Procedural variation parameters
    uint32_t mSeed = 1;
    math3d::Vec4 mParamsA{0.45f, 0.50f, 0.35f, 0.60f};
    math3d::Vec4 mParamsB{0.50f, 0.40f, 0.65f, 0.55f};
    math3d::Vec4 mTargetParamsA{0.45f, 0.50f, 0.35f, 0.60f};
    math3d::Vec4 mTargetParamsB{0.50f, 0.40f, 0.65f, 0.55f};

    // Camera
    float mCamYaw = 0.25f;
    float mCamPitch = 0.22f;
    float mCamDist = 15.5f;
    float mUserYawOffset = 0.0f;
    float mUserPitchOffset = 0.0f;

    // Interactive 3D mouse gravity
    bool mMouseActive = false;
    bool mMouseRepulse = false;
    float mMouseNormX = 0.0f;
    float mMouseNormY = 0.0f;
    math3d::Vec4 mMouseWorld{0.0f, 0.0f, 0.0f, 0.0f};
};
