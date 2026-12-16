#ifndef NOMINMAX
#define NOMINMAX
#endif
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif

#include "engine.h"
#include "dx11_hud.h"
#include "dx11_gen/vs_fullscreen.h"
#include "dx11_gen/ps_env.h"
#include "dx11_gen/ps_kaleidoscope.h"
#include "dx11_gen/ps_garden_bg.h"
#include "dx11_gen/ps_christmas_bg.h"
#include "dx11_gen/cs_particle.h"
#include "dx11_gen/vs_particle.h"
#include "dx11_gen/ps_particle.h"
#include "dx11_gen/vs_cube.h"
#include "dx11_gen/ps_cube.h"
#include "dx11_gen/vs_aquarium.h"
#include "dx11_gen/ps_aquarium.h"
#include "dx11_gen/vs_garden.h"
#include "dx11_gen/ps_garden.h"
#include "dx11_gen/vs_christmas.h"
#include "dx11_gen/ps_christmas.h"
#include "dx11_gen/ps_trail_decay.h"
#include "dx11_gen/ps_bright.h"
#include "dx11_gen/ps_blur.h"
#include "dx11_gen/ps_composite.h"
#include <windows.h>
#include <d3d11.h>
#include <dxgi1_4.h>
#include <dxgi1_5.h>
#include <dxgi1_6.h>
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <vector>

namespace {

template <typename T>
void SafeRelease(T*& ptr) {
    if (ptr) {
        ptr->Release();
        ptr = nullptr;
    }
}

struct GpuParticle {
    float posLife[4];
    float velSize[4];
    float colorSeed[4];
    float extra[4];
};

struct alignas(16) EnvCBData {
    float uParamsA[4];
    float uParamsB[4];
    float uClearBursts[4][4];
    float uAudio[4];
    float uAudioBands[4][4];
    float uCamPos[3];    float uTime;
    float uCamForward[3]; int32_t uTheme;
    float uCamRight[3];  int32_t uPrevTheme;
    float uCamUp[3];     float uTransition;
    float uPalA[3];      float uPulse;
    float uPalB[3];      float uQuality;
    float uPalC[3];      float uEnvFlag;
    float uPalD[3];      float _pad1;
    float uResolution[2]; float _pad2[2];
};

struct alignas(16) ComputeCBData {
    float uParamsA[4];
    float uParamsB[4];
    float uMouseWorld[4];
    float uClearBursts[4][4];
    float uAudio[4];
    float uAudioBands[4][4];
    int32_t uParticleCount;
    float uTime;
    float uDt;
    int32_t uTheme;
    float uPulse;
    float uQuality;
    float _pad[2];
};

struct alignas(16) ParticleCBData {
    float uViewProj[16];
    float uParamsA[4];
    float uPalA[3]; float uTime;
    float uPalB[3]; int32_t uTheme;
    float uPalC[3]; float _p0;
    float uPalD[3]; float _p1;
    float uResolution[2]; float _p2[2];
};

struct alignas(16) CubeCBData {
    float uViewProj[16];
    float uCamPos[3];
    float uTime;
    uint32_t uVertStride;
    uint32_t _padStride[3];
};

struct alignas(16) PostCBData {
    float uPostA[4];
    float uPostB[4];
};

struct DXRenderTarget {
    ID3D11Texture2D* tex = nullptr;
    ID3D11RenderTargetView* rtv = nullptr;
    ID3D11ShaderResourceView* srv = nullptr;
    int w = 0;
    int h = 0;
};

bool AllocDXRenderTarget(ID3D11Device* dev, DXRenderTarget& rt, int w, int h) {
    rt.w = std::max(w, 16);
    rt.h = std::max(h, 16);

    D3D11_TEXTURE2D_DESC td{};
    td.Width = static_cast<UINT>(rt.w);
    td.Height = static_cast<UINT>(rt.h);
    td.MipLevels = 1;
    td.ArraySize = 1;
    td.Format = DXGI_FORMAT_R11G11B10_FLOAT;
    td.SampleDesc.Count = 1;
    td.Usage = D3D11_USAGE_DEFAULT;
    td.BindFlags = D3D11_BIND_RENDER_TARGET | D3D11_BIND_SHADER_RESOURCE;

    if (FAILED(dev->CreateTexture2D(&td, nullptr, &rt.tex))) return false;
    if (FAILED(dev->CreateRenderTargetView(rt.tex, nullptr, &rt.rtv))) return false;
    if (FAILED(dev->CreateShaderResourceView(rt.tex, nullptr, &rt.srv))) return false;
    return true;
}

void FreeDXRenderTarget(DXRenderTarget& rt) {
    SafeRelease(rt.srv);
    SafeRelease(rt.rtv);
    SafeRelease(rt.tex);
    rt.w = rt.h = 0;
}

template <typename T>
void UpdateConstantBuffer(ID3D11DeviceContext* ctx, ID3D11Buffer* buf, const T& data) {
    D3D11_MAPPED_SUBRESOURCE mapped{};
    if (SUCCEEDED(ctx->Map(buf, 0, D3D11_MAP_WRITE_DISCARD, 0, &mapped))) {
        std::memcpy(mapped.pData, &data, sizeof(T));
        ctx->Unmap(buf, 0);
    }
}

} // namespace

struct GfxImpl {
    HWND hwnd = nullptr;
    ID3D11Device* device = nullptr;
    ID3D11DeviceContext* ctx = nullptr;
    IDXGISwapChain1* swapChain = nullptr;
    ID3D11RenderTargetView* backBufferRtv = nullptr;
    bool tearingSupported = false;
    bool flipSwapChain = false;

    ID3D11VertexShader* vsFullscreen = nullptr;
    ID3D11PixelShader* psEnv = nullptr;
    ID3D11PixelShader* psKaleidoscope = nullptr;
    ID3D11PixelShader* psGardenBg = nullptr;
    ID3D11PixelShader* psChristmasBg = nullptr;
    ID3D11ComputeShader* csParticle = nullptr;
    ID3D11VertexShader* vsParticle = nullptr;
    ID3D11PixelShader* psParticle = nullptr;
    ID3D11VertexShader* vsCube = nullptr;
    ID3D11PixelShader* psCube = nullptr;
    ID3D11VertexShader* vsAquarium = nullptr;
    ID3D11PixelShader* psAquarium = nullptr;
    ID3D11VertexShader* vsGarden = nullptr;
    ID3D11PixelShader* psGarden = nullptr;
    ID3D11VertexShader* vsChristmas = nullptr;
    ID3D11PixelShader* psChristmas = nullptr;
    ID3D11PixelShader* psTrailDecay = nullptr;
    ID3D11PixelShader* psBright = nullptr;
    ID3D11PixelShader* psBlur = nullptr;
    ID3D11PixelShader* psComposite = nullptr;

    ID3D11Buffer* cbEnv = nullptr;
    ID3D11Buffer* cbCompute = nullptr;
    ID3D11Buffer* cbParticle = nullptr;
    ID3D11Buffer* cbCube = nullptr;
    ID3D11Buffer* cbPost = nullptr;

    ID3D11Buffer* particleBuf = nullptr;
    ID3D11ShaderResourceView* particleSrv = nullptr;
    ID3D11UnorderedAccessView* particleUav = nullptr;

    ID3D11Buffer* cubeBuf = nullptr;
    ID3D11ShaderResourceView* cubeSrv = nullptr;
    ID3D11Buffer* aquariumBuf = nullptr;
    ID3D11ShaderResourceView* aquariumSrv = nullptr;
    ID3D11Buffer* gardenBuf = nullptr;
    ID3D11ShaderResourceView* gardenSrv = nullptr;
    ID3D11Buffer* christmasBuf = nullptr;
    ID3D11ShaderResourceView* christmasSrv = nullptr;

    ID3D11SamplerState* linearClampSamp = nullptr;
    ID3D11RasterizerState* rsCullNone = nullptr;
    ID3D11DepthStencilState* dsDisabled = nullptr;
    ID3D11DepthStencilState* dsLessWrite = nullptr;
    ID3D11DepthStencilState* dsLessReadOnly = nullptr;
    ID3D11BlendState* bsOpaque = nullptr;
    ID3D11BlendState* bsAdditive = nullptr;
    ID3D11BlendState* bsAlphaAdd = nullptr;
    ID3D11BlendState* bsAlphaBlend = nullptr;

    DXRenderTarget rtScene;
    ID3D11Texture2D* depthTex = nullptr;
    ID3D11DepthStencilView* depthDsv = nullptr;
    DXRenderTarget rtTrail[2];
    DXRenderTarget rtBloomHalf[2];
    DXRenderTarget rtBloomQuarter[2];
    int trailPing = 0;

    DX11HudRenderer hud;

    void DestroyOffscreen() {
        FreeDXRenderTarget(rtScene);
        SafeRelease(depthDsv);
        SafeRelease(depthTex);
        FreeDXRenderTarget(rtTrail[0]);
        FreeDXRenderTarget(rtTrail[1]);
        FreeDXRenderTarget(rtBloomHalf[0]);
        FreeDXRenderTarget(rtBloomHalf[1]);
        FreeDXRenderTarget(rtBloomQuarter[0]);
        FreeDXRenderTarget(rtBloomQuarter[1]);
    }

