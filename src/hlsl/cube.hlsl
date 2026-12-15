#include "common.hlsli"

struct TetrisCube {
    float4 posAlpha;
    float4 scaleType;
    float4 rotGlow;
    float4 colorFlash;
};

StructuredBuffer<TetrisCube> cubes : register(t0);

cbuffer CubeCB : register(b0) {
    float4x4 uViewProj;
    float3 uCamPos;
    float uTime;
};

struct PSIn {
    float4 pos      : SV_Position;
    float3 normal   : TEXCOORD0;
    float2 faceUV   : TEXCOORD1;
    float3 worldPos : TEXCOORD2;
    float3 color    : TEXCOORD3;
    float  alpha    : TEXCOORD4;
    float  style    : TEXCOORD5;
    float  glow     : TEXCOORD6;
    float  flash    : TEXCOORD7;
};

float3 rotateXYZ(float3 p, float3 r) {
    float cx = cos(r.x), sx = sin(r.x);
    float cy = cos(r.y), sy = sin(r.y);
    float cz = cos(r.z), sz = sin(r.z);
    p.yz = float2(cx * p.y - sx * p.z, sx * p.y + cx * p.z);
    p.xz = float2(cy * p.x + sy * p.z, -sy * p.x + cy * p.z);
    p.xy = float2(cz * p.x - sz * p.y, sz * p.x + cz * p.y);
    return p;
}

PSIn VSMain(uint vid : SV_VertexID) {
    PSIn o;
    uint instId = vid / 36u;
    uint vIdx   = vid % 36u;
    uint faceId = vIdx / 6u;
    uint triV   = vIdx % 6u;

    const float2 q[6] = {
        float2(-1.0, -1.0), float2( 1.0, -1.0), float2( 1.0,  1.0),
        float2(-1.0, -1.0), float2( 1.0,  1.0), float2(-1.0,  1.0)
    };
    float2 uv = q[triV];

    float3 localPos;
    float3 localN;
    if (faceId == 0u)      { localPos = float3( uv.x,  uv.y,  1.0); localN = float3( 0.0,  0.0,  1.0); }
    else if (faceId == 1u) { localPos = float3(-uv.x,  uv.y, -1.0); localN = float3( 0.0,  0.0, -1.0); }
    else if (faceId == 2u) { localPos = float3( 1.0,  uv.y, -uv.x); localN = float3( 1.0,  0.0,  0.0); }
    else if (faceId == 3u) { localPos = float3(-1.0,  uv.y,  uv.x); localN = float3(-1.0,  0.0,  0.0); }
    else if (faceId == 4u) { localPos = float3( uv.x,  1.0, -uv.y); localN = float3( 0.0,  1.0,  0.0); }
    else                   { localPos = float3( uv.x, -1.0,  uv.y); localN = float3( 0.0, -1.0,  0.0); }

    TetrisCube c = cubes[instId];
    float3 scaled = localPos * (c.scaleType.xyz * 0.5);
    float3 rotP   = rotateXYZ(scaled, c.rotGlow.xyz);
    float3 rotN   = normalize(rotateXYZ(localN, c.rotGlow.xyz));
    float3 worldP = c.posAlpha.xyz + rotP;

    o.pos = mul(uViewProj, float4(worldP, 1.0));
    o.normal = rotN;
    o.faceUV = uv;
    o.worldPos = worldP;
    o.color = c.colorFlash.rgb;
    o.alpha = c.posAlpha.w;
    o.style = c.scaleType.w;
    o.glow  = c.rotGlow.w;
    o.flash = c.colorFlash.w;
    return o;
}

float4 PSMain(PSIn i) : SV_Target {
    float2 a = abs(i.faceUV);
    float maxEdge = max(a.x, a.y);
    float3 V = normalize(uCamPos - i.worldPos);
    float3 N = normalize(i.normal);
    float fresnel = pow(1.0 - max(dot(N, V), 0.0), 2.5);

    if (i.style > 0.5 && i.style < 1.5) {
        float rim = smoothstep(0.72, 0.96, maxEdge);
        float scan = 0.65 + 0.35 * sin(i.worldPos.y * 6.0 - uTime * 8.0);
        float3 col = i.color * (rim * 1.45 + 0.14) * i.glow * scan;
        return float4(sanitizeColor(col), clamp((rim * 0.85 + 0.12) * i.alpha, 0.0, 1.0));
    }
    if (i.style >= 1.5 && i.style < 2.5) {
        float core = exp(-maxEdge * maxEdge * 2.2);
        float edge = smoothstep(0.68, 0.98, maxEdge);
        float3 col = lerp(i.color, float3(1.5, 1.5, 1.6), i.flash) * (core * 0.95 + edge * 0.85) * i.glow;
        return float4(sanitizeColor(col), i.alpha);
    }
    if (i.style >= 2.5) {
        float rim = smoothstep(0.62, 0.98, maxEdge);
        float3 col = lerp(i.color, float3(1.6, 1.5, 1.7), i.flash + fresnel * 0.45) * (0.75 + rim * 0.95) * i.glow;
        return float4(sanitizeColor(col), i.alpha);
    }

    float bevelEdge = smoothstep(0.76, 0.96, maxEdge);
    float innerCore = exp(-dot(i.faceUV, i.faceUV) * 1.65);
    float3 L = normalize(float3(0.35, 0.75, 0.85));
    float diff = 0.42 + 0.58 * max(dot(N, L), 0.0);
    float3 bodyCol = i.color * (0.38 + 0.62 * diff + 0.45 * innerCore);
    float3 neonEdgeCol = lerp(i.color * 1.45, float3(1.35, 1.4, 1.5), 0.32) * (bevelEdge * 1.45 + fresnel * 0.65);
    float3 col = (bodyCol + neonEdgeCol) * i.glow;
    col = lerp(col, float3(2.2, 2.2, 2.4), i.flash);
    return float4(sanitizeColor(col), i.alpha);
}
