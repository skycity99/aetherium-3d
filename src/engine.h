#pragma once

#include "audio_reactive.h"
#include "aquarium_scene.h"
#include "breakout_scene.h"
#include "christmas_scene.h"
#include "garden_scene.h"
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

enum class HdrMode : int {
    Off = 0,
    Vivid = 1,
    Hyper = 2
};

enum class CameraAutoMode : int {
    Off = 0,
    Cinematic = 1,
    Dynamic = 2
};

enum class CameraAutoScope : int {
    AllThemes = 0,
    Scenic3D = 1,
    CoreThree = 2
};

enum class CameraAutoSpeed : int {
    Slow = 0,
    Normal = 1,
    Fast = 2
};

struct GfxImpl;

enum class KaleidoscopeStyle : int {
    AutoMorph = -1,
    StainedGlass = 0,
    SacredLotus = 1,
    MobiusFractal = 2,
    ButterflyLace = 3,
    CrystalPrism3D = 4,
    OpalSilk = 5
};

enum class KaleidoscopePace : int {
    Dreamy = 0,
    Flow = 1,
    VividFast = 2
};

enum class KaleidoscopeColorMode : int {
    IridescentDream = 0,
    PaletteSync = 1,
    JewelGlass = 2
};

struct KaleidoscopeState {
    KaleidoscopeStyle mode = KaleidoscopeStyle::AutoMorph;
    int forcedFolds = 0; // 0 = Auto (5..16), else fixed 6/8/10/12/16
    KaleidoscopePace pace = KaleidoscopePace::Flow;
    KaleidoscopeColorMode colorMode = KaleidoscopeColorMode::IridescentDream;

    int styleA = 0;
    int styleB = 1;
    int foldsA = 8;
    int foldsB = 10;
    int topoA = 0;
    int topoB = 2;
    float styleBlend = 0.0f;
    float morphTimer = 0.0f;
    float morphSpeedBoost = 1.0f;
    float bloomBurst = 0.0f;
    float dna[4] = { 0.37f, 1.42f, 2.81f, 0.94f };
    float dnaVel[4] = { 0.78f, 0.58f, 0.46f, 0.66f };
    float targetDnaVel[4] = { 0.78f, 0.58f, 0.46f, 0.66f };
    float mouseShiftX = 0.0f;
    float mouseShiftY = 0.0f;
    uint32_t rngState = 0x5EED19A3u;
};

enum class FireworksStyleMode : int {
    AllMix = 0,
    PinwheelShow = 1,
    SilverBlossomShow = 2,
    StarlightShow = 3,
    ChrysanthemumWillow = 4,
    RomanticShapes = 5,
    FinaleSpecials = 6
};

enum class FireworksDensity : int {
    Standard = 0,
    Festival = 1,
    GrandFinale = 2
};

enum class FireworksTempo : int {
    Slow = 0,
    Normal = 1,
    Rapid = 2
};

enum class FireworksColorMode : int {
    RainbowVivid = 0,
    GoldSilverGala = 1,
    PaletteSync = 2
};

enum class FireworksSparkle : int {
    Soft = 0,
    Bright = 1,
    HyperDiamond = 2
};

struct FireworksState {
    FireworksStyleMode styleMode = FireworksStyleMode::AllMix;
    FireworksDensity density = FireworksDensity::Festival;
    FireworksTempo tempo = FireworksTempo::Normal;
    FireworksColorMode colorMode = FireworksColorMode::RainbowVivid;
    FireworksSparkle sparkle = FireworksSparkle::Bright;
    float finalePulse = 0.0f;
    float seedOffset = 0.0f;
};

class EffectsEngine {
public:
    static constexpr int kThemeCount = 22;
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

    // HDR Display & High-Contrast Mode
    void SetHdrMode(HdrMode mode);
    void CycleHdrMode();
    HdrMode GetHdrMode() const { return mHdrMode; }
    bool IsHdrDisplaySupported() const { return mHdrDisplaySupported; }
    bool IsNativeHdrActive() const { return mHdrNativeActive; }
    float GetHdrDisplayMaxNits() const { return mHdrMaxNits; }
    const char* GetHdrModeName() const;