    bool CreateOffscreen(int rw, int rh) {
        int hw = std::max(rw / 2, 16);
        int hh = std::max(rh / 2, 16);
        int qw = std::max(rw / 4, 16);
        int qh = std::max(rh / 4, 16);

        bool ok = AllocDXRenderTarget(device, rtScene, rw, rh);

        D3D11_TEXTURE2D_DESC dd{};
        dd.Width = static_cast<UINT>(rtScene.w);
        dd.Height = static_cast<UINT>(rtScene.h);
        dd.MipLevels = 1;
        dd.ArraySize = 1;
        dd.Format = DXGI_FORMAT_D24_UNORM_S8_UINT;
        dd.SampleDesc.Count = 1;
        dd.Usage = D3D11_USAGE_DEFAULT;
        dd.BindFlags = D3D11_BIND_DEPTH_STENCIL;
        if (FAILED(device->CreateTexture2D(&dd, nullptr, &depthTex)) ||
            FAILED(device->CreateDepthStencilView(depthTex, nullptr, &depthDsv))) {
            ok = false;
        }

        ok &= AllocDXRenderTarget(device, rtTrail[0], rw, rh);
        ok &= AllocDXRenderTarget(device, rtTrail[1], rw, rh);
        ok &= AllocDXRenderTarget(device, rtBloomHalf[0], hw, hh);
        ok &= AllocDXRenderTarget(device, rtBloomHalf[1], hw, hh);
        ok &= AllocDXRenderTarget(device, rtBloomQuarter[0], qw, qh);
        ok &= AllocDXRenderTarget(device, rtBloomQuarter[1], qw, qh);

        if (ok && ctx) {
            const float black[4] = { 0.0f, 0.0f, 0.0f, 0.0f };
            ctx->ClearRenderTargetView(rtScene.rtv, black);
            ctx->ClearRenderTargetView(rtTrail[0].rtv, black);
            ctx->ClearRenderTargetView(rtTrail[1].rtv, black);
            ctx->ClearRenderTargetView(rtBloomHalf[0].rtv, black);
            ctx->ClearRenderTargetView(rtBloomHalf[1].rtv, black);
            ctx->ClearRenderTargetView(rtBloomQuarter[0].rtv, black);
            ctx->ClearRenderTargetView(rtBloomQuarter[1].rtv, black);
        }
        return ok;
    }

    bool CreateBackBufferRTV() {
        ID3D11Texture2D* bb = nullptr;
        if (FAILED(swapChain->GetBuffer(0, __uuidof(ID3D11Texture2D), reinterpret_cast<void**>(&bb)))) {
            return false;
        }
        HRESULT hr = device->CreateRenderTargetView(bb, nullptr, &backBufferRtv);
        bb->Release();
        return SUCCEEDED(hr);
    }
};

EffectsEngine::~EffectsEngine() {
    Shutdown();
}

const char* EffectsEngine::GetBackendName() const {
    return "DirectX 11";
}

