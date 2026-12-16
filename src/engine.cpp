#include "engine.h"
#include "gl_loader.h"
#include "shaders.h"
#include "shaders_extra.h"
#include "shaders_aquarium.h"
#include "shaders_kaleidoscope.h"
#include "shaders_garden.h"
#include "shaders_christmas.h"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <vector>

namespace {

struct GpuParticle {
    float posLife[4];
    float velSize[4];
    float colorSeed[4];
    float extra[4];
};

struct RenderTarget {
    GLuint fbo = 0;
    GLuint tex = 0;
    int w = 0;
    int h = 0;
};

GLuint CompileShaderParts(GLenum type, const char* const* parts, int count, const char* label, std::string& outError) {
    GLuint s = glCreateShader(type);
    glShaderSource(s, count, parts, nullptr);
    glCompileShader(s);
    GLint ok = 0;
    glGetShaderiv(s, GL_COMPILE_STATUS, &ok);
    if (!ok) {
        GLint len = 0;
        glGetShaderiv(s, GL_INFO_LOG_LENGTH, &len);
        std::string log(len > 1 ? len : 1, '\0');
        glGetShaderInfoLog(s, len, nullptr, &log[0]);
        outError = std::string("Shader compile error [") + label + "]:\n" + log;
        glDeleteShader(s);
        return 0;
    }
    return s;
}

GLuint LinkProgram(GLuint* shaders, int count, const char* label, std::string& outError) {
    GLuint p = glCreateProgram();
    for (int i = 0; i < count; ++i) glAttachShader(p, shaders[i]);
    glLinkProgram(p);
    for (int i = 0; i < count; ++i) glDeleteShader(shaders[i]);

    GLint ok = 0;
    glGetProgramiv(p, GL_LINK_STATUS, &ok);
    if (!ok) {
        GLint len = 0;
        glGetProgramiv(p, GL_INFO_LOG_LENGTH, &len);
        std::string log(len > 1 ? len : 1, '\0');
        glGetProgramInfoLog(p, len, nullptr, &log[0]);
        outError = std::string("Program link error [") + label + "]:\n" + log;
        glDeleteProgram(p);
        return 0;
    }
    return p;
}

GLuint BuildFullscreenProgram(const char* fsParts[], int fsCount, const char* label, std::string& outError) {
    const char* vsParts[] = { shaders::kGLSLHeader, shaders::kFullscreenVS };
    GLuint vs = CompileShaderParts(GL_VERTEX_SHADER, vsParts, 2, label, outError);
    if (!vs) return 0;
    GLuint fs = CompileShaderParts(GL_FRAGMENT_SHADER, fsParts, fsCount, label, outError);
    if (!fs) {
        glDeleteShader(vs);
        return 0;
    }
    GLuint pair[2] = { vs, fs };
    return LinkProgram(pair, 2, label, outError);
}

bool AllocRenderTarget(RenderTarget& rt, int w, int h) {
    rt.w = std::max(w, 16);
    rt.h = std::max(h, 16);

    glGenTextures(1, &rt.tex);
    glBindTexture(GL_TEXTURE_2D, rt.tex);
    // Use 4-byte/px R11F_G11F_B10F to cut Intel Iris Xe memory bandwidth in half
    glTexImage2D(GL_TEXTURE_2D, 0, GL_R11F_G11F_B10F, rt.w, rt.h, 0, GL_RGB, GL_FLOAT, nullptr);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);

    glGenFramebuffers(1, &rt.fbo);
    glBindFramebuffer(GL_FRAMEBUFFER, rt.fbo);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, rt.tex, 0);
    GLenum status = glCheckFramebufferStatus(GL_FRAMEBUFFER);
    if (status != GL_FRAMEBUFFER_COMPLETE) {
        glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA16F, rt.w, rt.h, 0, GL_RGBA, GL_FLOAT, nullptr);
        glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, rt.tex, 0);
        status = glCheckFramebufferStatus(GL_FRAMEBUFFER);
    }
    glBindTexture(GL_TEXTURE_2D, 0);

    glViewport(0, 0, rt.w, rt.h);
    glClearColor(0.0f, 0.0f, 0.0f, 0.0f);
    glClear(GL_COLOR_BUFFER_BIT);
    glBindFramebuffer(GL_FRAMEBUFFER, 0);

    return status == GL_FRAMEBUFFER_COMPLETE;
}

void FreeRenderTarget(RenderTarget& rt) {
    if (rt.fbo) glDeleteFramebuffers(1, &rt.fbo);
    if (rt.tex) glDeleteTextures(1, &rt.tex);
    rt.fbo = rt.tex = 0;
    rt.w = rt.h = 0;
}

} // namespace

struct GfxImpl {
    HWND hwnd = nullptr;
    HDC hdc = nullptr;
    HGLRC hrc = nullptr;

    GLuint progEnv = 0;
    GLuint progCompute = 0;
    GLuint progParticle = 0;
    GLuint progTrailDecay = 0;
    GLuint progBright = 0;
    GLuint progBlur = 0;
    GLuint progComposite = 0;
    GLuint progTetrisCube = 0;
    GLuint progAquarium = 0;
    GLuint progGarden = 0;
    GLuint progChristmas = 0;

    GLuint emptyVao = 0;
    GLuint particleSsbo = 0;
    GLuint tetrisSsbo = 0;
    GLuint aquariumSsbo = 0;
    GLuint gardenSsbo = 0;
    GLuint christmasSsbo = 0;

    RenderTarget rtScene;
    GLuint sceneDepthTex = 0;
    RenderTarget rtTrail[2];
    RenderTarget rtBloomHalf[2];
    RenderTarget rtBloomQuarter[2];
    int trailPing = 0;

    HudRenderer hud;

    void DestroyFbos() {
        FreeRenderTarget(rtScene);
        if (sceneDepthTex) {
            glDeleteTextures(1, &sceneDepthTex);
            sceneDepthTex = 0;
        }
        FreeRenderTarget(rtTrail[0]);
        FreeRenderTarget(rtTrail[1]);
        FreeRenderTarget(rtBloomHalf[0]);
        FreeRenderTarget(rtBloomHalf[1]);
        FreeRenderTarget(rtBloomQuarter[0]);
        FreeRenderTarget(rtBloomQuarter[1]);
    }

    bool CreateFbos(int rw, int rh) {
        int hw = std::max(rw / 2, 16);
        int hh = std::max(rh / 2, 16);
        int qw = std::max(rw / 4, 16);
        int qh = std::max(rh / 4, 16);

        bool ok = true;
        ok &= AllocRenderTarget(rtScene, rw, rh);

        glGenTextures(1, &sceneDepthTex);
        glBindTexture(GL_TEXTURE_2D, sceneDepthTex);
        glTexImage2D(GL_TEXTURE_2D, 0, GL_DEPTH_COMPONENT24, rtScene.w, rtScene.h, 0, GL_DEPTH_COMPONENT, GL_UNSIGNED_INT, nullptr);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
        glBindTexture(GL_TEXTURE_2D, 0);

        glBindFramebuffer(GL_FRAMEBUFFER, rtScene.fbo);
        glFramebufferTexture2D(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_TEXTURE_2D, sceneDepthTex, 0);
        ok &= (glCheckFramebufferStatus(GL_FRAMEBUFFER) == GL_FRAMEBUFFER_COMPLETE);
        glBindFramebuffer(GL_FRAMEBUFFER, 0);

        ok &= AllocRenderTarget(rtTrail[0], rw, rh);
        ok &= AllocRenderTarget(rtTrail[1], rw, rh);
        ok &= AllocRenderTarget(rtBloomHalf[0], hw, hh);
        ok &= AllocRenderTarget(rtBloomHalf[1], hw, hh);
        ok &= AllocRenderTarget(rtBloomQuarter[0], qw, qh);
        ok &= AllocRenderTarget(rtBloomQuarter[1], qw, qh);
        return ok;
    }
};

EffectsEngine::~EffectsEngine() {
    Shutdown();
}

const char* EffectsEngine::GetBackendName() const {
    return "OpenGL 4.3";
}