    // Tetris & Snake AI Settings
    void SetTetrisConcurrentPieces(int count) { mTetris.SetConcurrentPieces(count); }
    int GetTetrisConcurrentPieces() const { return mTetris.GetConcurrentPieces(); }
    void SetTetrisColorMode(TetrisColorMode mode) { mTetris.SetColorMode(mode); }
    TetrisColorMode GetTetrisColorMode() const { return mTetris.GetColorMode(); }
    void SetTetrisClearFxLevel(TetrisClearFxLevel lvl) { mTetris.SetClearFxLevel(lvl); }
    TetrisClearFxLevel GetTetrisClearFxLevel() const { return mTetris.GetClearFxLevel(); }
    void TriggerTetrisOverdrive() { mTetris.TriggerOverdriveClear(); }

    void SetSnakeCount(int count) { mSnake.SetSnakeCount(count); }
    int GetSnakeCount() const { return mSnake.GetSnakeCount(); }
    void SetSnakeColorMode(TetrisColorMode mode) { mSnake.SetColorMode(mode); }
    TetrisColorMode GetSnakeColorMode() const { return mSnake.GetColorMode(); }
    void TriggerSnakeBurst() { mSnake.TriggerBurstAll(); }

    // Cyber Neon Aquarium Settings
    void SetAquariumDensity(AquariumDensity d) { mAquarium.SetDensity(d); }
    AquariumDensity GetAquariumDensity() const { return mAquarium.GetDensity(); }
    void SetAquariumTankSize(AquariumTankSize s) { mAquarium.SetTankSize(s); }
    AquariumTankSize GetAquariumTankSize() const { return mAquarium.GetTankSize(); }
    void SetAquariumKelpLevel(AquariumKelpLevel k) { mAquarium.SetKelpLevel(k); }
    AquariumKelpLevel GetAquariumKelpLevel() const { return mAquarium.GetKelpLevel(); }
    void SetAquariumSwimPace(AquariumSwimPace p) { mAquarium.SetSwimPace(p); }
    AquariumSwimPace GetAquariumSwimPace() const { return mAquarium.GetSwimPace(); }
    void SetAquariumPredatorCount(int count) { mAquarium.SetPredatorCount(count); }
    int GetAquariumPredatorCount() const { return mAquarium.GetPredatorCount(); }
    void ToggleAquariumPredation() { mAquarium.TogglePredation(); }
    bool IsAquariumPredationEnabled() const { return mAquarium.IsPredationEnabled(); }
    void SetAquariumColorMode(TetrisColorMode mode) { mAquarium.SetColorMode(mode); }
    TetrisColorMode GetAquariumColorMode() const { return mAquarium.GetColorMode(); }
    void SetAquariumNightMode(bool night) { mAquarium.SetNightMode(night); }
    bool IsAquariumNightMode() const { return mAquarium.IsNightMode(); }
    void ToggleAquariumNightMode() { mAquarium.ToggleNightMode(); }
    void TriggerAquariumFeed() { mAquarium.TriggerFeedFrenzy(); }

    // 3D Neon Fireworks Settings (Theme 15)
    void SetFireworksStyleMode(FireworksStyleMode m) { mFireworks.styleMode = m; }
    FireworksStyleMode GetFireworksStyleMode() const { return mFireworks.styleMode; }
    const char* GetFireworksStyleName() const;
    void SetFireworksDensity(FireworksDensity d) { mFireworks.density = d; }
    FireworksDensity GetFireworksDensity() const { return mFireworks.density; }
    int GetFireworksShellCount() const;
    void SetFireworksTempo(FireworksTempo t) { mFireworks.tempo = t; }
    FireworksTempo GetFireworksTempo() const { return mFireworks.tempo; }
    const char* GetFireworksTempoName() const;
    void SetFireworksColorMode(FireworksColorMode c) { mFireworks.colorMode = c; }
    FireworksColorMode GetFireworksColorMode() const { return mFireworks.colorMode; }
    const char* GetFireworksColorModeName() const;
    void SetFireworksSparkle(FireworksSparkle s) { mFireworks.sparkle = s; }
    FireworksSparkle GetFireworksSparkle() const { return mFireworks.sparkle; }
    void TriggerFireworksFinale();
    float GetFireworksFinalePulse() const { return mFireworks.finalePulse; }