bool EffectsEngine::Init(void* nativeHwnd, int width, int height, bool debugGfx, bool enableLiveAudio, std::string& outError) {
    mWidth = std::max(width, 64);
    mHeight = std::max(height, 64);
    ComputeRenderDimensions(mRenderW, mRenderH);

    mGfx = new GfxImpl();
    mGfx->hwnd = reinterpret_cast<HWND>(nativeHwnd);

    UINT createFlags = debugGfx ? D3D11_CREATE_DEVICE_DEBUG : 0u;
    const D3D_FEATURE_LEVEL reqLevels[] = { D3D_FEATURE_LEVEL_11_0, D3D_FEATURE_LEVEL_11_1 };
    D3D_FEATURE_LEVEL obtained = D3D_FEATURE_LEVEL_11_0;

    HRESULT hr = D3D11CreateDevice(nullptr, D3D_DRIVER_TYPE_HARDWARE, nullptr, createFlags,
                                   reqLevels, 2, D3D11_SDK_VERSION,
                                   &mGfx->device, &obtained, &mGfx->ctx);
    if (FAILED(hr) && debugGfx) {
        hr = D3D11CreateDevice(nullptr, D3D_DRIVER_TYPE_HARDWARE, nullptr, 0,
                               reqLevels, 2, D3D11_SDK_VERSION,
                               &mGfx->device, &obtained, &mGfx->ctx);
    }
    if (FAILED(hr)) {
        outError = "Failed to initialize Direct3D 11 device.";
        Shutdown();
        return false;
    }

    IDXGIDevice* dxgiDev = nullptr;
    IDXGIAdapter* adapter = nullptr;
    IDXGIFactory2* factory2 = nullptr;
    if (SUCCEEDED(mGfx->device->QueryInterface(__uuidof(IDXGIDevice), reinterpret_cast<void**>(&dxgiDev))) &&
        SUCCEEDED(dxgiDev->GetAdapter(&adapter)) &&
        SUCCEEDED(adapter->GetParent(__uuidof(IDXGIFactory2), reinterpret_cast<void**>(&factory2)))) {

        DXGI_ADAPTER_DESC ad{};
        if (SUCCEEDED(adapter->GetDesc(&ad))) {
            char nameUtf8[256] = {};
            WideCharToMultiByte(CP_UTF8, 0, ad.Description, -1, nameUtf8, sizeof(nameUtf8), nullptr, nullptr);
            std::printf("[DX11] Adapter : %s (VRAM %zu MB)\n",
                        nameUtf8, static_cast<size_t>(ad.DedicatedVideoMemory / (1024 * 1024)));
        }

        IDXGIFactory5* factory5 = nullptr;
        if (SUCCEEDED(factory2->QueryInterface(__uuidof(IDXGIFactory5), reinterpret_cast<void**>(&factory5)))) {
            BOOL allowTearing = FALSE;
            if (SUCCEEDED(factory5->CheckFeatureSupport(DXGI_FEATURE_PRESENT_ALLOW_TEARING,
                                                        &allowTearing, sizeof(allowTearing)))) {
                mGfx->tearingSupported = (allowTearing == TRUE);
            }
            factory5->Release();
        }

        DXGI_SWAP_CHAIN_DESC1 scd{};
        scd.Width = static_cast<UINT>(mWidth);
        scd.Height = static_cast<UINT>(mHeight);
        scd.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
        scd.SampleDesc.Count = 1;
        scd.BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT;
        scd.BufferCount = 2;
        scd.Scaling = DXGI_SCALING_STRETCH;
        scd.SwapEffect = DXGI_SWAP_EFFECT_FLIP_DISCARD;
        scd.Flags = mGfx->tearingSupported ? DXGI_SWAP_CHAIN_FLAG_ALLOW_TEARING : 0u;
        mGfx->flipSwapChain = true;

        hr = factory2->CreateSwapChainForHwnd(mGfx->device, mGfx->hwnd, &scd, nullptr, nullptr, &mGfx->swapChain);
        if (FAILED(hr)) {
            scd.SwapEffect = DXGI_SWAP_EFFECT_DISCARD;
            scd.BufferCount = 1;
            scd.Flags = 0;
            mGfx->tearingSupported = false;
            mGfx->flipSwapChain = false;
            hr = factory2->CreateSwapChainForHwnd(mGfx->device, mGfx->hwnd, &scd, nullptr, nullptr, &mGfx->swapChain);
        }
        factory2->MakeWindowAssociation(mGfx->hwnd, DXGI_MWA_NO_ALT_ENTER);
    } else {
        hr = E_FAIL;
    }
    SafeRelease(factory2);
    SafeRelease(adapter);
    SafeRelease(dxgiDev);

    if (FAILED(hr) || !mGfx->swapChain || !mGfx->CreateBackBufferRTV()) {
        outError = "Failed to create DXGI SwapChain.";
        Shutdown();
        return false;
    }

    // Create precompiled SM 5.0 shaders (zero runtime D3DCompile latency)
    if (FAILED(mGfx->device->CreateVertexShader(g_vsFullscreen, sizeof(g_vsFullscreen), nullptr, &mGfx->vsFullscreen)) ||
        FAILED(mGfx->device->CreatePixelShader(g_psEnv, sizeof(g_psEnv), nullptr, &mGfx->psEnv)) ||
        FAILED(mGfx->device->CreatePixelShader(g_psKaleidoscope, sizeof(g_psKaleidoscope), nullptr, &mGfx->psKaleidoscope)) ||
        FAILED(mGfx->device->CreatePixelShader(g_psGardenBg, sizeof(g_psGardenBg), nullptr, &mGfx->psGardenBg)) ||
        FAILED(mGfx->device->CreatePixelShader(g_psChristmasBg, sizeof(g_psChristmasBg), nullptr, &mGfx->psChristmasBg)) ||
        FAILED(mGfx->device->CreateComputeShader(g_csParticle, sizeof(g_csParticle), nullptr, &mGfx->csParticle)) ||
        FAILED(mGfx->device->CreateVertexShader(g_vsParticle, sizeof(g_vsParticle), nullptr, &mGfx->vsParticle)) ||
        FAILED(mGfx->device->CreatePixelShader(g_psParticle, sizeof(g_psParticle), nullptr, &mGfx->psParticle)) ||
        FAILED(mGfx->device->CreateVertexShader(g_vsCube, sizeof(g_vsCube), nullptr, &mGfx->vsCube)) ||
        FAILED(mGfx->device->CreatePixelShader(g_psCube, sizeof(g_psCube), nullptr, &mGfx->psCube)) ||
        FAILED(mGfx->device->CreateVertexShader(g_vsAquarium, sizeof(g_vsAquarium), nullptr, &mGfx->vsAquarium)) ||
        FAILED(mGfx->device->CreatePixelShader(g_psAquarium, sizeof(g_psAquarium), nullptr, &mGfx->psAquarium)) ||
        FAILED(mGfx->device->CreateVertexShader(g_vsGarden, sizeof(g_vsGarden), nullptr, &mGfx->vsGarden)) ||
        FAILED(mGfx->device->CreatePixelShader(g_psGarden, sizeof(g_psGarden), nullptr, &mGfx->psGarden)) ||
        FAILED(mGfx->device->CreateVertexShader(g_vsChristmas, sizeof(g_vsChristmas), nullptr, &mGfx->vsChristmas)) ||
        FAILED(mGfx->device->CreatePixelShader(g_psChristmas, sizeof(g_psChristmas), nullptr, &mGfx->psChristmas)) ||
        FAILED(mGfx->device->CreatePixelShader(g_psTrailDecay, sizeof(g_psTrailDecay), nullptr, &mGfx->psTrailDecay)) ||
        FAILED(mGfx->device->CreatePixelShader(g_psBright, sizeof(g_psBright), nullptr, &mGfx->psBright)) ||
        FAILED(mGfx->device->CreatePixelShader(g_psBlur, sizeof(g_psBlur), nullptr, &mGfx->psBlur)) ||
        FAILED(mGfx->device->CreatePixelShader(g_psComposite, sizeof(g_psComposite), nullptr, &mGfx->psComposite))) {
        outError = "Failed to instantiate precompiled DirectX 11 shaders.";
        Shutdown();
        return false;
    }

    auto makeCB = [&](UINT byteSize, ID3D11Buffer** outBuf) -> bool {
        D3D11_BUFFER_DESC bd{};
        bd.ByteWidth = byteSize;
        bd.Usage = D3D11_USAGE_DYNAMIC;
        bd.BindFlags = D3D11_BIND_CONSTANT_BUFFER;
        bd.CPUAccessFlags = D3D11_CPU_ACCESS_WRITE;
        return SUCCEEDED(mGfx->device->CreateBuffer(&bd, nullptr, outBuf));
    };
    if (!makeCB(sizeof(EnvCBData), &mGfx->cbEnv) ||
        !makeCB(sizeof(ComputeCBData), &mGfx->cbCompute) ||
        !makeCB(sizeof(ParticleCBData), &mGfx->cbParticle) ||
        !makeCB(sizeof(CubeCBData), &mGfx->cbCube) ||
        !makeCB(sizeof(PostCBData), &mGfx->cbPost)) {
        outError = "Failed to allocate DX11 constant buffers.";
        Shutdown();
        return false;
    }

    // Initialize particle StructuredBuffer + SRV + UAV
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

    D3D11_BUFFER_DESC pDesc{};
    pDesc.ByteWidth = static_cast<UINT>(initData.size() * sizeof(GpuParticle));
    pDesc.Usage = D3D11_USAGE_DEFAULT;
    pDesc.BindFlags = D3D11_BIND_UNORDERED_ACCESS | D3D11_BIND_SHADER_RESOURCE;
    pDesc.MiscFlags = D3D11_RESOURCE_MISC_BUFFER_STRUCTURED;
    pDesc.StructureByteStride = sizeof(GpuParticle);
    D3D11_SUBRESOURCE_DATA pSub{ initData.data(), 0, 0 };
    if (FAILED(mGfx->device->CreateBuffer(&pDesc, &pSub, &mGfx->particleBuf)) ||
        FAILED(mGfx->device->CreateShaderResourceView(mGfx->particleBuf, nullptr, &mGfx->particleSrv)) ||
        FAILED(mGfx->device->CreateUnorderedAccessView(mGfx->particleBuf, nullptr, &mGfx->particleUav))) {
        outError = "Failed to allocate DX11 Particle StructuredBuffer.";
        Shutdown();
        return false;
    }

    D3D11_BUFFER_DESC cDesc{};
    cDesc.ByteWidth = static_cast<UINT>(TetrisScene::kMaxCubes * sizeof(TetrisCubeInstance));
    cDesc.Usage = D3D11_USAGE_DYNAMIC;
    cDesc.BindFlags = D3D11_BIND_SHADER_RESOURCE;
    cDesc.CPUAccessFlags = D3D11_CPU_ACCESS_WRITE;
    cDesc.MiscFlags = D3D11_RESOURCE_MISC_BUFFER_STRUCTURED;
    cDesc.StructureByteStride = sizeof(TetrisCubeInstance);
    if (FAILED(mGfx->device->CreateBuffer(&cDesc, nullptr, &mGfx->cubeBuf)) ||
        FAILED(mGfx->device->CreateShaderResourceView(mGfx->cubeBuf, nullptr, &mGfx->cubeSrv))) {
        outError = "Failed to allocate DX11 Cube StructuredBuffer.";
        Shutdown();
        return false;
    }

    D3D11_BUFFER_DESC aqDesc = cDesc;
    aqDesc.ByteWidth = static_cast<UINT>(AquariumScene::kMaxEntities * sizeof(AquariumEntity));
    aqDesc.StructureByteStride = sizeof(AquariumEntity);
    if (FAILED(mGfx->device->CreateBuffer(&aqDesc, nullptr, &mGfx->aquariumBuf)) ||
        FAILED(mGfx->device->CreateShaderResourceView(mGfx->aquariumBuf, nullptr, &mGfx->aquariumSrv))) {
        outError = "Failed to allocate DX11 Aquarium StructuredBuffer.";
        Shutdown();
        return false;
    }

    D3D11_BUFFER_DESC gdDesc = cDesc;
    gdDesc.ByteWidth = static_cast<UINT>(GardenScene::kMaxEntities * sizeof(GardenEntity));
    gdDesc.StructureByteStride = sizeof(GardenEntity);
    if (FAILED(mGfx->device->CreateBuffer(&gdDesc, nullptr, &mGfx->gardenBuf)) ||
        FAILED(mGfx->device->CreateShaderResourceView(mGfx->gardenBuf, nullptr, &mGfx->gardenSrv))) {
        outError = "Failed to allocate DX11 Garden StructuredBuffer.";
        Shutdown();
        return false;
    }

    D3D11_BUFFER_DESC xmDesc = cDesc;
    xmDesc.ByteWidth = static_cast<UINT>(ChristmasScene::kMaxEntities * sizeof(ChristmasEntity));
    xmDesc.StructureByteStride = sizeof(ChristmasEntity);
    if (FAILED(mGfx->device->CreateBuffer(&xmDesc, nullptr, &mGfx->christmasBuf)) ||
        FAILED(mGfx->device->CreateShaderResourceView(mGfx->christmasBuf, nullptr, &mGfx->christmasSrv))) {
        outError = "Failed to allocate DX11 Christmas StructuredBuffer.";
        Shutdown();
        return false;
    }

    D3D11_SAMPLER_DESC sd{};
    sd.Filter = D3D11_FILTER_MIN_MAG_MIP_LINEAR;
    sd.AddressU = D3D11_TEXTURE_ADDRESS_CLAMP;
    sd.AddressV = D3D11_TEXTURE_ADDRESS_CLAMP;
    sd.AddressW = D3D11_TEXTURE_ADDRESS_CLAMP;
    mGfx->device->CreateSamplerState(&sd, &mGfx->linearClampSamp);

    D3D11_RASTERIZER_DESC rsd{};
    rsd.FillMode = D3D11_FILL_SOLID;
    rsd.CullMode = D3D11_CULL_NONE;
    rsd.DepthClipEnable = TRUE;
    mGfx->device->CreateRasterizerState(&rsd, &mGfx->rsCullNone);

    D3D11_DEPTH_STENCIL_DESC dsd{};
    dsd.DepthEnable = FALSE;
    dsd.DepthWriteMask = D3D11_DEPTH_WRITE_MASK_ZERO;
    mGfx->device->CreateDepthStencilState(&dsd, &mGfx->dsDisabled);

    dsd.DepthEnable = TRUE;
    dsd.DepthWriteMask = D3D11_DEPTH_WRITE_MASK_ALL;
    dsd.DepthFunc = D3D11_COMPARISON_LESS;
    mGfx->device->CreateDepthStencilState(&dsd, &mGfx->dsLessWrite);

    dsd.DepthWriteMask = D3D11_DEPTH_WRITE_MASK_ZERO;
    mGfx->device->CreateDepthStencilState(&dsd, &mGfx->dsLessReadOnly);

    D3D11_BLEND_DESC bsd{};
    bsd.RenderTarget[0].BlendEnable = FALSE;
    bsd.RenderTarget[0].RenderTargetWriteMask = D3D11_COLOR_WRITE_ENABLE_ALL;
    mGfx->device->CreateBlendState(&bsd, &mGfx->bsOpaque);

    bsd.RenderTarget[0].BlendEnable = TRUE;
    bsd.RenderTarget[0].SrcBlend = D3D11_BLEND_ONE;
    bsd.RenderTarget[0].DestBlend = D3D11_BLEND_ONE;
    bsd.RenderTarget[0].BlendOp = D3D11_BLEND_OP_ADD;
    bsd.RenderTarget[0].SrcBlendAlpha = D3D11_BLEND_ONE;
    bsd.RenderTarget[0].DestBlendAlpha = D3D11_BLEND_ONE;
    bsd.RenderTarget[0].BlendOpAlpha = D3D11_BLEND_OP_ADD;
    mGfx->device->CreateBlendState(&bsd, &mGfx->bsAdditive);

    bsd.RenderTarget[0].SrcBlend = D3D11_BLEND_SRC_ALPHA;
    bsd.RenderTarget[0].DestBlend = D3D11_BLEND_ONE;
    bsd.RenderTarget[0].SrcBlendAlpha = D3D11_BLEND_SRC_ALPHA;
    bsd.RenderTarget[0].DestBlendAlpha = D3D11_BLEND_ONE;
    mGfx->device->CreateBlendState(&bsd, &mGfx->bsAlphaAdd);

    bsd.RenderTarget[0].SrcBlend = D3D11_BLEND_SRC_ALPHA;
    bsd.RenderTarget[0].DestBlend = D3D11_BLEND_INV_SRC_ALPHA;
    bsd.RenderTarget[0].SrcBlendAlpha = D3D11_BLEND_ONE;
    bsd.RenderTarget[0].DestBlendAlpha = D3D11_BLEND_ZERO;
    mGfx->device->CreateBlendState(&bsd, &mGfx->bsAlphaBlend);

    if (!mGfx->CreateOffscreen(mRenderW, mRenderH)) {
        outError = "Failed to allocate DX11 HDR render targets.";
        Shutdown();
        return false;
    }

    if (!mGfx->hud.Init(mGfx->device, outError)) {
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
    SetHdrMode(HdrMode::Off);
    return true;
}

void EffectsEngine::Shutdown() {
    mAudio.Shutdown();
    if (!mGfx) return;

    mGfx->hud.Shutdown();
    mGfx->DestroyOffscreen();
    SafeRelease(mGfx->backBufferRtv);

    SafeRelease(mGfx->bsAlphaBlend);
    SafeRelease(mGfx->bsAlphaAdd);
    SafeRelease(mGfx->bsAdditive);
    SafeRelease(mGfx->bsOpaque);
    SafeRelease(mGfx->dsLessReadOnly);
    SafeRelease(mGfx->dsLessWrite);
    SafeRelease(mGfx->dsDisabled);
    SafeRelease(mGfx->rsCullNone);
    SafeRelease(mGfx->linearClampSamp);

    SafeRelease(mGfx->christmasSrv);
    SafeRelease(mGfx->christmasBuf);
    SafeRelease(mGfx->gardenSrv);
    SafeRelease(mGfx->gardenBuf);
    SafeRelease(mGfx->aquariumSrv);
    SafeRelease(mGfx->aquariumBuf);
    SafeRelease(mGfx->cubeSrv);
    SafeRelease(mGfx->cubeBuf);
    SafeRelease(mGfx->particleUav);
    SafeRelease(mGfx->particleSrv);
    SafeRelease(mGfx->particleBuf);

    SafeRelease(mGfx->cbPost);
    SafeRelease(mGfx->cbCube);
    SafeRelease(mGfx->cbParticle);
    SafeRelease(mGfx->cbCompute);
    SafeRelease(mGfx->cbEnv);

    SafeRelease(mGfx->psComposite);
    SafeRelease(mGfx->psBlur);
    SafeRelease(mGfx->psBright);
    SafeRelease(mGfx->psTrailDecay);
    SafeRelease(mGfx->psChristmas);
    SafeRelease(mGfx->vsChristmas);
    SafeRelease(mGfx->psGarden);
    SafeRelease(mGfx->vsGarden);
    SafeRelease(mGfx->psAquarium);
    SafeRelease(mGfx->vsAquarium);
    SafeRelease(mGfx->psCube);
    SafeRelease(mGfx->vsCube);
    SafeRelease(mGfx->psParticle);
    SafeRelease(mGfx->vsParticle);
    SafeRelease(mGfx->csParticle);
    SafeRelease(mGfx->psChristmasBg);
    SafeRelease(mGfx->psGardenBg);
    SafeRelease(mGfx->psKaleidoscope);
    SafeRelease(mGfx->psEnv);
    SafeRelease(mGfx->vsFullscreen);

    if (mGfx->swapChain) {
        mGfx->swapChain->SetFullscreenState(FALSE, nullptr);
    }
    SafeRelease(mGfx->swapChain);
    SafeRelease(mGfx->ctx);
    SafeRelease(mGfx->device);

    delete mGfx;
    mGfx = nullptr;
}

void EffectsEngine::Resize(int width, int height) {
    if (!mGfx || !mGfx->swapChain || width < 64 || height < 64) return;
    bool backBufferChanged = (width != mWidth || height != mHeight);
    mWidth = width;
    mHeight = height;

    if (backBufferChanged) {
        mGfx->ctx->OMSetRenderTargets(0, nullptr, nullptr);
        SafeRelease(mGfx->backBufferRtv);
        UINT flags = mGfx->tearingSupported ? DXGI_SWAP_CHAIN_FLAG_ALLOW_TEARING : 0u;
        mGfx->swapChain->ResizeBuffers(0, static_cast<UINT>(mWidth), static_cast<UINT>(mHeight),
                                       DXGI_FORMAT_UNKNOWN, flags);
        mGfx->CreateBackBufferRTV();
    }

    int newRW = 0, newRH = 0;
    ComputeRenderDimensions(newRW, newRH);
    if (newRW != mRenderW || newRH != mRenderH) {
        mRenderW = newRW;
        mRenderH = newRH;
        mGfx->DestroyOffscreen();
        mGfx->CreateOffscreen(mRenderW, mRenderH);
    }
}

void EffectsEngine::Present() {
    if (!mGfx || !mGfx->swapChain) return;
    UINT syncInterval = mVSync ? 1u : 0u;
    UINT flags = (!mVSync && mGfx->tearingSupported) ? DXGI_PRESENT_ALLOW_TEARING : 0u;
    mGfx->swapChain->Present(syncInterval, flags);
}

void EffectsEngine::SetVSync(bool enabled) {
    mVSync = enabled;
}

void EffectsEngine::SetHdrMode(HdrMode mode) {
    mHdrMode = mode;
    if (!mGfx || !mGfx->swapChain || !mGfx->ctx) {
        mHdrNativeActive = false;
        return;
    }

    // Re-query DXGI Output6 so toggling Windows HDR on/off at runtime is detected live
    mHdrDisplaySupported = false;
    mHdrMaxNits = 600.0f;
    IDXGIOutput* out = nullptr;
    if (SUCCEEDED(mGfx->swapChain->GetContainingOutput(&out)) && out) {
        IDXGIOutput6* out6 = nullptr;
        if (SUCCEEDED(out->QueryInterface(__uuidof(IDXGIOutput6), reinterpret_cast<void**>(&out6))) && out6) {
            DXGI_OUTPUT_DESC1 desc1{};
            if (SUCCEEDED(out6->GetDesc1(&desc1))) {
                mHdrDisplaySupported = (desc1.ColorSpace == DXGI_COLOR_SPACE_RGB_FULL_G2084_NONE_P2020);
                if (desc1.MaxLuminance > 100.0f) {
                    mHdrMaxNits = math3d::clamp(desc1.MaxLuminance, 400.0f, 1200.0f);
                }
            }
            out6->Release();
        }
        out->Release();
    }

    bool wantNative = (mode != HdrMode::Off) && mHdrDisplaySupported && mGfx->flipSwapChain;
    if (wantNative != mHdrNativeActive) {
        mGfx->ctx->OMSetRenderTargets(0, nullptr, nullptr);
        SafeRelease(mGfx->backBufferRtv);
        UINT flags = mGfx->tearingSupported ? DXGI_SWAP_CHAIN_FLAG_ALLOW_TEARING : 0u;
        DXGI_FORMAT fmt = wantNative ? DXGI_FORMAT_R16G16B16A16_FLOAT : DXGI_FORMAT_R8G8B8A8_UNORM;
        HRESULT hr = mGfx->swapChain->ResizeBuffers(0, static_cast<UINT>(mWidth), static_cast<UINT>(mHeight), fmt, flags);
        bool ok = SUCCEEDED(hr);
        if (ok) {
            IDXGISwapChain3* sc3 = nullptr;
            if (SUCCEEDED(mGfx->swapChain->QueryInterface(__uuidof(IDXGISwapChain3), reinterpret_cast<void**>(&sc3))) && sc3) {
                DXGI_COLOR_SPACE_TYPE cs = wantNative
                    ? DXGI_COLOR_SPACE_RGB_FULL_G10_NONE_P709
                    : DXGI_COLOR_SPACE_RGB_FULL_G22_NONE_P709;
                UINT csSupport = 0;
                if (SUCCEEDED(sc3->CheckColorSpaceSupport(cs, &csSupport)) &&
                    (csSupport & DXGI_SWAP_CHAIN_COLOR_SPACE_SUPPORT_FLAG_PRESENT) != 0) {
                    ok = SUCCEEDED(sc3->SetColorSpace1(cs));
                } else if (wantNative) {
                    ok = false;
                }
                sc3->Release();
            } else if (wantNative) {
                ok = false;
            }
        }
        if (ok) {
            mHdrNativeActive = wantNative;
        } else {
            mGfx->swapChain->ResizeBuffers(0, static_cast<UINT>(mWidth), static_cast<UINT>(mHeight),
                                           DXGI_FORMAT_R8G8B8A8_UNORM, flags);
            IDXGISwapChain3* sc3 = nullptr;
            if (SUCCEEDED(mGfx->swapChain->QueryInterface(__uuidof(IDXGISwapChain3), reinterpret_cast<void**>(&sc3))) && sc3) {
                sc3->SetColorSpace1(DXGI_COLOR_SPACE_RGB_FULL_G22_NONE_P709);
                sc3->Release();
            }
            mHdrNativeActive = false;
        }
        mGfx->CreateBackBufferRTV();
    }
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
    ComputeCamera(camPos, camFwd, camRight, camUp, viewProj, true);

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

    ComputeCBData cb{};
    cb.uParamsA[0] = mParamsA.x; cb.uParamsA[1] = mParamsA.y; cb.uParamsA[2] = mParamsA.z; cb.uParamsA[3] = mParamsA.w;
    cb.uParamsB[0] = mParamsB.x; cb.uParamsB[1] = mParamsB.y; cb.uParamsB[2] = mParamsB.z; cb.uParamsB[3] = mParamsB.w;
    cb.uMouseWorld[0] = mMouseWorld.x; cb.uMouseWorld[1] = mMouseWorld.y; cb.uMouseWorld[2] = mMouseWorld.z; cb.uMouseWorld[3] = mMouseWorld.w;
    for (int i = 0; i < 4; ++i) {
        cb.uClearBursts[i][0] = bursts[i].x; cb.uClearBursts[i][1] = bursts[i].y;
        cb.uClearBursts[i][2] = bursts[i].z; cb.uClearBursts[i][3] = bursts[i].w;
        cb.uAudioBands[i][0] = mLastAudio.bands[i * 4 + 0];
        cb.uAudioBands[i][1] = mLastAudio.bands[i * 4 + 1];
        cb.uAudioBands[i][2] = mLastAudio.bands[i * 4 + 2];
        cb.uAudioBands[i][3] = mLastAudio.bands[i * 4 + 3];
    }
    cb.uAudio[0] = mLastAudio.bass; cb.uAudio[1] = mLastAudio.mid;
    cb.uAudio[2] = mLastAudio.treble; cb.uAudio[3] = mLastAudio.overall;
    cb.uParticleCount = static_cast<int32_t>(mParticleCount);
    cb.uTime = mTime;
    cb.uDt = safeDt;
    cb.uTheme = mTheme;
    cb.uPulse = 0.5f + 0.5f * std::sin(mTime * 2.6f) + (mAudio.IsEnabled() ? mLastAudio.bass * 0.45f : 0.0f);
    cb.uQuality = GetQualityFactor();
    UpdateConstantBuffer(mGfx->ctx, mGfx->cbCompute, cb);

    ID3D11ShaderResourceView* nullSrvs[4] = { nullptr, nullptr, nullptr, nullptr };
    mGfx->ctx->VSSetShaderResources(0, 4, nullSrvs);
    mGfx->ctx->PSSetShaderResources(0, 4, nullSrvs);

    mGfx->ctx->CSSetShader(mGfx->csParticle, nullptr, 0);
    mGfx->ctx->CSSetConstantBuffers(0, 1, &mGfx->cbCompute);
    mGfx->ctx->CSSetUnorderedAccessViews(0, 1, &mGfx->particleUav, nullptr);

    UINT groups = (mParticleCount + 255u) / 256u;
    mGfx->ctx->Dispatch(groups, 1, 1);

    ID3D11UnorderedAccessView* nullUav = nullptr;
    mGfx->ctx->CSSetUnorderedAccessViews(0, 1, &nullUav, nullptr);
}

void EffectsEngine::Render() {
    if (!mGfx || !mGfx->backBufferRtv) return;
    ID3D11DeviceContext* ctx = mGfx->ctx;

    math3d::Vec3 camPos, camFwd, camRight, camUp;
    math3d::Mat4 viewProj;
    ComputeCamera(camPos, camFwd, camRight, camUp, viewProj, true);

    math3d::Vec3 palA, palB, palC, palD;
    GetBlendedPalette(palA, palB, palC, palD);
    float pulse = 0.5f + 0.5f * std::sin(mTime * 2.6f);

    ID3D11ShaderResourceView* nullSrvs[4] = { nullptr, nullptr, nullptr, nullptr };
    const float blendZero[4] = { 0, 0, 0, 0 };

    ctx->IASetInputLayout(nullptr);
    ctx->IASetVertexBuffers(0, 0, nullptr, nullptr, nullptr);
    ctx->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
    ctx->RSSetState(mGfx->rsCullNone);
    ctx->OMSetDepthStencilState(mGfx->dsDisabled, 0);
    ctx->OMSetBlendState(mGfx->bsOpaque, blendZero, 0xffffffff);

    // 1. Render 3D Environment into scaled rtScene
    ctx->PSSetShaderResources(0, 4, nullSrvs);
    ctx->OMSetRenderTargets(1, &mGfx->rtScene.rtv, nullptr);
    D3D11_VIEWPORT vpScene{ 0.0f, 0.0f, static_cast<float>(mGfx->rtScene.w), static_cast<float>(mGfx->rtScene.h), 0.0f, 1.0f };
    ctx->RSSetViewports(1, &vpScene);

    math3d::Vec4 bursts[TetrisScene::kMaxClearBursts];
    auto fillBurstsForTheme = [&](int themeId) {
        if (themeId == 14) FillFireworksBursts(bursts);
        else if (themeId == 15) mSnake.GetClearBursts(bursts);
        else if (themeId == 17) mAquarium.GetBiteBursts(bursts);
        else if (themeId == 18) FillKaleidoscopeBursts(bursts);
        else if (themeId == 19) mGarden.GetWindBursts(bursts);
        else if (themeId == 20) mChristmas.GetSceneBursts(bursts);
        else if (themeId == 21) mBreakout.GetExplosionBursts(bursts);
        else mTetris.GetClearBursts(bursts);
    };
    auto getEnvPsForTheme = [&](int themeId) -> ID3D11PixelShader* {
        if (themeId == 18) return mGfx->psKaleidoscope;
        if (themeId == 19) return mGfx->psGardenBg;
        if (themeId == 20) return mGfx->psChristmasBg;
        return mGfx->psEnv;
    };
    auto getEnvFlagForTheme = [&](int themeId) -> float {
        if (themeId == 21) return static_cast<float>(static_cast<int>(mBreakout.GetBackdropStyle()));
        if (themeId == 19) return static_cast<float>(static_cast<int>(mGarden.GetAtmosphere()));
        if (themeId == 20) return static_cast<float>(static_cast<int>(mChristmas.GetAtmosphere()));
        return mAquarium.IsNightMode() ? 1.0f : 0.0f;
    };

    EnvCBData envCb{};
    envCb.uParamsA[0] = mParamsA.x; envCb.uParamsA[1] = mParamsA.y; envCb.uParamsA[2] = mParamsA.z; envCb.uParamsA[3] = mParamsA.w;
    envCb.uParamsB[0] = mParamsB.x; envCb.uParamsB[1] = mParamsB.y; envCb.uParamsB[2] = mParamsB.z; envCb.uParamsB[3] = mParamsB.w;
    for (int i = 0; i < 4; ++i) {
        envCb.uAudioBands[i][0] = mLastAudio.bands[i * 4 + 0];
        envCb.uAudioBands[i][1] = mLastAudio.bands[i * 4 + 1];
        envCb.uAudioBands[i][2] = mLastAudio.bands[i * 4 + 2];
        envCb.uAudioBands[i][3] = mLastAudio.bands[i * 4 + 3];
    }
    envCb.uAudio[0] = mLastAudio.bass; envCb.uAudio[1] = mLastAudio.mid;
    envCb.uAudio[2] = mLastAudio.treble; envCb.uAudio[3] = mLastAudio.overall;
    envCb.uCamPos[0] = camPos.x; envCb.uCamPos[1] = camPos.y; envCb.uCamPos[2] = camPos.z; envCb.uTime = mTime;
    envCb.uCamForward[0] = camFwd.x; envCb.uCamForward[1] = camFwd.y; envCb.uCamForward[2] = camFwd.z;
    envCb.uCamRight[0] = camRight.x; envCb.uCamRight[1] = camRight.y; envCb.uCamRight[2] = camRight.z;
    envCb.uCamUp[0] = camUp.x; envCb.uCamUp[1] = camUp.y; envCb.uCamUp[2] = camUp.z;
    envCb.uPalA[0] = palA.x; envCb.uPalA[1] = palA.y; envCb.uPalA[2] = palA.z;
    envCb.uPulse = pulse + (mAudio.IsEnabled() ? mLastAudio.bass * 0.45f : 0.0f);
    envCb.uPalB[0] = palB.x; envCb.uPalB[1] = palB.y; envCb.uPalB[2] = palB.z; envCb.uQuality = GetQualityFactor();
    envCb.uPalC[0] = palC.x; envCb.uPalC[1] = palC.y; envCb.uPalC[2] = palC.z; envCb.uEnvFlag = getEnvFlagForTheme(mTheme);
    envCb.uPalD[0] = palD.x; envCb.uPalD[1] = palD.y; envCb.uPalD[2] = palD.z;
    envCb.uResolution[0] = static_cast<float>(mGfx->rtScene.w);
    envCb.uResolution[1] = static_cast<float>(mGfx->rtScene.h);

    auto applyBursts = [&]() {
        for (int i = 0; i < 4; ++i) {
            envCb.uClearBursts[i][0] = bursts[i].x; envCb.uClearBursts[i][1] = bursts[i].y;
            envCb.uClearBursts[i][2] = bursts[i].z; envCb.uClearBursts[i][3] = bursts[i].w;
        }
    };

    ctx->VSSetShader(mGfx->vsFullscreen, nullptr, 0);
    ctx->PSSetConstantBuffers(0, 1, &mGfx->cbEnv);

    bool isFading = (mThemeTransition < 0.999f && mPrevTheme != mTheme);
    bool splitFade = isFading && (getEnvPsForTheme(mTheme) != getEnvPsForTheme(mPrevTheme));
    if (!splitFade) {
        fillBurstsForTheme(mTheme);
        applyBursts();
        envCb.uEnvFlag = getEnvFlagForTheme(mTheme);
        envCb.uTheme = mTheme; envCb.uPrevTheme = mPrevTheme; envCb.uTransition = mThemeTransition;
        UpdateConstantBuffer(ctx, mGfx->cbEnv, envCb);
        ctx->PSSetShader(getEnvPsForTheme(mTheme), nullptr, 0);
        ctx->Draw(3, 0);
    } else {
        auto isDedicatedBg = [](int tid) { return tid == 18 || tid == 19 || tid == 20; };
        int baseTheme = isDedicatedBg(mTheme) ? mPrevTheme : mTheme;
        int overlayTheme = isDedicatedBg(mTheme) ? mTheme : mPrevTheme;
        fillBurstsForTheme(baseTheme);
        applyBursts();
        envCb.uEnvFlag = getEnvFlagForTheme(baseTheme);
        envCb.uTheme = baseTheme; envCb.uPrevTheme = baseTheme; envCb.uTransition = 1.0f;
        UpdateConstantBuffer(ctx, mGfx->cbEnv, envCb);
        ctx->PSSetShader(getEnvPsForTheme(baseTheme), nullptr, 0);
        ctx->Draw(3, 0);

        fillBurstsForTheme(overlayTheme);
        applyBursts();
        envCb.uEnvFlag = getEnvFlagForTheme(overlayTheme);
        envCb.uTheme = mTheme; envCb.uPrevTheme = mPrevTheme; envCb.uTransition = mThemeTransition;
        UpdateConstantBuffer(ctx, mGfx->cbEnv, envCb);
        ctx->OMSetBlendState(mGfx->bsAlphaBlend, blendZero, 0xffffffff);
        ctx->PSSetShader(getEnvPsForTheme(overlayTheme), nullptr, 0);
        ctx->Draw(3, 0);
        ctx->OMSetBlendState(mGfx->bsOpaque, blendZero, 0xffffffff);
    }

    // 1.5 Hyper Tetris AI (Theme 8), 3D AI Snake Battle (Theme 15) & 3D Hyper Breakout (Theme 21) Cubes
    bool drawTetris   = (mTheme == 8  || (mPrevTheme == 8  && mThemeTransition < 1.0f));
    bool drawSnake    = (mTheme == 15 || (mPrevTheme == 15 && mThemeTransition < 1.0f));
    bool drawBreakout = (mTheme == 21 || (mPrevTheme == 21 && mThemeTransition < 1.0f));
    if (drawTetris || drawSnake || drawBreakout) {
        ctx->ClearDepthStencilView(mGfx->depthDsv, D3D11_CLEAR_DEPTH, 1.0f, 0);
        ctx->OMSetRenderTargets(1, &mGfx->rtScene.rtv, mGfx->depthDsv);

        CubeCBData cubeCb{};
        std::memcpy(cubeCb.uViewProj, viewProj.m, sizeof(cubeCb.uViewProj));
        cubeCb.uCamPos[0] = camPos.x; cubeCb.uCamPos[1] = camPos.y; cubeCb.uCamPos[2] = camPos.z;
        cubeCb.uTime = mTime;
        UpdateConstantBuffer(ctx, mGfx->cbCube, cubeCb);

        ctx->VSSetShader(mGfx->vsCube, nullptr, 0);
        ctx->VSSetConstantBuffers(0, 1, &mGfx->cbCube);
        ctx->VSSetShaderResources(0, 1, &mGfx->cubeSrv);
        ctx->PSSetShader(mGfx->psCube, nullptr, 0);
        ctx->PSSetConstantBuffers(0, 1, &mGfx->cbCube);

        const auto& opaque = (mTheme == 21 || (!drawTetris && !drawSnake && drawBreakout))
                           ? mBreakout.GetOpaqueCubes()
                           : ((mTheme == 15 || (!drawTetris && drawSnake)) ? mSnake.GetOpaqueCubes() : mTetris.GetOpaqueCubes());
        if (!opaque.empty()) {
            size_t count = std::min<size_t>(opaque.size(), TetrisScene::kMaxCubes);
            D3D11_MAPPED_SUBRESOURCE mapped{};
            if (SUCCEEDED(ctx->Map(mGfx->cubeBuf, 0, D3D11_MAP_WRITE_DISCARD, 0, &mapped))) {
                std::memcpy(mapped.pData, opaque.data(), count * sizeof(TetrisCubeInstance));
                ctx->Unmap(mGfx->cubeBuf, 0);
            }
            ctx->OMSetDepthStencilState(mGfx->dsLessWrite, 0);
            ctx->OMSetBlendState(mGfx->bsOpaque, blendZero, 0xffffffff);
            ctx->Draw(static_cast<UINT>(count * 36u), 0);
        }

        const auto& addCubes = (mTheme == 21 || (!drawTetris && !drawSnake && drawBreakout))
                             ? mBreakout.GetAdditiveCubes()
                             : ((mTheme == 15 || (!drawTetris && drawSnake)) ? mSnake.GetAdditiveCubes() : mTetris.GetAdditiveCubes());
        if (!addCubes.empty()) {
            size_t count = std::min<size_t>(addCubes.size(), TetrisScene::kMaxCubes);
            D3D11_MAPPED_SUBRESOURCE mapped{};
            if (SUCCEEDED(ctx->Map(mGfx->cubeBuf, 0, D3D11_MAP_WRITE_DISCARD, 0, &mapped))) {
                std::memcpy(mapped.pData, addCubes.data(), count * sizeof(TetrisCubeInstance));
                ctx->Unmap(mGfx->cubeBuf, 0);
            }
            ctx->OMSetDepthStencilState(mGfx->dsLessReadOnly, 0);
            ctx->OMSetBlendState(mGfx->bsAlphaAdd, blendZero, 0xffffffff);
            ctx->Draw(static_cast<UINT>(count * 36u), 0);
        }

        ctx->OMSetDepthStencilState(mGfx->dsDisabled, 0);
        ctx->VSSetShaderResources(0, 4, nullSrvs);
    }

    // 1.6 Cyber Neon Aquarium (Theme 18) 3D Marine Creatures
    bool drawAquarium = (mTheme == 17 || (mPrevTheme == 17 && mThemeTransition < 1.0f));
    if (drawAquarium) {
        if (!(drawTetris || drawSnake || drawBreakout)) {
            ctx->ClearDepthStencilView(mGfx->depthDsv, D3D11_CLEAR_DEPTH, 1.0f, 0);
        }
        ctx->OMSetRenderTargets(1, &mGfx->rtScene.rtv, mGfx->depthDsv);

        CubeCBData aqCb{};
        std::memcpy(aqCb.uViewProj, viewProj.m, sizeof(aqCb.uViewProj));
        aqCb.uCamPos[0] = camPos.x; aqCb.uCamPos[1] = camPos.y; aqCb.uCamPos[2] = camPos.z;
        aqCb.uTime = mTime;
        UpdateConstantBuffer(ctx, mGfx->cbCube, aqCb);

        ctx->VSSetShader(mGfx->vsAquarium, nullptr, 0);
        ctx->VSSetConstantBuffers(0, 1, &mGfx->cbCube);
        ctx->VSSetShaderResources(0, 1, &mGfx->aquariumSrv);
        ctx->PSSetShader(mGfx->psAquarium, nullptr, 0);
        ctx->PSSetConstantBuffers(0, 1, &mGfx->cbCube);

        const auto& opaqueAq = mAquarium.GetOpaqueEntities();
        if (!opaqueAq.empty()) {
            size_t count = std::min<size_t>(opaqueAq.size(), AquariumScene::kMaxEntities);
            D3D11_MAPPED_SUBRESOURCE mapped{};
            if (SUCCEEDED(ctx->Map(mGfx->aquariumBuf, 0, D3D11_MAP_WRITE_DISCARD, 0, &mapped))) {
                std::memcpy(mapped.pData, opaqueAq.data(), count * sizeof(AquariumEntity));
                ctx->Unmap(mGfx->aquariumBuf, 0);
            }
            ctx->OMSetDepthStencilState(mGfx->dsLessWrite, 0);
            ctx->OMSetBlendState(mGfx->bsOpaque, blendZero, 0xffffffff);
            ctx->Draw(static_cast<UINT>(count * 108u), 0);
        }

        const auto& addAq = mAquarium.GetAdditiveEntities();
        if (!addAq.empty()) {
            size_t count = std::min<size_t>(addAq.size(), AquariumScene::kMaxEntities);
            D3D11_MAPPED_SUBRESOURCE mapped{};
            if (SUCCEEDED(ctx->Map(mGfx->aquariumBuf, 0, D3D11_MAP_WRITE_DISCARD, 0, &mapped))) {
                std::memcpy(mapped.pData, addAq.data(), count * sizeof(AquariumEntity));
                ctx->Unmap(mGfx->aquariumBuf, 0);
            }
            ctx->OMSetDepthStencilState(mGfx->dsLessReadOnly, 0);
            ctx->OMSetBlendState(mGfx->bsAlphaAdd, blendZero, 0xffffffff);
            ctx->Draw(static_cast<UINT>(count * 108u), 0);
        }

        ctx->OMSetDepthStencilState(mGfx->dsDisabled, 0);
        ctx->VSSetShaderResources(0, 4, nullSrvs);
    }

    // 1.7 Blooming Garden (Theme 20) 3D Flowers, Butterflies, Bees, Petals & Leaves
    bool drawGarden = (mTheme == 19 || (mPrevTheme == 19 && mThemeTransition < 1.0f));
    if (drawGarden) {
        if (!(drawTetris || drawSnake || drawBreakout || drawAquarium)) {
            ctx->ClearDepthStencilView(mGfx->depthDsv, D3D11_CLEAR_DEPTH, 1.0f, 0);
        }
        ctx->OMSetRenderTargets(1, &mGfx->rtScene.rtv, mGfx->depthDsv);

        CubeCBData gdCb{};
        std::memcpy(gdCb.uViewProj, viewProj.m, sizeof(gdCb.uViewProj));
        gdCb.uCamPos[0] = camPos.x; gdCb.uCamPos[1] = camPos.y; gdCb.uCamPos[2] = camPos.z;
        gdCb.uTime = mTime;
        UpdateConstantBuffer(ctx, mGfx->cbCube, gdCb);

        ctx->VSSetShader(mGfx->vsGarden, nullptr, 0);
        ctx->VSSetConstantBuffers(0, 1, &mGfx->cbCube);
        ctx->VSSetShaderResources(0, 1, &mGfx->gardenSrv);
        ctx->PSSetShader(mGfx->psGarden, nullptr, 0);
        ctx->PSSetConstantBuffers(0, 1, &mGfx->cbCube);

        const auto& opaqueGd = mGarden.GetOpaqueEntities();
        if (!opaqueGd.empty()) {
            size_t count = std::min<size_t>(opaqueGd.size(), GardenScene::kMaxEntities);
            D3D11_MAPPED_SUBRESOURCE mapped{};
            if (SUCCEEDED(ctx->Map(mGfx->gardenBuf, 0, D3D11_MAP_WRITE_DISCARD, 0, &mapped))) {
                std::memcpy(mapped.pData, opaqueGd.data(), count * sizeof(GardenEntity));
                ctx->Unmap(mGfx->gardenBuf, 0);
            }
            ctx->OMSetDepthStencilState(mGfx->dsLessWrite, 0);
            ctx->OMSetBlendState(mGfx->bsOpaque, blendZero, 0xffffffff);
            ctx->Draw(static_cast<UINT>(count * 108u), 0);
        }

        const auto& addGd = mGarden.GetAdditiveEntities();
        if (!addGd.empty()) {
            size_t count = std::min<size_t>(addGd.size(), GardenScene::kMaxEntities);
            D3D11_MAPPED_SUBRESOURCE mapped{};
            if (SUCCEEDED(ctx->Map(mGfx->gardenBuf, 0, D3D11_MAP_WRITE_DISCARD, 0, &mapped))) {
                std::memcpy(mapped.pData, addGd.data(), count * sizeof(GardenEntity));
                ctx->Unmap(mGfx->gardenBuf, 0);
            }
            ctx->OMSetDepthStencilState(mGfx->dsLessReadOnly, 0);
            ctx->OMSetBlendState(mGfx->bsAlphaAdd, blendZero, 0xffffffff);
            ctx->Draw(static_cast<UINT>(count * 108u), 0);
        }

        ctx->OMSetDepthStencilState(mGfx->dsDisabled, 0);
        ctx->VSSetShaderResources(0, 4, nullSrvs);
    }

    // 1.8 Merry Max Christmas Night (Theme 21)
    bool drawChristmas = (mTheme == 20 || (mPrevTheme == 20 && mThemeTransition < 1.0f));
    if (drawChristmas) {
        if (!(drawTetris || drawSnake || drawBreakout || drawAquarium || drawGarden)) {
            ctx->ClearDepthStencilView(mGfx->depthDsv, D3D11_CLEAR_DEPTH, 1.0f, 0);
        }
        ctx->OMSetRenderTargets(1, &mGfx->rtScene.rtv, mGfx->depthDsv);

        CubeCBData xmCb{};
        std::memcpy(xmCb.uViewProj, viewProj.m, sizeof(xmCb.uViewProj));
        xmCb.uCamPos[0] = camPos.x; xmCb.uCamPos[1] = camPos.y; xmCb.uCamPos[2] = camPos.z;
        xmCb.uTime = mTime;
        UpdateConstantBuffer(ctx, mGfx->cbCube, xmCb);

        ctx->VSSetShader(mGfx->vsChristmas, nullptr, 0);
        ctx->VSSetConstantBuffers(0, 1, &mGfx->cbCube);
        ctx->VSSetShaderResources(0, 1, &mGfx->christmasSrv);
        ctx->PSSetShader(mGfx->psChristmas, nullptr, 0);
        ctx->PSSetConstantBuffers(0, 1, &mGfx->cbCube);

        const auto& opaqueXm = mChristmas.GetOpaqueEntities();
        if (!opaqueXm.empty()) {
            size_t count = std::min<size_t>(opaqueXm.size(), ChristmasScene::kMaxEntities);
            xmCb.uVertStride = 144u;
            UpdateConstantBuffer(ctx, mGfx->cbCube, xmCb);
            D3D11_MAPPED_SUBRESOURCE mapped{};
            if (SUCCEEDED(ctx->Map(mGfx->christmasBuf, 0, D3D11_MAP_WRITE_DISCARD, 0, &mapped))) {
                std::memcpy(mapped.pData, opaqueXm.data(), count * sizeof(ChristmasEntity));
                ctx->Unmap(mGfx->christmasBuf, 0);
            }
            ctx->OMSetDepthStencilState(mGfx->dsLessWrite, 0);
            ctx->OMSetBlendState(mGfx->bsOpaque, blendZero, 0xffffffff);
            ctx->Draw(static_cast<UINT>(count * 144u), 0);
        }

        const auto& addXm = mChristmas.GetAdditiveEntities();
        if (!addXm.empty()) {
            size_t count = std::min<size_t>(addXm.size(), ChristmasScene::kMaxEntities);
            xmCb.uVertStride = 12u;
            UpdateConstantBuffer(ctx, mGfx->cbCube, xmCb);
            D3D11_MAPPED_SUBRESOURCE mapped{};
            if (SUCCEEDED(ctx->Map(mGfx->christmasBuf, 0, D3D11_MAP_WRITE_DISCARD, 0, &mapped))) {
                std::memcpy(mapped.pData, addXm.data(), count * sizeof(ChristmasEntity));
                ctx->Unmap(mGfx->christmasBuf, 0);
            }
            ctx->OMSetDepthStencilState(mGfx->dsLessReadOnly, 0);
            ctx->OMSetBlendState(mGfx->bsAlphaAdd, blendZero, 0xffffffff);
            ctx->Draw(static_cast<UINT>(count * 12u), 0);
        }

        ctx->OMSetDepthStencilState(mGfx->dsDisabled, 0);
        ctx->VSSetShaderResources(0, 4, nullSrvs);
    }
    // 2. Motion Trail Feedback (ping-pong)
    static const float kTrailDecays[4] = {0.30f, 0.52f, 0.68f, 0.80f};
    int nextTrail = 1 - mGfx->trailPing;
    ctx->PSSetShaderResources(0, 4, nullSrvs);
    ctx->OMSetRenderTargets(1, &mGfx->rtTrail[nextTrail].rtv, nullptr);
    D3D11_VIEWPORT vpTrail{ 0.0f, 0.0f, static_cast<float>(mGfx->rtTrail[nextTrail].w), static_cast<float>(mGfx->rtTrail[nextTrail].h), 0.0f, 1.0f };
    ctx->RSSetViewports(1, &vpTrail);
    ctx->OMSetBlendState(mGfx->bsOpaque, blendZero, 0xffffffff);

    PostCBData postCb{};
    postCb.uPostA[0] = kTrailDecays[mTrailLevel];
    postCb.uPostA[1] = (mTheme == 0 || mTheme == 7) ? 0.0085f : ((mTheme == 18) ? 0.0045f : 0.0015f);
    UpdateConstantBuffer(ctx, mGfx->cbPost, postCb);

    ctx->VSSetShader(mGfx->vsFullscreen, nullptr, 0);
    ctx->PSSetShader(mGfx->psTrailDecay, nullptr, 0);
    ctx->PSSetConstantBuffers(0, 1, &mGfx->cbPost);
    ctx->PSSetShaderResources(0, 1, &mGfx->rtTrail[mGfx->trailPing].srv);
    ctx->PSSetSamplers(0, 1, &mGfx->linearClampSamp);
    ctx->Draw(3, 0);

    // 2.5 Additive Particles into rtTrail[nextTrail]
    ctx->OMSetBlendState(mGfx->bsAdditive, blendZero, 0xffffffff);
    ParticleCBData pCb{};
    std::memcpy(pCb.uViewProj, viewProj.m, sizeof(pCb.uViewProj));
    pCb.uParamsA[0] = mParamsA.x; pCb.uParamsA[1] = mParamsA.y; pCb.uParamsA[2] = mParamsA.z; pCb.uParamsA[3] = mParamsA.w;
    pCb.uPalA[0] = palA.x; pCb.uPalA[1] = palA.y; pCb.uPalA[2] = palA.z; pCb.uTime = mTime;
    pCb.uPalB[0] = palB.x; pCb.uPalB[1] = palB.y; pCb.uPalB[2] = palB.z; pCb.uTheme = mTheme;
    pCb.uPalC[0] = palC.x; pCb.uPalC[1] = palC.y; pCb.uPalC[2] = palC.z;
    pCb.uPalD[0] = palD.x; pCb.uPalD[1] = palD.y; pCb.uPalD[2] = palD.z;
    pCb.uResolution[0] = static_cast<float>(mGfx->rtTrail[nextTrail].w);
    pCb.uResolution[1] = static_cast<float>(mGfx->rtTrail[nextTrail].h);
    UpdateConstantBuffer(ctx, mGfx->cbParticle, pCb);

    ctx->VSSetShader(mGfx->vsParticle, nullptr, 0);
    ctx->VSSetConstantBuffers(0, 1, &mGfx->cbParticle);
    ctx->VSSetShaderResources(0, 1, &mGfx->particleSrv);
    ctx->PSSetShader(mGfx->psParticle, nullptr, 0);
    ctx->Draw(static_cast<UINT>(mParticleCount * 6u), 0);

    ctx->VSSetShaderResources(0, 4, nullSrvs);
    mGfx->trailPing = nextTrail;

    // 3. Multi-pass Separable Bloom
    ctx->OMSetBlendState(mGfx->bsOpaque, blendZero, 0xffffffff);
    ctx->PSSetShaderResources(0, 4, nullSrvs);
    ctx->OMSetRenderTargets(1, &mGfx->rtBloomHalf[0].rtv, nullptr);
    D3D11_VIEWPORT vpHalf{ 0.0f, 0.0f, static_cast<float>(mGfx->rtBloomHalf[0].w), static_cast<float>(mGfx->rtBloomHalf[0].h), 0.0f, 1.0f };
    ctx->RSSetViewports(1, &vpHalf);

    postCb.uPostA[0] = 0.58f;
    UpdateConstantBuffer(ctx, mGfx->cbPost, postCb);
    ctx->VSSetShader(mGfx->vsFullscreen, nullptr, 0);
    ctx->PSSetShader(mGfx->psBright, nullptr, 0);
    ctx->PSSetConstantBuffers(0, 1, &mGfx->cbPost);
    ID3D11ShaderResourceView* brightSrvs[2] = { mGfx->rtScene.srv, mGfx->rtTrail[mGfx->trailPing].srv };
    ctx->PSSetShaderResources(0, 2, brightSrvs);
    ctx->Draw(3, 0);

    ctx->PSSetShader(mGfx->psBlur, nullptr, 0);
    auto doBlur = [&](DXRenderTarget& dst, DXRenderTarget& src, float dx, float dy, D3D11_VIEWPORT& vp) {
        ctx->PSSetShaderResources(0, 4, nullSrvs);
        ctx->OMSetRenderTargets(1, &dst.rtv, nullptr);
        ctx->RSSetViewports(1, &vp);
        postCb.uPostA[2] = dx;
        postCb.uPostA[3] = dy;
        UpdateConstantBuffer(ctx, mGfx->cbPost, postCb);
        ctx->PSSetShaderResources(0, 1, &src.srv);
        ctx->Draw(3, 0);
    };

    doBlur(mGfx->rtBloomHalf[1], mGfx->rtBloomHalf[0], 1.0f / static_cast<float>(mGfx->rtBloomHalf[0].w), 0.0f, vpHalf);
    doBlur(mGfx->rtBloomHalf[0], mGfx->rtBloomHalf[1], 0.0f, 1.0f / static_cast<float>(mGfx->rtBloomHalf[0].h), vpHalf);

    D3D11_VIEWPORT vpQuarter{ 0.0f, 0.0f, static_cast<float>(mGfx->rtBloomQuarter[0].w), static_cast<float>(mGfx->rtBloomQuarter[0].h), 0.0f, 1.0f };
    doBlur(mGfx->rtBloomQuarter[1], mGfx->rtBloomHalf[0], 1.0f / static_cast<float>(mGfx->rtBloomQuarter[0].w), 0.0f, vpQuarter);
    doBlur(mGfx->rtBloomQuarter[0], mGfx->rtBloomQuarter[1], 0.0f, 1.0f / static_cast<float>(mGfx->rtBloomQuarter[0].h), vpQuarter);

    // 4. Final OLED Composite to native swapchain backbuffer
    ctx->PSSetShaderResources(0, 4, nullSrvs);
    ctx->OMSetRenderTargets(1, &mGfx->backBufferRtv, nullptr);
    D3D11_VIEWPORT vpFull{ 0.0f, 0.0f, static_cast<float>(mWidth), static_cast<float>(mHeight), 0.0f, 1.0f };
    ctx->RSSetViewports(1, &vpFull);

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
    float ca = (mTheme == 0 ? 0.018f : ((mTheme == 21) ? 0.004f : 0.008f)) + (1.0f - mThemeTransition) * 0.025f
             + ((mTheme == 8) ? mTetris.GetCameraShake() * 0.035f : 0.0f)
             + ((mTheme == 15) ? mSnake.GetCameraShake() * 0.035f : 0.0f)
             + ((mTheme == 9) ? 0.008f * pulse : 0.0f)
             + ((mTheme == 18) ? (0.004f + GetKaleidoscopeBloomBurst() * 0.014f) : 0.0f);

    postCb.uPostA[0] = kBloomStrengths[mBloomLevel] + extraBloom;
    postCb.uPostA[1] = ca;
    float peakScale = math3d::clamp(mHdrMaxNits / 80.0f, 5.0f, 15.0f) * ((mHdrMode == HdrMode::Hyper) ? 1.0f : 0.85f);
    postCb.uPostB[0] = static_cast<float>(static_cast<int>(mHdrMode));
    postCb.uPostB[1] = mHdrNativeActive ? 1.0f : 0.0f;
    postCb.uPostB[2] = mHdrNativeActive ? peakScale : 1.0f;
    postCb.uPostB[3] = mHdrNativeActive ? 2.5f : 1.0f;
    UpdateConstantBuffer(ctx, mGfx->cbPost, postCb);

    ID3D11ShaderResourceView* compSrvs[4] = {
        mGfx->rtScene.srv,
        mGfx->rtTrail[mGfx->trailPing].srv,
        mGfx->rtBloomHalf[0].srv,
        mGfx->rtBloomQuarter[0].srv
    };
    ctx->PSSetShader(mGfx->psComposite, nullptr, 0);
    ctx->PSSetConstantBuffers(0, 1, &mGfx->cbPost);
    ctx->PSSetShaderResources(0, 4, compSrvs);
    ctx->Draw(3, 0);
    ctx->PSSetShaderResources(0, 4, nullSrvs);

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
        info.backendName = "DX11";
        info.renderScalePct = GetEffectiveRenderScalePct();
        info.perfProfile = GetPerfProfileName();
        info.camAutoName = GetCameraAutoModeName();
        info.hdrModeName = GetHdrModeName();

        math3d::Vec3 acc = math3d::evalPalette4(mTime * 0.12f, palA, palB, palC, palD);
        float accR = math3d::clamp(acc.x, 0.35f, 1.0f);
        float accG = math3d::clamp(acc.y, 0.35f, 1.0f);
        float accB = math3d::clamp(acc.z, 0.45f, 1.0f);
        mGfx->hud.Render(ctx, mWidth, mHeight, info, accR, accG, accB, mHdrNativeActive ? 2.5f : 0.0f);
    }
}