bool EffectsEngine::Init(void* nativeHwnd, int width, int height, bool debugGfx, bool enableLiveAudio, std::string& outError) {
    mWidth = std::max(width, 64);
    mHeight = std::max(height, 64);
    ComputeRenderDimensions(mRenderW, mRenderH);

    mGfx = new GfxImpl();
    mGfx->hwnd = reinterpret_cast<HWND>(nativeHwnd);

    if (!gl_loader::CreateModernGLContext(mGfx->hwnd, mGfx->hdc, mGfx->hrc, debugGfx, outError)) {
        delete mGfx;
        mGfx = nullptr;
        return false;
    }

    const char* vendor = reinterpret_cast<const char*>(glGetString(GL_VENDOR));
    const char* renderer = reinterpret_cast<const char*>(glGetString(GL_RENDERER));
    const char* version = reinterpret_cast<const char*>(glGetString(GL_VERSION));
    std::printf("[OpenGL] Vendor  : %s\n", vendor ? vendor : "?");
    std::printf("[OpenGL] Renderer: %s\n", renderer ? renderer : "?");
    std::printf("[OpenGL] Version : %s\n", version ? version : "?");

    {
        const char* fsParts[] = {
            shaders::kGLSLHeader, shaders::kCommonGLSL_A, shaders::kCommonGLSL_B,
            shaders::kEnvironmentFS_Part1, shaders::kEnvironmentFS_Part2,
            shaders::kEnvironmentFS_Part3A, shaders::kEnvironmentFS_Part3B,
            shaders::kEnvironmentFS_Part3C, shaders::kEnvironmentFS_Part3D,
            shaders::kEnvironmentFS_Part3E
        };
        mGfx->progEnv = BuildFullscreenProgram(fsParts, 10, "Environment", outError);
        if (!mGfx->progEnv) { Shutdown(); return false; }
    }
    {
        const char* csParts[] = {
            shaders::kGLSLHeader, shaders::kCommonGLSL_A, shaders::kCommonGLSL_B,
            shaders::kParticleCS_Part1, shaders::kParticleCS_Part2, shaders::kParticleCS_Part3,
            shaders::kParticleCS_Part4A, shaders::kParticleCS_Part4B,
            shaders::kParticleCS_Fireworks, shaders::kParticleCS_Part4C
        };
        GLuint cs = CompileShaderParts(GL_COMPUTE_SHADER, csParts, 10, "ParticleCompute", outError);
        if (!cs) { Shutdown(); return false; }
        mGfx->progCompute = LinkProgram(&cs, 1, "ParticleCompute", outError);
        if (!mGfx->progCompute) { Shutdown(); return false; }
    }
    {
        const char* vsParts[] = { shaders::kGLSLHeader, shaders::kCommonGLSL_A, shaders::kCommonGLSL_B, shaders::kParticleVS };
        const char* fsParts[] = { shaders::kGLSLHeader, shaders::kCommonGLSL_A, shaders::kCommonGLSL_B, shaders::kParticleFS };
        GLuint vs = CompileShaderParts(GL_VERTEX_SHADER, vsParts, 4, "ParticleVS", outError);
        if (!vs) { Shutdown(); return false; }
        GLuint fs = CompileShaderParts(GL_FRAGMENT_SHADER, fsParts, 4, "ParticleFS", outError);
        if (!fs) { glDeleteShader(vs); Shutdown(); return false; }
        GLuint pair[2] = { vs, fs };
        mGfx->progParticle = LinkProgram(pair, 2, "ParticleRender", outError);
        if (!mGfx->progParticle) { Shutdown(); return false; }
    }
    {
        const char* fsParts[] = { shaders::kGLSLHeader, shaders::kCommonGLSL_A, shaders::kCommonGLSL_B, shaders::kTrailDecayFS };
        mGfx->progTrailDecay = BuildFullscreenProgram(fsParts, 4, "TrailDecay", outError);
        if (!mGfx->progTrailDecay) { Shutdown(); return false; }
    }
    {
        const char* fsParts[] = { shaders::kGLSLHeader, shaders::kCommonGLSL_A, shaders::kCommonGLSL_B, shaders::kBrightExtractFS };
        mGfx->progBright = BuildFullscreenProgram(fsParts, 4, "BrightExtract", outError);
        if (!mGfx->progBright) { Shutdown(); return false; }
    }
    {
        const char* fsParts[] = { shaders::kGLSLHeader, shaders::kCommonGLSL_A, shaders::kCommonGLSL_B, shaders::kBlurFS };
        mGfx->progBlur = BuildFullscreenProgram(fsParts, 4, "GaussianBlur", outError);
        if (!mGfx->progBlur) { Shutdown(); return false; }
    }
    {
        const char* fsParts[] = { shaders::kGLSLHeader, shaders::kFinalCompositeFS };
        mGfx->progComposite = BuildFullscreenProgram(fsParts, 2, "FinalComposite", outError);
        if (!mGfx->progComposite) { Shutdown(); return false; }
    }
    {
        const char* vsParts[] = { shaders::kGLSLHeader, shaders::kTetrisCubeVS };
        const char* fsParts[] = { shaders::kGLSLHeader, shaders::kCommonGLSL_A, shaders::kCommonGLSL_B, shaders::kTetrisCubeFS };
        GLuint vs = CompileShaderParts(GL_VERTEX_SHADER, vsParts, 2, "TetrisCubeVS", outError);
        if (!vs) { Shutdown(); return false; }
        GLuint fs = CompileShaderParts(GL_FRAGMENT_SHADER, fsParts, 4, "TetrisCubeFS", outError);
        if (!fs) { glDeleteShader(vs); Shutdown(); return false; }
        GLuint pair[2] = { vs, fs };
        mGfx->progTetrisCube = LinkProgram(pair, 2, "TetrisCube", outError);
        if (!mGfx->progTetrisCube) { Shutdown(); return false; }
    }
    {
        const char* vsParts[] = { shaders::kGLSLHeader, shaders::kCommonGLSL_A, shaders::kCommonGLSL_B,
                                  shaders::kAquariumVS_Part1, shaders::kAquariumVS_Part2 };
        const char* fsParts[] = { shaders::kGLSLHeader, shaders::kCommonGLSL_A, shaders::kCommonGLSL_B,
                                  shaders::kAquariumFS };
        GLuint vs = CompileShaderParts(GL_VERTEX_SHADER, vsParts, 5, "AquariumVS", outError);
        if (!vs) { Shutdown(); return false; }
        GLuint fs = CompileShaderParts(GL_FRAGMENT_SHADER, fsParts, 4, "AquariumFS", outError);
        if (!fs) { glDeleteShader(vs); Shutdown(); return false; }
        GLuint pair[2] = { vs, fs };
        mGfx->progAquarium = LinkProgram(pair, 2, "Aquarium", outError);
        if (!mGfx->progAquarium) { Shutdown(); return false; }
    }
    {
        const char* vsParts[] = { shaders::kGLSLHeader, shaders::kCommonGLSL_A, shaders::kCommonGLSL_B,
                                  shaders::kGardenVS_Part1, shaders::kGardenVS_Part2 };
        const char* fsParts[] = { shaders::kGLSLHeader, shaders::kCommonGLSL_A, shaders::kCommonGLSL_B,
                                  shaders::kGardenFS };
        GLuint vs = CompileShaderParts(GL_VERTEX_SHADER, vsParts, 5, "GardenVS", outError);
        if (!vs) { Shutdown(); return false; }
        GLuint fs = CompileShaderParts(GL_FRAGMENT_SHADER, fsParts, 4, "GardenFS", outError);
        if (!fs) { glDeleteShader(vs); Shutdown(); return false; }
        GLuint pair[2] = { vs, fs };
        mGfx->progGarden = LinkProgram(pair, 2, "Garden", outError);
        if (!mGfx->progGarden) { Shutdown(); return false; }
    }
    {
        const char* vsParts[] = { shaders::kGLSLHeader, shaders::kCommonGLSL_A, shaders::kCommonGLSL_B,
                                  shaders::kChristmasVS_Part1, shaders::kChristmasVS_Part2, shaders::kChristmasVS_Part3 };
        const char* fsParts[] = { shaders::kGLSLHeader, shaders::kCommonGLSL_A, shaders::kCommonGLSL_B,
                                  shaders::kChristmasFS };
        GLuint vs = CompileShaderParts(GL_VERTEX_SHADER, vsParts, 6, "ChristmasVS", outError);
        if (!vs) { Shutdown(); return false; }
        GLuint fs = CompileShaderParts(GL_FRAGMENT_SHADER, fsParts, 4, "ChristmasFS", outError);
        if (!fs) { glDeleteShader(vs); Shutdown(); return false; }
        GLuint pair[2] = { vs, fs };
        mGfx->progChristmas = LinkProgram(pair, 2, "Christmas", outError);
        if (!mGfx->progChristmas) { Shutdown(); return false; }
    }

    glGenVertexArrays(1, &mGfx->emptyVao);

    // Initialize Particle SSBO
    std::vector<GpuParticle> initData(kMaxParticles);
    math3d::Rng rng(0xCAFEBABEu);
    for (uint32_t i = 0; i < kMaxParticles; ++i) {
        GpuParticle& p = initData[i];
        float a = rng.range(0.0f, math3d::kTwoPi);
        float r = std::pow(rng.nextFloat(), 0.65f) * 9.0f + 0.3f;
        p.posLife[0] = std::cos(a) * r;
        p.posLife[1] = rng.range(-3.0f, 3.0f);
        p.posLife[2] = std::sin(a) * r;
        p.posLife[3] = rng.nextFloat();
        p.velSize[0] = -std::sin(a) * 2.0f;
        p.velSize[1] = rng.range(-0.5f, 0.5f);
        p.velSize[2] = std::cos(a) * 2.0f;
        p.velSize[3] = rng.range(2.2f, 5.2f);
        p.colorSeed[0] = rng.nextFloat();
        p.colorSeed[1] = rng.range(0.7f, 1.35f);
        p.colorSeed[2] = rng.nextFloat();
        p.colorSeed[3] = rng.nextFloat();
        p.extra[0] = rng.nextFloat();
        p.extra[1] = rng.nextFloat();
        p.extra[2] = rng.nextFloat();
        p.extra[3] = 0.0f;
    }

    glGenBuffers(1, &mGfx->particleSsbo);
    glBindBuffer(GL_SHADER_STORAGE_BUFFER, mGfx->particleSsbo);
    glBufferData(GL_SHADER_STORAGE_BUFFER, static_cast<GLsizeiptr>(initData.size() * sizeof(GpuParticle)),
                 initData.data(), GL_DYNAMIC_DRAW);
    glBindBufferBase(GL_SHADER_STORAGE_BUFFER, 0, mGfx->particleSsbo);

    glGenBuffers(1, &mGfx->tetrisSsbo);
    glBindBuffer(GL_SHADER_STORAGE_BUFFER, mGfx->tetrisSsbo);
    glBufferData(GL_SHADER_STORAGE_BUFFER, static_cast<GLsizeiptr>(TetrisScene::kMaxCubes * sizeof(TetrisCubeInstance)),
                 nullptr, GL_DYNAMIC_DRAW);
    glBindBufferBase(GL_SHADER_STORAGE_BUFFER, 1, mGfx->tetrisSsbo);

    glGenBuffers(1, &mGfx->aquariumSsbo);
    glBindBuffer(GL_SHADER_STORAGE_BUFFER, mGfx->aquariumSsbo);
    glBufferData(GL_SHADER_STORAGE_BUFFER, static_cast<GLsizeiptr>(AquariumScene::kMaxEntities * sizeof(AquariumEntity)),
                 nullptr, GL_DYNAMIC_DRAW);
    glBindBufferBase(GL_SHADER_STORAGE_BUFFER, 2, mGfx->aquariumSsbo);

    glGenBuffers(1, &mGfx->gardenSsbo);
    glBindBuffer(GL_SHADER_STORAGE_BUFFER, mGfx->gardenSsbo);
    glBufferData(GL_SHADER_STORAGE_BUFFER, static_cast<GLsizeiptr>(GardenScene::kMaxEntities * sizeof(GardenEntity)),
                 nullptr, GL_DYNAMIC_DRAW);
    glBindBufferBase(GL_SHADER_STORAGE_BUFFER, 3, mGfx->gardenSsbo);

    glGenBuffers(1, &mGfx->christmasSsbo);
    glBindBuffer(GL_SHADER_STORAGE_BUFFER, mGfx->christmasSsbo);
    glBufferData(GL_SHADER_STORAGE_BUFFER, static_cast<GLsizeiptr>(ChristmasScene::kMaxEntities * sizeof(ChristmasEntity)),
                 nullptr, GL_DYNAMIC_DRAW);
    glBindBufferBase(GL_SHADER_STORAGE_BUFFER, 4, mGfx->christmasSsbo);
    glBindBuffer(GL_SHADER_STORAGE_BUFFER, 0);

    if (!mGfx->CreateFbos(mRenderW, mRenderH)) {
        outError = "Failed to allocate HDR/Bloom framebuffers.";
        Shutdown();
        return false;
    }

    if (!mGfx->hud.Init()) {
        outError = "Failed to initialize HUD renderer.";
        Shutdown();
        return false;
    }

    mSeed = NextEntropySeed();
    mTetris.Init(mSeed);
    mSnake.Init(mSeed + 77u);
    mAquarium.Init(mSeed + 177u);
    mGarden.Init(NextEntropySeed());
    mChristmas.Init(NextEntropySeed());
    mBreakout.Init(NextEntropySeed());
    mAudio.Init(enableLiveAudio);
    MutateParameters();
    SetVSync(mVSync);
    return true;
}

