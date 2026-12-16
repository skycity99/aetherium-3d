#include "breakout_scene.h"
#include <algorithm>
#include <cmath>
#include <cstdio>

namespace {

// Balanced alternating crystal-jewel palette so neighboring bricks sparkle crisply
static const math3d::Vec3 kBreakoutClassicColors[8] = {
    {0.08f, 0.92f, 1.16f}, // 0: Crystal Cyan
    {1.16f, 0.26f, 0.36f}, // 1: Ruby Crystal
    {0.16f, 1.08f, 0.50f}, // 2: Emerald Crystal
    {1.16f, 0.86f, 0.12f}, // 3: Amber Gold
    {0.26f, 0.58f, 1.18f}, // 4: Sapphire Blue
    {1.16f, 0.52f, 0.14f}, // 5: Topaz Orange
    {0.14f, 1.06f, 0.92f}, // 6: Aquamarine
    {0.74f, 1.10f, 0.18f}  // 7: Peridot Lime
};

static const math3d::Vec3 kLightningBlue{0.08f, 0.88f, 1.48f};

void PushCubeSafe(std::vector<TetrisCubeInstance>& dst, const TetrisCubeInstance& inst) {
    if (static_cast<int>(dst.size()) < BreakoutScene::kMaxCubes) {
        dst.push_back(inst);
    }
}

float HashUnit(uint32_t x) {
    x ^= x >> 16;
    x *= 0x7feb352du;
    x ^= x >> 15;
    x *= 0x846ca68bu;
    x ^= x >> 16;
    return static_cast<float>(x & 0x00FFFFFFu) / 16777215.0f;
}

TetrisCubeInstance MakeCube(const math3d::Vec3& pos, const math3d::Vec3& scale,
                            const math3d::Vec3& rot, const math3d::Vec3& col,
                            float alpha, float style, float glow, float flash) {
    TetrisCubeInstance c{};
    c.posAlpha[0] = pos.x; c.posAlpha[1] = pos.y; c.posAlpha[2] = pos.z; c.posAlpha[3] = alpha;
    c.scaleType[0] = scale.x; c.scaleType[1] = scale.y; c.scaleType[2] = scale.z; c.scaleType[3] = style;
    c.rotGlow[0] = rot.x; c.rotGlow[1] = rot.y; c.rotGlow[2] = rot.z; c.rotGlow[3] = glow;
    c.colorFlash[0] = col.x; c.colorFlash[1] = col.y; c.colorFlash[2] = col.z; c.colorFlash[3] = flash;
    return c;
}

void PushBoltSeg(std::vector<TetrisCubeInstance>& dst, const math3d::Vec3& a, const math3d::Vec3& b,
                 float thickness, const math3d::Vec3& col, float alpha, float glow, float flash) {
    math3d::Vec3 diff = b - a;
    float len = math3d::length(diff);
    if (len < 0.015f || len > 3.2f) return;
    math3d::Vec3 mid = (a + b) * 0.5f;
    float angZ = std::atan2(diff.y, diff.x);
    PushCubeSafe(dst, MakeCube(
        mid, {len + thickness * 0.45f, thickness, thickness},
        {0.0f, 0.0f, angZ}, col, alpha, 2.0f, glow, flash));
}

math3d::Vec3 PowerUpColor(int kind) {
    switch (kind) {
        case 0: return {0.08f, 1.35f, 0.92f}; // Laser (Emerald-Cyan, 3s)
        case 1: return {0.22f, 1.05f, 1.55f}; // Lightning Chain (Lightning Blue-White, 5s)
        case 2: return {1.45f, 0.36f, 0.12f}; // Fireball (Crimson-Gold, 5s)
        case 3: return {0.55f, 1.32f, 1.55f}; // Multiball Split (Ice Cyan-Silver, instant)
        case 4: return {0.16f, 1.38f, 0.52f}; // Wide Paddle (Neon Emerald, 8s)
        case 5: return {0.42f, 1.40f, 1.58f}; // Frost Nova (Crystal Ice, instant)
        case 6: return {0.10f, 1.25f, 1.25f}; // Gravity Vortex (Turquoise-Gold, 5s)
        default: return {1.42f, 1.12f, 0.16f}; // Plasma Shield (Laser Gold, 8s)
    }
}

} // namespace

void BreakoutScene::ComputeGridMetrics(int& outCols, int& outRows, float& outStepX, float& outStepY,
                                       float& outBrickW, float& outBrickH, float& outBrickZ, float& outStartX) const {
    if (mDensity == BreakoutDensity::Classic16x9) {
        outCols = 16; outRows = 9;
    } else if (mDensity == BreakoutDensity::Micro30x14) {
        outCols = 30; outRows = 14;
    } else {
        outCols = 24; outRows = 12;
    }

    const float usableW = (kHalfW - 0.55f) * 2.0f;
    outStepX = usableW / static_cast<float>(outCols);
    outBrickW = outStepX * 0.88f;

    const float usableH = 9.8f;
    outStepY = usableH / static_cast<float>(outRows);
    outBrickH = outStepY * 0.80f;
    outBrickZ = math3d::clamp(outBrickH * 1.32f, 0.52f, 0.92f);
    outStartX = -(usableW * 0.5f) + outStepX * 0.5f;
}

float BreakoutScene::SlotCenterX(int col, int spanW) const {
    return mStartX + (static_cast<float>(col) + 0.5f * static_cast<float>(spanW - 1)) * mStepX;
}

float BreakoutScene::SlotCenterY(int row, int spanH) const {
    return 8.70f - (static_cast<float>(row) + 0.5f * static_cast<float>(spanH - 1)) * mStepY;
}

void BreakoutScene::RebuildOccupancy() {
    for (int i = 0; i < kMaxBricks; ++i) mOcc[i] = -1;
    mRemainingBricks = 0;
    for (int bi = 0; bi < static_cast<int>(mBricks.size()); ++bi) {
        const Brick& b = mBricks[bi];
        if (!b.alive) continue;
        ++mRemainingBricks;
        for (int dr = 0; dr < b.spanH; ++dr) {
            for (int dc = 0; dc < b.spanW; ++dc) {
                int r = b.row + dr;
                int c = b.col + dc;
                if (r >= 0 && r < mRows && c >= 0 && c < mCols) {
                    mOcc[r * mCols + c] = bi;
                }
            }
        }
    }
}

bool BreakoutScene::CanPlaceAt(int col, int row, int spanW, int spanH) const {
    if (col < 0 || row < 0 || col + spanW > mCols || row + spanH > mRows) return false;
    for (int dr = 0; dr < spanH; ++dr) {
        for (int dc = 0; dc < spanW; ++dc) {
            if (mOcc[(row + dr) * mCols + (col + dc)] != -1) return false;
        }
    }
    return true;
}

int BreakoutScene::PlaceBrick(int col, int row, int spanW, int spanH, BrickKind kind, int hp, int colorIdx,
                              float posY, float targetY, float velY) {
    Brick b{};
    b.alive = true;
    b.kind = kind;
    b.col = col;
    b.row = row;
    b.spanW = spanW;
    b.spanH = spanH;
    b.hp = hp;
    b.maxHp = hp;
    b.colorIdx = colorIdx & 7;
    b.pos = {SlotCenterX(col, spanW), posY, (spanW == 2 && spanH == 2) ? 0.14f : 0.0f};
    float gapX = std::max(0.16f, mStepX * 0.18f);
    float gapY = std::max(0.14f, mStepY * 0.22f);
    float w = std::max(0.25f, static_cast<float>(spanW) * mStepX - gapX);
    float h = std::max(0.20f, static_cast<float>(spanH) * mStepY - gapY);
    float z = mBrickZ * ((spanW == 2 && spanH == 2) ? 1.48f : ((spanW >= 3 || kind == BrickKind::Armor) ? 1.18f : 1.0f));
    b.size = {w, h, z};
    b.targetY = targetY;
    b.velY = velY;

    int idx = static_cast<int>(mBricks.size());
    mBricks.push_back(b);
    for (int dr = 0; dr < spanH; ++dr) {
        for (int dc = 0; dc < spanW; ++dc) {
            int r = row + dr;
            int c = col + dc;
            if (r >= 0 && r < mRows && c >= 0 && c < mCols) {
                mOcc[r * mCols + c] = idx;
            }
        }
    }
    ++mRemainingBricks;
    return idx;
}

void BreakoutScene::AddShake(float amount) {
    if (mShakeMode == BreakoutShakeMode::Off) {
        mCameraShake = 0.0f;
        return;
    }
    if (mShakeMode == BreakoutShakeMode::Subtle) {
        mCameraShake = std::min(0.18f, mCameraShake + amount * 0.38f);
    } else {
        mCameraShake = std::min(0.55f, mCameraShake + amount);
    }
}

void BreakoutScene::Init(uint32_t seed) {
    mRng = math3d::Rng(seed ? seed : 0xB4EA4071u);
    mBricks.reserve(512);
    mOpaqueCubes.reserve(1024);
    mAdditiveCubes.reserve(2048);
    mShards.reserve(960);
    mRings.reserve(32);
    mBolts.reserve(48);
    mPowerUps.reserve(24);
    mLasers.reserve(48);

    mScore = 0;
    mBricksBroken = 0;
    mDropWaveCounter = 0;
    mStageNumber = 1;
    mFormationIdx = 0;
    mPaddleX = 0.0f;
    mPaddleVelX = 0.0f;
    mPaddleTargetX = 0.0f;
    mTrackedBallIdx = -1;
    mPaddleWidth = 6.4f;
    mPaddleFlash = 0.0f;
    mRailFlash = 0.0f;

    // All buff timers strictly start OFF (only activate when a falling treasure is caught!)
    mLaserModeTimer = 0.0f;
    mLaserFireAccum = 0.0f;
    mLightningTimer = 0.0f;
    mWidePaddleTimer = 0.0f;
    mShieldTimer = 0.0f;
    mVortexTimer = 0.0f;
    mVortexPulseAccum = 0.0f;
    mFrostWaveActive = false;
    mPowerUpDropCooldown = 1.5f;
    mPowerUpCatchCooldown = 0.0f;
    mLaserCooldown = 0.0f;
    mLastPowerUpKind = -1;
    mCameraShake = 0.0f;
    mBloomPulse = 0.0f;
    for (int i = 0; i < kMaxBursts; ++i) mBursts[i] = ExplosionBurst{};

    LoadStage(0);
    for (int i = 0; i < kMaxBalls; ++i) mBalls[i] = Ball{};
    for (int i = 0; i < mBaseBallCount; ++i) {
        float offsetX = (static_cast<float>(i) - 0.5f * static_cast<float>(mBaseBallCount - 1)) * 2.2f;
        float ang = 1.570796f + mRng.range(-0.58f, 0.58f);
        float spd = TargetBallSpeed();
        SpawnBall({offsetX, kPaddleY + 0.9f, 0.0f},
                  {std::cos(ang) * spd, std::sin(ang) * spd, 0.0f}, i);
    }
}

