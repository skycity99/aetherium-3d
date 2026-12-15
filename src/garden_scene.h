#pragma once

#include "math3d.h"
#include "tetris_scene.h"
#include <cstdint>
#include <vector>

enum class GardenAtmosphere : int {
    SpringDay = 0,
    NightContrast = 1,
    Twilight = 2
};

enum class GardenDensity : int {
    Calm = 0,
    Rich = 1,
    Lush = 2
};

enum class GardenWindLevel : int {
    Gentle = 0,
    Breezy = 1,
    Gusty = 2
};

// Strictly 80 bytes (5 x float4) matching std430 GLSL & HLSL StructuredBuffer
struct GardenEntity {
    float posScale[4]; // xyz = world pos, w = size scale
    float dirPhase[4]; // flowers: (swayX, bloomOpen, swayZ, phase); others: (fwdX, fwdY, fwdZ, phase)
    float colorA[4];   // rgb = primary color, w = eType (0..5 flowers, 6=butterfly, 7=bee, 8=petal, 9=leaf, 10=halo)
    float colorB[4];   // rgb = secondary/center color, w = energy/glow
    float extra[4];    // x = roll/lean, y = subStyle (butterfly wing 0..2 / leaf 0..1), z = alpha, w = seed
};

class GardenScene {
public:
    static constexpr int kMaxEntities = 4096;
    static constexpr int kMaxWindBursts = 4;

    void Init(uint32_t seed = 1);
    void Update(float dt, float time,
                const math3d::Vec3& palA, const math3d::Vec3& palB,
                const math3d::Vec3& palC, const math3d::Vec3& palD,
                const math3d::Vec4& mouseWorld);

    void SetAtmosphere(GardenAtmosphere a) { mAtmosphere = a; }
    GardenAtmosphere GetAtmosphere() const { return mAtmosphere; }
    const char* GetAtmosphereName() const;

    void SetDensity(GardenDensity d);
    GardenDensity GetDensity() const { return mDensity; }

    void SetWindLevel(GardenWindLevel w) { mWindLevel = w; }
    GardenWindLevel GetWindLevel() const { return mWindLevel; }
    const char* GetWindLevelName() const;

    void SetColorMode(TetrisColorMode mode) { mColorMode = mode; }
    TetrisColorMode GetColorMode() const { return mColorMode; }
    const char* GetColorModeName() const;

    void TriggerWindGustBloom();
    void RandomizeGardenLayout(uint32_t seed);
    void Mutate(uint32_t seed);

    const std::vector<GardenEntity>& GetOpaqueEntities() const { return mOpaqueEntities; }
    const std::vector<GardenEntity>& GetAdditiveEntities() const { return mAdditiveEntities; }

    int GetFlowerCount() const { return static_cast<int>(mFlowers.size()); }
    int GetButterflyCount() const { return static_cast<int>(mButterflies.size()); }
    int GetBeeCount() const { return static_cast<int>(mBees.size()); }
    float GetBloomPulse() const { return mBloomPulse; }
    void GetWindBursts(math3d::Vec4 out[kMaxWindBursts]) const;

private:
    struct Flower {
        math3d::Vec3 pos;
        float height = 2.4f;
        int species = 0; // 0..5: Rose, Sunflower, Tulip, CherryBlossom, Lavender, OrchidLotus
        float bloom = 0.8f;
        float targetBloom = 1.0f;
        float phase = 0.0f;
        float swayX = 0.0f;
        float swayZ = 0.0f;
        float wobble = 0.0f;
        int colorIdx = 0;
        float seed = 0.0f;
    };

    struct Butterfly {
        math3d::Vec3 pos;
        math3d::Vec3 vel;
        float size = 0.65f;
        float phase = 0.0f;
        float roll = 0.0f;
        int wingShape = 0; // 0=Swallowtail, 1=Morpho, 2=Monarch
        int colorIdx = 0;
        int flightTier = 0; // 0=foreground, 1=meadow, 2=highSky
        int perchFlower = -1;
        float perchTimer = 0.0f;
        float flash = 0.0f;
        float seed = 0.0f;
    };

