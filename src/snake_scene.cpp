#include "snake_scene.h"
#include <algorithm>
#include <cmath>

namespace {

static const math3d::Vec3 kSnakeClassicColors[8] = {
    {0.05f, 1.00f, 1.20f}, // Cyan
    {1.20f, 0.16f, 0.72f}, // Hot Magenta
    {1.18f, 0.88f, 0.08f}, // Laser Gold
    {0.15f, 1.18f, 0.42f}, // Neon Emerald
    {0.35f, 0.45f, 1.25f}, // Cobalt
    {1.22f, 0.36f, 0.10f}, // Solar Orange
    {0.82f, 0.18f, 1.22f}, // Electric Violet
    {1.15f, 0.14f, 0.28f}  // Crimson
};

math3d::Vec3 EvalSnakePalette(float t, const math3d::Vec3& a, const math3d::Vec3& b,
                              const math3d::Vec3& c, const math3d::Vec3& d) {
    return math3d::evalPalette4(t, a, b, c, d);
}

} // namespace

void SnakeScene::Init(uint32_t seed) {
    mRng = math3d::Rng(seed ? seed : 0x5A4CE123u);
    mOpaqueCubes.reserve(1024);
    mAdditiveCubes.reserve(256);
    mShards.reserve(600);
    ResetArena();
}

void SnakeScene::ResetArena() {
    mShards.clear();
    for (int i = 0; i < TetrisScene::kMaxClearBursts; ++i) mBursts[i] = ClearBurstEvent{};
    mTotalScore = 0;
    mCameraShake = 0.0f;
    mBloomPulse = 0.0f;
    for (int i = 0; i < kMaxSnakes; ++i) {
        mSnakes[i] = Snake{};
    }
    for (int i = 0; i < mSnakeCount; ++i) {
        SpawnSnake(i);
    }
    for (int i = 0; i < kMaxOrbs; ++i) {
        SpawnOrb(i);
    }
}

void SnakeScene::SetSnakeCount(int count) {
    mSnakeCount = std::max(2, std::min(kMaxSnakes, count));
    for (int i = 0; i < mSnakeCount; ++i) {
        if (!mSnakes[i].alive && mSnakes[i].respawnTimer <= 0.0f) {
            SpawnSnake(i);
        }
    }
    for (int i = mSnakeCount; i < kMaxSnakes; ++i) {
        mSnakes[i].alive = false;
    }
}

const char* SnakeScene::GetColorModeName() const {
    switch (mColorMode) {
        case TetrisColorMode::ClassicNeon: return "CLASSIC NEON";
        case TetrisColorMode::PaletteSync: return "PALETTE SYNC";
        default:                           return "HYBRID BLEND";
    }
}

void SnakeScene::Mutate(uint32_t seed) {
    mRng = math3d::Rng(seed * 1103515245u + 12345u);
    mSpeedScale = mRng.range(0.85f, 1.35f);
    mColorPhase = mRng.nextFloat();
}

math3d::Vec3 SnakeScene::CellToWorld(float gx, float gy, float gz) const {
    return {
        (gx + 0.5f) - static_cast<float>(kCols) * 0.5f,
        (gy + 0.5f) - static_cast<float>(kRows) * 0.5f,
        gz
    };
}

bool SnakeScene::IsOccupied(int gx, int gy, int ignoreSnakeIdx) const {
    if (gx < 0 || gx >= kCols || gy < 0 || gy >= kRows) return true;
    for (int i = 0; i < mSnakeCount; ++i) {
        if (i == ignoreSnakeIdx || !mSnakes[i].alive) continue;
        for (const GridPt& pt : mSnakes[i].body) {
            if (pt.x == gx && pt.y == gy) return true;
        }
    }
    if (ignoreSnakeIdx >= 0 && ignoreSnakeIdx < mSnakeCount && mSnakes[ignoreSnakeIdx].alive) {
        const auto& b = mSnakes[ignoreSnakeIdx].body;
        // Allow moving onto own tail tip (last element) since it moves away
        for (size_t k = 0; k + 1 < b.size(); ++k) {
            if (b[k].x == gx && b[k].y == gy) return true;
        }
    }
    return false;
}