void BreakoutScene::SetBaseBallCount(int count) {
    mBaseBallCount = std::max(3, std::min(12, count));
}

void BreakoutScene::SetDensity(BreakoutDensity density) {
    if (mDensity == density) return;
    mDensity = density;
    LoadStage(mFormationIdx);
    for (int i = 0; i < kMaxBalls; ++i) {
        if (mBalls[i].alive) mBalls[i].radius = mBallRadius;
    }
}

void BreakoutScene::SetPowerUpRate(BreakoutPowerUpRate rate) {
    mPowerUpRate = rate;
    if (rate == BreakoutPowerUpRate::Off) {
        mPowerUps.erase(
            std::remove_if(mPowerUps.begin(), mPowerUps.end(),
                           [](const PowerUp& p) { return !p.fromFrenzy; }),
            mPowerUps.end());
    }
}

void BreakoutScene::SetLaserRate(BreakoutLaserRate rate) {
    mLaserRate = rate;
    if (rate == BreakoutLaserRate::Off) {
        mPowerUps.erase(
            std::remove_if(mPowerUps.begin(), mPowerUps.end(),
                           [](const PowerUp& p) { return p.kind == PowerUpKind::Laser; }),
            mPowerUps.end());
        mLaserModeTimer = 0.0f;
    }
}

bool BreakoutScene::HasActiveTimedBuff() const {
    if (mLaserModeTimer > 0.0f || mLightningTimer > 0.0f || mWidePaddleTimer > 0.0f ||
        mVortexTimer > 0.0f || mShieldTimer > 0.0f || mFrostWaveActive) {
        return true;
    }
    for (int i = 0; i < kMaxBalls; ++i) {
        if (mBalls[i].alive && mBalls[i].fireballTimer > 0.0f) return true;
    }
    return false;
}

float BreakoutScene::GetLaserProbability() const {
    switch (mLaserRate) {
        case BreakoutLaserRate::Off:     return 0.00f;
        case BreakoutLaserRate::VeryLow: return 0.03f;
        case BreakoutLaserRate::Low:     return 0.06f;
        case BreakoutLaserRate::Medium:  return 0.12f;
        case BreakoutLaserRate::High:    return 0.25f;
    }
    return 0.06f;
}

const char* BreakoutScene::GetDensityName() const {
    if (mDensity == BreakoutDensity::Classic16x9) return "16x9 MIX";
    if (mDensity == BreakoutDensity::Micro30x14) return "30x14 MIX";
    return "24x12 MIX";
}

const char* BreakoutScene::GetPaceName() const {
    if (mPace == BreakoutPace::Normal) return "ARCADE";
    if (mPace == BreakoutPace::Hyper) return "HYPER";
    return "TURBO";
}

const char* BreakoutScene::GetColorModeName() const {
    switch (mColorMode) {
        case TetrisColorMode::ClassicNeon: return "JEWEL NEON";
        case TetrisColorMode::PaletteSync: return "PALETTE SYNC";
        default:                           return "HYBRID BLEND";
    }
}

const char* BreakoutScene::GetActiveBuffSummary() const {
    mBuffSummary[0] = '\0';
    auto appendBuff = [&](const char* fmt, float val) {
        if (val <= 0.0f) return;
        size_t len = std::strlen(mBuffSummary);
        if (len >= sizeof(mBuffSummary) - 16) return;
        std::snprintf(mBuffSummary + len, sizeof(mBuffSummary) - len,
                      (len > 0 ? " | " : ""), 0.0f);
        len = std::strlen(mBuffSummary);
        std::snprintf(mBuffSummary + len, sizeof(mBuffSummary) - len, fmt, val);
    };
    appendBuff("LASER %.1fs", mLaserModeTimer);
    appendBuff("BOLT %.1fs", mLightningTimer);
    appendBuff("WIDE %.1fs", mWidePaddleTimer);
    appendBuff("VORTEX %.1fs", mVortexTimer);
    appendBuff("SHIELD %.1fs", mShieldTimer);
    int fireCount = 0;
    float maxFire = 0.0f;
    for (int i = 0; i < kMaxBalls; ++i) {
        if (mBalls[i].alive && mBalls[i].fireballTimer > maxFire) {
            maxFire = mBalls[i].fireballTimer;
            ++fireCount;
        }
    }
    if (fireCount > 0) appendBuff("FIRE %.1fs", maxFire);
    if (mBuffSummary[0] == '\0') {
        if (mPowerUpRate == BreakoutPowerUpRate::Off) {
            return "DROPS:OFF";
        }
        const char* dropTag = (mPowerUpRate == BreakoutPowerUpRate::Rare) ? "10%"
                            : ((mPowerUpRate == BreakoutPowerUpRate::Frequent) ? "45%" : "25%");
        const char* laserTag = "6%";
        switch (mLaserRate) {
            case BreakoutLaserRate::Off:     laserTag = "0%"; break;
            case BreakoutLaserRate::VeryLow: laserTag = "3%"; break;
            case BreakoutLaserRate::Low:     laserTag = "6%"; break;
            case BreakoutLaserRate::Medium:  laserTag = "12%"; break;
            case BreakoutLaserRate::High:    laserTag = "25%"; break;
        }
        std::snprintf(mBuffSummary, sizeof(mBuffSummary), "DROP:%s LSR:%s", dropTag, laserTag);
    }
    return mBuffSummary;
}

float BreakoutScene::TargetBallSpeed() const {
    if (mPace == BreakoutPace::Normal) return 14.5f;
    if (mPace == BreakoutPace::Hyper) return 23.0f;
    return 18.2f;
}

float BreakoutScene::PredictBallLandingX(const Ball& b) const {
    if (b.vel.y >= -0.5f) return b.pos.x;
    float tHit = math3d::clamp((b.pos.y - kPaddleY) / (-b.vel.y), 0.0f, 1.6f);
    float px = b.pos.x + b.vel.x * tHit;
    float limit = kHalfW - b.radius;
    if (px < -limit) px = -2.0f * limit - px;
    else if (px > limit) px = 2.0f * limit - px;
    return math3d::clamp(px, -limit, limit);
}

void BreakoutScene::Mutate(uint32_t seed) {
    mRng = math3d::Rng(seed * 1103515245u + 12345u);
    mColorPhase = mRng.nextFloat();
    NextStage(seed);
}

void BreakoutScene::NextStage(uint32_t seed) {
    if (seed != 0u) mRng = math3d::Rng(seed * 2654435761u + 97u);
    mFormationIdx = (mFormationIdx + 1) % 6;
    ++mStageNumber;
    LoadStage(mFormationIdx);
    mBloomPulse = std::min(0.45f, mBloomPulse + 0.30f);
}

void BreakoutScene::TriggerFrenzy() {
    // Drop a celebratory shower of distinct power-ups for the paddle to catch + split balls!
    PowerUpKind shower[5] = {
        (mLaserRate == BreakoutLaserRate::Off) ? PowerUpKind::WidePaddle : PowerUpKind::Laser,
        PowerUpKind::Lightning, PowerUpKind::Fireball,
        PowerUpKind::FrostNova, PowerUpKind::Vortex
    };
    for (int i = 0; i < 5; ++i) {
        float px = mPaddleX + (static_cast<float>(i) - 2.0f) * 2.2f;
        px = math3d::clamp(px, -kHalfW + 2.5f, kHalfW - 2.5f);
        SpawnPowerUp({px, -1.0f + static_cast<float>(i % 2) * 1.4f, 0.0f}, false, shower[i], true);
    }
    for (int i = 0; i < 3; ++i) {
        float ang = 1.570796f + mRng.range(-0.75f, 0.75f);
        float spd = TargetBallSpeed() * 1.10f;
        SpawnBall({mPaddleX + mRng.range(-1.5f, 1.5f), kPaddleY + 0.9f, 0.0f},
                  {std::cos(ang) * spd, std::fabs(std::sin(ang)) * spd, 0.0f}, i);
    }
    AddShake(0.28f);
}

