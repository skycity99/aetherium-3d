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
    float  seed     : TEXCOORD8;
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
    float st = c.scaleType.w;
    if (st >= 3.5 && st < 5.5) {
        if (faceId > 0u) {
            o.pos = float4(2.0, 2.0, 2.0, 1.0);
            o.normal = float3(0.0, 0.0, 1.0);
            o.faceUV = float2(0.0, 0.0);
            o.worldPos = c.posAlpha.xyz;
            o.color = c.colorFlash.rgb;
            o.alpha = 0.0;
            o.style = st;
            o.glow = 0.0;
            o.flash = 0.0;
            o.seed = 0.0;
            return o;
        }
        float3 toCam = normalize(uCamPos - c.posAlpha.xyz + float3(0.0, 0.0, 1e-5));
        float3 right = normalize(cross(float3(0.0, 1.0, 0.0), toCam) + float3(1e-5, 0.0, 0.0));
        float3 up = cross(toCam, right);
        float3 worldP = c.posAlpha.xyz + right * (uv.x * c.scaleType.x * 0.5) + up * (uv.y * c.scaleType.y * 0.5);
        o.pos = mul(uViewProj, float4(worldP, 1.0));
        o.normal = toCam;
        o.faceUV = uv;
        o.worldPos = worldP;
        o.color = c.colorFlash.rgb;
        o.alpha = c.posAlpha.w;
        o.style = st;
        o.glow  = c.rotGlow.w;
        o.flash = c.colorFlash.w;
        o.seed  = c.rotGlow.x;
        return o;
    }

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
    o.seed  = 0.0;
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
    if (i.style >= 2.5 && i.style < 3.5) {
        float rim = smoothstep(0.62, 0.98, maxEdge);
        float3 col = lerp(i.color, float3(1.6, 1.5, 1.7), i.flash + fresnel * 0.45) * (0.75 + rim * 0.95) * i.glow;
        return float4(sanitizeColor(col), i.alpha);
    }
    if (i.style >= 3.5 && i.style < 4.5) {
        float r2 = dot(i.faceUV, i.faceUV);
        if (r2 > 1.0) discard;
        float r = sqrt(r2);
        float nz = sqrt(max(1.0 - r2, 0.0));
        float3 sphN = normalize(float3(i.faceUV, nz));

        float3 Ls = normalize(float3(-0.42, 0.62, 0.66));
        float diffS = max(dot(sphN, Ls), 0.0);
        float spec1 = pow(max(dot(reflect(-Ls, sphN), float3(0.0, 0.0, 1.0)), 0.0), 42.0);
        float spec2 = pow(max(dot(reflect(-normalize(float3(0.55, -0.45, 0.70)), sphN), float3(0.0, 0.0, 1.0)), 0.0), 22.0);
        float rim = pow(1.0 - nz, 3.0);
        float3 darkGlass = i.color * (0.032 + 0.06 * diffS + 0.12 * exp(-r2 * 2.8));

        float pulse = 0.88 + 0.12 * sin(uTime * 28.0 + i.seed * 19.0);
        float coreHot = exp(-r2 * 30.0) * pulse;
        float coreAura = exp(-r2 * 10.5) * 0.38;

        float tSnap = floor(uTime * 20.0 + i.seed * 13.0);
        float boltCore = 0.0;
        float boltGlow = 0.0;
        float tipSparks = 0.0;
        for (int k = 0; k < 3; ++k) {
            float fk = float(k);
            float jitter = sin(tSnap * (3.7 + fk * 1.9) + i.seed * 11.3 + fk * 5.1) * 0.42;
            float baseAng = fk * 2.094395 + uTime * (1.8 + 0.35 * fk) + i.seed * 6.28318 + jitter;
            float cs = cos(-baseAng);
            float sn = sin(-baseAng);
            float lx = i.faceUV.x * cs - i.faceUV.y * sn;
            float ly = i.faceUV.x * sn + i.faceUV.y * cs;
            if (lx > 0.0) {
                float ph1 = tSnap * 5.3 + fk * 7.1 + i.seed * 9.7;
                float ph2 = tSnap * 11.7 - fk * 4.3 + i.seed * 3.1;
                float kink = (sin(lx * 13.0 + ph1) * 0.115
                            + sin(lx * 29.0 + ph2) * 0.058
                            + sin(lx * 59.0 - ph1 * 1.7) * 0.026)
                           * smoothstep(0.0, 0.18, lx) * (1.0 - 0.18 * lx);
                float dBolt = abs(ly - kink);
                float spanMask = smoothstep(0.02, 0.10, lx) * smoothstep(0.97, 0.86, lx);
                boltCore += exp(-dBolt * 21.0) * spanMask;
                boltGlow += exp(-dBolt * 8.5) * spanMask;
                tipSparks += exp(-length(float2(lx - 0.89, ly - kink)) * 18.0);
            }
        }

        float ang = atan2(i.faceUV.y, i.faceUV.x + 1e-6);
        float rimJitter = sin(ang * 7.0 + tSnap * 4.3 + i.seed * 8.0) * 0.032
                        + sin(ang * 15.0 - tSnap * 8.9) * 0.016;
        float rimArc = exp(-abs(r - (0.88 + rimJitter)) * 24.0)
                     * (0.55 + 0.45 * sin(ang * 5.0 - uTime * 22.0 + i.seed * 12.0));

        float edgeMask = smoothstep(1.0, 0.91, r);
        float3 electricWhite = lerp(i.color, float3(1.85, 1.95, 2.15), 0.76) * 1.15;
        float3 boltCol = i.color * (min(boltGlow, 2.0) * 0.85 + coreAura + rim * 1.15 + rimArc * 0.90)
                       + electricWhite * (min(boltCore, 1.8) * 1.35 + coreHot * 1.55
                                        + min(tipSparks, 1.5) * 0.95 + rimArc * 0.65
                                        + spec1 * 1.15 + spec2 * 0.35);
        float3 col = (darkGlass + boltCol) * edgeMask;
        col = lerp(col, float3(2.2, 2.3, 2.5), i.flash * 0.35) * i.glow;
        return float4(sanitizeColor(col), clamp(edgeMask * i.alpha, 0.0, 1.0));
    }
    if (i.style >= 4.5 && i.style < 5.5) {
        float r2 = dot(i.faceUV, i.faceUV);
        if (r2 > 1.0) discard;
        float r = sqrt(r2);
        float soft = exp(-r2 * 3.6) * smoothstep(1.0, 0.12, r);
        float core = exp(-r2 * 10.0);
        float3 col = (i.color * soft * 0.95 + lerp(i.color, float3(1.3, 1.5, 1.7), 0.45) * core * 0.85) * i.glow;
        return float4(sanitizeColor(col), clamp(soft * i.alpha, 0.0, 1.0));
    }
    if (i.style >= 5.5) {
        // Crystal-Clear 3D Cut Glass Brick (translucent jewel body + bright chamfer + crisp seam)
        float outerSeam = 1.0 - smoothstep(0.91, 0.99, maxEdge) * 0.78;
        float bevelRidge = smoothstep(0.76, 0.86, maxEdge) * (1.0 - smoothstep(0.89, 0.96, maxEdge));
        float3 L = normalize(float3(0.32, 0.78, 0.65));
        float diff = 0.48 + 0.52 * max(dot(N, L), 0.0);
        float2 causticOff = i.faceUV - float2(0.12, -0.18);
        float innerTrans = 0.78 + 0.36 * exp(-dot(causticOff, causticOff) * 1.45);
        float diag = i.faceUV.y - i.faceUV.x * 0.62;
        float glassSheen = smoothstep(0.16, 0.86, diag) * 0.34 + smoothstep(0.56, 0.92, diag) * 0.24;
        float spec = pow(max(dot(reflect(-L, N), V), 0.0), 30.0) * 0.52;
        float glassRim = fresnel * 0.34;
        float3 crystalBody = i.color * (0.46 + 0.58 * diff) * innerTrans;
        float3 crystalShine = lerp(i.color * 1.22, float3(1.52, 1.60, 1.70), 0.56)
                            * (bevelRidge * 0.58 + glassSheen * ((abs(N.z) > 0.5) ? 0.52 : 0.24) + spec + glassRim);
        float3 col = (crystalBody + crystalShine) * outerSeam * i.glow;
        col = lerp(col, float3(2.1, 2.1, 2.3), i.flash);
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