void SnakeScene::SpawnSnake(int idx) {
    Snake& s = mSnakes[idx];
    s.body.clear();
    s.prevBody.clear();

    static const int kDirs[4][2] = {{1, 0}, {-1, 0}, {0, 1}, {0, -1}};
    int sx = 4 + static_cast<int>(mRng.nextU32() % static_cast<uint32_t>(kCols - 8));
    int sy = 3 + static_cast<int>(mRng.nextU32() % static_cast<uint32_t>(kRows - 6));
    int d = static_cast<int>(mRng.nextU32() % 4u);

    for (int tries = 0; tries < 24; ++tries) {
        if (!IsOccupied(sx, sy) && !IsOccupied(sx - kDirs[d][0], sy - kDirs[d][1])) break;
        sx = 3 + static_cast<int>(mRng.nextU32() % static_cast<uint32_t>(kCols - 6));
        sy = 3 + static_cast<int>(mRng.nextU32() % static_cast<uint32_t>(kRows - 6));
        d = static_cast<int>(mRng.nextU32() % 4u);
    }

    s.alive = true;
    s.dirX = kDirs[d][0];
    s.dirY = kDirs[d][1];
    for (int k = 0; k < 5; ++k) {
        int px = std::max(1, std::min(kCols - 2, sx - s.dirX * k));
        int py = std::max(1, std::min(kRows - 2, sy - s.dirY * k));
        s.body.push_back({px, py});
    }
    s.prevBody = s.body;
    s.stepTimer = 0.0f;
    s.stepInterval = mRng.range(0.072f, 0.105f) / mSpeedScale;
    s.respawnTimer = 0.0f;
    s.hue = static_cast<float>(idx) / 8.0f;
    s.flash = 0.8f;
    s.pendingGrow = 0;
}

void SnakeScene::SpawnOrb(int idx) {
    EnergyOrb& orb = mOrbs[idx];
    for (int tries = 0; tries < 30; ++tries) {
        int ox = static_cast<int>(mRng.nextU32() % static_cast<uint32_t>(kCols));
        int oy = static_cast<int>(mRng.nextU32() % static_cast<uint32_t>(kRows));
        if (!IsOccupied(ox, oy)) {
            orb.x = ox;
            orb.y = oy;
            break;
        }
    }
    orb.hue = mRng.nextFloat();
    orb.phase = mRng.range(0.0f, math3d::kTwoPi);
}

void SnakeScene::SpawnShards(float wx, float wy, const math3d::Vec3& col, int count, float spdMul) {
    if (mShards.size() >= 600) return;
    for (int i = 0; i < count; ++i) {
        ShatterShard s;
        s.pos = {wx + mRng.range(-0.22f, 0.22f), wy + mRng.range(-0.22f, 0.22f), mRng.range(-0.2f, 0.4f)};
        s.vel = {
            mRng.range(-10.0f, 10.0f) * spdMul,
            mRng.range(-7.0f, 11.0f) * spdMul,
            mRng.range(3.0f, 13.0f) * spdMul
        };
        s.rot = {mRng.range(0.0f, 6.28f), mRng.range(0.0f, 6.28f), mRng.range(0.0f, 6.28f)};
        s.angVel = {mRng.range(-13.0f, 13.0f), mRng.range(-13.0f, 13.0f), mRng.range(-13.0f, 13.0f)};
        s.color = col;
        s.size = mRng.range(0.24f, 0.48f);
        s.life = 0.0f;
        s.maxLife = mRng.range(0.7f, 1.3f);
        mShards.push_back(s);
    }
}

void SnakeScene::PushBurst(float worldY, float intensity, float hue) {
    mBursts[mNextBurstSlot] = {worldY, 0.0f, intensity, hue};
    mNextBurstSlot = (mNextBurstSlot + 1) % TetrisScene::kMaxClearBursts;
}

void SnakeScene::ExplodeSnake(int idx, const math3d::Vec3& col) {
    Snake& s = mSnakes[idx];
    if (!s.alive) return;
    for (size_t k = 0; k < s.body.size(); ++k) {
        math3d::Vec3 wp = CellToWorld(static_cast<float>(s.body[k].x), static_cast<float>(s.body[k].y));
        SpawnShards(wp.x, wp.y, col, 2, 1.1f);
        if (k == 0) PushBurst(wp.y, 1.25f, s.hue);
    }
    s.alive = false;
    s.respawnTimer = 0.45f;
    mCameraShake = std::max(mCameraShake, 0.22f);
    mBloomPulse = std::min(2.0f, mBloomPulse + 0.65f);
}