void BreakoutScene::LoadStage(int formationIdx) {
    mBricks.clear();
    mShards.clear();
    mRings.clear();
    mBolts.clear();
    mPowerUps.clear();
    mLasers.clear();
    mStageTransitionTimer = 0.0f;
    mTrackedBallIdx = -1;
    mPowerUpDropCooldown = std::max(mPowerUpDropCooldown, 1.2f);

    ComputeGridMetrics(mCols, mRows, mStepX, mStepY, mBrickW, mBrickH, mBrickZ, mStartX);
    mBallRadius = (mDensity == BreakoutDensity::Classic16x9) ? 0.40f : 0.34f;
    for (int i = 0; i < kMaxBricks; ++i) mOcc[i] = -1;
    for (int c = 0; c < kMaxCols; ++c) mColRefillCooldown[c] = mRng.range(0.05f, 0.16f);

    for (int r = 0; r < mRows; ++r) {
        for (int c = 0; c < mCols; ++c) {
            if (mOcc[r * mCols + c] != -1) continue;

            float nx = static_cast<float>(c) / static_cast<float>(std::max(mCols - 1, 1));
            float ny = static_cast<float>(r) / static_cast<float>(std::max(mRows - 1, 1));
            bool place = true;
            if (formationIdx == 0) {
                if (r >= mRows - 2 && (nx > 0.25f && nx < 0.75f) && ((c + r) % 3 == 0)) place = false;
            } else if (formationIdx == 1) {
                float dx = std::fabs(nx - 0.5f) * 2.0f;
                float dy = std::fabs(ny - 0.5f) * 2.0f;
                place = (dx + dy <= 1.32f);
            } else if (formationIdx == 2) {
                float ax = std::fabs(nx - 0.5f) * 2.0f;
                place = (ny > 0.14f || ax > 0.45f) && !(ny > 0.32f && ny < 0.48f && ax > 0.20f && ax < 0.42f);
            } else if (formationIdx == 3) {
                float w = 0.55f + 0.35f * std::sin(nx * 12.56f);
                place = (ny <= w);
            } else if (formationIdx == 4) {
                place = !(ny > 0.25f && ny < 0.55f && nx > 0.35f && nx < 0.65f);
            } else {
                place = ((r + c) % 2 == 0) || (r <= 1) || (r >= mRows - 2);
            }
            if (!place) continue;

            // Choose mixed brick size: 2x2 Giant Block (~16%), 3x1 Long Bar (~13%), 2x1 Standard (~35%), 1x1 Mini Gem (~36%)
            int spanW = 1, spanH = 1;
            float szRoll = mRng.nextFloat();
            if (szRoll < 0.16f && CanPlaceAt(c, r, 2, 2)) {
                spanW = 2; spanH = 2;
            } else if (szRoll < 0.29f && CanPlaceAt(c, r, 3, 1)) {
                spanW = 3; spanH = 1;
            } else if (szRoll < 0.64f && CanPlaceAt(c, r, 2, 1)) {
                spanW = 2; spanH = 1;
            }

            int colorIdx = (formationIdx == 0) ? ((r * 3 + c) & 7) : ((r * 3 + c + spanW) & 7);
            int hp = 1;
            BrickKind kind = BrickKind::Normal;
            if (spanW == 2 && spanH == 2) {
                kind = BrickKind::Armor;
                hp = 2 + (r == 0 ? 1 : 0);
            } else {
                float roll = mRng.nextFloat();
                if (roll < 0.08f) {
                    kind = BrickKind::Bomb;
                    colorIdx = 1; // Ruby Coral Bomb
                } else if (roll < 0.17f) {
                    kind = BrickKind::Split;
                    colorIdx = 0; // Electric Cyan Split
                } else if (r <= 1 || roll < 0.28f) {
                    kind = BrickKind::Armor;
                    hp = 2;
                }
            }

            float ty = SlotCenterY(r, spanH);
            int idx = PlaceBrick(c, r, spanW, spanH, kind, hp, colorIdx, ty, ty, 0.0f);
            mBricks[idx].spawnAnim = 0.020f * static_cast<float>(r + (c % 6));
        }
    }
    RebuildOccupancy();
}

void BreakoutScene::ApplyGravityAndRefill(float dt) {
    // 1. Periodically compact dead bricks vector to stay tiny
    int deadCount = 0;
    for (const auto& b : mBricks) if (!b.alive) ++deadCount;
    if (deadCount > 140) {
        mBricks.erase(std::remove_if(mBricks.begin(), mBricks.end(), [](const Brick& b) { return !b.alive; }),
                      mBricks.end());
        RebuildOccupancy();
    }

    // 2. Multi-cell column gravity cascade (a brick falls if every column under it is empty)
    bool anyDropped = true;
    while (anyDropped) {
        anyDropped = false;
        for (int bi = 0; bi < static_cast<int>(mBricks.size()); ++bi) {
            Brick& b = mBricks[bi];
            if (!b.alive) continue;
            int rBelow = b.row + b.spanH;
            if (rBelow >= mRows) continue;
            bool clearBelow = true;
            for (int dc = 0; dc < b.spanW; ++dc) {
                if (mOcc[rBelow * mCols + (b.col + dc)] != -1) {
                    clearBelow = false;
                    break;
                }
            }
            if (clearBelow) {
                for (int dc = 0; dc < b.spanW; ++dc) {
                    mOcc[b.row * mCols + (b.col + dc)] = -1;
                    mOcc[rBelow * mCols + (b.col + dc)] = bi;
                }
                ++b.row;
                b.targetY = SlotCenterY(b.row, b.spanH);
                anyDropped = true;
            }
        }
    }

    // 3. Rain mixed-size new bricks into open top slots
    for (int c = 0; c < mCols; ++c) {
        mColRefillCooldown[c] -= dt;
        if (!mEndlessDrop || mColRefillCooldown[c] > 0.0f) continue;

        // Find lowest open row at the top of column c
        int topOpenEnd = -1;
        for (int r = 0; r < mRows; ++r) {
            if (mOcc[r * mCols + c] == -1) topOpenEnd = r;
            else break;
        }
        if (topOpenEnd < 0) continue;

        mColRefillCooldown[c] = mRng.range(0.09f, 0.18f);
        int spanW = 1, spanH = 1;
        int spawnRow = topOpenEnd;
        float szRoll = mRng.nextFloat();
        if (szRoll < 0.16f && topOpenEnd >= 1 && CanPlaceAt(c, topOpenEnd - 1, 2, 2)) {
            spanW = 2; spanH = 2; spawnRow = topOpenEnd - 1;
        } else if (szRoll < 0.30f && CanPlaceAt(c, topOpenEnd, 3, 1)) {
            spanW = 3; spanH = 1;
        } else if (szRoll < 0.62f && CanPlaceAt(c, topOpenEnd, 2, 1)) {
            spanW = 2; spanH = 1;
        }

        int colorIdx = (((mDropWaveCounter / 5) + c * 3 + spawnRow * 5) & 7);
        ++mDropWaveCounter;

        BrickKind kind = BrickKind::Normal;
        int hp = 1;
        if (spanW == 2 && spanH == 2) {
            kind = BrickKind::Armor;
            hp = 2;
        } else {
            float roll = mRng.nextFloat();
            if (roll < 0.08f) {
                kind = BrickKind::Bomb;
                colorIdx = 1;
            } else if (roll < 0.16f) {
                kind = BrickKind::Split;
                colorIdx = 0;
            } else if (roll < 0.28f) {
                kind = BrickKind::Armor;
                hp = 2;
            }
        }

        float spawnY = kHalfH + 1.0f + mStepY * static_cast<float>(spanH) * 0.5f;
        float ty = SlotCenterY(spawnRow, spanH);
        PlaceBrick(c, spawnRow, spanW, spanH, kind, hp, colorIdx, spawnY, ty, -8.5f);
    }
}

void BreakoutScene::SpawnBall(const math3d::Vec3& pos, const math3d::Vec3& vel, int colorIdx, float fireballSec) {
    for (int i = 0; i < kMaxBalls; ++i) {
        if (!mBalls[i].alive) {
            Ball& b = mBalls[i];
            b.alive = true;
            b.pos = pos;
            b.vel = vel;
            b.radius = mBallRadius;
            b.color = kLightningBlue;
            b.flash = 0.75f;
            b.fireballTimer = fireballSec;
            b.huePhase = static_cast<float>(colorIdx) * 0.17f;
            b.trailHead = 0;
            b.trailTimer = 0.0f;
            for (int t = 0; t < kTrailLen; ++t) b.trail[t] = pos;
            return;
        }
    }
}

void BreakoutScene::SpawnPowerUp(const math3d::Vec3& pos, bool forceRandom, PowerUpKind forcedKind, bool fromFrenzy) {
    if (!fromFrenzy) {
        if (mPowerUpRate == BreakoutPowerUpRate::Off) return;
        if (!mPowerUps.empty()) return;
    } else {
        if (mPowerUps.size() >= 14) return;
    }

    PowerUp pu{};
    pu.active = true;
    pu.fromFrenzy = fromFrenzy;
    if (forceRandom) {
        bool laserAlreadyFalling = false;
        for (const auto& existing : mPowerUps) {
            if (existing.active && existing.kind == PowerUpKind::Laser) {
                laserAlreadyFalling = true;
                break;
            }
        }
        float laserProb = GetLaserProbability();
        bool canRollLaser = (laserProb > 0.0f) && (mLaserModeTimer <= 0.0f) &&
                            (mLaserCooldown <= 0.0f) && !laserAlreadyFalling;
        if (canRollLaser && mRng.nextFloat() < laserProb) {
            pu.kind = PowerUpKind::Laser;
        } else {
            int kindIdx = 1 + static_cast<int>(mRng.nextU32() % 7u);
            if (kindIdx == mLastPowerUpKind) {
                kindIdx = 1 + ((kindIdx - 1 + 1 + static_cast<int>(mRng.nextU32() % 6u)) % 7);
            }
            pu.kind = static_cast<PowerUpKind>(kindIdx);
        }
    } else {
        pu.kind = forcedKind;
    }
    pu.pos = pos;
    pu.vy = -5.4f - mRng.range(0.0f, 1.4f);
    mPowerUps.push_back(pu);

    if (!fromFrenzy) {
        mLastPowerUpKind = static_cast<int>(pu.kind);
        mPowerUpDropCooldown = (mPowerUpRate == BreakoutPowerUpRate::Rare) ? 6.0f
                             : ((mPowerUpRate == BreakoutPowerUpRate::Frequent) ? 2.0f : 4.0f);
    }
}

