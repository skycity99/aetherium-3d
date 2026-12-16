#pragma once

#include "math3d.h"
#include <cstdint>
#include <vector>

enum class ChristmasAtmosphere : int {
    CozyStarry = 0,
    AuroraWinter = 1,
    MoonlitFrost = 2
};

enum class ChristmasSnowLevel : int {
    Gentle = 0,
    Cozy = 1,
    Blizzard = 2
};

enum class ChristmasDensity : int {
    Village = 0,
    Town = 1,
    Wonderland = 2
};

enum class ChristmasLightMode : int {
    MulticolorAuto = 0,
    WarmClassic = 1,
    FrostPalette = 2
};

enum class ChristmasWildlifeLevel : int {
    Calm = 0,
    Lively = 1,
    Wonderland = 2
};

// Strictly 80 bytes (5 x float4) matching std430 GLSL & HLSL StructuredBuffer
struct ChristmasEntity {
    float posScale[4]; // xyz = world pos, w = size scale
    float dirPhase[4]; // xyz = forward/streak dir, w = anim phase
    float colorA[4];   // rgb = primary color, w = eType (0..14)
    float colorB[4];   // rgb = secondary/glow color, w = energy/brightness
    float extra[4];    // x = roll/aspect/squash, y = subStyle/blink, z = alpha/flightBlend, w = seed
};

class ChristmasScene {
public:
    static constexpr int kMaxEntities = 12288;
    static constexpr int kMaxSceneBursts = 4;

    void Init(uint32_t seed = 1);
    void Update(float dt, float time,
                const math3d::Vec3& palA, const math3d::Vec3& palB,
                const math3d::Vec3& palC, const math3d::Vec3& palD,
                const math3d::Vec4& mouseWorld, float audioBass = 0.0f);

    void SetAtmosphere(ChristmasAtmosphere a) { mAtmosphere = a; }
    ChristmasAtmosphere GetAtmosphere() const { return mAtmosphere; }
    const char* GetAtmosphereName() const;

    void SetSnowLevel(ChristmasSnowLevel s);
    ChristmasSnowLevel GetSnowLevel() const { return mSnowLevel; }
    const char* GetSnowLevelName() const;

    void SetDensity(ChristmasDensity d);
    ChristmasDensity GetDensity() const { return mDensity; }
    const char* GetDensityName() const;

    void SetLightMode(ChristmasLightMode m) { mLightMode = m; }
    ChristmasLightMode GetLightMode() const { return mLightMode; }
    const char* GetLightModeName() const;

    void SetWildlifeLevel(ChristmasWildlifeLevel w);
    ChristmasWildlifeLevel GetWildlifeLevel() const { return mWildlifeLevel; }
    const char* GetWildlifeLevelName() const;

    void TriggerMagicSpectacle();
    void RandomizeVillageLayout(uint32_t seed);
    void Mutate(uint32_t seed);

    const std::vector<ChristmasEntity>& GetOpaqueEntities() const { return mOpaqueEntities; }
    const std::vector<ChristmasEntity>& GetAdditiveEntities() const { return mAdditiveEntities; }

    int GetTreeCount() const { return static_cast<int>(mTrees.size()); }
    int GetCabinCount() const { return static_cast<int>(mCabins.size()); }
    int GetAnimalCount() const;
    float GetBloomPulse() const { return mBloomPulse; }
    void GetSceneBursts(math3d::Vec4 out[kMaxSceneBursts]) const;

private:
    struct Tree {
        math3d::Vec3 pos;
        float height = 3.0f;
        float aspect = 1.0f;
        float phase = 0.0f;
        float swayX = 0.0f;
        float swayZ = 0.0f;
        int bulbCount = 18;
        int ornCount = 6;
        bool isHero = false;
        float seed = 0.0f;
    };

    struct Cabin {
        math3d::Vec3 pos;
        float yaw = 0.0f;
        float scale = 2.2f;
        float aspect = 1.0f;
        float windowFlicker = 1.0f;
        float smokeTimer = 0.0f;
        float seed = 0.0f;
    };