void SnakeScene::TriggerBurstAll() {
    int best = -1;
    size_t bestLen = 0;
    for (int i = 0; i < mSnakeCount; ++i) {
        if (mSnakes[i].alive && mSnakes[i].body.size() >= bestLen) {
            bestLen = mSnakes[i].body.size();
            best = i;
        }
    }
    if (best >= 0) {
        ExplodeSnake(best, kSnakeClassicColors[best % 8]);
    }
}

void SnakeScene::StepSnake(int idx, const math3d::Vec3& col) {
    Snake& s = mSnakes[idx];
    if (!s.alive || s.body.empty()) return;

    s.prevBody = s.body;
    GridPt head = s.body[0];

    // Evaluate 3 forward/turn directions (never 180-reverse)
    struct Cand { int dx, dy; float score; };
    Cand cands[3] = {
        {s.dirX, s.dirY, -1e6f},
        {-s.dirY, s.dirX, -1e6f},
        {s.dirY, -s.dirX, -1e6f}
    };

    int bestIdx = -1;
    float bestScore = -1e8f;
    for (int i = 0; i < 3; ++i) {
        int nx = head.x + cands[i].dx;
        int ny = head.y + cands[i].dy;
        if (IsOccupied(nx, ny, idx)) continue;

        // 2-step lookahead freedom score
        int freeNeighbors = 0;
        static const int kNbr[4][2] = {{1,0},{-1,0},{0,1},{0,-1}};
        for (int n = 0; n < 4; ++n) {
            if (!IsOccupied(nx + kNbr[n][0], ny + kNbr[n][1], idx)) ++freeNeighbors;
        }

        // Nearest energy orb Manhattan distance
        int minDist = 999;
        for (int o = 0; o < kMaxOrbs; ++o) {
            int d = std::abs(nx - mOrbs[o].x) + std::abs(ny - mOrbs[o].y);
            if (d < minDist) minDist = d;
        }

        float sc = static_cast<float>(freeNeighbors) * 6.5f
                 - static_cast<float>(minDist) * 1.35f
                 + ((i == 0) ? 0.45f : 0.0f)
                 + mRng.range(-0.25f, 0.25f);
        if (freeNeighbors == 0) sc -= 50.0f;

        if (sc > bestScore) {
            bestScore = sc;
            bestIdx = i;
        }
    }

    if (bestIdx < 0) {
        ExplodeSnake(idx, col);
        return;
    }

    s.dirX = cands[bestIdx].dx;
    s.dirY = cands[bestIdx].dy;
    GridPt nextHead{head.x + s.dirX, head.y + s.dirY};

    s.body.insert(s.body.begin(), nextHead);
    if (s.pendingGrow > 0) {
        --s.pendingGrow;
    } else {
        s.body.pop_back();
    }

    // Check orb pickup
    for (int o = 0; o < kMaxOrbs; ++o) {
        if (nextHead.x == mOrbs[o].x && nextHead.y == mOrbs[o].y) {
            s.pendingGrow += 2;
            s.flash = 1.0f;
            ++mTotalScore;
            mBloomPulse = std::min(1.6f, mBloomPulse + 0.35f);
            math3d::Vec3 wp = CellToWorld(static_cast<float>(nextHead.x), static_cast<float>(nextHead.y));
            SpawnShards(wp.x, wp.y, col, 6, 0.85f);
            PushBurst(wp.y, 0.65f, s.hue);
            SpawnOrb(o);
            if (s.body.size() >= 34) {
                ExplodeSnake(idx, col);
                return;
            }
        }
    }
}