void BreakoutScene::ActivatePowerUp(PowerUpKind kind, float time,
                                    const math3d::Vec3& palA, const math3d::Vec3& palB,
                                    const math3d::Vec3& palC, const math3d::Vec3& palD) {
    (void)time; (void)palA; (void)palB; (void)palC; (void)palD;
    math3d::Vec3 fxCol = PowerUpColor(static_cast<int>(kind));
    SpawnShards({mPaddleX, kPaddleY + 0.4f, 0.2f}, fxCol, 10, 0.85f);

    switch (kind) {
        case PowerUpKind::Laser:
            mLaserModeTimer = 3.0f; // Strictly 3 seconds when caught!
            mLaserFireAccum = 0.0f;
            switch (mLaserRate) {
                case BreakoutLaserRate::Off:     mLaserCooldown = 30.0f; break;
                case BreakoutLaserRate::VeryLow: mLaserCooldown = 22.0f; break;
                case BreakoutLaserRate::Low:     mLaserCooldown = 16.0f; break;
                case BreakoutLaserRate::Medium:  mLaserCooldown = 10.0f; break;
                case BreakoutLaserRate::High:    mLaserCooldown = 6.0f;  break;
            }
            break;
        case PowerUpKind::Lightning:
            mLightningTimer = 5.0f;
            break;
        case PowerUpKind::Fireball:
            for (int i = 0; i < kMaxBalls; ++i) {
                if (mBalls[i].alive) mBalls[i].fireballTimer = 5.0f;
            }
            break;
        case PowerUpKind::Multiball: {
            float spd = TargetBallSpeed();
            for (int s = 0; s < 3; ++s) {
                float ang = 1.570796f + mRng.range(-0.78f, 0.78f);
                SpawnBall({mPaddleX, kPaddleY + 0.9f, 0.0f},
                          {std::cos(ang) * spd, std::fabs(std::sin(ang)) * spd, 0.0f}, s);
            }
            break;
        }
        case PowerUpKind::WidePaddle:
            mWidePaddleTimer = 8.0f;
            break;
        case PowerUpKind::FrostNova:
            mFrostWaveActive = true;
            mFrostWaveY = kPaddleY + 0.6f;
            mBloomPulse = std::min(0.65f, mBloomPulse + 0.35f);
            break;
        case PowerUpKind::Vortex:
            mVortexTimer = 5.0f;
            mVortexPulseAccum = 0.0f;
            mVortexPos = {mRng.range(-7.5f, 7.5f), mRng.range(2.2f, 5.2f), 0.2f};
            break;
        case PowerUpKind::Shield:
            mShieldTimer = 8.0f;
            mRailFlash = 1.0f;
            break;
    }

    float catchCd = (mPowerUpRate == BreakoutPowerUpRate::Rare) ? 9.0f
                  : ((mPowerUpRate == BreakoutPowerUpRate::Frequent) ? 3.0f : 6.0f);
    mPowerUpCatchCooldown = std::max(mPowerUpCatchCooldown, catchCd);
}

math3d::Vec3 BreakoutScene::EvalColor(int colorIdx, float phaseShift, float time,
                                      const math3d::Vec3& palA, const math3d::Vec3& palB,
                                      const math3d::Vec3& palC, const math3d::Vec3& palD) const {
    math3d::Vec3 classic = kBreakoutClassicColors[(colorIdx & 7)];
    math3d::Vec3 pal = math3d::evalPalette4(
        mColorPhase + static_cast<float>(colorIdx) * 0.13f + phaseShift * 0.25f + time * 0.04f,
        palA, palB, palC, palD) * 1.15f;
    if (mColorMode == TetrisColorMode::ClassicNeon) return classic;
    if (mColorMode == TetrisColorMode::PaletteSync) return pal;
    return math3d::lerp(classic, pal, 0.35f);
}

void BreakoutScene::PushBurst(float x, float y, float intensity) {
    ExplosionBurst& b = mBursts[mNextBurstSlot];
    b.x = x; b.y = y; b.age = 0.0f; b.intensity = intensity;
    mNextBurstSlot = (mNextBurstSlot + 1) % kMaxBursts;
}

void BreakoutScene::SpawnShards(const math3d::Vec3& center, const math3d::Vec3& col, int count, float speedMul) {
    if (mShards.size() > 760) return;
    for (int i = 0; i < count; ++i) {
        ShatterShard s;
        s.pos = {
            center.x + mRng.range(-0.45f, 0.45f),
            center.y + mRng.range(-0.28f, 0.28f),
            center.z + mRng.range(-0.25f, 0.30f)
        };
        float ang = mRng.range(0.0f, 6.28318f);
        float outSpd = mRng.range(3.6f, 11.2f) * speedMul;
        s.vel = {
            std::cos(ang) * outSpd,
            std::sin(ang) * outSpd + mRng.range(1.2f, 4.6f),
            mRng.range(-4.5f, 7.5f) * speedMul
        };
        s.rot = {mRng.range(0.0f, 6.28f), mRng.range(0.0f, 6.28f), mRng.range(0.0f, 6.28f)};
        s.angVel = {mRng.range(-12.0f, 12.0f), mRng.range(-12.0f, 12.0f), mRng.range(-12.0f, 12.0f)};
        s.color = col * mRng.range(0.95f, 1.28f);
        s.size = mRng.range(0.12f, 0.27f);
        s.life = 0.0f;
        s.maxLife = mRng.range(0.55f, 1.15f);
        mShards.push_back(s);
    }
}

void BreakoutScene::SpawnShockRing(const math3d::Vec3& center, const math3d::Vec3& col, float maxR, float dur) {
    if (mRings.size() >= 10) return;
    ShockRing r;
    r.pos = center; r.color = col; r.radius = 0.35f; r.maxRadius = maxR; r.life = 0.0f; r.maxLife = dur;
    mRings.push_back(r);
}

void BreakoutScene::TriggerLightningChain(int sourceBrickIdx, const math3d::Vec3& origin, float time,
                                          const math3d::Vec3& palA, const math3d::Vec3& palB,
                                          const math3d::Vec3& palC, const math3d::Vec3& palD) {
    math3d::Vec3 cur = origin;
    for (int hop = 0; hop < 4; ++hop) {
        int bestIdx = -1;
        float bestD2 = 42.0f;
        for (int bi = 0; bi < static_cast<int>(mBricks.size()); ++bi) {
            if (bi == sourceBrickIdx || !mBricks[bi].alive) continue;
            math3d::Vec3 d = mBricks[bi].pos - cur;
            float d2 = math3d::dot(d, d);
            if (d2 > 0.1f && d2 < bestD2) {
                bestD2 = d2;
                bestIdx = bi;
            }
        }
        if (bestIdx < 0) break;

        math3d::Vec3 tgt = mBricks[bestIdx].pos;
        if (mBolts.size() < 40) {
            LightningBolt lb;
            lb.pts[0] = cur;
            lb.pts[1] = math3d::lerp(cur, tgt, 0.34f) + math3d::Vec3{mRng.range(-0.6f, 0.6f), mRng.range(-0.5f, 0.5f), 0.35f};
            lb.pts[2] = math3d::lerp(cur, tgt, 0.68f) + math3d::Vec3{mRng.range(-0.6f, 0.6f), mRng.range(-0.5f, 0.5f), 0.35f};
            lb.pts[3] = tgt;
            lb.color = {0.25f, 1.15f, 1.65f};
            lb.life = 0.0f;
            lb.maxLife = 0.24f;
            mBolts.push_back(lb);
        }
        HitBrick(bestIdx, 18.0f, time, palA, palB, palC, palD, false, false, false);
        cur = tgt;
        sourceBrickIdx = bestIdx;
    }
}

void BreakoutScene::DetonateBombArea(int sourceIdx, const math3d::Vec3& center, float time,
                                     const math3d::Vec3& palA, const math3d::Vec3& palB,
                                     const math3d::Vec3& palC, const math3d::Vec3& palD) {
    math3d::Vec3 bombCol = EvalColor(1, 0.0f, time, palA, palB, palC, palD);
    if (mFxLevel != BreakoutFxLevel::Clean) {
        float ringR = (mFxLevel == BreakoutFxLevel::Hyper) ? 5.8f : 4.2f;
        SpawnShockRing(center, bombCol, ringR, 0.35f);
    }
    PushBurst(center.x, center.y, 1.30f);
    AddShake(0.40f);
    mBloomPulse = std::min(0.60f, mBloomPulse + 0.32f);

    float radX = mStepX * 2.35f;
    float radY = mStepY * 2.35f;
    for (int i = 0; i < static_cast<int>(mBricks.size()); ++i) {
        if (i == sourceIdx || !mBricks[i].alive) continue;
        float dx = std::fabs(mBricks[i].pos.x - center.x);
        float dy = std::fabs(mBricks[i].pos.y - center.y);
        if (dx < radX && dy < radY) {
            HitBrick(i, 2.0f, time, palA, palB, palC, palD, true, false, false);
        }
    }
}

void BreakoutScene::HitBrick(int brickIdx, float impactSpeed, float time,
                             const math3d::Vec3& palA, const math3d::Vec3& palB,
                             const math3d::Vec3& palC, const math3d::Vec3& palD,
                             bool chainBomb, bool allowLightning, bool allowPowerUp) {
    Brick& b = mBricks[brickIdx];
    if (!b.alive) return;

    // ALWAYS evaluate THIS brick's own jewel color for shards (fixes all-orange explosion bug!)
    math3d::Vec3 ownColor = EvalColor(b.colorIdx, static_cast<float>(b.row) * 0.14f, time, palA, palB, palC, palD);

    b.hp -= (chainBomb ? 3 : 1);
    b.flash = 0.85f;
    b.shake = 0.85f;

    if (b.hp > 0) {
        mScore += 25;
        SpawnShards(b.pos, ownColor, (mFxLevel == BreakoutFxLevel::Clean) ? 2 : 4, 0.65f);
        return;
    }

    b.alive = false;
    --mRemainingBricks;
    ++mBricksBroken;
    for (int dr = 0; dr < b.spanH; ++dr) {
        for (int dc = 0; dc < b.spanW; ++dc) {
            int r = b.row + dr;
            int c = b.col + dc;
            if (r >= 0 && r < mRows && c >= 0 && c < mCols) {
                mOcc[r * mCols + c] = -1;
            }
        }
    }

    if (mEndlessDrop && (mBricksBroken % 120) == 0) {
        ++mStageNumber;
        mBloomPulse = std::min(0.50f, mBloomPulse + 0.25f);
    }
    mScore += (b.kind == BrickKind::Bomb ? 250 : (b.spanW >= 2 ? 180 : 100));

    int baseShards = (mFxLevel == BreakoutFxLevel::Clean) ? 3
                   : ((mFxLevel == BreakoutFxLevel::Hyper) ? 11 : 6);
    int areaBonus = (b.spanW * b.spanH >= 4) ? baseShards : 0;
    SpawnShards(b.pos, ownColor, baseShards + areaBonus, 0.80f + impactSpeed * 0.018f);

    if (b.kind == BrickKind::Bomb) {
        PushBurst(b.pos.x, b.pos.y, 1.25f);
    } else if (!chainBomb) {
        PushBurst(b.pos.x, b.pos.y, 0.78f);
    }
    mBloomPulse = std::min(0.45f, mBloomPulse + 0.07f);

    if (b.kind == BrickKind::Split) {
        for (int s = 0; s < 2; ++s) {
            float ang = 1.570796f + (s == 0 ? -0.65f : 0.65f) + mRng.range(-0.22f, 0.22f);
            float spd = TargetBallSpeed();
            SpawnBall(b.pos, {std::cos(ang) * spd, -std::fabs(std::sin(ang)) * spd, 0.0f}, b.colorIdx + s + 1);
        }
    } else if (b.kind == BrickKind::Bomb && !chainBomb) {
        DetonateBombArea(brickIdx, b.pos, time, palA, palB, palC, palD);
    }

    if (allowLightning && mLightningTimer > 0.0f) {
        TriggerLightningChain(brickIdx, b.pos, time, palA, palB, palC, palD);
    }

    // Controlled power-up drops: never spawn back-to-back while a buff or cooldown is active!
    if (allowPowerUp && !chainBomb && mPowerUpRate != BreakoutPowerUpRate::Off &&
        mPowerUpDropCooldown <= 0.0f && mPowerUpCatchCooldown <= 0.0f &&
        !HasActiveTimedBuff() && mPowerUps.empty()) {
        float dropChance = 0.25f;
        if (mPowerUpRate == BreakoutPowerUpRate::Rare) {
            dropChance = 0.10f;
        } else if (mPowerUpRate == BreakoutPowerUpRate::Frequent) {
            dropChance = 0.45f;
        }
        if (mRng.nextFloat() < dropChance) {
            SpawnPowerUp(b.pos);
        }
    }
}

