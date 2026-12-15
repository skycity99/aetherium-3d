#include "common.hlsli"

cbuffer EnvCB : register(b0) {
    float4 uParamsA;
    float4 uParamsB;
    float4 uClearBursts[4];
    float4 uAudio;
    float4 uAudioBands[4];
    float3 uCamPos;    float uTime;
    float3 uCamForward; int uTheme;
    float3 uCamRight;  int uPrevTheme;
    float3 uCamUp;     float uTransition;
    float3 uPalA;      float uPulse;
    float3 uPalB;      float uQuality;
    float3 uPalC;      float uEnvFlag;
    float3 uPalD;      float _pad1;
    float2 uResolution; float2 _pad2;
};

struct PSIn {
    float4 pos : SV_Position;
    float2 uv  : TEXCOORD0;
};

float3 renderGardenBackdrop(float3 ro, float3 rd, float t) {
    float atmo = uEnvFlag; // 0=SpringDay, 1=NightContrast, 2=Twilight
    float gust = uClearBursts[0].z;
    float3 col = float3(0.0, 0.0, 0.0);

    if (atmo < 0.5) {
        // Spring Morning (明媚春日: fresh cerulean sky, soft warm sunbeams, rolling emerald meadow)
        float h = clamp(rd.y * 0.5 + 0.5, 0.0, 1.0);
        float3 skyBot = float3(0.32, 0.72, 0.92);
        float3 skyMid = float3(0.12, 0.52, 0.88);
        float3 skyTop = float3(0.06, 0.30, 0.72);
        col = lerp(skyBot, skyMid, smoothstep(0.45, 0.68, h));
        col = lerp(col, skyTop, smoothstep(0.68, 0.98, h));

        // Soft wispy sunlit spring clouds + golden horizon warmth
        if (rd.y > -0.02) {
            float cl = fastNoise3(float3(rd.xz / (max(rd.y, 0.0) + 0.26) * 1.4 + float2(t * 0.03, 0.0), 1.7));
            float cloud = smoothstep(0.10, 0.72, cl) * smoothstep(-0.02, 0.25, rd.y) * 0.28;
            col = lerp(col, float3(0.90, 0.96, 1.00), cloud);
        }
        col += float3(0.45, 0.65, 0.50) * exp(-abs(rd.y) * 9.0) * 0.20;

        // Warm morning sun + gentle diagonal sunbeams
        float3 sunDir = normalize(float3(0.48, 0.44, -0.75));
        float sunAlign = max(0.0, dot(rd, sunDir));
        col += float3(1.00, 0.86, 0.52) * pow(sunAlign, 24.0) * 0.55;
        col += float3(0.95, 0.90, 0.72) * pow(sunAlign, 5.0) * 0.14;
    } else if (atmo < 1.5) {
        // Enchanted Night (深黑高對比: pure midnight sky + twinkling stars + faint moon glow)
        col = float3(0.002, 0.004, 0.014);
        if (rd.y > -0.05) {
            float3 sp = floor(rd * 34.0);
            float3 sr = hash33(sp);
            if (sr.x > 0.91) {
                float3 sdir = normalize(sp + 0.5 + (sr - 0.5) * 0.4);
                float tw = 0.65 + 0.35 * sin(t * (2.0 + sr.y * 4.0) + sr.z * 20.0);
                float glow = exp(-length(rd - sdir) * 32.0) * tw;
                col += lerp(float3(0.45, 0.85, 1.25), float3(1.15, 0.92, 0.55), sr.y) * glow * 0.75;
            }
        }
    } else {
        // Twilight Sunset (夢幻暮光: royal violet zenith -> warm coral-gold horizon)
        float h = clamp(rd.y * 0.5 + 0.5, 0.0, 1.0);
        float3 twTop = float3(0.04, 0.02, 0.14);
        float3 twMid = float3(0.24, 0.07, 0.30);
        float3 twHor = float3(0.68, 0.22, 0.24);
        col = lerp(twHor, twMid, smoothstep(0.46, 0.66, h));
        col = lerp(col, twTop, smoothstep(0.66, 0.95, h));
        float3 sunDir = normalize(float3(-0.35, 0.14, -0.92));
        float sunAlign = max(0.0, dot(rd, sunDir));
        col += float3(1.00, 0.55, 0.18) * pow(sunAlign, 18.0) * 0.55;
    }

    // Rolling 3D Sloped Flower-Sea Hillside matching MeadowY(x, z)
    float tGround = -1.0;
    float denomSlope = rd.y + 0.14 * rd.z;
    if (denomSlope < -0.004) {
        float tSlope = (-7.81 - (ro.y + 0.14 * ro.z)) / denomSlope;
        if (tSlope > 0.0 && (ro.z + rd.z * tSlope) <= -4.0) {
            tGround = tSlope;
        }
    }
    if (tGround < 0.0 && rd.y < -0.008) {
        float tFlat = (-7.25 - ro.y) / rd.y;
        if (tFlat > 0.0 && (ro.z + rd.z * tFlat) > -4.0) {
            tGround = tFlat;
        }
    }

    if (tGround > 0.0 && tGround < 155.0) {
        float3 gp = ro + rd * tGround;
        float hillWave = 0.5 + 0.5 * sin(gp.x * 0.13 + gp.z * 0.10);
        float windRipple = 0.5 + 0.5 * sin(gp.x * 0.28 - t * 1.45 + gp.z * 0.16);
        float grassTex = fastNoise3(float3(gp.xz * 0.65 - float2(t * 0.25 * gust, 0.0), 2.1));
        float fade = exp(-tGround * 0.011);

        // Multi-scale distant flower-sea bokeh carpet
        float2 bUV1 = gp.xz * 1.15;
        float2 loc1 = frac(bUV1) - 0.5;
        float3 hr1 = hash33(float3(floor(bUV1), 5.1));
        float dot1 = smoothstep(0.32, 0.05, length(loc1 - (hr1.xy - 0.5) * 0.58)) * step(0.18, hr1.z);

        float2 bUV2 = gp.xz * 0.48 + float2(3.7, 9.2);
        float2 loc2 = frac(bUV2) - 0.5;
        float3 hr2 = hash33(float3(floor(bUV2), 11.3));
        float dot2 = smoothstep(0.35, 0.06, length(loc2 - (hr2.xy - 0.5) * 0.55)) * step(0.28, hr2.z);

        float3 fPal1 = 0.55 + 0.45 * cos(TAU * (hr1.x * 1.7 + hr1.y * 0.6 + float3(0.0, 0.33, 0.67)));
        float3 fPal2 = 0.55 + 0.45 * cos(TAU * (hr2.y * 1.9 + float3(0.12, 0.45, 0.80)));
        float3 bokehFlowers = fPal1 * dot1 + fPal2 * dot2 * 0.85;
        float farWeight = smoothstep(4.0, 22.0, -gp.z + 6.0);

        if (atmo < 0.5) {
            float3 grassDark = float3(0.05, 0.34, 0.11);
            float3 grassLit  = float3(0.18, 0.66, 0.18);
            float3 meadow = lerp(grassDark, grassLit, 0.38 + 0.32 * hillWave + 0.18 * windRipple + 0.12 * grassTex);
            meadow = lerp(meadow, bokehFlowers * 1.08, clamp((dot1 + dot2) * 0.72 * (0.35 + 0.65 * farWeight), 0.0, 0.90));
            float horizonMist = smoothstep(55.0, 145.0, tGround) * 0.55;
            col = lerp(col, meadow, 0.96 * fade);
            col = lerp(col, float3(0.45, 0.78, 0.94), horizonMist * 0.55);
        } else if (atmo < 1.5) {
            float3 meadowNight = float3(0.004, 0.018, 0.009) * (0.7 + 0.5 * windRipple + 0.3 * grassTex);
            meadowNight += bokehFlowers * clamp((dot1 + dot2) * 0.28, 0.0, 0.42);
            col = lerp(col, meadowNight, 0.92 * fade);
        } else {
            float3 meadowTw = lerp(float3(0.03, 0.08, 0.04), float3(0.16, 0.20, 0.06), hillWave * 0.5 + windRipple * 0.35);
            meadowTw = lerp(meadowTw, bokehFlowers * float3(1.1, 0.75, 0.55), clamp((dot1 + dot2) * 0.58, 0.0, 0.75));
            col = lerp(col, meadowTw, 0.94 * fade);
        }
    }
    return col;
}

float4 main(PSIn i) : SV_Target {
    float2 ndc = float2(i.uv.x * 2.0 - 1.0, (1.0 - i.uv.y) * 2.0 - 1.0);
    float aspect = uResolution.x / max(uResolution.y, 1.0);
    float3 rd = normalize(uCamForward + uCamRight * (ndc.x * aspect * 0.72) + uCamUp * (ndc.y * 0.72));
    float3 col = renderGardenBackdrop(uCamPos, rd, uTime);
    float alpha = 1.0;
    if (uTransition < 0.999 && uPrevTheme != uTheme) {
        float tr = smoothstep(0.0, 1.0, uTransition);
        alpha = (uTheme == 19) ? tr : (1.0 - tr);
    }
    return float4(sanitizeColor(col), alpha);
}