bool EffectsEngine::RunSmokeTest(int& outErrorCount) {
    outErrorCount = 0;
    if (!mGfx || !mGfx->swapChain) return false;

    bool prevAutoTheme = mAutoSwitchTheme;
    bool prevAutoPal = mAutoCyclePalette;
    bool prevHud = mShowHud;
    HdrMode prevHdr = mHdrMode;
    mAutoSwitchTheme = false;
    mAutoCyclePalette = false;
    mShowHud = false;
    SetHdrMode(HdrMode::Off);

    D3D11_TEXTURE2D_DESC stDesc{};
    stDesc.Width = static_cast<UINT>(mWidth);
    stDesc.Height = static_cast<UINT>(mHeight);
    stDesc.MipLevels = 1;
    stDesc.ArraySize = 1;
    stDesc.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
    stDesc.SampleDesc.Count = 1;
    stDesc.Usage = D3D11_USAGE_STAGING;
    stDesc.CPUAccessFlags = D3D11_CPU_ACCESS_READ;

    ID3D11Texture2D* staging = nullptr;
    if (FAILED(mGfx->device->CreateTexture2D(&stDesc, nullptr, &staging))) {
        ++outErrorCount;
        return false;
    }

    D3D11_QUERY_DESC qd{};
    qd.Query = D3D11_QUERY_EVENT;
    ID3D11Query* gpuSync = nullptr;
    mGfx->device->CreateQuery(&qd, &gpuSync);
    auto waitGpu = [&]() {
        if (!gpuSync) { mGfx->ctx->Flush(); return; }
        mGfx->ctx->End(gpuSync);
        mGfx->ctx->Flush();
        while (mGfx->ctx->GetData(gpuSync, nullptr, 0, 0) == S_FALSE) {
            Sleep(0);
        }
    };

    LARGE_INTEGER freq{}, tStart{}, tEnd{};
    QueryPerformanceFrequency(&freq);
    double totalMs = 0.0;
    const float black[4] = { 0.0f, 0.0f, 0.0f, 0.0f };

    for (int t = 0; t < kThemeCount; ++t) {
        mGfx->ctx->ClearRenderTargetView(mGfx->rtTrail[0].rtv, black);
        mGfx->ctx->ClearRenderTargetView(mGfx->rtTrail[1].rtv, black);

        SetTheme(t);
        mThemeTransition = 1.0f;
        int frames = (t == 8 || t == 15 || t == 17 || t == 18 || t == 19 || t == 20) ? 10 : 8;
        waitGpu();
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
        }
        waitGpu();
        QueryPerformanceCounter(&tEnd);
        double avgMs = (static_cast<double>(tEnd.QuadPart - tStart.QuadPart) * 1000.0)
                     / (static_cast<double>(freq.QuadPart) * static_cast<double>(frames));
        totalMs += avgMs;

        ID3D11Texture2D* bb = nullptr;
        double sumLuma = 0.0, sumSat = 0.0;
        size_t visiblePx = 0, darkPx = 0, whiteClipped = 0;
        size_t totalPx = static_cast<size_t>(mWidth) * static_cast<size_t>(mHeight);
        if (SUCCEEDED(mGfx->swapChain->GetBuffer(0, __uuidof(ID3D11Texture2D), reinterpret_cast<void**>(&bb)))) {
            mGfx->ctx->CopyResource(staging, bb);
            bb->Release();
            D3D11_MAPPED_SUBRESOURCE mapped{};
            if (SUCCEEDED(mGfx->ctx->Map(staging, 0, D3D11_MAP_READ, 0, &mapped))) {
                const uint8_t* rows = reinterpret_cast<const uint8_t*>(mapped.pData);
                for (int y = 0; y < mHeight; ++y) {
                    const uint8_t* row = rows + static_cast<size_t>(y) * mapped.RowPitch;
                    for (int x = 0; x < mWidth; ++x) {
                        uint8_t r = row[x * 4 + 0], g = row[x * 4 + 1], b = row[x * 4 + 2];
                        uint8_t mx = std::max(r, std::max(g, b));
                        uint8_t mn = std::min(r, std::min(g, b));
                        sumLuma += (0.2126 * r + 0.7152 * g + 0.0722 * b) / 255.0;
                        if (mx > 25) { sumSat += static_cast<double>(mx - mn) / static_cast<double>(mx); ++visiblePx; }
                        if (mx < 22) ++darkPx;
                        if (mn >= 235) ++whiteClipped;
                    }
                }
                mGfx->ctx->Unmap(staging, 0);
            } else {
                ++outErrorCount;
            }
        } else {
            ++outErrorCount;
        }
        HRESULT devReason = mGfx->device->GetDeviceRemovedReason();
        if (FAILED(devReason)) {
            std::fprintf(stderr, "[SmokeTest][DX11] Device removed 0x%08lX in theme %d\n",
                         static_cast<unsigned long>(devReason), t);
            ++outErrorCount;
        }
        std::printf("[SmokeTest][DX11] %2d/%d %-24s : OK (%.2fms | luma=%.2f sat=%.2f dark=%.1f%% white=%.2f%%)\n",
                    t + 1, kThemeCount, GetThemeName(t), avgMs,
                    sumLuma / static_cast<double>(totalPx),
                    visiblePx ? (sumSat / static_cast<double>(visiblePx)) : 0.0,
                    100.0 * static_cast<double>(darkPx) / static_cast<double>(totalPx),
                    100.0 * static_cast<double>(whiteClipped) / static_cast<double>(totalPx));
    }
    double overallMs = totalMs / static_cast<double>(kThemeCount);
    std::printf("[SmokeTest][DX11] Overall Avg Frame Time: %.2f ms (~%.0f FPS at %dx%d, scale %d%%)\n",
                overallMs, 1000.0 / std::max(overallMs, 0.01), mWidth, mHeight, GetEffectiveRenderScalePct());

    // Quick HDR mode toggle verification
    SetHdrMode(HdrMode::Vivid);
    Update(0.016f);
    Render();
    SetHdrMode(HdrMode::Hyper);
    Update(0.016f);
    Render();
    SetHdrMode(prevHdr);
    if (FAILED(mGfx->device->GetDeviceRemovedReason())) ++outErrorCount;

    SafeRelease(gpuSync);
    SafeRelease(staging);
    mShowHud = prevHud;
    mAutoSwitchTheme = prevAutoTheme;
    mAutoCyclePalette = prevAutoPal;
    return outErrorCount == 0;
}