void BreakoutScene::Update(float dt, float time,
                           const math3d::Vec3& palA, const math3d::Vec3& palB,
                           const math3d::Vec3& palC, const math3d::Vec3& palD,
                           const math3d::Vec4& mouseWorld, float audioBass) {
    float safeDt = std::min(dt, 0.04f);

    mCameraShake = std::max(0.0f, mCameraShake - safeDt * 2.8f);
    mBloomPulse = std::max(0.0f, mBloomPulse - safeDt * 2.1f);
    mPaddleFlash = std::max(0.0f, mPaddleFlash - safeDt * 4.0f);
    mRailFlash = std::max(0.0f, mRailFlash - safeDt * 3.0f);

    mLaserModeTimer = std::max(0.0f, mLaserModeTimer - safeDt);
    mLightningTimer = std::max(0.0f, mLightningTimer - safeDt);
    mWidePaddleTimer = std::max(0.0f, mWidePaddleTimer - safeDt);
    mShieldTimer = std::max(0.0f, mShieldTimer - safeDt);
    mVortexTimer = std::max(0.0f, mVortexTimer - safeDt);

    mPowerUpDropCooldown = std::max(0.0f, mPowerUpDropCooldown - safeDt);
    mLaserCooldown = std::max(0.0f, mLaserCooldown - safeDt);
    mPowerUpCatchCooldown = std::max(0.0f, mPowerUpCatchCooldown - safeDt);
    if (HasActiveTimedBuff()) {
        float postBuffBreather = (mPowerUpRate == BreakoutPowerUpRate::Rare) ? 5.5f
                               : ((mPowerUpRate == BreakoutPowerUpRate::Frequent) ? 1.5f : 3.5f);
        mPowerUpCatchCooldown = std::max(mPowerUpCatchCooldown, postBuffBreather);
    }

    float targetPadW = (mWidePaddleTimer > 0.0f) ? 10.2f : 6.4f;
    mPaddleWidth = math3d::lerp(mPaddleWidth, targetPadW, math3d::clamp(safeDt * 8.0f, 0.0f, 1.0f));

    for (int i = 0; i < kMaxBursts; ++i) {
        mBursts[i].age += safeDt;
    }

    ApplyGravityAndRefill(safeDt);

    for (auto& b : mBricks) {
        if (!b.alive) continue;
        b.flash = std::max(0.0f, b.flash - safeDt * 4.5f);
        b.shake = std::max(0.0f, b.shake - safeDt * 6.5f);
        b.bounce = std::max(0.0f, b.bounce - safeDt * 3.2f);
        if (b.spawnAnim > 0.0f) b.spawnAnim = std::max(0.0f, b.spawnAnim - safeDt * 2.8f);

        if (b.pos.y > b.targetY) {
            b.velY -= 68.0f * safeDt;
            b.pos.y += b.velY * safeDt;
            if (b.pos.y <= b.targetY) {
                b.pos.y = b.targetY;
                b.velY = 0.0f;
                b.bounce = 0.22f;
                b.flash = std::max(b.flash, 0.14f);
            }
        }
    }

    // Active Gravity Vortex pulls and shatters nearby bricks while swirling particles!
    if (mVortexTimer > 0.0f) {
        mVortexPos.x = std::sin(time * 1.4f) * 7.8f;
        mVortexPos.y = 3.6f + std::cos(time * 1.9f) * 2.2f;
        mVortexPulseAccum += safeDt;
        if (mVortexPulseAccum >= 0.22f) {
            mVortexPulseAccum = 0.0f;
            for (int bi = 0; bi < static_cast<int>(mBricks.size()); ++bi) {
                if (!mBricks[bi].alive) continue;
                math3d::Vec3 d = mBricks[bi].pos - mVortexPos;
                if (d.x * d.x + d.y * d.y < 14.5f) {
                    HitBrick(bi, 16.0f, time, palA, palB, palC, palD, false, false, false);
                    break;
                }
            }
        }
    }

    // Frost Nova Crystal Sweep clears bottom bricks with cool ice shards
    if (mFrostWaveActive) {
        mFrostWaveY += 26.0f * safeDt;
        for (int bi = 0; bi < static_cast<int>(mBricks.size()); ++bi) {
            if (!mBricks[bi].alive) continue;
            if (std::fabs(mBricks[bi].pos.y - mFrostWaveY) < mStepY * 0.9f) {
                HitBrick(bi, 22.0f, time, palA, palB, palC, palD, true, false, false);
            }
        }
        if (mFrostWaveY > 2.6f) {
            mFrostWaveActive = false;
        }
    }

    if (!mEndlessDrop && mRemainingBricks <= 0) {
        mStageTransitionTimer += safeDt;
        if (mStageTransitionTimer > 0.75f) {
            NextStage();
        }
    }

    // Strictly ONLY fires bullets while mLaserModeTimer > 0 (triggered for 3s when Laser treasure is caught!)
    if (mLaserModeTimer > 0.0f) {
        mLaserFireAccum += safeDt;
        if (mLaserFireAccum >= 0.16f) {
            mLaserFireAccum = 0.0f;
            float tipX = mPaddleWidth * 0.42f;
            mLasers.push_back({true, {mPaddleX - tipX, kPaddleY + 0.65f, 0.0f}, 36.0f, {0.10f, 1.35f, 0.92f}});
            mLasers.push_back({true, {mPaddleX + tipX, kPaddleY + 0.65f, 0.0f}, 36.0f, {0.10f, 1.35f, 1.25f}});
            mPaddleFlash = std::max(mPaddleFlash, 0.35f);
        }
    }

    for (auto& ls : mLasers) {
        if (!ls.active) continue;
        ls.pos.y += ls.vy * safeDt;
        if (ls.pos.y > kHalfH + 1.0f) {
            ls.active = false;
            continue;
        }
        for (int i = 0; i < static_cast<int>(mBricks.size()); ++i) {
            Brick& b = mBricks[i];
            if (!b.alive) continue;
            if (std::fabs(ls.pos.x - b.pos.x) <= b.size.x * 0.56f &&
                std::fabs(ls.pos.y - b.pos.y) <= b.size.y * 0.70f) {
                HitBrick(i, 24.0f, time, palA, palB, palC, palD, false, false, false);
                ls.active = false;
                break;
            }
        }
    }
    mLasers.erase(std::remove_if(mLasers.begin(), mLasers.end(), [](const LaserShot& l) { return !l.active; }), mLasers.end());

    // Realistic Rail AI Paddle: predictive landing + locked-ball hysteresis + physical accel/speed caps
    float bestUrgency = -1e9f;
    int bestBall = -1;
    float bestTimeToHit = 1.6f;
    float avgBallX = 0.0f;
    int aliveBalls = 0;

    for (int i = 0; i < kMaxBalls; ++i) {
        const Ball& b = mBalls[i];
        if (!b.alive) continue;
        avgBallX += b.pos.x;
        ++aliveBalls;
        if (b.vel.y < -0.5f) {
            float tHit = (b.pos.y - kPaddleY) / (-b.vel.y);
            if (tHit >= 0.0f) {
                float urgency = 10.0f / (tHit + 0.18f);
                if (i == mTrackedBallIdx) urgency *= 1.38f;
                if (urgency > bestUrgency) {
                    bestUrgency = urgency;
                    bestBall = i;
                    bestTimeToHit = tHit;
                }
            }
        }
    }

    float rawTargetX = (aliveBalls > 0) ? (avgBallX / static_cast<float>(aliveBalls)) * 0.5f : 0.0f;
    if (bestBall >= 0) {
        mTrackedBallIdx = bestBall;
        rawTargetX = PredictBallLandingX(mBalls[bestBall])
                   + std::sin(time * 0.9f + static_cast<float>(bestBall) * 2.1f) * (mPaddleWidth * 0.18f);
    } else {
        mTrackedBallIdx = -1;
    }

    for (const auto& pu : mPowerUps) {
        if (pu.active && pu.pos.y < -1.5f && (mPowerUpCatchCooldown <= 0.0f || pu.fromFrenzy)) {
            if (bestBall < 0 || bestTimeToHit > 0.55f) {
                rawTargetX = math3d::lerp(rawTargetX, pu.pos.x, 0.65f);
            }
            break;
        }
    }

    float maxPadX = kHalfW - mPaddleWidth * 0.5f - 0.35f;
    rawTargetX = math3d::clamp(rawTargetX, -maxPadX, maxPadX);
    mPaddleTargetX = math3d::lerp(mPaddleTargetX, rawTargetX, math3d::clamp(safeDt * 6.5f, 0.0f, 1.0f));

    float maxSpeed = (mPace == BreakoutPace::Normal) ? 14.0f
                   : ((mPace == BreakoutPace::Hyper) ? 23.5f : 18.5f);
    float maxAccel = (mPace == BreakoutPace::Normal) ? 48.0f
                   : ((mPace == BreakoutPace::Hyper) ? 78.0f : 62.0f);

    float diffX = mPaddleTargetX - mPaddleX;
    float dist = std::fabs(diffX);
    float desiredVel = 0.0f;
    if (dist > 0.03f) {
        float brakeSpeed = std::sqrt(2.0f * maxAccel * 0.72f * dist);
        desiredVel = (diffX >= 0.0f ? 1.0f : -1.0f) * std::min(maxSpeed, brakeSpeed);
    }

    float velStep = maxAccel * safeDt;
    float dv = desiredVel - mPaddleVelX;
    if (std::fabs(dv) <= velStep) mPaddleVelX = desiredVel;
    else mPaddleVelX += (dv >= 0.0f ? velStep : -velStep);

    mPaddleX += mPaddleVelX * safeDt;
    if (mPaddleX < -maxPadX) {
        mPaddleX = -maxPadX;
        if (mPaddleVelX < 0.0f) mPaddleVelX = 0.0f;
    } else if (mPaddleX > maxPadX) {
        mPaddleX = maxPadX;
        if (mPaddleVelX > 0.0f) mPaddleVelX = 0.0f;
    }

    for (auto& pu : mPowerUps) {
        if (!pu.active) continue;
        pu.pos.y += pu.vy * safeDt;
        pu.spin += safeDt * 4.5f;
        if (std::fabs(pu.pos.x - mPaddleX) <= mPaddleWidth * 0.56f &&
            std::fabs(pu.pos.y - kPaddleY) <= 0.90f) {
            pu.active = false;
            mPaddleFlash = 1.0f;
            ActivatePowerUp(pu.kind, time, palA, palB, palC, palD);
        } else if (pu.pos.y < -kHalfH - 1.5f) {
            pu.active = false;
        }
    }
    mPowerUps.erase(std::remove_if(mPowerUps.begin(), mPowerUps.end(), [](const PowerUp& p) { return !p.active; }), mPowerUps.end());

    int aliveBefore = 0;
    for (int i = 0; i < kMaxBalls; ++i) {
        if (mBalls[i].alive) ++aliveBefore;
    }

    float baseSpeed = TargetBallSpeed() * (1.0f + audioBass * 0.14f);
    for (int i = 0; i < kMaxBalls; ++i) {
        Ball& b = mBalls[i];
        if (!b.alive) continue;

        b.flash = std::max(0.0f, b.flash - safeDt * 3.8f);
        b.fireballTimer = std::max(0.0f, b.fireballTimer - safeDt);
        b.huePhase += safeDt * 0.35f;
        b.color = (b.fireballTimer > 0.0f) ? math3d::Vec3{1.48f, 0.44f, 0.12f} : kLightningBlue;

        if (std::fabs(mouseWorld.w) > 0.01f) {
            math3d::Vec3 toM = {mouseWorld.x - b.pos.x, mouseWorld.y - b.pos.y, 0.0f};
            float d2 = toM.x * toM.x + toM.y * toM.y + 4.0f;
            float invD = 1.0f / std::sqrt(d2);
            float pull = (32.0f / d2) * mouseWorld.w;
            b.vel.x += toM.x * invD * pull * safeDt;
            b.vel.y += toM.y * invD * pull * safeDt;
        }

        float curSpd = std::sqrt(b.vel.x * b.vel.x + b.vel.y * b.vel.y);
        float wantSpd = baseSpeed * (b.fireballTimer > 0.0f ? 1.15f : 1.0f);
        if (curSpd > 0.01f) {
            float k = math3d::lerp(curSpd, wantSpd, 0.25f) / curSpd;
            b.vel.x *= k;
            b.vel.y *= k;
        } else {
            b.vel = {wantSpd * 0.6f, wantSpd * 0.8f, 0.0f};
        }
        if (std::fabs(b.vel.y) < 4.5f) {
            b.vel.y = (b.vel.y >= 0.0f) ? 4.5f : -4.5f;
            float horizMax = std::sqrt(std::max(1.0f, wantSpd * wantSpd - b.vel.y * b.vel.y));
            b.vel.x = (b.vel.x >= 0.0f ? 1.0f : -1.0f) * horizMax;
        }

        const int subSteps = 2;
        float subDt = safeDt / static_cast<float>(subSteps);
        for (int step = 0; step < subSteps; ++step) {
            b.pos.x += b.vel.x * subDt;
            b.pos.y += b.vel.y * subDt;

            if (b.pos.x - b.radius < -kHalfW) {
                b.pos.x = -kHalfW + b.radius;
                b.vel.x = std::fabs(b.vel.x);
                b.flash = std::max(b.flash, 0.35f);
            } else if (b.pos.x + b.radius > kHalfW) {
                b.pos.x = kHalfW - b.radius;
                b.vel.x = -std::fabs(b.vel.x);
                b.flash = std::max(b.flash, 0.35f);
            }

            if (b.pos.y + b.radius > kHalfH) {
                b.pos.y = kHalfH - b.radius;
                b.vel.y = -std::fabs(b.vel.y);
                b.flash = std::max(b.flash, 0.35f);
            }

            float padHalfW = mPaddleWidth * 0.5f + b.radius * 0.7f;
            float padHalfH = 0.36f + b.radius;
            if (b.vel.y < 0.0f &&
                std::fabs(b.pos.x - mPaddleX) <= padHalfW &&
                std::fabs(b.pos.y - kPaddleY) <= padHalfH) {
                b.pos.y = kPaddleY + padHalfH;
                float hitOffset = math3d::clamp((b.pos.x - mPaddleX) / std::max(padHalfW, 0.5f), -0.92f, 0.92f);
                float bounceAng = 1.570796f - hitOffset * 1.05f;
                float spd = std::sqrt(b.vel.x * b.vel.x + b.vel.y * b.vel.y);
                b.vel.x = std::cos(bounceAng) * spd + mPaddleVelX * 0.12f;
                b.vel.y = std::fabs(std::sin(bounceAng)) * spd;
                b.flash = 0.95f;
                mPaddleFlash = 1.0f;
                if (mFxLevel != BreakoutFxLevel::Clean) {
                    SpawnShards({b.pos.x, kPaddleY + 0.35f, 0.0f}, kLightningBlue, 4, 0.50f);
                }
            }

            if (b.pos.y - b.radius < kRailY) {
                if (mShieldTimer > 0.0f || aliveBefore <= mBaseBallCount) {
                    b.pos.y = kRailY + b.radius;
                    b.vel.y = std::fabs(b.vel.y);
                    b.vel.x += mRng.range(-2.5f, 2.5f);
                    b.flash = 0.90f;
                    mRailFlash = 0.90f;
                    if (mFxLevel != BreakoutFxLevel::Clean) {
                        SpawnShards({b.pos.x, kRailY, 0.0f},
                                    (mShieldTimer > 0.0f) ? math3d::Vec3{1.42f, 1.12f, 0.16f} : kLightningBlue,
                                    4, 0.55f);
                    }
                } else {
                    b.alive = false;
                    --aliveBefore;
                    mRailFlash = std::max(mRailFlash, 0.55f);
                    if (mFxLevel != BreakoutFxLevel::Clean) {
                        SpawnShards(b.pos, kLightningBlue, 6, 0.70f);
                    }
                    break;
                }
            }

            for (int bi = 0; bi < static_cast<int>(mBricks.size()); ++bi) {
                Brick& br = mBricks[bi];
                if (!br.alive) continue;
                float hw = br.size.x * 0.5f + b.radius * 0.85f;
                float hh = br.size.y * 0.5f + b.radius * 0.85f;
                float dx = b.pos.x - br.pos.x;
                float dy = b.pos.y - br.pos.y;
                if (std::fabs(dx) < hw && std::fabs(dy) < hh) {
                    b.flash = 0.85f;
                    if (b.fireballTimer <= 0.0f) {
                        float overlapX = hw - std::fabs(dx);
                        float overlapY = hh - std::fabs(dy);
                        if (overlapX < overlapY) {
                            b.vel.x = (dx >= 0.0f) ? std::fabs(b.vel.x) : -std::fabs(b.vel.x);
                            b.pos.x += (dx >= 0.0f ? overlapX : -overlapX);
                        } else {
                            b.vel.y = (dy >= 0.0f) ? std::fabs(b.vel.y) : -std::fabs(b.vel.y);
                            b.pos.y += (dy >= 0.0f ? overlapY : -overlapY);
                        }
                    }
                    HitBrick(bi, wantSpd, time, palA, palB, palC, palD, false, true);
                    if (b.fireballTimer <= 0.0f) break;
                }
            }
            if (!b.alive) break;
        }

        b.trailTimer += safeDt;
        if (b.trailTimer >= 0.008f) {
            b.trailTimer = 0.0f;
            b.trailHead = (b.trailHead + kTrailLen - 1) % kTrailLen;
            b.trail[b.trailHead] = b.pos;
        }
    }

    mActiveBallCount = 0;
    for (int i = 0; i < kMaxBalls; ++i) {
        if (mBalls[i].alive) ++mActiveBallCount;
    }
    while (mActiveBallCount < mBaseBallCount) {
        float ang = 1.570796f + mRng.range(-0.62f, 0.62f);
        SpawnBall({mPaddleX, kPaddleY + 0.85f, 0.0f},
                  {std::cos(ang) * baseSpeed, std::sin(ang) * baseSpeed, 0.0f},
                  mActiveBallCount);
        ++mActiveBallCount;
    }

    for (auto& lb : mBolts) lb.life += safeDt;
    mBolts.erase(
        std::remove_if(mBolts.begin(), mBolts.end(), [](const LightningBolt& b) { return b.life >= b.maxLife; }),
        mBolts.end());

    for (auto& s : mShards) {
        s.pos = s.pos + s.vel * safeDt;
        s.vel.y -= 14.0f * safeDt;
        s.vel = s.vel * 0.990f;
        s.rot = s.rot + s.angVel * safeDt;
        s.life += safeDt;
    }
    mShards.erase(
        std::remove_if(mShards.begin(), mShards.end(), [](const ShatterShard& s) { return s.life >= s.maxLife; }),
        mShards.end());

    for (auto& r : mRings) {
        r.life += safeDt;
        float u = math3d::clamp(r.life / std::max(r.maxLife, 0.01f), 0.0f, 1.0f);
        r.radius = math3d::lerp(0.35f, r.maxRadius, 1.0f - (1.0f - u) * (1.0f - u));
    }
    mRings.erase(
        std::remove_if(mRings.begin(), mRings.end(), [](const ShockRing& r) { return r.life >= r.maxLife; }),
        mRings.end());

    BuildInstances(time, audioBass, palA, palB, palC, palD);
}

