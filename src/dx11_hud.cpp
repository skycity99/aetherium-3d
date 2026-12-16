#include "dx11_hud.h"
#include "dx11_gen/vs_hud.h"
#include "dx11_gen/ps_hud.h"
#include "font8x8.h"
#include <algorithm>
#include <cstdio>
#include <cstring>

namespace {

template <typename T>
void SafeRelease(T*& ptr) {
    if (ptr) {
        ptr->Release();
        ptr = nullptr;
    }
}

} // namespace

bool DX11HudRenderer::Init(ID3D11Device* device, std::string& outError) {
    if (!device) return false;

    if (FAILED(device->CreateVertexShader(g_vsHud, sizeof(g_vsHud), nullptr, &mVS))) {
        outError = "Failed to create DX11 HUD vertex shader.";
        return false;
    }
    if (FAILED(device->CreatePixelShader(g_psHud, sizeof(g_psHud), nullptr, &mPS))) {
        outError = "Failed to create DX11 HUD pixel shader.";
        return false;
    }

    D3D11_INPUT_ELEMENT_DESC layoutDesc[] = {
        { "POSITION", 0, DXGI_FORMAT_R32G32_FLOAT,       0, 0,  D3D11_INPUT_PER_VERTEX_DATA, 0 },
        { "TEXCOORD", 0, DXGI_FORMAT_R32G32_FLOAT,       0, 8,  D3D11_INPUT_PER_VERTEX_DATA, 0 },
        { "COLOR",    0, DXGI_FORMAT_R32G32B32A32_FLOAT, 0, 16, D3D11_INPUT_PER_VERTEX_DATA, 0 },
    };
    if (FAILED(device->CreateInputLayout(layoutDesc, 3, g_vsHud, sizeof(g_vsHud), &mLayout))) {
        outError = "Failed to create DX11 HUD input layout.";
        return false;
    }

    // Dynamic vertex buffer (64 KB)
    D3D11_BUFFER_DESC vboDesc{};
    vboDesc.ByteWidth = 65536;
    vboDesc.Usage = D3D11_USAGE_DYNAMIC;
    vboDesc.BindFlags = D3D11_BIND_VERTEX_BUFFER;
    vboDesc.CPUAccessFlags = D3D11_CPU_ACCESS_WRITE;
    if (FAILED(device->CreateBuffer(&vboDesc, nullptr, &mVbo))) {
        outError = "Failed to create DX11 HUD vertex buffer.";
        return false;
    }

    D3D11_BUFFER_DESC cbDesc{};
    cbDesc.ByteWidth = 16;
    cbDesc.Usage = D3D11_USAGE_DYNAMIC;
    cbDesc.BindFlags = D3D11_BIND_CONSTANT_BUFFER;
    cbDesc.CPUAccessFlags = D3D11_CPU_ACCESS_WRITE;
    if (FAILED(device->CreateBuffer(&cbDesc, nullptr, &mCbuf))) {
        outError = "Failed to create DX11 HUD constant buffer.";
        return false;
    }

    // Build 128x48 R8 font atlas
    constexpr int texW = 128;
    constexpr int texH = 48;
    std::vector<uint8_t> pixels(texW * texH, 0);
    for (int idx = 0; idx < 95; ++idx) {
        int gx = (idx % 16) * 8;
        int gy = (idx / 16) * 8;
        for (int row = 0; row < 8; ++row) {
            uint8_t bits = kFont8x8[idx][row];
            for (int col = 0; col < 8; ++col) {
                pixels[(gy + row) * texW + (gx + col)] = (bits & (0x80u >> col)) ? 255 : 0;
            }
        }
    }

    D3D11_TEXTURE2D_DESC texDesc{};
    texDesc.Width = texW;
    texDesc.Height = texH;
    texDesc.MipLevels = 1;
    texDesc.ArraySize = 1;
    texDesc.Format = DXGI_FORMAT_R8_UNORM;
    texDesc.SampleDesc.Count = 1;
    texDesc.Usage = D3D11_USAGE_IMMUTABLE;
    texDesc.BindFlags = D3D11_BIND_SHADER_RESOURCE;

    D3D11_SUBRESOURCE_DATA initSub{};
    initSub.pSysMem = pixels.data();
    initSub.SysMemPitch = texW;
    if (FAILED(device->CreateTexture2D(&texDesc, &initSub, &mFontTex)) ||
        FAILED(device->CreateShaderResourceView(mFontTex, nullptr, &mFontSrv))) {
        outError = "Failed to create DX11 font atlas texture.";
        return false;
    }

    D3D11_SAMPLER_DESC sampDesc{};
    sampDesc.Filter = D3D11_FILTER_MIN_MAG_MIP_POINT;
    sampDesc.AddressU = D3D11_TEXTURE_ADDRESS_CLAMP;
    sampDesc.AddressV = D3D11_TEXTURE_ADDRESS_CLAMP;
    sampDesc.AddressW = D3D11_TEXTURE_ADDRESS_CLAMP;
    device->CreateSamplerState(&sampDesc, &mPointSampler);

    D3D11_BLEND_DESC blendDesc{};
    blendDesc.RenderTarget[0].BlendEnable = TRUE;
    blendDesc.RenderTarget[0].SrcBlend = D3D11_BLEND_SRC_ALPHA;
    blendDesc.RenderTarget[0].DestBlend = D3D11_BLEND_INV_SRC_ALPHA;
    blendDesc.RenderTarget[0].BlendOp = D3D11_BLEND_OP_ADD;
    blendDesc.RenderTarget[0].SrcBlendAlpha = D3D11_BLEND_ONE;
    blendDesc.RenderTarget[0].DestBlendAlpha = D3D11_BLEND_INV_SRC_ALPHA;
    blendDesc.RenderTarget[0].BlendOpAlpha = D3D11_BLEND_OP_ADD;
    blendDesc.RenderTarget[0].RenderTargetWriteMask = D3D11_COLOR_WRITE_ENABLE_ALL;
    device->CreateBlendState(&blendDesc, &mAlphaBlend);

    D3D11_DEPTH_STENCIL_DESC dsDesc{};
    dsDesc.DepthEnable = FALSE;
    dsDesc.DepthWriteMask = D3D11_DEPTH_WRITE_MASK_ZERO;
    device->CreateDepthStencilState(&dsDesc, &mNoDepth);

    D3D11_RASTERIZER_DESC rsDesc{};
    rsDesc.FillMode = D3D11_FILL_SOLID;
    rsDesc.CullMode = D3D11_CULL_NONE;
    rsDesc.DepthClipEnable = TRUE;
    device->CreateRasterizerState(&rsDesc, &mCullNone);

    mVertices.reserve(2048);
    return true;
}