    struct Bee {
        math3d::Vec3 pos;
        math3d::Vec3 vel;
        float size = 0.36f;
        float phase = 0.0f;
        float roll = 0.0f;
        int targetFlower = 0;
        float forageTimer = 0.0f;
        bool nearCamera = false;
        float seed = 0.0f;
    };

    struct FallingPetal {
        math3d::Vec3 pos;
        math3d::Vec3 vel;
        float size = 0.24f;
        float phase = 0.0f;
        float spinRate = 2.0f;
        int colorIdx = 0;
        float alpha = 0.95f;
        float seed = 0.0f;
    };

    struct DriftingLeaf {
        math3d::Vec3 pos;
        math3d::Vec3 vel;
        float size = 0.34f;
        float phase = 0.0f;
        float spinRate = 1.6f;
        int style = 0; // 0=Maple, 1=Willow
        int colorIdx = 0;
        float alpha = 0.95f;
        float seed = 0.0f;
    };

    struct PollenHalo {
        math3d::Vec3 pos;
        math3d::Vec3 color;
        float age = 0.0f;
        float maxAge = 0.7f;
    };

    struct FlowerCluster {
        float cx = 0.0f;
        float cz = 0.0f;
        float radiusX = 8.0f;
        float radiusZ = 8.0f;
        float sizeBias = 1.0f;
        int dominantSpecies = 0;
        int dominantColor = 0;
    };

    void ResetEcosystem();
    void RollLayoutParameters();
    int PickWeightedSpecies();
    void ApplyDensityCounts();
    Flower MakeFlower(int idx);
    Butterfly MakeButterfly(int idx);
    Bee MakeBee(int idx);
    FallingPetal MakePetal(bool fromSky);
    DriftingLeaf MakeLeaf(bool fromSky);
    math3d::Vec2 EvalWind(float x, float z, float time) const;

    math3d::Rng mRng{0xB100F10Au};
    GardenAtmosphere mAtmosphere = GardenAtmosphere::SpringDay;
    GardenDensity mDensity = GardenDensity::Rich;
    GardenWindLevel mWindLevel = GardenWindLevel::Breezy;
    TetrisColorMode mColorMode = TetrisColorMode::ClassicNeon;

    std::vector<Flower> mFlowers;
    std::vector<Butterfly> mButterflies;
    std::vector<Bee> mBees;
    std::vector<FallingPetal> mPetals;
    std::vector<DriftingLeaf> mLeaves;
    std::vector<PollenHalo> mPollenHalos;

    float mWindX = 1.0f;
    float mWindZ = 0.3f;
    float mGustStrength = 0.4f;
    float mGustBoost = 0.0f;
    float mBloomPulse = 0.0f;

    // Randomized garden layout parameters (rolled fresh per launch & per theme switch)
    int mLayoutStyle = 0; // 0=FullSea, 1=Clusters, 2=RibbonWaves, 3=ConcentricRings, 4=WildValley
    float mAreaHalfX = 32.0f;
    float mAreaMinZ = -25.0f;
    float mAreaMaxZ = 10.2f;
    float mAreaOffsetX = 0.0f;
    float mAreaOffsetZ = 0.0f;
    float mSizeMin = 0.80f;
    float mSizeMax = 1.55f;
    float mRibbonAngle = 0.0f;
    float mFlowerCountMul = 1.0f;
    float mButterflyCountMul = 1.0f;
    float mBeeCountMul = 1.0f;
    float mPetalCountMul = 1.0f;
    float mLeafCountMul = 1.0f;
    int mSpeciesWeights[6] = { 1, 1, 1, 1, 1, 1 };
    std::vector<FlowerCluster> mClusters;

    std::vector<GardenEntity> mOpaqueEntities;
    std::vector<GardenEntity> mAdditiveEntities;
};