void EffectsEngine::Shutdown() {
    mAudio.Shutdown();
    if (!mGfx) return;

    mGfx->hud.Shutdown();
    mGfx->DestroyFbos();

    if (mGfx->christmasSsbo) glDeleteBuffers(1, &mGfx->christmasSsbo);
    if (mGfx->gardenSsbo) glDeleteBuffers(1, &mGfx->gardenSsbo);
    if (mGfx->aquariumSsbo) glDeleteBuffers(1, &mGfx->aquariumSsbo);
    if (mGfx->tetrisSsbo) glDeleteBuffers(1, &mGfx->tetrisSsbo);
    if (mGfx->particleSsbo) glDeleteBuffers(1, &mGfx->particleSsbo);
    if (mGfx->emptyVao) glDeleteVertexArrays(1, &mGfx->emptyVao);

    GLuint progs[] = {
        mGfx->progEnv, mGfx->progCompute, mGfx->progParticle, mGfx->progTrailDecay,
        mGfx->progBright, mGfx->progBlur, mGfx->progComposite, mGfx->progTetrisCube,
        mGfx->progAquarium, mGfx->progGarden, mGfx->progChristmas
    };
    for (GLuint p : progs) {
        if (p) glDeleteProgram(p);
    }

    if (mGfx->hrc) {
        gl_loader::DestroyModernGLContext(mGfx->hwnd, mGfx->hdc, mGfx->hrc);
    }
    delete mGfx;
    mGfx = nullptr;
}

void EffectsEngine::Resize(int width, int height) {
    if (!mGfx || width < 64 || height < 64) return;
    mWidth = width;
    mHeight = height;
    int newRW = 0, newRH = 0;
    ComputeRenderDimensions(newRW, newRH);
    if (newRW == mRenderW && newRH == mRenderH) return;
    mRenderW = newRW;
    mRenderH = newRH;
    mGfx->DestroyFbos();
    mGfx->CreateFbos(mRenderW, mRenderH);
}

void EffectsEngine::Present() {
    if (mGfx && mGfx->hdc) {
        SwapBuffers(mGfx->hdc);
    }
}

void EffectsEngine::SetVSync(bool enabled) {
    mVSync = enabled;
    gl_loader::SetVSync(enabled);
}

void EffectsEngine::SetHdrMode(HdrMode mode) {
    mHdrMode = mode;
    mHdrNativeActive = false;
    mHdrDisplaySupported = false;
}

