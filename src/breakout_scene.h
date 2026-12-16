#pragma once

#include "math3d.h"
#include "tetris_scene.h"
#include <cstdint>
#include <vector>

enum class BreakoutPace : int {
    Normal = 0,
    Turbo = 1,
    Hyper = 2
};

enum class BreakoutDensity : int {
    Classic16x9 = 0,
    Dense24x12 = 1,
    Micro30x14 = 2
};

enum class BreakoutShakeMode : int {
    Off = 0,
    Subtle = 1,
    Arcade = 2
};

enum class BreakoutFxLevel : int {
    Clean = 0,
    Balanced = 1,
    Hyper = 2
};

enum class BreakoutBackdropStyle : int {
    OledCyanGrid = 0,
    PureBlack = 1,
    SynthSubtle = 2
};

enum class BreakoutTrailStyle : int {
    Short = 0,
    Medium = 1,
    Long = 2
};

enum class BreakoutPowerUpRate : int {
    Off = 0,
    Rare = 1,
    Normal = 2,
    Frequent = 3
};

enum class BreakoutLaserRate : int {
    Off = 0,
    VeryLow = 1,
    Low = 2,
    Medium = 3,
    High = 4
};

class BreakoutScene {
public:
    static constexpr int kMaxCols = 30;
    static constexpr int kMaxRows = 14;
    static constexpr int kMaxBricks = kMaxCols * kMaxRows;
    static constexpr int kMaxBalls = 16;
    static constexpr int kTrailLen = 14;
    static constexpr int kMaxCubes = TetrisScene::kMaxCubes;
    static constexpr int kMaxBursts = TetrisScene::kMaxClearBursts;

    static constexpr float kHalfW = 17.6f;
    static constexpr float kHalfH = 9.8f;
    static constexpr float kPaddleY = -8.25f;
    static constexpr float kRailY = -9.45f;

    void Init(uint32_t seed = 1);
    void Update(float dt, float time,
                const math3d::Vec3& palA, const math3d::Vec3& palB,
                const math3d::Vec3& palC, const math3d::Vec3& palD,
                const math3d::Vec4& mouseWorld, float audioBass);

    void SetBaseBallCount(int count);
    int GetBaseBallCount() const { return mBaseBallCount; }

    void SetPace(BreakoutPace pace) { mPace = pace; }
    BreakoutPace GetPace() const { return mPace; }
    const char* GetPaceName() const;

    void SetDensity(BreakoutDensity density);
    BreakoutDensity GetDensity() const { return mDensity; }
    const char* GetDensityName() const;

    void SetEndlessDrop(bool enabled) { mEndlessDrop = enabled; }
    bool IsEndlessDrop() const { return mEndlessDrop; }

    void SetShakeMode(BreakoutShakeMode mode) { mShakeMode = mode; if (mode == BreakoutShakeMode::Off) mCameraShake = 0.0f; }
    BreakoutShakeMode GetShakeMode() const { return mShakeMode; }

    void SetFxLevel(BreakoutFxLevel lvl) { mFxLevel = lvl; }
    BreakoutFxLevel GetFxLevel() const { return mFxLevel; }

    void SetBackdropStyle(BreakoutBackdropStyle s) { mBackdropStyle = s; }
    BreakoutBackdropStyle GetBackdropStyle() const { return mBackdropStyle; }

    void SetTrailStyle(BreakoutTrailStyle s) { mTrailStyle = s; }
    BreakoutTrailStyle GetTrailStyle() const { return mTrailStyle; }

    void SetPowerUpRate(BreakoutPowerUpRate rate);
    BreakoutPowerUpRate GetPowerUpRate() const { return mPowerUpRate; }

    void SetLaserRate(BreakoutLaserRate rate);
    BreakoutLaserRate GetLaserRate() const { return mLaserRate; }

    void SetColorMode(TetrisColorMode mode) { mColorMode = mode; }
    TetrisColorMode GetColorMode() const { return mColorMode; }
    const char* GetColorModeName() const;

    void Mutate(uint32_t seed);
    void TriggerFrenzy();
    void NextStage(uint32_t seed = 0);

    const std::vector<TetrisCubeInstance>& GetOpaqueCubes() const { return mOpaqueCubes; }
    const std::vector<TetrisCubeInstance>& GetAdditiveCubes() const { return mAdditiveCubes; }

