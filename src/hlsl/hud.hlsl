cbuffer HudCB : register(b0) {
    float2 uResolution;
    float uHdrLinearScale;
    float _pad;
};

Texture2D uFontTex : register(t0);
SamplerState uSamp : register(s0);

struct VSIn {
    float2 pos   : POSITION;
    float2 uv    : TEXCOORD0;
    float4 color : COLOR0;
};

struct PSIn {
    float4 pos   : SV_Position;
    float2 uv    : TEXCOORD0;
    float4 color : COLOR0;
};

PSIn VSMain(VSIn i) {
    PSIn o;
    float2 ndc = (i.pos / max(uResolution, float2(1.0, 1.0))) * 2.0 - 1.0;
    ndc.y = -ndc.y;
    o.pos = float4(ndc, 0.0, 1.0);
    o.uv = i.uv;
    o.color = i.color;
    return o;
}

float4 PSMain(PSIn i) : SV_Target {
    float4 c = i.color;
    if (i.uv.x >= 0.0) {
        float cov = uFontTex.Sample(uSamp, i.uv).r;
        if (cov < 0.1) discard;
        c.a *= cov;
    }
    if (uHdrLinearScale > 0.01) {
        c.rgb = pow(max(c.rgb, float3(0.0, 0.0, 0.0)), float3(2.2, 2.2, 2.2)) * uHdrLinearScale;
    }
    return c;
}
