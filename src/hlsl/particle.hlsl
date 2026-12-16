#include "common.hlsli"

struct Particle {
    float4 posLife;
    float4 velSize;
    float4 colorSeed;
    float4 extra;
};

StructuredBuffer<Particle> particles : register(t0);

cbuffer ParticleCB : register(b0) {
    float4x4 uViewProj;
    float4 uParamsA;
    float3 uPalA; float uTime;
    float3 uPalB; int uTheme;
    float3 uPalC; float _p0;
    float3 uPalD; float _p1;
    float2 uResolution; float2 _p2;
};

struct PSIn {
    float4 pos   : SV_Position;
    float2 uv    : TEXCOORD0;
    float3 color : TEXCOORD1;
    float  alpha : TEXCOORD2;
};

PSIn VSMain(uint vid : SV_VertexID) {
    PSIn o;
    uint id = vid / 6u;
    uint cornerId = vid % 6u;

    const float2 corners[6] = {
        float2(-1.0, -1.0), float2( 1.0, -1.0), float2( 1.0,  1.0),
        float2(-1.0, -1.0), float2( 1.0,  1.0), float2(-1.0,  1.0)
    };
    float2 c = corners[cornerId];
    o.uv = c;

    Particle p = particles[id];
    float3 worldPos = p.posLife.xyz;
    float3 worldVel = p.velSize.xyz;

    if (uTheme == 0) {
        float camZ = uTime * (9.5 + 3.0 * uParamsA.w);
        float2 camCenter = tunnelPath(camZ, uTime, uParamsA);
        worldPos -= float3(camCenter.x, camCenter.y, camZ);
    }

    float4 clipHead = mul(uViewProj, float4(worldPos, 1.0));
    if (clipHead.w <= 0.08) {
        o.pos = float4(2.0, 2.0, 2.0, 1.0);
        o.color = float3(0.0, 0.0, 0.0);
        o.alpha = 0.0;
        return o;
    }

    float tailStep = (uTheme == 14) ? 0.044 : ((uTheme == 16) ? 0.036 : ((uTheme == 9 || uTheme == 10) ? 0.030 : 0.022));
    float3 tailPos = worldPos - worldVel * tailStep;
    float4 clipTail = mul(uViewProj, float4(tailPos, 1.0));
    float2 ndcHead = clipHead.xy / clipHead.w;
    float2 ndcTail = (clipTail.w > 0.08) ? (clipTail.xy / clipTail.w) : ndcHead;

    float2 screenDelta = (ndcHead - ndcTail) * (uResolution * 0.5);
    float maxStreak = (uTheme == 14) ? 44.0 : ((uTheme == 16) ? 36.0 : ((uTheme == 9 || uTheme == 10) ? 28.0 : 20.0));
    float streakLen = clamp(length(screenDelta), 0.0, maxStreak);
    float2 dir = (streakLen > 0.25) ? normalize(screenDelta) : float2(1.0, 0.0);
    float2 perp = float2(-dir.y, dir.x);

    float distFactor = clamp(10.0 / clipHead.w, 0.35, 2.0);
    float resScale = min(uResolution.y / 720.0, 1.35);
    float fwSparkle = (uTheme == 14) ? frac(p.posLife.w) : 0.0;
    float radiusPx = clamp(p.velSize.w * 0.42 * distFactor * resScale, 0.85, 3.8);
    if (uTheme == 14) radiusPx *= (1.0 + fwSparkle * 0.65);
    float halfLenPx = radiusPx + streakLen * 0.52;

    float2 offsetPx = dir * (c.x * halfLenPx) + perp * (c.y * radiusPx);
    float2 ndcOffset = offsetPx / (uResolution * 0.5);
    o.pos = float4(ndcHead + ndcOffset, clamp(clipHead.z / clipHead.w, 0.0001, 0.9999), 1.0);

    float angHue = atan2(worldPos.y, worldPos.x) / TAU;
    float hueArg = angHue + length(worldPos) * 0.026 + worldPos.z * 0.014
                 + p.extra.z * 0.10 + uTime * 0.06;
    float3 palCol = evalPalette(hueArg, uPalA, uPalB, uPalC, uPalD);
    if (uTheme == 9) {
        float3 elecCol = evalPalette(p.colorSeed.z * 0.65 + p.extra.z * 0.25 + uTime * 0.08,
                                     float3(0.00, 0.95, 1.00), float3(0.10, 0.42, 1.00),
                                     float3(0.72, 0.12, 1.00), float3(1.00, 0.14, 0.72));
        palCol = lerp(palCol, elecCol, 0.78);
    } else if (uTheme == 12) {
        float3 matCol = lerp(float3(0.04, 1.15, 0.40), float3(0.04, 0.95, 1.15), p.extra.z);
        palCol = lerp(matCol, palCol, 0.25);
    } else if (uTheme == 13) {
        float hNorm = clamp((worldPos.y + 4.2) / 7.5, 0.0, 1.0);
        float3 oceanCol = evalPalette(hNorm * 0.62 + worldPos.x * 0.012 - uTime * 0.08,
                                      float3(0.04, 0.30, 1.00), float3(0.00, 0.96, 1.00),
                                      float3(1.00, 0.10, 0.78), float3(0.25, 1.00, 0.95));
        palCol = lerp(oceanCol, palCol, 0.25);
    } else if (uTheme == 14) {
        int m = int(floor(p.extra.w + 0.01));
        float shellHue = frac(p.extra.w);
        int colorMode = int(floor(p.posLife.w + 0.01));
        float3 fwCol;
        if (colorMode == 2) {
            fwCol = evalPalette(shellHue + p.extra.y * 0.16 + uTime * 0.04, uPalA, uPalB, uPalC, uPalD);
        } else if (colorMode == 1) {
            fwCol = evalPalette(shellHue + p.extra.y * 0.14,
                                float3(1.10, 0.94, 0.48), float3(0.92, 0.98, 1.15),
                                float3(1.00, 0.54, 0.10), float3(0.68, 0.86, 1.12));
        } else {
            fwCol = evalPalette(shellHue + p.extra.y * 0.16 + uTime * 0.04,
                                float3(1.00, 0.12, 0.48), float3(1.00, 0.78, 0.04),
                                float3(0.02, 0.98, 0.82), float3(0.32, 0.42, 1.00));
            fwCol = lerp(fwCol, palCol, 0.28);
        }
        if (m == 1 || m == 8 || (m == 11 && p.extra.y >= 0.35)) {
            float3 goldCol = evalPalette(p.extra.y * 0.35 + p.colorSeed.y * 0.2,
                                         float3(1.05, 0.88, 0.16), float3(1.00, 0.46, 0.04),
                                         float3(1.00, 0.80, 0.42), float3(1.00, 0.22, 0.48));
            fwCol = lerp(fwCol, goldCol, 0.72);
        } else if (m == 5) {
            float3 silverCol = lerp(float3(0.95, 1.00, 1.12), float3(0.42, 0.82, 1.18), smoothstep(0.28, 0.95, p.extra.y));
            fwCol = lerp(silverCol, fwCol, (colorMode == 2) ? 0.35 : 0.18);
        } else if (m == 6) {
            fwCol = lerp(fwCol, float3(1.05, 1.08, 1.18), clamp(fwSparkle * 0.85, 0.0, 0.85));
        } else if (m == 4) {
            fwCol = lerp(float3(1.08, 0.62, 0.06), fwCol * 1.15, smoothstep(0.15, 0.85, p.extra.y));
        }
        palCol = fwCol + float3(0.25, 0.25, 0.30) * (fwSparkle * 0.55);
    } else if (uTheme == 16) {
        float role = p.colorSeed.z;
        if (role >= 0.62 && role < 0.84) {
            palCol = evalPalette(length(worldPos) * 0.06 - uTime * 0.14,
                                 float3(0.00, 0.96, 1.00), float3(0.18, 0.46, 1.00),
                                 float3(0.76, 0.12, 1.00), float3(1.00, 0.14, 0.72));
        } else if (role >= 0.34) {
            palCol = evalPalette(length(worldPos) * 0.05 + p.colorSeed.z * 0.35 - uTime * 0.05,
                                 float3(1.00, 0.84, 0.14), float3(1.00, 0.34, 0.04),
                                 float3(0.95, 0.08, 0.30), float3(0.55, 0.12, 1.00));
        } else {
            float3 nebCol = evalPalette(angHue * 0.6 + length(worldPos) * 0.04 - uTime * 0.06,
                                        float3(0.06, 0.42, 1.00), float3(0.68, 0.14, 1.00),
                                        float3(1.00, 0.16, 0.65), float3(0.00, 0.95, 1.00));
            palCol = lerp(nebCol, palCol, 0.35);
        }
    } else if (uTheme == 17) {
        float3 seaCol = evalPalette(p.colorSeed.z * 0.65 + worldPos.y * 0.04 + uTime * 0.04,
                                    float3(0.00, 0.98, 1.00), float3(0.08, 0.48, 1.00),
                                    float3(0.12, 1.00, 0.68), float3(0.82, 0.14, 1.00));
        palCol = lerp(seaCol, palCol, 0.25);
    } else if (uTheme == 18) {
        palCol = evalPalette(angHue * 1.2 + length(worldPos) * 0.04 + uTime * 0.08, uPalA, uPalB, uPalC, uPalD);
    } else if (uTheme == 19) {
        palCol = evalPalette(p.colorSeed.z * 0.8 + worldPos.x * 0.03 + uTime * 0.05,
                             float3(1.00, 0.86, 0.14), float3(1.00, 0.34, 0.68),
                             float3(0.18, 0.96, 0.48), float3(1.00, 0.62, 0.08));
    } else if (uTheme == 20) {
        if (p.colorSeed.z < 0.75) {
            palCol = lerp(float3(0.96, 0.99, 1.18), float3(1.18, 1.22, 1.32), p.colorSeed.w);
        } else {
            palCol = evalPalette(p.colorSeed.z * 1.4 + uTime * 0.08,
                                 float3(1.18, 0.88, 0.24), float3(1.15, 0.24, 0.38),
                                 float3(0.24, 1.02, 0.56), float3(0.85, 0.94, 1.18));
        }
    } else if (uTheme == 21) {
        palCol = lerp(
            evalPalette(p.colorSeed.x * 1.8 + p.colorSeed.w * 0.9 + uTime * 0.14,
                        float3(0.04, 0.96, 1.25), float3(0.10, 1.15, 0.56),
                        float3(0.22, 0.65, 1.28), float3(1.18, 0.22, 0.42)),
            float3(1.18, 0.92, 0.12), 0.22);
    }
    o.color = palCol * (0.78 + 0.68 * p.colorSeed.y);
    float themeFade = (uTheme == 0) ? 0.72 : ((uTheme == 8 || uTheme == 15 || uTheme == 21) ? smoothstep(0.32, 1.1, p.colorSeed.y) : ((uTheme == 17) ? 0.65 : ((uTheme == 18) ? 0.36 : ((uTheme == 19) ? 0.52 : ((uTheme == 20) ? 0.86 : 1.0)))));
    o.alpha = clamp(0.085 + 0.075 * distFactor, 0.05, 0.23) * themeFade;
    return o;
}

float4 PSMain(PSIn i) : SV_Target {
    float r2 = dot(i.uv, i.uv);
    if (r2 > 1.0) discard;
    float r = sqrt(r2);
    float halo = exp(-r2 * 5.0);
    float core = exp(-r2 * 18.0);
    float glint = exp(-abs(i.uv.x) * 10.0) * exp(-abs(i.uv.y) * 3.0)
                + exp(-abs(i.uv.y) * 10.0) * exp(-abs(i.uv.x) * 3.0);
    float3 col = i.color * (halo * 0.55 + core * 0.85 + glint * 0.16);
    float alpha = (halo * 0.7 + core * 0.5) * i.alpha * smoothstep(1.0, 0.45, r);
    return float4(sanitizeColor(col * alpha), 1.0);
}
