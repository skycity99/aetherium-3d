#include "common.hlsli"

Texture2D uTex0 : register(t0);
Texture2D uTex1 : register(t1);
Texture2D uTex2 : register(t2);
Texture2D uTex3 : register(t3);
SamplerState uSamp : register(s0);

cbuffer PostCB : register(b0) {
    float4 uPostA;
    float4 uPostB; // x=hdrMode (0=Off,1=Vivid,2=Hyper), y=isScRgbLinear, z=peakScale, w=paperWhiteScale
};

struct PSIn {
    float4 pos : SV_Position;
    float2 uv  : TEXCOORD0;
};

float4 PSTrailDecay(PSIn i) : SV_Target {
    float2 uv = (i.uv - 0.5) * (1.0 - uPostA.y) + 0.5;
    float3 prev = uTex0.Sample(uSamp, clamp(uv, float2(0.001, 0.001), float2(0.999, 0.999))).rgb;
    return float4(sanitizeColor(prev * uPostA.x), 1.0);
}

float4 PSBrightExtract(PSIn i) : SV_Target {
    float3 hdr = uTex0.Sample(uSamp, i.uv).rgb + uTex1.Sample(uSamp, i.uv).rgb * 0.82;
    float lum = dot(hdr, float3(0.2126, 0.7152, 0.0722));
    float soft = smoothstep(uPostA.x * 0.80, uPostA.x * 1.50, lum);
    float3 bright = hdr * soft;
    float mn = min(bright.r, min(bright.g, bright.b));
    bright = max(bright - float3(mn, mn, mn) * 0.55, float3(0.0, 0.0, 0.0));
    float bLuma = dot(bright, float3(0.2126, 0.7152, 0.0722));
    bright = lerp(float3(bLuma, bLuma, bLuma), bright, 1.45);
    return float4(sanitizeColor(bright), 1.0);
}

float4 PSBlur(PSIn i) : SV_Target {
    static const float w[5] = { 0.227027, 0.1945946, 0.1216216, 0.054054, 0.016216 };
    float2 dir = float2(uPostA.z, uPostA.w);
    float3 result = uTex0.Sample(uSamp, i.uv).rgb * w[0];
    for (int k = 1; k < 5; ++k) {
        float2 off = dir * (float(k) * 1.35);
        result += uTex0.Sample(uSamp, clamp(i.uv + off, float2(0.001, 0.001), float2(0.999, 0.999))).rgb * w[k];
        result += uTex0.Sample(uSamp, clamp(i.uv - off, float2(0.001, 0.001), float2(0.999, 0.999))).rgb * w[k];
    }
    return float4(sanitizeColor(result), 1.0);
}

