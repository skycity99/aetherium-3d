#pragma once

#include "math3d.h"
#include "tetris_scene.h" // Reuse TetrisColorMode & ClearBurstEvent types
#include <cstdint>
#include <vector>

enum class AquariumDensity : int {
    Calm = 0,
    Rich = 1,
    Packed = 2,
    MegaSwarm = 3
};

enum class AquariumTankSize : int {
    Standard = 0,
    GrandReef = 1,
    OceanPanorama = 2
};

enum class AquariumKelpLevel : int {
    Light = 0,
    Lush = 1,
    Forest = 2,
    Jungle = 3
};

enum class AquariumSwimPace : int {
    Calm = 0,
    Natural = 1,
    Lively = 2
};

// Strictly 80 bytes (5 x float4) matching std430 GLSL & HLSL StructuredBuffer
struct AquariumEntity {
    float posScale[4]; // xyz = world pos, w = size scale
    float dirPhase[4]; // xyz = normalized heading, w = swim/pulse phase (rad)
    float colorA[4];   // rgb = primary neon body color, w = type (0=small,1=tropical,2=shark,3=manta,4=jelly,5=kelp,6=fx)
    float colorB[4];   // rgb = secondary fin/accent color, w = energy/flash [0..2.5]
    float extra[4];    // x = roll/bank, y = subStyle (type 6: 0=bubble,1=food,2=biteRing), z = alpha, w = speciesSeed
};

class AquariumScene {
public:
    static constexpr int kMaxEntities = 4096;
    static constexpr int kMaxBiteBursts = 4;

    void Init(uint32_t seed = 1);
    void Update(float dt, float time,
                const math3d::Vec3& palA, const math3d::Vec3& palB,
                const math3d::Vec3& palC, const math3d::Vec3& palD,
                const math3d::Vec4& mouseWorld);

    void SetDensity(AquariumDensity d);
    AquariumDensity GetDensity() const { return mDensity; }

    void SetTankSize(AquariumTankSize s);
    AquariumTankSize GetTankSize() const { return mTankSize; }
    float GetTankScale() const;
    const char* GetTankSizeName() const;

    void SetKelpLevel(AquariumKelpLevel k);
    AquariumKelpLevel GetKelpLevel() const { return mKelpLevel; }
    int GetKelpCount() const { return static_cast<int>(mKelp.size()); }

    void SetSwimPace(AquariumSwimPace p) { mSwimPace = p; }
    AquariumSwimPace GetSwimPace() const { return mSwimPace; }

    void SetPredatorCount(int count);
    int GetPredatorCount() const { return mPredatorCount; }

    void TogglePredation() { mPredationEnabled = !mPredationEnabled; }
    void SetPredationEnabled(bool enabled) { mPredationEnabled = enabled; }
    bool IsPredationEnabled() const { return mPredationEnabled; }

    void SetColorMode(TetrisColorMode mode) { mColorMode = mode; }
    TetrisColorMode GetColorMode() const { return mColorMode; }
    const char* GetColorModeName() const;

    void SetNightMode(bool night) { mNightMode = night; }
    bool IsNightMode() const { return mNightMode; }
    void ToggleNightMode() { mNightMode = !mNightMode; }

    void TriggerFeedFrenzy();
    void Mutate(uint32_t seed);

    const std::vector<AquariumEntity>& GetOpaqueEntities() const { return mOpaqueEntities; }
    const std::vector<AquariumEntity>& GetAdditiveEntities() const { return mAdditiveEntities; }

    int GetFishCount() const;
    int GetJellyCount() const { return static_cast<int>(mJellies.size()); }
    int GetAnglerCount() const { return static_cast<int>(mAnglers.size()); }
    int GetStarfishCount() const { return static_cast<int>(mStarfish.size()); }
    int GetOctopusCount() const { return static_cast<int>(mOctopuses.size()); }
    int GetEatenCount() const { return mEatenCount; }
    float GetBloomPulse() const { return mBloomPulse; }
    void GetBiteBursts(math3d::Vec4 out[kMaxBiteBursts]) const;

private:
    struct Swimmer {
        math3d::Vec3 pos;
        math3d::Vec3 vel;
        float size = 0.5f;
        float phase = 0.0f;
        float roll = 0.0f;
        float flash = 0.0f;
        float seed = 0.0f;
        int type = 0;      // 0=small, 1=tropical, 2=shark, 3=manta
        int schoolId = 0;
        int targetIdx = -1;
        bool alive = true;
        float respawnTimer = 0.0f;
    };