void DX11HudRenderer::Shutdown() {
    SafeRelease(mCullNone);
    SafeRelease(mNoDepth);
    SafeRelease(mAlphaBlend);
    SafeRelease(mPointSampler);
    SafeRelease(mFontSrv);
    SafeRelease(mFontTex);
    SafeRelease(mCbuf);
    SafeRelease(mVbo);
    SafeRelease(mLayout);
    SafeRelease(mPS);
    SafeRelease(mVS);
}

void DX11HudRenderer::AddRect(float x, float y, float w, float h, float r, float g, float b, float a) {
    Vertex v0{x, y, -1.0f, -1.0f, r, g, b, a};
    Vertex v1{x + w, y, -1.0f, -1.0f, r, g, b, a};
    Vertex v2{x + w, y + h, -1.0f, -1.0f, r, g, b, a};
    Vertex v3{x, y + h, -1.0f, -1.0f, r, g, b, a};
    mVertices.push_back(v0); mVertices.push_back(v1); mVertices.push_back(v2);
    mVertices.push_back(v0); mVertices.push_back(v2); mVertices.push_back(v3);
}

void DX11HudRenderer::AddText(float x, float y, float scale, const std::string& text, float r, float g, float b, float a) {
    float cx = x;
    float adv = 8.0f * scale;
    constexpr float invW = 1.0f / 128.0f;
    constexpr float invH = 1.0f / 48.0f;

    for (char ch : text) {
        if (ch < 32 || ch > 126) ch = '?';
        int idx = static_cast<int>(ch - 32);
        float u0 = (idx % 16) * 8.0f * invW;
        float v0 = (idx / 16) * 8.0f * invH;
        float u1 = u0 + 8.0f * invW;
        float v1 = v0 + 8.0f * invH;

        Vertex p0{cx, y, u0, v0, r, g, b, a};
        Vertex p1{cx + adv, y, u1, v0, r, g, b, a};
        Vertex p2{cx + adv, y + adv, u1, v1, r, g, b, a};
        Vertex p3{cx, y + adv, u0, v1, r, g, b, a};

        mVertices.push_back(p0); mVertices.push_back(p1); mVertices.push_back(p2);
        mVertices.push_back(p0); mVertices.push_back(p2); mVertices.push_back(p3);
        cx += adv;
    }
}