    struct Prop {
        math3d::Vec3 pos;
        float yaw = 0.0f;
        float scale = 0.6f;
        int subStyle = 0; // 0=gift, 1=snowman, 2=candy/ornament, 3=streetlamp
        math3d::Vec3 colA;
        math3d::Vec3 colB;
        float phase = 0.0f;
        float seed = 0.0f;
    };

    struct SmokePuff {
        math3d::Vec3 pos;
        math3d::Vec3 vel;
        float size = 0.35f;
        float age = 0.0f;
        float maxAge = 4.5f;
        float seed = 0.0f;
    };

    struct Bunny {
        math3d::Vec3 pos;
        math3d::Vec3 fwd{0.0f, 0.0f, 1.0f};
        math3d::Vec3 homePos;
        math3d::Vec3 targetPos;
        int familyId = 0;
        int parentIdx = -1; // -1 = adult parent, >=0 = baby following parent
        bool isBaby = false;
        float scale = 0.8f;
        float hopPhase = 0.0f;
        float hopHeight = 0.0f;
        float squash = 1.0f;
        float pauseTimer = 0.0f;
        float earWiggle = 0.0f;
        math3d::Vec3 furColor{0.96f, 0.96f, 0.98f};
        float seed = 0.0f;
    };

    struct Owl {
        math3d::Vec3 pos;
        math3d::Vec3 fwd{0.0f, 0.0f, 1.0f};
        int perchTreeIdx = 0;
        int targetTreeIdx = 0;
        bool flying = false;
        float flightProgress = 0.0f;
        float flightDuration = 3.0f;
        math3d::Vec3 flightStart;
        math3d::Vec3 flightEnd;
        float perchTimer = 2.0f;
        float blinkTimer = 1.5f;
        float blinkOpen = 1.0f; // 1.0=open, 0.0=closed
        bool sleepySquint = false;
        float headTilt = 0.0f;
        float wingPhase = 0.0f;
        float flightBlend = 0.0f;
        int style = 0; // 0=snowy, 1=tawny
        float scale = 0.55f;
        float seed = 0.0f;
    };

    struct GroundCritter {
        math3d::Vec3 pos;
        math3d::Vec3 fwd{1.0f, 0.0f, 0.0f};
        math3d::Vec3 homePos;
        math3d::Vec3 targetPos;
        int subStyle = 0; // 0=fox, 1=squirrel, 2=cabinPet
        float scale = 0.65f;
        float phase = 0.0f;
        float waitTimer = 0.0f;
        float tailWag = 0.0f;
        math3d::Vec3 colA{0.95f, 0.42f, 0.14f};
        math3d::Vec3 colB{0.96f, 0.95f, 0.96f};
        float seed = 0.0f;
    };

    struct Robin {
        math3d::Vec3 pos;
        math3d::Vec3 fwd{0.0f, 0.0f, 1.0f};
        int perchTreeIdx = 0;
        int targetTreeIdx = 0;
        math3d::Vec3 perchLocal{0.0f, 1.0f, 0.0f};
        math3d::Vec3 flightStart;
        math3d::Vec3 flightEnd;
        bool flying = false;
        float flightProgress = 0.0f;
        float waitTimer = 1.0f;
        float wingPhase = 0.0f;
        int style = 0; // 0=cardinal, 1=robin
        float scale = 0.34f;
        float seed = 0.0f;
    };

    struct WoodlandDeer {
        math3d::Vec3 pos;
        math3d::Vec3 fwd{1.0f, 0.0f, 0.0f};
        math3d::Vec3 targetPos;
        bool isFawn = false;
        float scale = 1.0f;
        float walkPhase = 0.0f;
        float pauseTimer = 1.0f;
        float lookSky = 0.0f;
        float seed = 0.0f;
    };

