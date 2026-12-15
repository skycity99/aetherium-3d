#pragma once

#include "math3d.h"
#include <cstdint>
#include <vector>

enum class TetrisColorMode {
    ClassicNeon = 0,
    PaletteSync = 1,
    HybridBlend = 2
};

enum class TetrisClearFxLevel : int {
    Classic = 0,   // Original clean & crisp clear FX (Default)
    Enhanced = 1,  // Moderate shake & brighter bursts
    Strong = 2,    // Strong impact shake & multi-layer lasers
    Overdrive = 3  // Maximum quake, 1500 shards & full plasma pillars
};

// Strictly vec4-aligned (64 bytes) matching std430 GLSL SSBO layout
struct TetrisCubeInstance {
    float posAlpha[4];   // xyz = world center, w = alpha
    float scaleType[4];  // xyz = half-extents*2 (full size), w = style (0=solid,1=ghost,2=laser/frame,3=shard)
    float rotGlow[4];    // xyz = Euler angles (rad), w = HDR glow multiplier
    float colorFlash[4]; // rgb = neon color, w = white-hot flash [0..1]
};

struct ClearBurstEvent {
    float worldY = 0.0f;
    float age = 10.0f;
    float intensity = 0.0f;
    float hue = 0.0f;
};

class TetrisScene {
public:
    static constexpr int kCols = 34;
    static constexpr int kRows = 19;
    static constexpr int kMaxActivePieces = 8;
    static constexpr int kMaxClearBursts = 4;
    static constexpr int kMaxCubes = 4096;

    void Init(uint32_t seed = 1);
    void Update(float dt, float time,
                const math3d::Vec3& palA, const math3d::Vec3& palB,
                const math3d::Vec3& palC, const math3d::Vec3& palD);

    void SetConcurrentPieces(int count);
    int GetConcurrentPieces() const { return mConcurrentPieces; }

    void SetColorMode(TetrisColorMode mode) { mColorMode = mode; }
    TetrisColorMode GetColorMode() const { return mColorMode; }
    const char* GetColorModeName() const;

    void SetClearFxLevel(TetrisClearFxLevel lvl) { mClearFxLevel = lvl; }
    TetrisClearFxLevel GetClearFxLevel() const { return mClearFxLevel; }
    const char* GetClearFxLevelName() const;

    void Mutate(uint32_t seed);
    void TriggerOverdriveClear();

    const std::vector<TetrisCubeInstance>& GetOpaqueCubes() const { return mOpaqueCubes; }
    const std::vector<TetrisCubeInstance>& GetAdditiveCubes() const { return mAdditiveCubes; }

    int GetLinesCleared() const { return mLinesCleared; }
    int GetCombo() const { return mCombo; }
    int GetActivePieceCount() const;
    float GetCameraShake() const { return mCameraShake; }
    float GetBloomPulse() const { return mBloomPulse; }
    void GetClearBursts(math3d::Vec4 out[kMaxClearBursts]) const;

private:
    struct Cell {
        bool occupied = false;
        int type = 0;
        float hue = 0.0f;
        float flash = 0.0f;
        float visualOffsetY = 0.0f;
    };

    struct ActivePiece {
        bool active = false;
        int type = 0;
        int targetRot = 0;
        int targetX = 0;
        int plannedLandY = 0;
        float x = 0.0f;
        float y = 0.0f;
        float rotAngle = 0.0f;
        float fallSpeed = 8.0f;
        float hue = 0.0f;
        bool settling = false;
    };

    struct ShatterShard {
        math3d::Vec3 pos;
        math3d::Vec3 vel;
        math3d::Vec3 rot;
        math3d::Vec3 angVel;
        math3d::Vec3 color;
        float size = 0.25f;
        float life = 0.0f;
        float maxLife = 1.0f;
    };

    struct LaserRing {
        float worldY = 0.0f;
        float age = 0.0f;
        float maxAge = 0.5f;
        math3d::Vec3 color{1.0f, 1.0f, 1.0f};
    };

    void ResetBoard();
    int NextBagPiece();
    bool Collides(const Cell board[kRows][kCols], int type, int rot, int gx, int gy) const;
    int FindDropY(const Cell board[kRows][kCols], int type, int rot, int gx, int startY) const;
    bool SpawnCoordinatedPiece();
    void LockPiece(ActivePiece& p);
    void CheckCompletedRows();
    void FinalizeClearedRows();
    void SpawnShatterBlock(float wx, float wy, const math3d::Vec3& col, float speedMul);
    void PushClearBurst(float worldY, float intensity, float hue);

    math3d::Vec3 EvalPieceColor(int type, float hueSeed, float time,
                                const math3d::Vec3& palA, const math3d::Vec3& palB,
                                const math3d::Vec3& palC, const math3d::Vec3& palD) const;

    void BuildInstances(float time,
                        const math3d::Vec3& palA, const math3d::Vec3& palB,
                        const math3d::Vec3& palC, const math3d::Vec3& palD);

    math3d::Vec3 CellToWorld(float gx, float gy, float gz = 0.0f) const;

    Cell mBoard[kRows][kCols]{};
    float mClearingRowTimer[kRows]{};
    bool mRowClearing[kRows]{};

    ActivePiece mPieces[kMaxActivePieces]{};
    std::vector<ShatterShard> mShards;
    std::vector<LaserRing> mLaserRings;
    ClearBurstEvent mBursts[kMaxClearBursts]{};
    int mNextBurstSlot = 0;

    int mBag[7]{};
    int mBagIdx = 7;
    math3d::Rng mRng;

    int mConcurrentPieces = 6; // Default 6 (user-configurable 3..8)
    TetrisColorMode mColorMode = TetrisColorMode::HybridBlend;
    TetrisClearFxLevel mClearFxLevel = TetrisClearFxLevel::Classic;
    float mSpawnCooldown = 0.0f;
    float mSpeedScale = 1.0f;
    float mColorPhase = 0.0f;

    int mLinesCleared = 0;
    int mCombo = 0;
    float mComboResetTimer = 0.0f;
    float mCameraShake = 0.0f;
    float mBloomPulse = 0.0f;

    std::vector<TetrisCubeInstance> mOpaqueCubes;
    std::vector<TetrisCubeInstance> mAdditiveCubes;
};