void EffectsEngine::Update(float dt) {
    if (!mGfx) return;
    float safeDt = math3d::clamp(dt, 0.0001f, 0.05f);
    float instFps = 1.0f / std::max(dt, 0.0005f);
    mFpsSmoothed = math3d::lerp(mFpsSmoothed, math3d::clamp(instFps, 1.0f, 999.0f), 0.08f);

    if (mThemeTransition < 1.0f) {
        mThemeTransition = math3d::clamp(mThemeTransition + safeDt * 1.15f, 0.0f, 1.0f);
    }
    if (mPaletteTransition < 1.0f) {
        mPaletteTransition = math3d::clamp(mPaletteTransition + safeDt * 0.85f, 0.0f, 1.0f);
    }

    if (mPaused) return;

    mTime += safeDt;
    UpdateCameraDirector(safeDt);
    UpdateProceduralParams(safeDt);

    if (mAutoSwitchTheme) {
        mThemeTimer += safeDt;
        if (mThemeTimer >= 18.0f) {
            NextTheme(1);
            MutateParameters();
        }
    }
    if (mAutoCyclePalette) {
        mPaletteTimer += safeDt;
        if (mPaletteTimer >= 10.0f) {
            NextPalette(1);
        }
    }

    math3d::Vec3 camPos, camFwd, camRight, camUp;
    math3d::Mat4 viewProj;
    ComputeCamera(camPos, camFwd, camRight, camUp, viewProj, false);

    if (mMouseActive) {
        float aspect = static_cast<float>(mWidth) / static_cast<float>(std::max(mHeight, 1));
        math3d::Vec3 rayDir = math3d::normalize(
            camFwd + camRight * (mMouseNormX * aspect * 0.72f) + camUp * (mMouseNormY * 0.72f));
        float planeDist = (mTheme == 0) ? 10.0f : ((mTheme == 17) ? 20.5f : ((mTheme == 19) ? 12.2f : ((mTheme == 20) ? 13.8f : ((mTheme == 21) ? 19.5f : mCamDist * 0.85f))));
        math3d::Vec3 worldPt = camPos + rayDir * planeDist;
        if (mTheme == 0) {
            float camZ = mTime * (9.5f + 3.0f * mParamsA.w);
            float freq = 0.095f + 0.03f * mParamsA.z;
            float ampX = 2.2f + 0.9f * mParamsA.x;
            float ampY = 1.8f + 0.7f * mParamsA.y;
            float cx = std::sin(camZ * freq + mTime * 0.85f) * ampX + std::cos(camZ * freq * 0.45f - mTime * 0.55f) * 1.1f;
            float cy = std::cos(camZ * freq * 0.82f - mTime * 0.72f) * ampY + std::sin(camZ * freq * 0.37f + mTime * 0.48f) * 0.9f;
            worldPt.x += cx;
            worldPt.y += cy;
            worldPt.z += camZ;
        }
        mMouseWorld = {worldPt.x, worldPt.y, worldPt.z, mMouseRepulse ? -1.8f : 1.5f};
    } else {
        mMouseWorld.w = 0.0f;
    }

    math3d::Vec3 palA, palB, palC, palD;
    GetBlendedPalette(palA, palB, palC, palD);
    if (mTheme == 8 || (mPrevTheme == 8 && mThemeTransition < 1.0f)) {
        mTetris.Update(safeDt, mTime, palA, palB, palC, palD);
    }
    if (mTheme == 14 || (mPrevTheme == 14 && mThemeTransition < 1.0f)) {
        UpdateFireworks(safeDt);
    }
    if (mTheme == 15 || (mPrevTheme == 15 && mThemeTransition < 1.0f)) {
        mSnake.Update(safeDt, mTime, palA, palB, palC, palD);
    }
    if (mTheme == 17 || (mPrevTheme == 17 && mThemeTransition < 1.0f)) {
        mAquarium.Update(safeDt, mTime, palA, palB, palC, palD, mMouseWorld);
    }
    if (mTheme == 18 || (mPrevTheme == 18 && mThemeTransition < 1.0f)) {
        UpdateKaleidoscope(safeDt);
    }
    if (mTheme == 19 || (mPrevTheme == 19 && mThemeTransition < 1.0f)) {
        mGarden.Update(safeDt, mTime, palA, palB, palC, palD, mMouseWorld);
    }
    mLastAudio = mAudio.GetFrame(mTime, true);
    if (mTheme == 20 || (mPrevTheme == 20 && mThemeTransition < 1.0f)) {
        mChristmas.Update(safeDt, mTime, palA, palB, palC, palD, mMouseWorld, mAudio.IsEnabled() ? mLastAudio.bass : 0.0f);
    }
    if (mTheme == 21 || (mPrevTheme == 21 && mThemeTransition < 1.0f)) {
        mBreakout.Update(safeDt, mTime, palA, palB, palC, palD, mMouseWorld, mAudio.IsEnabled() ? mLastAudio.bass : 0.0f);
    }

    math3d::Vec4 bursts[TetrisScene::kMaxClearBursts];
    if (mTheme == 14) FillFireworksBursts(bursts);
    else if (mTheme == 15) mSnake.GetClearBursts(bursts);
    else if (mTheme == 17) mAquarium.GetBiteBursts(bursts);
    else if (mTheme == 18 || (mPrevTheme == 18 && mThemeTransition < 1.0f && mTheme != 8 && mTheme != 19 && mTheme != 20 && mTheme != 21)) FillKaleidoscopeBursts(bursts);
    else if (mTheme == 19) mGarden.GetWindBursts(bursts);
    else if (mTheme == 20) mChristmas.GetSceneBursts(bursts);
    else if (mTheme == 21) mBreakout.GetExplosionBursts(bursts);
    else mTetris.GetClearBursts(bursts);

    glBindBufferBase(GL_SHADER_STORAGE_BUFFER, 0, mGfx->particleSsbo);
    glUseProgram(mGfx->progCompute);
    glUniform1i(glGetUniformLocation(mGfx->progCompute, "uParticleCount"), static_cast<GLint>(mParticleCount));
    glUniform1f(glGetUniformLocation(mGfx->progCompute, "uTime"), mTime);
    glUniform1f(glGetUniformLocation(mGfx->progCompute, "uDt"), safeDt);
    glUniform1i(glGetUniformLocation(mGfx->progCompute, "uTheme"), mTheme);
    glUniform4f(glGetUniformLocation(mGfx->progCompute, "uParamsA"), mParamsA.x, mParamsA.y, mParamsA.z, mParamsA.w);
    glUniform4f(glGetUniformLocation(mGfx->progCompute, "uParamsB"), mParamsB.x, mParamsB.y, mParamsB.z, mParamsB.w);
    glUniform4f(glGetUniformLocation(mGfx->progCompute, "uMouseWorld"), mMouseWorld.x, mMouseWorld.y, mMouseWorld.z, mMouseWorld.w);
    float pulse = 0.5f + 0.5f * std::sin(mTime * 2.6f) + (mAudio.IsEnabled() ? mLastAudio.bass * 0.45f : 0.0f);
    glUniform1f(glGetUniformLocation(mGfx->progCompute, "uPulse"), pulse);
    glUniform4f(glGetUniformLocation(mGfx->progCompute, "uAudio"),
                mLastAudio.bass, mLastAudio.mid, mLastAudio.treble, mLastAudio.overall);
    for (int i = 0; i < 4; ++i) {
        char aname[32];
        std::snprintf(aname, sizeof(aname), "uAudioBands[%d]", i);
        glUniform4f(glGetUniformLocation(mGfx->progCompute, aname),
                    mLastAudio.bands[i * 4 + 0], mLastAudio.bands[i * 4 + 1],
                    mLastAudio.bands[i * 4 + 2], mLastAudio.bands[i * 4 + 3]);
    }
    for (int i = 0; i < TetrisScene::kMaxClearBursts; ++i) {
        char uname[32];
        std::snprintf(uname, sizeof(uname), "uClearBursts[%d]", i);
        glUniform4f(glGetUniformLocation(mGfx->progCompute, uname),
                    bursts[i].x, bursts[i].y, bursts[i].z, bursts[i].w);
    }

    GLuint groups = (mParticleCount + 255u) / 256u;
    glDispatchCompute(groups, 1, 1);
    glMemoryBarrier(GL_SHADER_STORAGE_BARRIER_BIT);
}