    // Dream Kaleidoscope Settings (Theme 19)
    void SetKaleidoscopeStyle(KaleidoscopeStyle s);
    KaleidoscopeStyle GetKaleidoscopeStyle() const { return mKaleido.mode; }
    void SetKaleidoscopeFolds(int folds); // 0=Auto, or 6,8,10,12,16
    int GetKaleidoscopeFolds() const { return mKaleido.forcedFolds; }
    int GetKaleidoscopeActiveFolds() const { return (mKaleido.styleBlend > 0.5f) ? mKaleido.foldsB : mKaleido.foldsA; }
    void SetKaleidoscopePace(KaleidoscopePace p) { mKaleido.pace = p; }
    KaleidoscopePace GetKaleidoscopePace() const { return mKaleido.pace; }
    void SetKaleidoscopeColorMode(KaleidoscopeColorMode c) { mKaleido.colorMode = c; }
    KaleidoscopeColorMode GetKaleidoscopeColorMode() const { return mKaleido.colorMode; }
    void TriggerKaleidoscopeMorph();
    const char* GetKaleidoscopeStyleName() const;
    const char* GetKaleidoscopePaceName() const;
    const char* GetKaleidoscopeColorModeName() const;
    float GetKaleidoscopeBloomBurst() const { return mKaleido.bloomBurst; }

    // Blooming Garden Settings (Theme 20)
    void SetGardenAtmosphere(GardenAtmosphere a) { mGarden.SetAtmosphere(a); }
    GardenAtmosphere GetGardenAtmosphere() const { return mGarden.GetAtmosphere(); }
    void SetGardenDensity(GardenDensity d) { mGarden.SetDensity(d); }
    GardenDensity GetGardenDensity() const { return mGarden.GetDensity(); }
    void SetGardenWindLevel(GardenWindLevel w) { mGarden.SetWindLevel(w); }
    GardenWindLevel GetGardenWindLevel() const { return mGarden.GetWindLevel(); }
    void SetGardenColorMode(TetrisColorMode m) { mGarden.SetColorMode(m); }
    TetrisColorMode GetGardenColorMode() const { return mGarden.GetColorMode(); }
    void TriggerGardenGust() { mGarden.TriggerWindGustBloom(); }

    // Merry Max Christmas Night Settings (Theme 21)
    void SetChristmasAtmosphere(ChristmasAtmosphere a) { mChristmas.SetAtmosphere(a); }
    ChristmasAtmosphere GetChristmasAtmosphere() const { return mChristmas.GetAtmosphere(); }
    void SetChristmasSnowLevel(ChristmasSnowLevel s) { mChristmas.SetSnowLevel(s); }
    ChristmasSnowLevel GetChristmasSnowLevel() const { return mChristmas.GetSnowLevel(); }
    void SetChristmasDensity(ChristmasDensity d) { mChristmas.SetDensity(d); }
    ChristmasDensity GetChristmasDensity() const { return mChristmas.GetDensity(); }
    void SetChristmasLightMode(ChristmasLightMode m) { mChristmas.SetLightMode(m); }
    ChristmasLightMode GetChristmasLightMode() const { return mChristmas.GetLightMode(); }
    void SetChristmasWildlife(ChristmasWildlifeLevel w) { mChristmas.SetWildlifeLevel(w); }
    ChristmasWildlifeLevel GetChristmasWildlife() const { return mChristmas.GetWildlifeLevel(); }
    void TriggerChristmasSpectacle() { mChristmas.TriggerMagicSpectacle(); }
    void RandomizeChristmasVillage() { mChristmas.RandomizeVillageLayout(NextEntropySeed()); }

    // 3D Hyper Breakout Settings (Theme 22)
    void SetBreakoutBallCount(int count) { mBreakout.SetBaseBallCount(count); }
    int GetBreakoutBallCount() const { return mBreakout.GetBaseBallCount(); }
    void SetBreakoutPace(BreakoutPace pace) { mBreakout.SetPace(pace); }
    BreakoutPace GetBreakoutPace() const { return mBreakout.GetPace(); }
    void SetBreakoutDensity(BreakoutDensity d) { mBreakout.SetDensity(d); }
    BreakoutDensity GetBreakoutDensity() const { return mBreakout.GetDensity(); }
    void SetBreakoutEndlessDrop(bool enabled) { mBreakout.SetEndlessDrop(enabled); }
    bool IsBreakoutEndlessDrop() const { return mBreakout.IsEndlessDrop(); }
    void SetBreakoutShakeMode(BreakoutShakeMode m) { mBreakout.SetShakeMode(m); }
    BreakoutShakeMode GetBreakoutShakeMode() const { return mBreakout.GetShakeMode(); }
    void SetBreakoutFxLevel(BreakoutFxLevel lvl) { mBreakout.SetFxLevel(lvl); }
    BreakoutFxLevel GetBreakoutFxLevel() const { return mBreakout.GetFxLevel(); }
    void SetBreakoutBackdropStyle(BreakoutBackdropStyle s) { mBreakout.SetBackdropStyle(s); }
    BreakoutBackdropStyle GetBreakoutBackdropStyle() const { return mBreakout.GetBackdropStyle(); }
    void SetBreakoutTrailStyle(BreakoutTrailStyle s) { mBreakout.SetTrailStyle(s); }
    BreakoutTrailStyle GetBreakoutTrailStyle() const { return mBreakout.GetTrailStyle(); }
    void SetBreakoutPowerUpRate(BreakoutPowerUpRate r) { mBreakout.SetPowerUpRate(r); }
    BreakoutPowerUpRate GetBreakoutPowerUpRate() const { return mBreakout.GetPowerUpRate(); }
    void SetBreakoutLaserRate(BreakoutLaserRate r) { mBreakout.SetLaserRate(r); }
    BreakoutLaserRate GetBreakoutLaserRate() const { return mBreakout.GetLaserRate(); }
    void SetBreakoutColorMode(TetrisColorMode mode) { mBreakout.SetColorMode(mode); }
    TetrisColorMode GetBreakoutColorMode() const { return mBreakout.GetColorMode(); }
    void TriggerBreakoutFrenzy() { mBreakout.TriggerFrenzy(); }
    void NextBreakoutStage() { mBreakout.NextStage(NextEntropySeed()); }