    int GetActiveBallCount() const { return mActiveBallCount; }
    int GetRemainingBrickCount() const { return mRemainingBricks; }
    int GetStageNumber() const { return mStageNumber; }
    int GetScore() const { return mScore; }
    float GetCameraShake() const { return mCameraShake; }
    float GetBloomPulse() const { return mBloomPulse; }
    const char* GetActiveBuffSummary() const;
    void GetExplosionBursts(math3d::Vec4 out[kMaxBursts]) const;

private:
    enum class BrickKind : int {
        Normal = 0,
        Armor = 1,
        Bomb = 2,
        Split = 3
    };

    enum class PowerUpKind : int {
        Laser = 0,
        Lightning = 1,
        Fireball = 2,
        Multiball = 3,
        WidePaddle = 4,
        FrostNova = 5,
        Vortex = 6,
        Shield = 7
    };

    struct Brick {
        bool alive = false;
        BrickKind kind = BrickKind::Normal;
        int col = 0;
        int row = 0;
        int spanW = 1;
        int spanH = 1;
        int hp = 1;
        int maxHp = 1;
        int colorIdx = 0;
        math3d::Vec3 pos;
        math3d::Vec3 size;
        float targetY = 0.0f;
        float velY = 0.0f;
        float bounce = 0.0f;
        float flash = 0.0f;
        float shake = 0.0f;
        float spawnAnim = 0.0f;
    };

    struct Ball {
        bool alive = false;
        math3d::Vec3 pos;
        math3d::Vec3 vel;
        float radius = 0.34f;
        math3d::Vec3 color{0.08f, 0.88f, 1.45f};
        float flash = 0.0f;
        float fireballTimer = 0.0f;
        float huePhase = 0.0f;
        math3d::Vec3 trail[kTrailLen]{};
        int trailHead = 0;
        float trailTimer = 0.0f;
    };

    struct ShatterShard {
        math3d::Vec3 pos;
        math3d::Vec3 vel;
        math3d::Vec3 rot;
        math3d::Vec3 angVel;
        math3d::Vec3 color;
        float size = 0.22f;
        float life = 0.0f;
        float maxLife = 1.0f;
    };

    struct ShockRing {
        math3d::Vec3 pos;
        math3d::Vec3 color;
        float radius = 0.4f;
        float maxRadius = 4.2f;
        float life = 0.0f;
        float maxLife = 0.45f;
    };

    struct LightningBolt {
        math3d::Vec3 pts[4];
        math3d::Vec3 color{0.25f, 1.15f, 1.60f};
        float life = 0.0f;
        float maxLife = 0.24f;
    };

    struct PowerUp {
        bool active = false;
        bool fromFrenzy = false;
        PowerUpKind kind = PowerUpKind::Laser;
        math3d::Vec3 pos;
        float vy = -5.4f;
        float spin = 0.0f;
    };

    struct LaserShot {
        bool active = false;
        math3d::Vec3 pos;
        float vy = 36.0f;
        math3d::Vec3 color;
    };

    struct ExplosionBurst {
        float x = 0.0f;
        float y = 0.0f;
        float age = 10.0f;
        float intensity = 0.0f;
    };

    void ComputeGridMetrics(int& outCols, int& outRows, float& outStepX, float& outStepY,
                            float& outBrickW, float& outBrickH, float& outBrickZ, float& outStartX) const;
    float SlotCenterX(int col, int spanW) const;
    float SlotCenterY(int row, int spanH) const;
    void RebuildOccupancy();
    bool CanPlaceAt(int col, int row, int spanW, int spanH) const;
    int PlaceBrick(int col, int row, int spanW, int spanH, BrickKind kind, int hp, int colorIdx,
                   float posY, float targetY, float velY);
    void ApplyGravityAndRefill(float dt);
    void AddShake(float amount);
    void LoadStage(int formationIdx);
    void SpawnBall(const math3d::Vec3& pos, const math3d::Vec3& vel, int colorIdx, float fireballSec = 0.0f);
    void SpawnPowerUp(const math3d::Vec3& pos, bool forceRandom = true, PowerUpKind forcedKind = PowerUpKind::Laser, bool fromFrenzy = false);
    bool HasActiveTimedBuff() const;
    float GetLaserProbability() const;
    void ActivatePowerUp(PowerUpKind kind, float time,
                         const math3d::Vec3& palA, const math3d::Vec3& palB,
                         const math3d::Vec3& palC, const math3d::Vec3& palD);
    void TriggerLightningChain(int sourceBrickIdx, const math3d::Vec3& origin, float time,
                               const math3d::Vec3& palA, const math3d::Vec3& palB,
                               const math3d::Vec3& palC, const math3d::Vec3& palD);
    void HitBrick(int brickIdx, float impactSpeed, float time,
                  const math3d::Vec3& palA, const math3d::Vec3& palB,
                  const math3d::Vec3& palC, const math3d::Vec3& palD,
                  bool chainBomb = false, bool allowLightning = true, bool allowPowerUp = true);
    void DetonateBombArea(int sourceIdx, const math3d::Vec3& center, float time,
                          const math3d::Vec3& palA, const math3d::Vec3& palB,
                          const math3d::Vec3& palC, const math3d::Vec3& palD);
    void SpawnShards(const math3d::Vec3& center, const math3d::Vec3& col, int count, float speedMul);
    void SpawnShockRing(const math3d::Vec3& center, const math3d::Vec3& col, float maxR, float dur);
    void PushBurst(float x, float y, float intensity);
    float TargetBallSpeed() const;
    float PredictBallLandingX(const Ball& b) const;

