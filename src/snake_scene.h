#pragma once

#include "math3d.h"
#include "tetris_scene.h"
#include <cstdint>
#include <vector>

class SnakeScene {
public:
    static constexpr int kCols = 36;
    static constexpr int kRows = 20;
    static constexpr int kMaxSnakes = 8;
    static constexpr int kMaxOrbs = 6;
    static constexpr int kMaxCubes = 4096;

    void Init(uint32_t seed = 1);
    void Update(float dt, float time,
                const math3d::Vec3& palA, const math3d::Vec3& palB,
                const math3d::Vec3& palC, const math3d::Vec3& palD);

    void SetSnakeCount(int count);
    int GetSnakeCount() const { return mSnakeCount; }

    void SetColorMode(TetrisColorMode mode) { mColorMode = mode; }
    TetrisColorMode GetColorMode() const { return mColorMode; }
    const char* GetColorModeName() const;

    void Mutate(uint32_t seed);
    void TriggerBurstAll();

    const std::vector<TetrisCubeInstance>& GetOpaqueCubes() const { return mOpaqueCubes; }
    const std::vector<TetrisCubeInstance>& GetAdditiveCubes() const { return mAdditiveCubes; }

    int GetTotalScore() const { return mTotalScore; }
    float GetCameraShake() const { return mCameraShake; }
    float GetBloomPulse() const { return mBloomPulse; }
    void GetClearBursts(math3d::Vec4 out[TetrisScene::kMaxClearBursts]) const;

private:
    struct GridPt {
        int x = 0;
        int y = 0;
    };

    struct Snake {
        bool alive = false;
        std::vector<GridPt> body;
        std::vector<GridPt> prevBody;
        int dirX = 1;
        int dirY = 0;
        float stepTimer = 0.0f;
        float stepInterval = 0.085f;
        float respawnTimer = 0.0f;
        float hue = 0.0f;
        float flash = 0.0f;
        int pendingGrow = 0;
    };

    struct EnergyOrb {
        int x = 0;
        int y = 0;
        float hue = 0.0f;
        float phase = 0.0f;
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

    void ResetArena();
    void SpawnSnake(int idx);
    void SpawnOrb(int idx);
    bool IsOccupied(int gx, int gy, int ignoreSnakeIdx = -1) const;
    void StepSnake(int idx, const math3d::Vec3& col);
    void ExplodeSnake(int idx, const math3d::Vec3& col);
    void SpawnShards(float wx, float wy, const math3d::Vec3& col, int count, float spdMul);
    void PushBurst(float worldY, float intensity, float hue);

    math3d::Vec3 CellToWorld(float gx, float gy, float gz = 0.0f) const;
    math3d::Vec3 EvalSnakeColor(int idx, float segNorm, float time,
                                const math3d::Vec3& palA, const math3d::Vec3& palB,
                                const math3d::Vec3& palC, const math3d::Vec3& palD) const;

    void BuildInstances(float time,
                        const math3d::Vec3& palA, const math3d::Vec3& palB,
                        const math3d::Vec3& palC, const math3d::Vec3& palD);

    Snake mSnakes[kMaxSnakes]{};
    EnergyOrb mOrbs[kMaxOrbs]{};
    std::vector<ShatterShard> mShards;
    ClearBurstEvent mBursts[TetrisScene::kMaxClearBursts]{};
    int mNextBurstSlot = 0;

    math3d::Rng mRng;
    int mSnakeCount = 6;
    TetrisColorMode mColorMode = TetrisColorMode::HybridBlend;
    float mColorPhase = 0.0f;
    float mSpeedScale = 1.0f;
    int mTotalScore = 0;
    float mCameraShake = 0.0f;
    float mBloomPulse = 0.0f;

    std::vector<TetrisCubeInstance> mOpaqueCubes;
    std::vector<TetrisCubeInstance> mAdditiveCubes;
};