void BreakoutScene::BuildInstances(float time, float audioBass,
                                   const math3d::Vec3& palA, const math3d::Vec3& palB,
                                   const math3d::Vec3& palC, const math3d::Vec3& palD) {
    mOpaqueCubes.clear();
    mAdditiveCubes.clear();

    // 1. Mixed-Size 3D Jewelled Bricks (1x1, 2x1, 2x2 Giant Armor, 3x1 Long Bar)
    for (size_t i = 0; i < mBricks.size(); ++i) {
        const Brick& b = mBricks[i];
        if (!b.alive) continue;

        float waveScale = (b.spawnAnim > 0.0f) ? math3d::clamp(1.0f - b.spawnAnim * 0.7f, 0.15f, 1.0f) : 1.0f;
        math3d::Vec3 col = EvalColor(b.colorIdx, static_cast<float>(b.row) * 0.12f, time, palA, palB, palC, palD);
        float glow = 1.02f + audioBass * 0.08f;
        math3d::Vec3 pos = b.pos;
        math3d::Vec3 scale = b.size * waveScale;

        if (b.bounce > 0.0f) {
            scale.x *= (1.0f + b.bounce * 0.14f);
            scale.y *= (1.0f - b.bounce * 0.28f);
        }
        if (b.shake > 0.0f) {
            pos.x += std::sin(time * 75.0f + static_cast<float>(i)) * 0.06f * b.shake;
        }

        if (b.kind == BrickKind::Bomb) {
            float p = 0.5f + 0.5f * std::sin(time * 9.0f + static_cast<float>(i));
            col = math3d::lerp({1.24f, 0.18f, 0.34f}, {1.34f, 0.82f, 0.12f}, p);
            glow = 1.14f + 0.18f * p;
            scale = scale * (1.0f + 0.04f * p);
        } else if (b.kind == BrickKind::Split) {
            float p = 0.5f + 0.5f * std::cos(time * 8.0f + static_cast<float>(i));
            col = math3d::lerp({0.06f, 1.12f, 1.38f}, {0.68f, 1.28f, 1.48f}, p);
            glow = 1.12f + 0.16f * p;
        } else if (b.kind == BrickKind::Armor) {
            glow = (b.hp > 1) ? 1.12f : 1.02f;
        }

        PushCubeSafe(mOpaqueCubes, MakeCube(pos, scale, {0.0f, 0.0f, 0.0f}, col, 1.0f, 6.0f, glow, b.flash * 0.7f));

        // Bomb/Split emblem orb (only on Bomb and Split bricks, never on regular 2x2 giant blocks)
        if (b.kind == BrickKind::Bomb || b.kind == BrickKind::Split) {
            math3d::Vec3 coreCol = (b.kind == BrickKind::Bomb) ? math3d::Vec3{1.35f, 0.42f, 0.48f}
                                                              : math3d::Vec3{0.45f, 1.35f, 1.55f};
            float rOrb = std::min(scale.x, scale.y) * 0.42f;
            PushCubeSafe(mAdditiveCubes, MakeCube({pos.x, pos.y, pos.z + scale.z * 0.54f},
                                                  {rOrb, rOrb, rOrb}, {0.0f, 0.0f, 0.0f},
                                                  coreCol, 0.85f, 5.0f, 1.18f, b.flash * 0.5f));
        }
    }

    // 2. Electric Cyan AI 3D Paddle (strictly level horizontal rail glide, widens on WidePaddle buff)
    math3d::Vec3 paddleCol = (mLaserModeTimer > 0.0f) ? math3d::Vec3{0.10f, 1.30f, 1.10f}
                          : ((mWidePaddleTimer > 0.0f) ? math3d::Vec3{0.16f, 1.32f, 0.65f}
                          : math3d::Vec3{0.04f, 1.02f, 1.32f});
    PushCubeSafe(mOpaqueCubes, MakeCube(
        {mPaddleX, kPaddleY, 0.0f},
        {mPaddleWidth, 0.62f, 1.06f},
        {0.0f, 0.0f, 0.0f},
        paddleCol, 1.0f, 6.0f, 1.04f + mPaddleFlash * 0.30f, mPaddleFlash * 0.7f));
    for (int side = -1; side <= 1; side += 2) {
        float capX = mPaddleX + static_cast<float>(side) * (mPaddleWidth * 0.47f);
        math3d::Vec3 capCol = (mLaserModeTimer > 0.0f) ? math3d::Vec3{0.12f, 1.40f, 0.92f}
                                                       : math3d::Vec3{0.35f, 1.25f, 1.42f};
        PushCubeSafe(mAdditiveCubes, MakeCube(
            {capX, kPaddleY + (mLaserModeTimer > 0.0f ? 0.24f : 0.0f), 0.10f},
            {0.40f, (mLaserModeTimer > 0.0f ? 0.92f : 0.62f), 1.15f},
            {0.0f, 0.0f, 0.0f},
            capCol, 0.80f, 2.0f, 1.25f, mPaddleFlash * 0.6f));
    }

    // 3. Bottom Shield Rail (Gold-Cyan Plasma Shield when mShieldTimer > 0)
    bool shieldOn = (mShieldTimer > 0.0f);
    math3d::Vec3 railBase = shieldOn
                          ? math3d::Vec3{1.42f, 1.14f, 0.20f}
                          : ((mBackdropStyle == BreakoutBackdropStyle::SynthSubtle)
                             ? math3d::Vec3{0.85f, 0.14f, 0.72f}
                             : math3d::Vec3{0.08f, 0.82f, 1.18f});
    math3d::Vec3 railCol = math3d::lerp(railBase, {1.25f, 1.38f, 1.48f}, mRailFlash * 0.65f);
    PushCubeSafe(mAdditiveCubes, MakeCube(
        {0.0f, kRailY, -0.1f},
        {kHalfW * 2.06f, (shieldOn ? 0.18f : 0.08f) + mRailFlash * 0.07f, 0.14f},
        {0.0f, 0.0f, 0.0f},
        railCol, shieldOn ? 0.92f : 0.72f, 2.0f, (shieldOn ? 1.38f : 0.95f) + mRailFlash * 0.45f, mRailFlash * 0.4f));

    // 4. Clean Thin Cool-Cyan Arena Frame
    math3d::Vec3 borderCol = (mBackdropStyle == BreakoutBackdropStyle::SynthSubtle)
                           ? math3d::Vec3{0.42f, 0.12f, 0.68f}
                           : math3d::Vec3{0.08f, 0.56f, 0.96f};
    PushCubeSafe(mAdditiveCubes, MakeCube({-kHalfW - 0.14f, 0.1f, 0.0f}, {0.10f, kHalfH * 2.02f, 0.14f}, {0.0f, 0.0f, 0.0f}, borderCol, 0.48f, 2.0f, 0.85f, 0.0f));
    PushCubeSafe(mAdditiveCubes, MakeCube({ kHalfW + 0.14f, 0.1f, 0.0f}, {0.10f, kHalfH * 2.02f, 0.14f}, {0.0f, 0.0f, 0.0f}, borderCol, 0.48f, 2.0f, 0.85f, 0.0f));
    PushCubeSafe(mAdditiveCubes, MakeCube({0.0f, kHalfH + 0.14f, 0.0f}, {kHalfW * 2.03f, 0.10f, 0.14f}, {0.0f, 0.0f, 0.0f}, borderCol, 0.48f, 2.0f, 0.85f, 0.0f));

    // 5. Compact 3D Tesla Lightning Spheres + Subtle Micro-Arc + Sleek Jagged Electric Trail
    int trailSteps = (mTrailStyle == BreakoutTrailStyle::Short) ? 6
                   : ((mTrailStyle == BreakoutTrailStyle::Long) ? kTrailLen : 10);
    for (int i = 0; i < kMaxBalls; ++i) {
        const Ball& b = mBalls[i];
        if (!b.alive) continue;

        bool isFire = (b.fireballTimer > 0.0f);
        math3d::Vec3 sphereCol   = isFire ? math3d::Vec3{1.52f, 0.42f, 0.08f} : math3d::Vec3{0.10f, 0.72f, 1.55f};
        math3d::Vec3 arcCol      = isFire ? math3d::Vec3{2.05f, 1.05f, 0.25f} : math3d::Vec3{0.65f, 1.40f, 2.15f};
        math3d::Vec3 tailHeadCol = isFire ? math3d::Vec3{1.75f, 0.82f, 0.16f} : math3d::Vec3{0.48f, 1.25f, 2.00f};
        math3d::Vec3 tailEndCol  = isFire ? math3d::Vec3{1.15f, 0.20f, 0.06f} : math3d::Vec3{0.08f, 0.52f, 1.55f};

        // A. Compact Opaque 3D Tesla Lightning Sphere
        float dBall = b.radius * (isFire ? 2.10f : 1.90f);
        float visR = dBall * 0.5f;
        float ballSeed = b.huePhase + static_cast<float>(i) * 1.37f;
        PushCubeSafe(mOpaqueCubes, MakeCube(
            {b.pos.x, b.pos.y, b.pos.z + 0.36f},
            {dBall, dBall, dBall},
            {ballSeed, 0.0f, 0.0f},
            sphereCol, 1.0f, 4.0f, isFire ? 1.18f : 1.08f, b.flash * 0.65f));

        // B. Sleek Single-Strand Jagged Electric Lightning Tail
        uint32_t tailTick = static_cast<uint32_t>(time * 24.0f) + static_cast<uint32_t>(i) * 97u;
        math3d::Vec3 primaryPts[kTrailLen + 1]{};
        primaryPts[0] = {b.pos.x, b.pos.y, b.pos.z + 0.24f};

        int totalPts = std::min(trailSteps, kTrailLen);
        for (int t = 1; t < totalPts; ++t) {
            int slot = (b.trailHead + t - 1) % kTrailLen;
            math3d::Vec3 pt = {b.trail[slot].x, b.trail[slot].y, b.pos.z + 0.24f};
            math3d::Vec3 prev = (t == 1) ? primaryPts[0] : math3d::Vec3{
                b.trail[(b.trailHead + t - 2) % kTrailLen].x,
                b.trail[(b.trailHead + t - 2) % kTrailLen].y,
                b.pos.z + 0.24f
            };
            math3d::Vec3 dir = prev - pt;
            float dLen = std::sqrt(dir.x * dir.x + dir.y * dir.y);
            math3d::Vec3 perp = (dLen > 0.005f) ? math3d::Vec3{-dir.y / dLen, dir.x / dLen, 0.0f}
                                               : math3d::Vec3{1.0f, 0.0f, 0.0f};
            float u = static_cast<float>(t) / static_cast<float>(totalPts);
            float amp = 0.075f * (1.0f - u * 0.35f);
            float n1 = (HashUnit(tailTick * 131u + static_cast<uint32_t>(t) * 17u) * 2.0f - 1.0f);
            float sign = (t & 1) ? 1.0f : -1.0f;
            primaryPts[t] = pt + perp * ((0.55f * sign + 0.65f * n1) * amp);
        }

        for (int t = 0; t < totalPts - 1; ++t) {
            float u = static_cast<float>(t) / static_cast<float>(std::max(1, totalPts - 1));
            float fade = (1.0f - u) * (1.0f - u * 0.45f);
            math3d::Vec3 segCol = math3d::lerp(tailHeadCol, tailEndCol, u);
            float thick = math3d::lerp(0.042f, 0.012f, u);
            PushBoltSeg(mAdditiveCubes, primaryPts[t], primaryPts[t + 1],
                        thick, segCol, fade * 0.72f, 1.32f * (1.0f - u * 0.35f), 0.48f * (1.0f - u));
        }

        // C. Single Subtle Surface-Hugging Corona Micro-Arc
        uint32_t arcTick = static_cast<uint32_t>(time * 22.0f) + static_cast<uint32_t>(i) * 53u;
        float arcZ = b.pos.z + 0.44f;
        uint32_t hBase = arcTick * 193u;
        float a0 = HashUnit(hBase) * 6.28318f + time * 3.2f;
        float span = 0.65f + HashUnit(hBase + 1u) * 0.45f;
        float a2 = a0 + ((i & 1) ? -span : span);
        float a1 = math3d::lerp(a0, a2, 0.50f) + (HashUnit(hBase + 2u) - 0.5f) * 0.22f;
        float rMid = visR * (1.10f + HashUnit(hBase + 3u) * 0.08f);
        math3d::Vec3 p0{b.pos.x + std::cos(a0) * visR * 0.96f, b.pos.y + std::sin(a0) * visR * 0.96f, arcZ};
        math3d::Vec3 p1{b.pos.x + std::cos(a1) * rMid,         b.pos.y + std::sin(a1) * rMid,         arcZ};
        math3d::Vec3 p2{b.pos.x + std::cos(a2) * visR * 0.96f, b.pos.y + std::sin(a2) * visR * 0.96f, arcZ};
        PushBoltSeg(mAdditiveCubes, p0, p1, 0.024f, arcCol, 0.62f, 1.30f, 0.50f);
        PushBoltSeg(mAdditiveCubes, p1, p2, 0.024f, arcCol, 0.62f, 1.30f, 0.50f);
    }

    // 6. Active Twin Laser Bullets (strictly only when Laser buff caught!)
    for (const auto& ls : mLasers) {
        if (!ls.active) continue;
        PushCubeSafe(mAdditiveCubes, MakeCube(
            ls.pos, {0.20f, 1.45f, 0.20f}, {0.0f, 0.0f, 0.0f},
            ls.color, 0.95f, 2.0f, 1.55f, 0.25f));
    }

    // 7. Catchable Power-Up Treasures (Distinct color-coded rotating capsules + glowing orb core!)
    for (const auto& pu : mPowerUps) {
        if (!pu.active) continue;
        math3d::Vec3 pCol = PowerUpColor(static_cast<int>(pu.kind));
        PushCubeSafe(mAdditiveCubes, MakeCube(
            pu.pos, {1.22f, 0.56f, 0.58f}, {0.25f, pu.spin, pu.spin * 0.4f},
            pCol, 0.92f, 3.0f, 1.35f, 0.18f));
        PushCubeSafe(mAdditiveCubes, MakeCube(
            {pu.pos.x, pu.pos.y, pu.pos.z + 0.18f}, {0.82f, 0.82f, 0.82f}, {0.0f, 0.0f, 0.0f},
            pCol * 1.2f, 0.95f, 5.0f, 1.45f, 0.0f));
    }

    // 8. Jagged Electric Chain Lightning Bolts (style 2 segments + style 5 plasma nodes)
    for (const auto& lb : mBolts) {
        float u = math3d::clamp(lb.life / std::max(lb.maxLife, 0.01f), 0.0f, 1.0f);
        float alpha = (1.0f - u) * 0.95f;
        for (int s = 0; s < 3; ++s) {
            math3d::Vec3 a = lb.pts[s];
            math3d::Vec3 p2 = lb.pts[s + 1];
            math3d::Vec3 mid = (a + p2) * 0.5f;
            math3d::Vec3 diff = p2 - a;
            float len = math3d::length(diff);
            float angZ = std::atan2(diff.y, diff.x);
            PushCubeSafe(mAdditiveCubes, MakeCube(
                mid, {std::max(0.1f, len), 0.13f * (1.0f - u * 0.5f), 0.13f},
                {0.0f, 0.0f, angZ}, lb.color, alpha, 2.0f, 1.65f, 0.45f));
            PushCubeSafe(mAdditiveCubes, MakeCube(
                p2, {0.42f, 0.42f, 0.42f}, {0.0f, 0.0f, 0.0f},
                lb.color, alpha, 5.0f, 1.50f, 0.0f));
        }
    }

    // 9. Gravity Vortex & Frost Nova Sweep Visuals
    if (mVortexTimer > 0.0f) {
        float pulse = 0.85f + 0.25f * std::sin(time * 9.0f);
        PushCubeSafe(mAdditiveCubes, MakeCube(
            mVortexPos, {2.4f * pulse, 2.4f * pulse, 2.4f}, {0.0f, 0.0f, 0.0f},
            {0.10f, 1.28f, 1.42f}, 0.85f, 5.0f, 1.55f, 0.0f));
        for (int k = 0; k < 6; ++k) {
            float ang = time * 6.5f + static_cast<float>(k) * 1.0472f;
            math3d::Vec3 op = mVortexPos + math3d::Vec3{std::cos(ang) * 1.6f, std::sin(ang) * 1.4f, 0.25f};
            PushCubeSafe(mAdditiveCubes, MakeCube(
                op, {0.72f, 0.72f, 0.72f}, {0.0f, 0.0f, 0.0f},
                (k & 1) ? math3d::Vec3{1.35f, 1.12f, 0.18f} : math3d::Vec3{0.15f, 1.35f, 1.50f},
                0.88f, 5.0f, 1.45f, 0.0f));
        }
    }

    if (mFrostWaveActive) {
        PushCubeSafe(mAdditiveCubes, MakeCube(
            {0.0f, mFrostWaveY, 0.25f}, {kHalfW * 2.0f, 0.34f, 0.30f}, {0.0f, 0.0f, 0.0f},
            {0.42f, 1.40f, 1.58f}, 0.90f, 2.0f, 1.55f, 0.4f));
    }

    // 10. Thin Bomb Shockwave Rings Only
    for (const auto& r : mRings) {
        float u = math3d::clamp(r.life / std::max(r.maxLife, 0.01f), 0.0f, 1.0f);
        float alpha = (1.0f - u) * 0.42f;
        float thick = math3d::lerp(0.09f, 0.02f, u);
        float len = r.radius * 2.0f;
        PushCubeSafe(mAdditiveCubes, MakeCube({r.pos.x, r.pos.y + r.radius, 0.2f}, {len, thick, thick}, {0.0f, 0.0f, 0.0f}, r.color, alpha, 2.0f, 1.05f, 0.1f));
        PushCubeSafe(mAdditiveCubes, MakeCube({r.pos.x, r.pos.y - r.radius, 0.2f}, {len, thick, thick}, {0.0f, 0.0f, 0.0f}, r.color, alpha, 2.0f, 1.05f, 0.1f));
        PushCubeSafe(mAdditiveCubes, MakeCube({r.pos.x - r.radius, r.pos.y, 0.2f}, {thick, len, thick}, {0.0f, 0.0f, 0.0f}, r.color, alpha, 2.0f, 1.05f, 0.1f));
        PushCubeSafe(mAdditiveCubes, MakeCube({r.pos.x + r.radius, r.pos.y, 0.2f}, {thick, len, thick}, {0.0f, 0.0f, 0.0f}, r.color, alpha, 2.0f, 1.05f, 0.1f));
    }

    // 11. Per-Brick True Multi-Colored 3D Shatter Shards
    for (const auto& s : mShards) {
        float u = math3d::clamp(s.life / std::max(s.maxLife, 0.01f), 0.0f, 1.0f);
        float alpha = (1.0f - u * u) * 0.85f;
        float sz = s.size * (1.0f - 0.35f * u);
        PushCubeSafe(mAdditiveCubes, MakeCube(
            s.pos, {sz, sz, sz}, s.rot, s.color, alpha, 3.0f, 1.15f, (1.0f - u) * 0.22f));
    }
}

void BreakoutScene::GetExplosionBursts(math3d::Vec4 out[kMaxBursts]) const {
    for (int i = 0; i < kMaxBursts; ++i) {
        out[i] = {mBursts[i].x, mBursts[i].y, mBursts[i].age, mBursts[i].intensity};
    }
}