math3d::Vec3 SnakeScene::EvalSnakeColor(int idx, float segNorm, float time,
                                        const math3d::Vec3& palA, const math3d::Vec3& palB,
                                        const math3d::Vec3& palC, const math3d::Vec3& palD) const {
    const math3d::Vec3& classic = kSnakeClassicColors[idx % 8];
    math3d::Vec3 pal = EvalSnakePalette(mSnakes[idx].hue + segNorm * 0.25f + mColorPhase + time * 0.05f,
                                        palA, palB, palC, palD);
    if (mColorMode == TetrisColorMode::ClassicNeon) return classic;
    if (mColorMode == TetrisColorMode::PaletteSync) return pal;
    return math3d::lerp(classic, pal, 0.42f);
}

void SnakeScene::GetClearBursts(math3d::Vec4 out[TetrisScene::kMaxClearBursts]) const {
    for (int i = 0; i < TetrisScene::kMaxClearBursts; ++i) {
        out[i] = {mBursts[i].worldY, mBursts[i].age, mBursts[i].intensity, mBursts[i].hue};
    }
}

void SnakeScene::Update(float dt, float time,
                        const math3d::Vec3& palA, const math3d::Vec3& palB,
                        const math3d::Vec3& palC, const math3d::Vec3& palD) {
    float safeDt = math3d::clamp(dt, 0.0005f, 0.05f);
    mCameraShake = std::max(0.0f, mCameraShake - safeDt * 1.4f);
    mBloomPulse = std::max(0.0f, mBloomPulse - safeDt * 2.2f);
    for (int i = 0; i < TetrisScene::kMaxClearBursts; ++i) mBursts[i].age += safeDt;

    for (int i = 0; i < mSnakeCount; ++i) {
        Snake& s = mSnakes[i];
        if (!s.alive) {
            s.respawnTimer -= safeDt;
            if (s.respawnTimer <= 0.0f) SpawnSnake(i);
            continue;
        }
        s.flash = std::max(0.0f, s.flash - safeDt * 3.0f);
        s.stepTimer += safeDt;
        if (s.stepTimer >= s.stepInterval) {
            s.stepTimer -= s.stepInterval;
            math3d::Vec3 col = EvalSnakeColor(i, 0.0f, time, palA, palB, palC, palD);
            StepSnake(i, col);
        }
    }

    for (size_t i = 0; i < mShards.size();) {
        ShatterShard& sh = mShards[i];
        sh.life += safeDt;
        if (sh.life >= sh.maxLife) {
            mShards[i] = mShards.back();
            mShards.pop_back();
            continue;
        }
        sh.vel.y -= 13.0f * safeDt;
        sh.pos = sh.pos + sh.vel * safeDt;
        sh.rot = sh.rot + sh.angVel * safeDt;
        ++i;
    }

    BuildInstances(time, palA, palB, palC, palD);
}