    // Audio Reactive (WASAPI Loopback)
    void ToggleAudioReactive() { mAudio.SetEnabled(!mAudio.IsEnabled()); }
    bool IsAudioReactive() const { return mAudio.IsEnabled(); }
    bool IsLiveAudioDetected() const { return mAudio.IsLiveDetected(); }

    // Camera & Mouse Interaction
    void OnOrbitDrag(float dx, float dy);
    void OnZoom(float wheelDelta);
    void OnMouseGravity(bool active, bool repulse, float normX, float normY);

    // Auto Camera Director
    void SetCameraAutoMode(CameraAutoMode mode);
    CameraAutoMode GetCameraAutoMode() const { return mCamAutoMode; }
    void CycleCameraAutoMode();
    const char* GetCameraAutoModeName() const;
    void SetCameraAutoScope(CameraAutoScope scope) { mCamAutoScope = scope; }
    CameraAutoScope GetCameraAutoScope() const { return mCamAutoScope; }
    void SetCameraAutoSpeed(CameraAutoSpeed speed) { mCamAutoSpeed = speed; }
    CameraAutoSpeed GetCameraAutoSpeed() const { return mCamAutoSpeed; }
    void NextCameraShot();
    void ResetUserCameraOffset();
    bool IsCameraDirectorActiveForTheme(int themeIdx) const;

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
    void UpdateCameraDirector(float dt);
    void UpdateKaleidoscope(float dt);
    void UpdateFireworks(float dt);
    uint32_t NextEntropySeed();
    void FillKaleidoscopeBursts(math3d::Vec4 out[4]) const;
    void FillFireworksBursts(math3d::Vec4 out[4]) const;
    float GetQualityFactor() const;
    void ComputeRenderDimensions(int& outW, int& outH) const;

    GfxImpl* mGfx = nullptr;

    int mWidth = 1280;
    int mHeight = 720;
    int mRenderW = 960;
    int mRenderH = 540;

    TetrisScene mTetris;
    SnakeScene mSnake;
    AquariumScene mAquarium;
    GardenScene mGarden;
    ChristmasScene mChristmas;
    BreakoutScene mBreakout;
    KaleidoscopeState mKaleido;
    FireworksState mFireworks;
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

    HdrMode mHdrMode = HdrMode::Off;
    bool mHdrDisplaySupported = false;
    bool mHdrNativeActive = false;
    float mHdrMaxNits = 600.0f;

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
    CameraAutoMode mCamAutoMode = CameraAutoMode::Cinematic;
    CameraAutoScope mCamAutoScope = CameraAutoScope::AllThemes;
    CameraAutoSpeed mCamAutoSpeed = CameraAutoSpeed::Normal;
    float mCamDirectorTime = 0.0f;
    int mCamShotPrev = 0;
    int mCamShotCurr = 0;
    float mCamShotBlend = 1.0f;
    float mCamShotTimer = 0.0f;

    // Interactive 3D mouse gravity
    bool mMouseActive = false;
    bool mMouseRepulse = false;
    float mMouseNormX = 0.0f;
    float mMouseNormY = 0.0f;
    math3d::Vec4 mMouseWorld{0.0f, 0.0f, 0.0f, 0.0f};
};