    struct Snowflake {
        math3d::Vec3 pos;
        math3d::Vec3 vel;
        float size = 0.22f;
        float phase = 0.0f;
        float spinRate = 1.8f;
        float alpha = 0.85f;
        int style = 0; // 0=crystal, 1=soft foreground bokeh orb
        float seed = 0.0f;
    };

    struct FestoonStrand {
        math3d::Vec3 a;
        math3d::Vec3 b;
        float sag = 0.8f;
        int bulbs = 10;
        float seed = 0.0f;
    };

    struct Meteor {
        math3d::Vec3 pos;
        math3d::Vec3 vel;
        float age = 0.0f;
        float maxAge = 1.2f;
        float scale = 1.0f;
        math3d::Vec3 color{0.85f, 0.95f, 1.15f};
        float seed = 0.0f;
    };

    struct Comet {
        math3d::Vec3 pos;
        math3d::Vec3 vel;
        float phase = 0.0f;
        float scale = 2.4f;
        math3d::Vec3 headColor{0.85f, 0.96f, 1.20f};
        math3d::Vec3 tailColor{0.35f, 0.72f, 1.15f};
        float seed = 0.0f;
    };

    struct MagicSpark {
        math3d::Vec3 pos;
        math3d::Vec3 vel;
        math3d::Vec3 color{1.0f, 0.86f, 0.32f};
        float age = 0.0f;
        float maxAge = 2.0f;
        float size = 0.32f;
    };

    void RebuildScene();
    void RollLayoutParameters();
    void RebuildSnowflakes();
    void RebuildWildlife();
    math3d::Vec3 GetTreePerchWorldPos(int treeIdx, float heightFrac, float angleRad) const;
    math3d::Vec2 EvalWind(float x, float z, float time) const;
    void SpawnMeteor(bool showerBurst);

    math3d::Rng mRng{0x1225C415u};
    ChristmasAtmosphere mAtmosphere = ChristmasAtmosphere::CozyStarry;
    ChristmasSnowLevel mSnowLevel = ChristmasSnowLevel::Cozy;
    ChristmasDensity mDensity = ChristmasDensity::Town;
    ChristmasLightMode mLightMode = ChristmasLightMode::MulticolorAuto;
    ChristmasWildlifeLevel mWildlifeLevel = ChristmasWildlifeLevel::Lively;

    int mLayoutStyle = 0; // 0=StarlightPlaza, 1=StorybookValley, 2=CabinHamlet, 3=TwinBoulevard
    float mLayoutSeed = 0.37f;

    std::vector<Tree> mTrees;
    std::vector<Cabin> mCabins;
    std::vector<Prop> mProps;
    std::vector<FestoonStrand> mFestoons;
    std::vector<SmokePuff> mSmokePuffs;
    std::vector<Bunny> mBunnies;
    std::vector<Owl> mOwls;
    std::vector<GroundCritter> mCritters;
    std::vector<Robin> mRobins;
    std::vector<WoodlandDeer> mDeer;
    std::vector<Snowflake> mSnowflakes;
    std::vector<Meteor> mMeteors;
    std::vector<Comet> mComets;
    std::vector<MagicSpark> mSparks;

    math3d::Vec3 mSantaPos{0.0f, 8.0f, -6.0f};
    math3d::Vec3 mSantaPrevPos{-1.0f, 8.0f, -6.0f};
    math3d::Vec3 mSantaFwd{1.0f, 0.0f, 0.0f};
    float mSantaRoll = 0.0f;
    float mSantaLowPassTimer = 0.0f;
    float mSantaMagicTimer = 0.0f;

    float mWindX = 0.65f;
    float mWindZ = 0.15f;
    float mMeteorShowerTimer = 8.0f;
    float mMeteorShowerActive = 0.0f;
    float mBloomPulse = 0.0f;
    float mMagicBurst = 0.0f;
    float mLightCycleTimer = 0.0f;

    std::vector<ChristmasEntity> mOpaqueEntities;
    std::vector<ChristmasEntity> mAdditiveEntities;
};
