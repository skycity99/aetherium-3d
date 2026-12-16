#pragma once

#include "hud.h"
#include <d3d11.h>
#include <vector>

class DX11HudRenderer {
public:
    bool Init(ID3D11Device* device, std::string& outError);
    void Shutdown();
    void Render(ID3D11DeviceContext* ctx, int width, int height, const HudInfo& info,
                float accentR, float accentG, float accentB, float hdrLinearScale = 0.0f);

private:
    struct Vertex {
        float x, y;
        float u, v;
        float r, g, b, a;
    };

    ID3D11VertexShader* mVS = nullptr;
    ID3D11PixelShader* mPS = nullptr;
    ID3D11InputLayout* mLayout = nullptr;
    ID3D11Buffer* mVbo = nullptr;
    ID3D11Buffer* mCbuf = nullptr;
    ID3D11Texture2D* mFontTex = nullptr;
    ID3D11ShaderResourceView* mFontSrv = nullptr;
    ID3D11SamplerState* mPointSampler = nullptr;
    ID3D11BlendState* mAlphaBlend = nullptr;
    ID3D11DepthStencilState* mNoDepth = nullptr;
    ID3D11RasterizerState* mCullNone = nullptr;
    std::vector<Vertex> mVertices;

    void AddRect(float x, float y, float w, float h, float r, float g, float b, float a);
    void AddText(float x, float y, float scale, const std::string& text, float r, float g, float b, float a);
};