void DX11HudRenderer::Render(ID3D11DeviceContext* ctx, int width, int height, const HudInfo& info,
                             float accentR, float accentG, float accentB, float hdrLinearScale) {
    if (!ctx || !mVS || !mPS || width < 64 || height < 64) return;

    mVertices.clear();
    float s = (height >= 950) ? 2.0f : 1.5f;
    float pad = 12.0f;
    float panelW = 500.0f * (s / 1.5f);
    float lineH = 11.5f * s;
    float numLines = (info.isTetris || info.isFireworks || info.isSnake || info.isAquarium || info.isKaleidoscope || info.isGarden || info.isChristmas || info.isBreakout) ? 6.2f : 5.2f;
    float panelH = pad * 2.0f + lineH * numLines;

    AddRect(18.0f, 18.0f, panelW, panelH, 0.04f, 0.05f, 0.11f, 0.68f);
    AddRect(18.0f, 18.0f, 4.0f, panelH, accentR, accentG, accentB, 0.95f);

    const char* audioTag = !info.audioReactive ? "OFF" : (info.audioLive ? "LIVE" : "SYNTH");
    char line1[128], line2[112], line3[112], line4[112], line5[112], line6[112];
    std::snprintf(line1, sizeof(line1), "AETHERIUM 3D [%s %s %d%%] | %.0f FPS | %uK | AUD:%s",
                  info.backendName, info.perfProfile, info.renderScalePct,
                  info.fps, info.particleCount / 1000u, audioTag);
    std::snprintf(line2, sizeof(line2), "THEME [%d/%d]: %s",
                  info.themeIndex + 1, info.themeCount, info.themeName);
    std::snprintf(line3, sizeof(line3), "PALETTE: %s  |  SEED #%u",
                  info.paletteName, info.seed);
    std::snprintf(line4, sizeof(line4), "AUTO:%s CAM:%s HDR:%s TR:%d BL:%d %s",
                  info.autoCycle ? "ON " : "LCK",
                  info.camAutoName,
                  info.hdrModeName,
                  info.trailLevel + 1,
                  info.bloomLevel + 1,
                  info.paused ? "[PAUSED]" : (info.vsync ? "VSYNC" : "FREE"));
    if (info.isTetris) {
        std::snprintf(line5, sizeof(line5), "LINES: %d  COMBO: x%d  PIECES: %d  (%s | FX:%s)",
                      info.tetrisLines, info.tetrisCombo, info.tetrisConcurrent, info.tetrisColorMode, info.tetrisFxLevel);
        std::snprintf(line6, sizeof(line6), "RMB Click: Theme Menu | LMB Orbit | Wheel Zoom");
    } else if (info.isFireworks) {
        std::snprintf(line5, sizeof(line5), "SHELLS: %d  STYLE: %s (%s | %s)",
                      info.fwShellCount, info.fwStyleName, info.fwColorMode, info.fwTempoName);
        std::snprintf(line6, sizeof(line6), "RMB Click: Fireworks Menu (12 Styles) | [K] Auto Cam");
    } else if (info.isSnake) {
        std::snprintf(line5, sizeof(line5), "SNAKES: %d  ORBS EATEN: %d  (%s)",
                      info.snakeCount, info.snakeScore, info.snakeColorMode);
        std::snprintf(line6, sizeof(line6), "RMB Click: Theme Menu | LMB Orbit | Wheel Zoom");
    } else if (info.isAquarium) {
        std::snprintf(line5, sizeof(line5), "FISH: %d  KELP: %d  PRED: %d  JELLY: %d (%s | %s)",
                      info.aqFishCount, info.aqKelpCount, info.aqPredatorCount, info.aqJellyCount,
                      info.aqTankName, info.aqNightMode ? "NIGHT" : "DAY");
        std::snprintf(line6, sizeof(line6), "RMB Click: Tank Size/Fish/Kelp Menu | Wheel Zoom Out: Ocean View");
    } else if (info.isKaleidoscope) {
        std::snprintf(line5, sizeof(line5), "PATTERN: %s | %d-FOLD | %s (%s)",
                      info.kalStyleName, info.kalFolds, info.kalPaceName, info.kalColorMode);
        std::snprintf(line6, sizeof(line6), "RMB Click: Kaleidoscope Menu | [R] New Dream | LMB Tilt 3D");
    } else if (info.isGarden) {
        std::snprintf(line5, sizeof(line5), "FLOWERS: %d  BUTTERFLIES: %d  BEES: %d (%s | %s)",
                      info.gardenFlowers, info.gardenButterflies, info.gardenBees,
                      info.gardenAtmoName, info.gardenWindName);
        std::snprintf(line6, sizeof(line6), "RMB Click: Garden Menu (Day/Night) | Hold RMB: Breeze/Lure");
    } else if (info.isChristmas) {
        std::snprintf(line5, sizeof(line5), "TREES: %d  CABINS: %d  ANIMALS: %d (%s | %s)",
                      info.xmasTrees, info.xmasCabins, info.xmasAnimals,
                      info.xmasAtmoName, info.xmasSnowName);
        std::snprintf(line6, sizeof(line6), "RMB Click: Merry Max Menu | [R] New Village | Hold RMB: Snow Swirl");
    } else if (info.isBreakout) {
        std::snprintf(line5, sizeof(line5), "BALLS: %d  BRICKS: %d  (%s)  |  %s",
                      info.breakoutBalls, info.breakoutBricks, info.breakoutDensityName,
                      (info.breakoutBuffText && info.breakoutBuffText[0]) ? info.breakoutBuffText : "CATCH POWER-UPS!");
        std::snprintf(line6, sizeof(line6), "RMB Click: Brick/FX/Buff Menu | [R] Next Stage | Hold RMB: Ball Gravity");
    } else {
        std::snprintf(line5, sizeof(line5), "RMB Click: Theme Menu | Hold RMB: 3D Gravity");
    }

    float tx = 18.0f + pad + 4.0f;
    float ty = 18.0f + pad;
    AddText(tx, ty + lineH * 0.0f, s, line1, 0.95f, 0.97f, 1.0f, 0.98f);
    AddText(tx, ty + lineH * 1.0f, s, line2, accentR, accentG, accentB, 1.0f);
    AddText(tx, ty + lineH * 2.0f, s, line3, 0.78f, 0.88f, 1.0f, 0.92f);
    AddText(tx, ty + lineH * 3.0f, s, line4, 0.68f, 0.80f, 0.92f, 0.86f);
    if (info.isTetris || info.isFireworks || info.isSnake || info.isAquarium || info.isKaleidoscope || info.isGarden || info.isChristmas || info.isBreakout) {
        AddText(tx, ty + lineH * 4.0f, s, line5, 1.0f, 0.88f, 0.45f, 0.96f);
        AddText(tx, ty + lineH * 5.0f, s, line6, 0.56f, 0.72f, 0.85f, 0.80f);
    } else {
        AddText(tx, ty + lineH * 4.0f, s, line5, 0.56f, 0.72f, 0.85f, 0.80f);
    }

    std::string barText = "[1-9,0,F1-F10,F12,`/Space] Theme  [RMB] Menu  [C] Color  [D] HDR  [A] Lock  [K] Cam  [F11] Full  [H] HUD";
    float barScale = (width >= 1100) ? 1.5f : 1.0f;
    float barW = static_cast<float>(barText.size()) * 8.0f * barScale + 20.0f;
    if (barW < static_cast<float>(width) - 24.0f) {
        float bx = (static_cast<float>(width) - barW) * 0.5f;
        float by = static_cast<float>(height) - (8.0f * barScale + 22.0f);
        AddRect(bx, by, barW, 8.0f * barScale + 12.0f, 0.04f, 0.05f, 0.11f, 0.62f);
        AddText(bx + 10.0f, by + 6.0f, barScale, barText, 0.84f, 0.90f, 0.98f, 0.88f);
    }

    if (mVertices.empty()) return;
    size_t uploadBytes = mVertices.size() * sizeof(Vertex);
    if (uploadBytes > 65536) return;

    D3D11_MAPPED_SUBRESOURCE mapped{};
    if (SUCCEEDED(ctx->Map(mVbo, 0, D3D11_MAP_WRITE_DISCARD, 0, &mapped))) {
        std::memcpy(mapped.pData, mVertices.data(), uploadBytes);
        ctx->Unmap(mVbo, 0);
    }

    if (SUCCEEDED(ctx->Map(mCbuf, 0, D3D11_MAP_WRITE_DISCARD, 0, &mapped))) {
        float cb[4] = { static_cast<float>(width), static_cast<float>(height), hdrLinearScale, 0.0f };
        std::memcpy(mapped.pData, cb, sizeof(cb));
        ctx->Unmap(mCbuf, 0);
    }

    D3D11_VIEWPORT vp{ 0.0f, 0.0f, static_cast<float>(width), static_cast<float>(height), 0.0f, 1.0f };
    ctx->RSSetViewports(1, &vp);
    ctx->RSSetState(mCullNone);
    ctx->OMSetDepthStencilState(mNoDepth, 0);
    const float blendFactor[4] = {0, 0, 0, 0};
    ctx->OMSetBlendState(mAlphaBlend, blendFactor, 0xffffffff);

    UINT stride = sizeof(Vertex);
    UINT offset = 0;
    ctx->IASetInputLayout(mLayout);
    ctx->IASetVertexBuffers(0, 1, &mVbo, &stride, &offset);
    ctx->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);

    ctx->VSSetShader(mVS, nullptr, 0);
    ctx->VSSetConstantBuffers(0, 1, &mCbuf);
    ctx->PSSetShader(mPS, nullptr, 0);
    ctx->PSSetShaderResources(0, 1, &mFontSrv);
    ctx->PSSetSamplers(0, 1, &mPointSampler);

    ctx->Draw(static_cast<UINT>(mVertices.size()), 0);
}