float4 PSComposite(PSIn i) : SV_Target {
    float2 centered = i.uv - 0.5;
    float r2 = dot(centered, centered);
    float2 caOff = centered * (uPostA.y * r2);

    float3 scene;
    scene.r = uTex0.Sample(uSamp, clamp(i.uv + caOff, 0.0, 1.0)).r;
    scene.g = uTex0.Sample(uSamp, i.uv).g;
    scene.b = uTex0.Sample(uSamp, clamp(i.uv - caOff, 0.0, 1.0)).b;

    float3 trail;
    trail.r = uTex1.Sample(uSamp, clamp(i.uv + caOff * 0.7, 0.0, 1.0)).r;
    trail.g = uTex1.Sample(uSamp, i.uv).g;
    trail.b = uTex1.Sample(uSamp, clamp(i.uv - caOff * 0.7, 0.0, 1.0)).b;

    const float3 lumaW = float3(0.2126, 0.7152, 0.0722);
    float tLuma = dot(trail, lumaW);
    if (tLuma > 1e-4) {
        float gate = smoothstep(0.018, 0.11, tLuma);
        float tMapped = (tLuma / (1.0 + tLuma * 0.55)) * gate;
        trail *= (tMapped / tLuma);
    }

    float3 bloomHalf = uTex2.Sample(uSamp, i.uv).rgb;
    float3 bloomQuarter = uTex3.Sample(uSamp, i.uv).rgb;
    float3 hdr = scene * 1.25 + trail * 1.38 + (bloomHalf * 0.48 + bloomQuarter * 0.58) * uPostA.x;

    float hdrMode = uPostB.x;
    float isScRgb = uPostB.y;
    float maxOut  = max(uPostB.z, 1.0);
    float paperW  = max(uPostB.w, 1.0);
    float vig = clamp(1.0 - r2 * 0.24, 0.76, 1.0);

    if (hdrMode >= 0.5) {
        hdr *= (hdrMode > 1.5) ? 1.26 : 1.14;
    }

    float peak = max(hdr.r, max(hdr.g, hdr.b));
    float3 mapped = float3(0.0, 0.0, 0.0);
    if (peak > 1e-5) {
        float kExp = (hdrMode >= 0.5) ? ((hdrMode > 1.5) ? 1.52 : 1.38) : 1.28;
        float mappedPeak = 1.0 - exp(-peak * kExp);
        if (hdrMode >= 0.5) {
            mappedPeak *= smoothstep(0.010, 0.055, peak);
        }
        mapped = hdr * (mappedPeak / peak);
    }

    float mn = min(mapped.r, min(mapped.g, mapped.b));
    float mx = max(mapped.r, max(mapped.g, mapped.b));
    if (mx > 0.015) {
        float stripAmt = (hdrMode >= 0.5) ? 0.54 : 0.48;
        float strip = mn * stripAmt * (1.0 - smoothstep(0.90, 0.995, mn));
        float3 pure = max(mapped - float3(strip, strip, strip), float3(0.0, 0.0, 0.0));
        float newMx = max(pure.r, max(pure.g, pure.b));
        if (newMx > 1e-4) mapped = pure * (mx / newMx);
    }

    float outLuma = dot(mapped, lumaW);
    float sat = (hdrMode >= 0.5) ? ((hdrMode > 1.5) ? 1.58 : 1.48) : 1.42;
    mapped = clamp(lerp(float3(outLuma, outLuma, outLuma), mapped, sat), 0.0, 1.0);

    if (hdrMode >= 0.5 && isScRgb > 0.5) {
        // Native scRGB FP16 Linear HDR output: deep blacks + wide highlight headroom up to maxOut
        float3 linBase = pow(mapped, float3(2.02, 2.02, 2.02)) * paperW;
        float highlight = max(peak - 0.85, 0.0);
        float hdrHeadroom = max(maxOut - paperW, 0.0) * (1.0 - exp(-highlight * ((hdrMode > 1.5) ? 0.85 : 0.58)));
        float mPeak = max(max(mapped.r, max(mapped.g, mapped.b)), 1e-4);
        float3 hueDir = pow(mapped / mPeak, float3(1.35, 1.35, 1.35));
        float3 scOut = clamp((linBase + hueDir * hdrHeadroom) * vig, 0.0, maxOut);
        return float4(scOut, 1.0);
    }

    float gammaExp = (hdrMode >= 0.5) ? ((hdrMode > 1.5) ? 0.84 : 0.87) : 0.90;
    mapped = pow(mapped, float3(gammaExp, gammaExp, gammaExp));
    if (hdrMode >= 0.5) {
        // Extra crisp S-curve contrast punch on SDR displays
        float lumaContrast = dot(mapped, lumaW);
        float sCurve = lumaContrast * lumaContrast * (3.0 - 2.0 * lumaContrast);
        float blendC = (hdrMode > 1.5) ? 0.34 : 0.22;
        if (lumaContrast > 1e-4) {
            mapped = clamp(mapped * lerp(1.0, sCurve / lumaContrast, blendC), 0.0, 1.0);
        }
    }
    return float4(mapped * vig, 1.0);
}