void EffectsEngine::Render() {
    if (!mGfx) return;

    math3d::Vec3 camPos, camFwd, camRight, camUp;
    math3d::Mat4 viewProj;
    ComputeCamera(camPos, camFwd, camRight, camUp, viewProj, false);

    math3d::Vec3 palA, palB, palC, palD;
    GetBlendedPalette(palA, palB, palC, palD);
    float pulse = 0.5f + 0.5f * std::sin(mTime * 2.6f);

    glBindVertexArray(mGfx->emptyVao);
    glDisable(GL_DEPTH_TEST);

    // 1. Render 3D Environment into scaled mRtScene
    glBindFramebuffer(GL_FRAMEBUFFER, mGfx->rtScene.fbo);
    glViewport(0, 0, mGfx->rtScene.w, mGfx->rtScene.h);
    glDisable(GL_BLEND);

    glUseProgram(mGfx->progEnv);
    glUniform2f(glGetUniformLocation(mGfx->progEnv, "uResolution"), static_cast<float>(mGfx->rtScene.w), static_cast<float>(mGfx->rtScene.h));
    glUniform1f(glGetUniformLocation(mGfx->progEnv, "uTime"), mTime);
    glUniform1i(glGetUniformLocation(mGfx->progEnv, "uTheme"), mTheme);
    glUniform1i(glGetUniformLocation(mGfx->progEnv, "uPrevTheme"), mPrevTheme);
    glUniform1f(glGetUniformLocation(mGfx->progEnv, "uTransition"), mThemeTransition);
    glUniform4f(glGetUniformLocation(mGfx->progEnv, "uParamsA"), mParamsA.x, mParamsA.y, mParamsA.z, mParamsA.w);
    glUniform4f(glGetUniformLocation(mGfx->progEnv, "uParamsB"), mParamsB.x, mParamsB.y, mParamsB.z, mParamsB.w);
    glUniform3f(glGetUniformLocation(mGfx->progEnv, "uCamPos"), camPos.x, camPos.y, camPos.z);
    glUniform3f(glGetUniformLocation(mGfx->progEnv, "uCamForward"), camFwd.x, camFwd.y, camFwd.z);
    glUniform3f(glGetUniformLocation(mGfx->progEnv, "uCamRight"), camRight.x, camRight.y, camRight.z);
    glUniform3f(glGetUniformLocation(mGfx->progEnv, "uCamUp"), camUp.x, camUp.y, camUp.z);
    glUniform3f(glGetUniformLocation(mGfx->progEnv, "uPalA"), palA.x, palA.y, palA.z);
    glUniform3f(glGetUniformLocation(mGfx->progEnv, "uPalB"), palB.x, palB.y, palB.z);
    glUniform3f(glGetUniformLocation(mGfx->progEnv, "uPalC"), palC.x, palC.y, palC.z);
    glUniform3f(glGetUniformLocation(mGfx->progEnv, "uPalD"), palD.x, palD.y, palD.z);
    glUniform1f(glGetUniformLocation(mGfx->progEnv, "uPulse"), pulse + (mAudio.IsEnabled() ? mLastAudio.bass * 0.45f : 0.0f));
    glUniform1f(glGetUniformLocation(mGfx->progEnv, "uQuality"), GetQualityFactor());
    float envFlag = (mTheme == 21)
                  ? static_cast<float>(static_cast<int>(mBreakout.GetBackdropStyle()))
                  : ((mTheme == 20 || (mPrevTheme == 20 && mThemeTransition < 1.0f && mTheme != 17 && mTheme != 19))
                  ? static_cast<float>(static_cast<int>(mChristmas.GetAtmosphere()))
                  : ((mTheme == 19 || (mPrevTheme == 19 && mThemeTransition < 1.0f && mTheme != 17))
                  ? static_cast<float>(static_cast<int>(mGarden.GetAtmosphere()))
                  : (mAquarium.IsNightMode() ? 1.0f : 0.0f)));
    glUniform1f(glGetUniformLocation(mGfx->progEnv, "uEnvFlag"), envFlag);
    glUniform4f(glGetUniformLocation(mGfx->progEnv, "uAudio"),
                mLastAudio.bass, mLastAudio.mid, mLastAudio.treble, mLastAudio.overall);
    for (int i = 0; i < 4; ++i) {
        char aname[32];
        std::snprintf(aname, sizeof(aname), "uAudioBands[%d]", i);
        glUniform4f(glGetUniformLocation(mGfx->progEnv, aname),
                    mLastAudio.bands[i * 4 + 0], mLastAudio.bands[i * 4 + 1],
                    mLastAudio.bands[i * 4 + 2], mLastAudio.bands[i * 4 + 3]);
    }
    math3d::Vec4 bursts[TetrisScene::kMaxClearBursts];
    if (mTheme == 14) FillFireworksBursts(bursts);
    else if (mTheme == 15) mSnake.GetClearBursts(bursts);
    else if (mTheme == 17) mAquarium.GetBiteBursts(bursts);
    else if (mTheme == 18 || (mPrevTheme == 18 && mThemeTransition < 1.0f && mTheme != 8 && mTheme != 19 && mTheme != 20 && mTheme != 21)) FillKaleidoscopeBursts(bursts);
    else if (mTheme == 19) mGarden.GetWindBursts(bursts);
    else if (mTheme == 20) mChristmas.GetSceneBursts(bursts);
    else if (mTheme == 21) mBreakout.GetExplosionBursts(bursts);
    else mTetris.GetClearBursts(bursts);
    for (int i = 0; i < TetrisScene::kMaxClearBursts; ++i) {
        char uname[32];
        std::snprintf(uname, sizeof(uname), "uClearBursts[%d]", i);
        glUniform4f(glGetUniformLocation(mGfx->progEnv, uname),
                    bursts[i].x, bursts[i].y, bursts[i].z, bursts[i].w);
    }
    glDrawArrays(GL_TRIANGLES, 0, 3);

    // 1.5 Hyper Tetris AI (Theme 8), 3D AI Snake Battle (Theme 15) & 3D Hyper Breakout (Theme 21) Cubes
    bool drawTetris   = (mTheme == 8  || (mPrevTheme == 8  && mThemeTransition < 1.0f));
    bool drawSnake    = (mTheme == 15 || (mPrevTheme == 15 && mThemeTransition < 1.0f));
    bool drawBreakout = (mTheme == 21 || (mPrevTheme == 21 && mThemeTransition < 1.0f));
    if (drawTetris || drawSnake || drawBreakout) {
        glClear(GL_DEPTH_BUFFER_BIT);
        glEnable(GL_DEPTH_TEST);
        glDepthFunc(GL_LESS);

        glUseProgram(mGfx->progTetrisCube);
        glUniformMatrix4fv(glGetUniformLocation(mGfx->progTetrisCube, "uViewProj"), 1, GL_FALSE, viewProj.m);
        glUniform3f(glGetUniformLocation(mGfx->progTetrisCube, "uCamPos"), camPos.x, camPos.y, camPos.z);
        glUniform1f(glGetUniformLocation(mGfx->progTetrisCube, "uTime"), mTime);
        glBindBufferBase(GL_SHADER_STORAGE_BUFFER, 1, mGfx->tetrisSsbo);

        const auto& opaque = (mTheme == 21 || (!drawTetris && !drawSnake && drawBreakout))
                           ? mBreakout.GetOpaqueCubes()
                           : ((mTheme == 15 || (!drawTetris && drawSnake)) ? mSnake.GetOpaqueCubes() : mTetris.GetOpaqueCubes());
        if (!opaque.empty()) {
            size_t count = std::min<size_t>(opaque.size(), TetrisScene::kMaxCubes);
            glDisable(GL_BLEND);
            glDepthMask(GL_TRUE);
            glBindBuffer(GL_SHADER_STORAGE_BUFFER, mGfx->tetrisSsbo);
            glBufferSubData(GL_SHADER_STORAGE_BUFFER, 0,
                            static_cast<GLsizeiptr>(count * sizeof(TetrisCubeInstance)),
                            opaque.data());
            glDrawArrays(GL_TRIANGLES, 0, static_cast<GLsizei>(count * 36u));
        }

        const auto& addCubes = (mTheme == 21 || (!drawTetris && !drawSnake && drawBreakout))
                             ? mBreakout.GetAdditiveCubes()
                             : ((mTheme == 15 || (!drawTetris && drawSnake)) ? mSnake.GetAdditiveCubes() : mTetris.GetAdditiveCubes());
        if (!addCubes.empty()) {
            size_t count = std::min<size_t>(addCubes.size(), TetrisScene::kMaxCubes);
            glEnable(GL_BLEND);
            glBlendFunc(GL_SRC_ALPHA, GL_ONE);
            glDepthMask(GL_FALSE);
            glBindBuffer(GL_SHADER_STORAGE_BUFFER, mGfx->tetrisSsbo);
            glBufferSubData(GL_SHADER_STORAGE_BUFFER, 0,
                            static_cast<GLsizeiptr>(count * sizeof(TetrisCubeInstance)),
                            addCubes.data());
            glDrawArrays(GL_TRIANGLES, 0, static_cast<GLsizei>(count * 36u));
        }

        glDepthMask(GL_TRUE);
        glDisable(GL_DEPTH_TEST);
        glBindBuffer(GL_SHADER_STORAGE_BUFFER, 0);
    }

    // 1.6 Cyber Neon Aquarium (Theme 18) 3D Marine Creatures
    bool drawAquarium = (mTheme == 17 || (mPrevTheme == 17 && mThemeTransition < 1.0f));
    if (drawAquarium) {
        if (!(drawTetris || drawSnake || drawBreakout)) {
            glClear(GL_DEPTH_BUFFER_BIT);
        }
        glEnable(GL_DEPTH_TEST);
        glDepthFunc(GL_LESS);
        glDisable(GL_CULL_FACE);

        glUseProgram(mGfx->progAquarium);
        glUniformMatrix4fv(glGetUniformLocation(mGfx->progAquarium, "uViewProj"), 1, GL_FALSE, viewProj.m);
        glUniform3f(glGetUniformLocation(mGfx->progAquarium, "uCamPos"), camPos.x, camPos.y, camPos.z);
        glUniform1f(glGetUniformLocation(mGfx->progAquarium, "uTime"), mTime);
        glBindBufferBase(GL_SHADER_STORAGE_BUFFER, 2, mGfx->aquariumSsbo);

        const auto& opaqueAq = mAquarium.GetOpaqueEntities();
        if (!opaqueAq.empty()) {
            size_t count = std::min<size_t>(opaqueAq.size(), AquariumScene::kMaxEntities);
            glDisable(GL_BLEND);
            glDepthMask(GL_TRUE);
            glBindBuffer(GL_SHADER_STORAGE_BUFFER, mGfx->aquariumSsbo);
            glBufferSubData(GL_SHADER_STORAGE_BUFFER, 0,
                            static_cast<GLsizeiptr>(count * sizeof(AquariumEntity)),
                            opaqueAq.data());
            glDrawArrays(GL_TRIANGLES, 0, static_cast<GLsizei>(count * 108u));
        }

        const auto& addAq = mAquarium.GetAdditiveEntities();
        if (!addAq.empty()) {
            size_t count = std::min<size_t>(addAq.size(), AquariumScene::kMaxEntities);
            glEnable(GL_BLEND);
            glBlendFunc(GL_SRC_ALPHA, GL_ONE);
            glDepthMask(GL_FALSE);
            glBindBuffer(GL_SHADER_STORAGE_BUFFER, mGfx->aquariumSsbo);
            glBufferSubData(GL_SHADER_STORAGE_BUFFER, 0,
                            static_cast<GLsizeiptr>(count * sizeof(AquariumEntity)),
                            addAq.data());
            glDrawArrays(GL_TRIANGLES, 0, static_cast<GLsizei>(count * 108u));
        }

        glDepthMask(GL_TRUE);
        glDisable(GL_DEPTH_TEST);
        glBindBuffer(GL_SHADER_STORAGE_BUFFER, 0);
    }

    // 1.7 Blooming Garden (Theme 20) 3D Flowers, Butterflies, Bees, Petals & Leaves
    bool drawGarden = (mTheme == 19 || (mPrevTheme == 19 && mThemeTransition < 1.0f));
    if (drawGarden) {
        if (!(drawTetris || drawSnake || drawBreakout || drawAquarium)) {
            glClear(GL_DEPTH_BUFFER_BIT);
        }
        glEnable(GL_DEPTH_TEST);
        glDepthFunc(GL_LESS);
        glDisable(GL_CULL_FACE);

        glUseProgram(mGfx->progGarden);
        glUniformMatrix4fv(glGetUniformLocation(mGfx->progGarden, "uViewProj"), 1, GL_FALSE, viewProj.m);
        glUniform3f(glGetUniformLocation(mGfx->progGarden, "uCamPos"), camPos.x, camPos.y, camPos.z);
        glUniform1f(glGetUniformLocation(mGfx->progGarden, "uTime"), mTime);
        glBindBufferBase(GL_SHADER_STORAGE_BUFFER, 3, mGfx->gardenSsbo);

        const auto& opaqueGd = mGarden.GetOpaqueEntities();
        if (!opaqueGd.empty()) {
            size_t count = std::min<size_t>(opaqueGd.size(), GardenScene::kMaxEntities);
            glDisable(GL_BLEND);
            glDepthMask(GL_TRUE);
            glBindBuffer(GL_SHADER_STORAGE_BUFFER, mGfx->gardenSsbo);
            glBufferSubData(GL_SHADER_STORAGE_BUFFER, 0,
                            static_cast<GLsizeiptr>(count * sizeof(GardenEntity)),
                            opaqueGd.data());
            glDrawArrays(GL_TRIANGLES, 0, static_cast<GLsizei>(count * 108u));
        }

        const auto& addGd = mGarden.GetAdditiveEntities();
        if (!addGd.empty()) {
            size_t count = std::min<size_t>(addGd.size(), GardenScene::kMaxEntities);
            glEnable(GL_BLEND);
            glBlendFunc(GL_SRC_ALPHA, GL_ONE);
            glDepthMask(GL_FALSE);
            glBindBuffer(GL_SHADER_STORAGE_BUFFER, mGfx->gardenSsbo);
            glBufferSubData(GL_SHADER_STORAGE_BUFFER, 0,
                            static_cast<GLsizeiptr>(count * sizeof(GardenEntity)),
                            addGd.data());
            glDrawArrays(GL_TRIANGLES, 0, static_cast<GLsizei>(count * 108u));
        }

        glDepthMask(GL_TRUE);
        glDisable(GL_DEPTH_TEST);
        glBindBuffer(GL_SHADER_STORAGE_BUFFER, 0);
    }

    // 1.8 Merry Max Christmas Night (Theme 21)
    bool drawChristmas = (mTheme == 20 || (mPrevTheme == 20 && mThemeTransition < 1.0f));
    if (drawChristmas) {
        if (!(drawTetris || drawSnake || drawBreakout || drawAquarium || drawGarden)) {
            glClear(GL_DEPTH_BUFFER_BIT);
        }
        glEnable(GL_DEPTH_TEST);
        glDepthFunc(GL_LESS);
        glDisable(GL_CULL_FACE);

        glUseProgram(mGfx->progChristmas);
        glUniformMatrix4fv(glGetUniformLocation(mGfx->progChristmas, "uViewProj"), 1, GL_FALSE, viewProj.m);
        glUniform3f(glGetUniformLocation(mGfx->progChristmas, "uCamPos"), camPos.x, camPos.y, camPos.z);
        glUniform1f(glGetUniformLocation(mGfx->progChristmas, "uTime"), mTime);
        GLint locStride = glGetUniformLocation(mGfx->progChristmas, "uVertStride");
        glBindBufferBase(GL_SHADER_STORAGE_BUFFER, 4, mGfx->christmasSsbo);

        const auto& opaqueXm = mChristmas.GetOpaqueEntities();
        if (!opaqueXm.empty()) {
            size_t count = std::min<size_t>(opaqueXm.size(), ChristmasScene::kMaxEntities);
            glDisable(GL_BLEND);
            glDepthMask(GL_TRUE);
            glUniform1ui(locStride, 144u);
            glBindBuffer(GL_SHADER_STORAGE_BUFFER, mGfx->christmasSsbo);
            glBufferSubData(GL_SHADER_STORAGE_BUFFER, 0,
                            static_cast<GLsizeiptr>(count * sizeof(ChristmasEntity)),
                            opaqueXm.data());
            glDrawArrays(GL_TRIANGLES, 0, static_cast<GLsizei>(count * 144u));
        }

        const auto& addXm = mChristmas.GetAdditiveEntities();
        if (!addXm.empty()) {
            size_t count = std::min<size_t>(addXm.size(), ChristmasScene::kMaxEntities);
            glEnable(GL_BLEND);
            glBlendFunc(GL_SRC_ALPHA, GL_ONE);
            glDepthMask(GL_FALSE);
            glUniform1ui(locStride, 12u);
            glBindBuffer(GL_SHADER_STORAGE_BUFFER, mGfx->christmasSsbo);
            glBufferSubData(GL_SHADER_STORAGE_BUFFER, 0,
                            static_cast<GLsizeiptr>(count * sizeof(ChristmasEntity)),
                            addXm.data());
            glDrawArrays(GL_TRIANGLES, 0, static_cast<GLsizei>(count * 12u));
        }

        glDepthMask(GL_TRUE);
        glDisable(GL_DEPTH_TEST);
        glBindBuffer(GL_SHADER_STORAGE_BUFFER, 0);
    }

    // 2. Motion Trail Feedback (ping-pong) at scaled resolution
    static const float kTrailDecays[4] = {0.30f, 0.52f, 0.68f, 0.80f};
    int nextTrail = 1 - mGfx->trailPing;
    glBindFramebuffer(GL_FRAMEBUFFER, mGfx->rtTrail[nextTrail].fbo);
    glViewport(0, 0, mGfx->rtTrail[nextTrail].w, mGfx->rtTrail[nextTrail].h);
    glDisable(GL_BLEND);

    glUseProgram(mGfx->progTrailDecay);
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, mGfx->rtTrail[mGfx->trailPing].tex);
    glUniform1i(glGetUniformLocation(mGfx->progTrailDecay, "uPrevTrail"), 0);
    glUniform1f(glGetUniformLocation(mGfx->progTrailDecay, "uTrailDecay"), kTrailDecays[mTrailLevel]);
    float warpZoom = (mTheme == 0 || mTheme == 7) ? 0.0085f : ((mTheme == 18) ? 0.0045f : 0.0015f);
    glUniform1f(glGetUniformLocation(mGfx->progTrailDecay, "uWarpZoom"), warpZoom);
    glDrawArrays(GL_TRIANGLES, 0, 3);

    glEnable(GL_BLEND);
    glBlendFunc(GL_ONE, GL_ONE);
    glBindBufferBase(GL_SHADER_STORAGE_BUFFER, 0, mGfx->particleSsbo);
    glUseProgram(mGfx->progParticle);
    glUniformMatrix4fv(glGetUniformLocation(mGfx->progParticle, "uViewProj"), 1, GL_FALSE, viewProj.m);
    glUniform2f(glGetUniformLocation(mGfx->progParticle, "uResolution"), static_cast<float>(mGfx->rtTrail[nextTrail].w), static_cast<float>(mGfx->rtTrail[nextTrail].h));
    glUniform1f(glGetUniformLocation(mGfx->progParticle, "uTime"), mTime);
    glUniform1i(glGetUniformLocation(mGfx->progParticle, "uTheme"), mTheme);
    glUniform3f(glGetUniformLocation(mGfx->progParticle, "uPalA"), palA.x, palA.y, palA.z);
    glUniform3f(glGetUniformLocation(mGfx->progParticle, "uPalB"), palB.x, palB.y, palB.z);
    glUniform3f(glGetUniformLocation(mGfx->progParticle, "uPalC"), palC.x, palC.y, palC.z);
    glUniform3f(glGetUniformLocation(mGfx->progParticle, "uPalD"), palD.x, palD.y, palD.z);
    glUniform4f(glGetUniformLocation(mGfx->progParticle, "uParamsA"), mParamsA.x, mParamsA.y, mParamsA.z, mParamsA.w);
    glDrawArrays(GL_TRIANGLES, 0, static_cast<GLsizei>(mParticleCount * 6u));
    mGfx->trailPing = nextTrail;

    // 3. Multi-pass Separable Bloom
    glDisable(GL_BLEND);
    glBindFramebuffer(GL_FRAMEBUFFER, mGfx->rtBloomHalf[0].fbo);
    glViewport(0, 0, mGfx->rtBloomHalf[0].w, mGfx->rtBloomHalf[0].h);
    glUseProgram(mGfx->progBright);
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, mGfx->rtScene.tex);
    glActiveTexture(GL_TEXTURE1);
    glBindTexture(GL_TEXTURE_2D, mGfx->rtTrail[mGfx->trailPing].tex);
    glUniform1i(glGetUniformLocation(mGfx->progBright, "uSceneTex"), 0);
    glUniform1i(glGetUniformLocation(mGfx->progBright, "uTrailTex"), 1);
    glUniform1f(glGetUniformLocation(mGfx->progBright, "uThreshold"), 0.58f);
    glDrawArrays(GL_TRIANGLES, 0, 3);

    glUseProgram(mGfx->progBlur);
    GLint locTex = glGetUniformLocation(mGfx->progBlur, "uTex");
    GLint locDir = glGetUniformLocation(mGfx->progBlur, "uDirection");
    glUniform1i(locTex, 0);

    glBindFramebuffer(GL_FRAMEBUFFER, mGfx->rtBloomHalf[1].fbo);
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, mGfx->rtBloomHalf[0].tex);
    glUniform2f(locDir, 1.0f / static_cast<float>(mGfx->rtBloomHalf[0].w), 0.0f);
    glDrawArrays(GL_TRIANGLES, 0, 3);

    glBindFramebuffer(GL_FRAMEBUFFER, mGfx->rtBloomHalf[0].fbo);
    glBindTexture(GL_TEXTURE_2D, mGfx->rtBloomHalf[1].tex);
    glUniform2f(locDir, 0.0f, 1.0f / static_cast<float>(mGfx->rtBloomHalf[0].h));
    glDrawArrays(GL_TRIANGLES, 0, 3);

    glBindFramebuffer(GL_FRAMEBUFFER, mGfx->rtBloomQuarter[1].fbo);
    glViewport(0, 0, mGfx->rtBloomQuarter[1].w, mGfx->rtBloomQuarter[1].h);
    glBindTexture(GL_TEXTURE_2D, mGfx->rtBloomHalf[0].tex);
    glUniform2f(locDir, 1.0f / static_cast<float>(mGfx->rtBloomQuarter[0].w), 0.0f);
    glDrawArrays(GL_TRIANGLES, 0, 3);

    glBindFramebuffer(GL_FRAMEBUFFER, mGfx->rtBloomQuarter[0].fbo);
    glBindTexture(GL_TEXTURE_2D, mGfx->rtBloomQuarter[1].tex);
    glUniform2f(locDir, 0.0f, 1.0f / static_cast<float>(mGfx->rtBloomQuarter[0].h));
    glDrawArrays(GL_TRIANGLES, 0, 3);

    // 4. Final OLED Composite to full native backbuffer
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
    glViewport(0, 0, mWidth, mHeight);
    glUseProgram(mGfx->progComposite);
    glActiveTexture(GL_TEXTURE0); glBindTexture(GL_TEXTURE_2D, mGfx->rtScene.tex);
    glActiveTexture(GL_TEXTURE1); glBindTexture(GL_TEXTURE_2D, mGfx->rtTrail[mGfx->trailPing].tex);
    glActiveTexture(GL_TEXTURE2); glBindTexture(GL_TEXTURE_2D, mGfx->rtBloomHalf[0].tex);
    glActiveTexture(GL_TEXTURE3); glBindTexture(GL_TEXTURE_2D, mGfx->rtBloomQuarter[0].tex);

    glUniform1i(glGetUniformLocation(mGfx->progComposite, "uSceneTex"), 0);
    glUniform1i(glGetUniformLocation(mGfx->progComposite, "uTrailTex"), 1);
    glUniform1i(glGetUniformLocation(mGfx->progComposite, "uBloomHalfTex"), 2);
    glUniform1i(glGetUniformLocation(mGfx->progComposite, "uBloomQuarterTex"), 3);

    static const float kBloomStrengths[3] = {0.22f, 0.44f, 0.72f};
    float extraBloom = (mTheme == 8) ? mTetris.GetBloomPulse() * 0.32f
                     : ((mTheme == 14) ? GetFireworksFinalePulse() * 0.35f
                     : ((mTheme == 15) ? mSnake.GetBloomPulse() * 0.32f
                     : ((mTheme == 17) ? mAquarium.GetBloomPulse() * 0.28f
                     : ((mTheme == 18) ? GetKaleidoscopeBloomBurst() * 0.24f
                     : ((mTheme == 19) ? mGarden.GetBloomPulse() * 0.22f
                     : ((mTheme == 20) ? mChristmas.GetBloomPulse() * 0.25f
                     : ((mTheme == 21) ? mBreakout.GetBloomPulse() * 0.22f
                     : (mAudio.IsEnabled() ? mLastAudio.bass * 0.14f : 0.0f))))))));
    glUniform1f(glGetUniformLocation(mGfx->progComposite, "uBloomStrength"), kBloomStrengths[mBloomLevel] + extraBloom);
    float ca = (mTheme == 0 ? 0.018f : ((mTheme == 21) ? 0.004f : 0.008f)) + (1.0f - mThemeTransition) * 0.025f
             + ((mTheme == 8) ? mTetris.GetCameraShake() * 0.035f : 0.0f)
             + ((mTheme == 15) ? mSnake.GetCameraShake() * 0.035f : 0.0f)
             + ((mTheme == 9) ? 0.008f * pulse : 0.0f)
             + ((mTheme == 18) ? (0.004f + GetKaleidoscopeBloomBurst() * 0.014f) : 0.0f);
    glUniform1f(glGetUniformLocation(mGfx->progComposite, "uChromaticAmount"), ca);
    glUniform1i(glGetUniformLocation(mGfx->progComposite, "uHdrMode"), static_cast<int>(mHdrMode));
    glDrawArrays(GL_TRIANGLES, 0, 3);

    glBindVertexArray(0);

    // 5. Crisp native-res HUD Overlay
    if (mShowHud) {
        HudInfo info;
        info.themeIndex = mTheme;
        info.themeCount = kThemeCount;
        info.themeName = GetThemeName(mTheme);
        info.paletteName = GetPaletteName(mPalette);
        info.fps = mFpsSmoothed;
        info.particleCount = mParticleCount;
        info.autoCycle = mAutoSwitchTheme;
        info.paused = mPaused;
        info.vsync = mVSync;
        info.trailLevel = mTrailLevel;
        info.bloomLevel = mBloomLevel;
        info.seed = mSeed;
        info.isTetris = (mTheme == 8);
        info.tetrisLines = mTetris.GetLinesCleared();
        info.tetrisCombo = mTetris.GetCombo();
        info.tetrisConcurrent = mTetris.GetConcurrentPieces();
        info.tetrisColorMode = mTetris.GetColorModeName();
        info.tetrisFxLevel = mTetris.GetClearFxLevelName();
        info.isFireworks = (mTheme == 14);
        info.fwShellCount = GetFireworksShellCount();
        info.fwStyleName = GetFireworksStyleName();
        info.fwColorMode = GetFireworksColorModeName();
        info.fwTempoName = GetFireworksTempoName();
        info.isSnake = (mTheme == 15);
        info.snakeCount = mSnake.GetSnakeCount();
        info.snakeScore = mSnake.GetTotalScore();
        info.snakeColorMode = mSnake.GetColorModeName();
        info.isAquarium = (mTheme == 17);
        info.aqFishCount = mAquarium.GetFishCount();
        info.aqKelpCount = mAquarium.GetKelpCount();
        info.aqPredatorCount = mAquarium.GetPredatorCount();
        info.aqJellyCount = mAquarium.GetJellyCount();
        info.aqEatenCount = mAquarium.GetEatenCount();
        info.aqTankName = mAquarium.GetTankSizeName();
        info.aqColorMode = mAquarium.GetColorModeName();
        info.aqNightMode = mAquarium.IsNightMode();
        info.isKaleidoscope = (mTheme == 18);
        info.kalStyleName = GetKaleidoscopeStyleName();
        info.kalFolds = GetKaleidoscopeActiveFolds();
        info.kalPaceName = GetKaleidoscopePaceName();
        info.kalColorMode = GetKaleidoscopeColorModeName();
        info.isGarden = (mTheme == 19);
        info.gardenFlowers = mGarden.GetFlowerCount();
        info.gardenButterflies = mGarden.GetButterflyCount();
        info.gardenBees = mGarden.GetBeeCount();
        info.gardenAtmoName = mGarden.GetAtmosphereName();
        info.gardenWindName = mGarden.GetWindLevelName();
        info.isChristmas = (mTheme == 20);
        info.xmasTrees = mChristmas.GetTreeCount();
        info.xmasCabins = mChristmas.GetCabinCount();
        info.xmasAnimals = mChristmas.GetAnimalCount();
        info.xmasAtmoName = mChristmas.GetAtmosphereName();
        info.xmasSnowName = mChristmas.GetSnowLevelName();
        info.isBreakout = (mTheme == 21);
        info.breakoutBalls = mBreakout.GetActiveBallCount();
        info.breakoutBricks = mBreakout.GetRemainingBrickCount();
        info.breakoutStage = mBreakout.GetStageNumber();
        info.breakoutScore = mBreakout.GetScore();
        info.breakoutColorMode = mBreakout.GetColorModeName();
        info.breakoutPaceName = mBreakout.GetPaceName();
        info.breakoutDensityName = mBreakout.GetDensityName();
        info.breakoutBuffText = mBreakout.GetActiveBuffSummary();
        info.breakoutEndlessDrop = mBreakout.IsEndlessDrop();
        info.audioReactive = mAudio.IsEnabled();
        info.audioLive = mLastAudio.liveDetected;
        info.backendName = "GL43";
        info.renderScalePct = GetEffectiveRenderScalePct();
        info.perfProfile = GetPerfProfileName();
        info.camAutoName = GetCameraAutoModeName();
        info.hdrModeName = GetHdrModeName();

        math3d::Vec3 acc = math3d::evalPalette4(mTime * 0.12f, palA, palB, palC, palD);
        float accR = math3d::clamp(acc.x, 0.35f, 1.0f);
        float accG = math3d::clamp(acc.y, 0.35f, 1.0f);
        float accB = math3d::clamp(acc.z, 0.45f, 1.0f);
        mGfx->hud.Render(mWidth, mHeight, info, accR, accG, accB);
    }
}