    math3d::Vec3 EvalColor(int colorIdx, float phaseShift, float time,
                           const math3d::Vec3& palA, const math3d::Vec3& palB,
                           const math3d::Vec3& palC, const math3d::Vec3& palD) const;

    void BuildInstances(float time, float audioBass,
                        const math3d::Vec3& palA, const math3d::Vec3& palB,
                        const math3d::Vec3& palC, const math3d::Vec3& palD);

    std::vector<Brick> mBricks;
    int mOcc[kMaxBricks]{};
    float mColRefillCooldown[kMaxCols]{};
    Ball mBalls[kMaxBalls]{};
    std::vector<ShatterShard> mShards;
    std::vector<ShockRing> mRings;
    std::vector<LightningBolt> mBolts;
    std::vector<PowerUp> mPowerUps;
    std::vector<LaserShot> mLasers;
    ExplosionBurst mBursts[kMaxBursts]{};
    int mNextBurstSlot = 0;

    int mCols = 24;
    int mRows = 12;
    float mStepX = 1.4f;
    float mStepY = 0.8f;
    float mBrickW = 1.25f;
    float mBrickH = 0.65f;
    float mBrickZ = 0.84f;
    float mStartX = -16.3f;
    float mBallRadius = 0.34f;

    float mPaddleX = 0.0f;
    float mPaddleVelX = 0.0f;
    float mPaddleTargetX = 0.0f;
    int mTrackedBallIdx = -1;
    float mPaddleWidth = 6.4f;
    float mPaddleFlash = 0.0f;
    float mRailFlash = 0.0f;

    // Power-up skill timers (only active when corresponding treasure is caught!)
    float mLaserModeTimer = 0.0f;
    float mLaserFireAccum = 0.0f;
    float mLightningTimer = 0.0f;
    float mWidePaddleTimer = 0.0f;
    float mShieldTimer = 0.0f;
    float mVortexTimer = 0.0f;
    float mVortexPulseAccum = 0.0f;
    math3d::Vec3 mVortexPos{0.0f, 3.8f, 0.2f};
    bool mFrostWaveActive = false;
    float mFrostWaveY = -10.0f;
    float mStageTransitionTimer = 0.0f;
    float mPowerUpDropCooldown = 0.0f;
    float mPowerUpCatchCooldown = 0.0f;
    float mLaserCooldown = 0.0f;
    int mLastPowerUpKind = -1;

    math3d::Rng mRng;
    int mBaseBallCount = 5;
    int mActiveBallCount = 5;
    int mRemainingBricks = 0;
    int mBricksBroken = 0;
    int mDropWaveCounter = 0;
    int mStageNumber = 1;
    int mFormationIdx = 0;
    int mScore = 0;
    BreakoutPace mPace = BreakoutPace::Turbo;
    BreakoutDensity mDensity = BreakoutDensity::Dense24x12;
    BreakoutShakeMode mShakeMode = BreakoutShakeMode::Subtle;
    BreakoutFxLevel mFxLevel = BreakoutFxLevel::Balanced;
    BreakoutBackdropStyle mBackdropStyle = BreakoutBackdropStyle::OledCyanGrid;
    BreakoutTrailStyle mTrailStyle = BreakoutTrailStyle::Medium;
    BreakoutPowerUpRate mPowerUpRate = BreakoutPowerUpRate::Normal;
    BreakoutLaserRate mLaserRate = BreakoutLaserRate::Low;
    bool mEndlessDrop = true;
    TetrisColorMode mColorMode = TetrisColorMode::ClassicNeon;
    float mColorPhase = 0.0f;
    float mCameraShake = 0.0f;
    float mBloomPulse = 0.0f;
    mutable char mBuffSummary[96]{};

    std::vector<TetrisCubeInstance> mOpaqueCubes;
    std::vector<TetrisCubeInstance> mAdditiveCubes;
};