void SnakeScene::BuildInstances(float time,
                                const math3d::Vec3& palA, const math3d::Vec3& palB,
                                const math3d::Vec3& palC, const math3d::Vec3& palD) {
    mOpaqueCubes.clear();
    mAdditiveCubes.clear();

    auto pushOpaque = [&](const TetrisCubeInstance& inst) {
        if (static_cast<int>(mOpaqueCubes.size()) < kMaxCubes) mOpaqueCubes.push_back(inst);
    };
    auto pushAdd = [&](const TetrisCubeInstance& inst) {
        if (static_cast<int>(mAdditiveCubes.size()) < kMaxCubes) mAdditiveCubes.push_back(inst);
    };

    float boardW = static_cast<float>(kCols);
    float boardH = static_cast<float>(kRows);
    math3d::Vec3 frameCol = EvalSnakePalette(time * 0.08f, palA, palB, palC, palD);

    // Arena boundary rails
    float rt = 0.24f;
    pushOpaque({{-boardW * 0.5f - rt * 0.6f, 0.0f, 0.0f, 1.0f}, {rt, boardH + rt * 2.0f, 1.1f, 2.0f}, {0,0,0,1.35f}, {frameCol.x, frameCol.y, frameCol.z, 0.1f}});
    pushOpaque({{ boardW * 0.5f + rt * 0.6f, 0.0f, 0.0f, 1.0f}, {rt, boardH + rt * 2.0f, 1.1f, 2.0f}, {0,0,0,1.35f}, {frameCol.x, frameCol.y, frameCol.z, 0.1f}});
    pushOpaque({{0.0f, -boardH * 0.5f - rt * 0.6f, 0.0f, 1.0f}, {boardW + rt * 2.0f, rt, 1.1f, 2.0f}, {0,0,0,1.35f}, {frameCol.x, frameCol.y, frameCol.z, 0.1f}});
    pushOpaque({{0.0f,  boardH * 0.5f + rt * 0.6f, 0.0f, 1.0f}, {boardW + rt * 2.0f, rt, 1.1f, 2.0f}, {0,0,0,1.35f}, {frameCol.x, frameCol.y, frameCol.z, 0.1f}});

    // Pulsing 3D Rotating Energy Orbs
    for (int o = 0; o < kMaxOrbs; ++o) {
        const EnergyOrb& orb = mOrbs[o];
        math3d::Vec3 oc = EvalSnakePalette(orb.hue + time * 0.18f, palA, palB, palC, palD);
        float bob = 0.35f + 0.22f * std::sin(time * 4.5f + orb.phase);
        math3d::Vec3 wp = CellToWorld(static_cast<float>(orb.x), static_cast<float>(orb.y), bob);
        float sz = 0.72f + 0.14f * std::sin(time * 6.0f + orb.phase);
        pushOpaque({{wp.x, wp.y, wp.z, 1.0f},
                    {sz, sz, sz, 0.0f},
                    {time * 2.2f + orb.phase, time * 2.8f, time * 1.4f, 1.85f},
                    {oc.x, oc.y, oc.z, 0.28f}});
        pushAdd({{wp.x, wp.y, wp.z, 0.45f},
                 {sz * 1.55f, sz * 1.55f, sz * 1.55f, 1.0f},
                 {-time * 1.5f, time * 1.9f, 0.0f, 1.4f},
                 {oc.x, oc.y, oc.z, 0.1f}});
    }

    // 3D Interpolated Neon Snakes
    for (int i = 0; i < mSnakeCount; ++i) {
        const Snake& s = mSnakes[i];
        if (!s.alive || s.body.empty()) continue;
        float tInterp = math3d::clamp(s.stepTimer / std::max(s.stepInterval, 0.001f), 0.0f, 1.0f);

        for (size_t k = 0; k < s.body.size(); ++k) {
            GridPt cur = s.body[k];
            GridPt prev = (k < s.prevBody.size()) ? s.prevBody[k] : cur;
            float gx = math3d::lerp(static_cast<float>(prev.x), static_cast<float>(cur.x), tInterp);
            float gy = math3d::lerp(static_cast<float>(prev.y), static_cast<float>(cur.y), tInterp);
            float waveZ = 0.25f + 0.32f * std::sin(static_cast<float>(k) * 0.55f - time * 6.5f);
            float segNorm = static_cast<float>(k) / static_cast<float>(std::max<size_t>(s.body.size(), 1));

            math3d::Vec3 col = EvalSnakeColor(i, segNorm, time, palA, palB, palC, palD);
            math3d::Vec3 wp = CellToWorld(gx, gy, waveZ);
            float sz = (k == 0) ? 0.98f : math3d::lerp(0.88f, 0.52f, segNorm);
            float glow = (k == 0) ? (1.75f + s.flash) : (1.15f + s.flash * 0.7f);

            pushOpaque({{wp.x, wp.y, wp.z, 1.0f},
                        {sz, sz, sz * 0.95f, 0.0f},
                        {0.0f, 0.0f, 0.0f, glow},
                        {col.x, col.y, col.z, (k == 0 ? 0.35f : s.flash * 0.5f)}});
        }
    }

    // Tumbling 3D Crystal Shatter Shards
    for (const ShatterShard& sh : mShards) {
        float u = sh.life / sh.maxLife;
        float fade = 1.0f - u * u;
        float sc = sh.size * (1.0f - 0.3f * u);
        pushOpaque({{sh.pos.x, sh.pos.y, sh.pos.z, fade},
                    {sc, sc * 0.75f, sc * 0.85f, 3.0f},
                    {sh.rot.x, sh.rot.y, sh.rot.z, 1.85f * fade},
                    {sh.color.x, sh.color.y, sh.color.z, (1.0f - u) * 0.4f}});
    }
}