    struct Jellyfish {
        math3d::Vec3 pos;
        math3d::Vec3 vel;
        float scale = 1.0f;
        float phase = 0.0f;
        float speed = 2.0f;
        float seed = 0.0f;
    };

    struct KelpPlant {
        math3d::Vec3 pos;
        float height = 2.8f;
        float phase = 0.0f;
        float seed = 0.0f;
    };

    struct Bubble {
        math3d::Vec3 pos;
        float radius = 0.14f;
        float riseSpeed = 2.2f;
        float phase = 0.0f;
        float seed = 0.0f;
    };

    struct FoodOrb {
        math3d::Vec3 pos;
        float vy = -0.8f;
        float life = 10.0f;
        float seed = 0.0f;
    };

    struct BiteRing {
        math3d::Vec3 pos;
        math3d::Vec3 color;
        float age = 0.0f;
        float maxAge = 0.55f;
    };

    struct BiteBurst {
        math3d::Vec3 pos{0.0f, 0.0f, 0.0f};
        float age = 10.0f;
    };

    struct Anglerfish {
        math3d::Vec3 pos;
        math3d::Vec3 vel;
        float size = 1.15f;
        float phase = 0.0f;
        float roll = 0.0f;
        float flash = 0.0f;
        float seed = 0.0f;
        int targetIdx = -1;
    };

    struct Starfish {
        math3d::Vec3 pos;
        math3d::Vec3 normal{0.0f, 1.0f, 0.0f};
        float size = 0.65f;
        float phase = 0.0f;
        float seed = 0.0f;
    };

    struct Octopus {
        math3d::Vec3 pos;
        math3d::Vec3 vel;
        float size = 1.05f;
        float phase = 0.0f;
        float jetCooldown = 0.0f;
        float flash = 0.0f;
        float seed = 0.0f;
    };

    void UpdateTankBounds();
    void ResetEcosystem();
    void ApplyDensityCounts();
    void ApplyKelpCount();
    void ApplyPredatorCount();
    Swimmer MakeSwimmer(int type, int idx);
    KelpPlant MakeKelp();
    Starfish MakeStarfish();
    void EmitBurst(const math3d::Vec3& pos);
    void PickColors(int type, float seed, float time,
                    const math3d::Vec3& palA, const math3d::Vec3& palB,
                    const math3d::Vec3& palC, const math3d::Vec3& palD,
                    math3d::Vec3& outA, math3d::Vec3& outB) const;

    math3d::Rng mRng{0xF154A0A0u};
    AquariumDensity mDensity = AquariumDensity::Packed;
    AquariumTankSize mTankSize = AquariumTankSize::GrandReef;
    AquariumKelpLevel mKelpLevel = AquariumKelpLevel::Forest;
    AquariumSwimPace mSwimPace = AquariumSwimPace::Natural;
    int mPredatorCount = 7;
    bool mPredationEnabled = true;
    bool mNightMode = true;
    TetrisColorMode mColorMode = TetrisColorMode::ClassicNeon;

    float mHalfX = 33.0f;
    float mMinY  = -7.6f;
    float mMaxY  = 11.2f;
    float mMinZ  = -20.0f;
    float mMaxZ  = 14.5f;

    std::vector<Swimmer> mSmallFish;
    std::vector<Swimmer> mTropicalFish;
    std::vector<Swimmer> mPredators;
    std::vector<Jellyfish> mJellies;
    std::vector<KelpPlant> mKelp;
    std::vector<Bubble> mBubbles;
    std::vector<FoodOrb> mFoodOrbs;
    std::vector<BiteRing> mBiteRings;
    std::vector<Anglerfish> mAnglers;
    std::vector<Starfish> mStarfish;
    std::vector<Octopus> mOctopuses;

    BiteBurst mBursts[kMaxBiteBursts]{};
    int mBurstCursor = 0;
    int mEatenCount = 0;
    float mBloomPulse = 0.0f;

    std::vector<AquariumEntity> mOpaqueEntities;
    std::vector<AquariumEntity> mAdditiveEntities;
};