bool EffectsEngine::RunSmokeTest(int& outErrorCount) {
    outErrorCount = 0;
    if (!mGfx) return false;
    while (glGetError() != GL_NO_ERROR) {}

    bool prevAutoTheme = mAutoSwitchTheme;
    bool prevAutoPal = mAutoCyclePalette;
    bool prevHud = mShowHud;
    HdrMode prevHdr = mHdrMode;
    mAutoSwitchTheme = false;
    mAutoCyclePalette = false;
    mShowHud = false;
    SetHdrMode(HdrMode::Off);

    std::vector<uint8_t> pixels(static_cast<size_t>(mWidth) * static_cast<size_t>(mHeight) * 4u);
    LARGE_INTEGER freq{}, tStart{}, tEnd{};
    QueryPerformanceFrequency(&freq);
    double totalMs = 0.0;

    for (int t = 0; t < kThemeCount; ++t) {
        for (int b = 0; b < 2; ++b) {
            glBindFramebuffer(GL_FRAMEBUFFER, mGfx->rtTrail[b].fbo);
            glViewport(0, 0, mGfx->rtTrail[b].w, mGfx->rtTrail[b].h);
            glClearColor(0.0f, 0.0f, 0.0f, 0.0f);
            glClear(GL_COLOR_BUFFER_BIT);
        }
        glBindFramebuffer(GL_FRAMEBUFFER, 0);

        SetTheme(t);
        mThemeTransition = 1.0f;
        int frames = (t == 8 || t == 15 || t == 17 || t == 18 || t == 19 || t == 20) ? 10 : 8;
        glFinish();
        QueryPerformanceCounter(&tStart);
        for (int frame = 0; frame < frames; ++frame) {
            if (t == 8 && frame == 5) TriggerTetrisOverdrive();
            if (t == 15 && frame == 5) TriggerSnakeBurst();
            if (t == 17 && frame == 4) TriggerAquariumFeed();
            if (t == 18 && frame == 4) TriggerKaleidoscopeMorph();
            if (t == 19 && frame == 4) TriggerGardenGust();
            if (t == 20 && frame == 4) TriggerChristmasSpectacle();
            Update(0.016f);
            Render();
            GLenum err = glGetError();
            if (err != GL_NO_ERROR) {
                std::fprintf(stderr, "[SmokeTest] GL error 0x%X in theme %d (%s) frame %d\n",
                             err, t, GetThemeName(t), frame);
                ++outErrorCount;
            }
        }
        glFinish();
        QueryPerformanceCounter(&tEnd);
        double avgMs = (static_cast<double>(tEnd.QuadPart - tStart.QuadPart) * 1000.0)
                     / (static_cast<double>(freq.QuadPart) * static_cast<double>(frames));
        totalMs += avgMs;

        glBindFramebuffer(GL_FRAMEBUFFER, 0);
        glReadPixels(0, 0, mWidth, mHeight, GL_RGBA, GL_UNSIGNED_BYTE, pixels.data());
        double sumLuma = 0.0, sumSat = 0.0;
        size_t visiblePx = 0, darkPx = 0, whiteClipped = 0;
        size_t totalPx = static_cast<size_t>(mWidth) * static_cast<size_t>(mHeight);
        for (size_t i = 0; i < totalPx; ++i) {
            uint8_t r = pixels[i * 4 + 0], g = pixels[i * 4 + 1], b = pixels[i * 4 + 2];
            uint8_t mx = std::max(r, std::max(g, b));
            uint8_t mn = std::min(r, std::min(g, b));
            sumLuma += (0.2126 * r + 0.7152 * g + 0.0722 * b) / 255.0;
            if (mx > 25) { sumSat += static_cast<double>(mx - mn) / static_cast<double>(mx); ++visiblePx; }
            if (mx < 22) ++darkPx;
            if (mn >= 235) ++whiteClipped;
        }
        std::printf("[SmokeTest][GL43] %2d/%d %-24s : OK (%.2fms | luma=%.2f sat=%.2f dark=%.1f%% white=%.2f%%)\n",
                    t + 1, kThemeCount, GetThemeName(t), avgMs,
                    sumLuma / static_cast<double>(totalPx),
                    visiblePx ? (sumSat / static_cast<double>(visiblePx)) : 0.0,
                    100.0 * static_cast<double>(darkPx) / static_cast<double>(totalPx),
                    100.0 * static_cast<double>(whiteClipped) / static_cast<double>(totalPx));
    }
    double overallMs = totalMs / static_cast<double>(kThemeCount);
    std::printf("[SmokeTest][GL43] Overall Avg Frame Time: %.2f ms (~%.0f FPS at %dx%d, scale %d%%)\n",
                overallMs, 1000.0 / std::max(overallMs, 0.01), mWidth, mHeight, GetEffectiveRenderScalePct());

    SetHdrMode(HdrMode::Vivid);
    Update(0.016f);
    Render();
    SetHdrMode(HdrMode::Hyper);
    Update(0.016f);
    Render();
    SetHdrMode(prevHdr);
    if (glGetError() != GL_NO_ERROR) ++outErrorCount;

    mShowHud = prevHud;
    mAutoSwitchTheme = prevAutoTheme;
    mAutoCyclePalette = prevAutoPal;
    return outErrorCount == 0;
}
