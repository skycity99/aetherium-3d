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

float3 starLayer(float3 rd, float N, float thresh, float t, float seedOff, float bright) {
    float3 cell = floor(rd * N);
    float3 r = hash33(cell + seedOff);
    if (r.x < thresh) return float3(0.0, 0.0, 0.0);
    float3 sdir = normalize(cell + 0.30 + r * 0.40);
    float d = length(rd - sdir);
    float edgeMask = smoothstep(0.22 / N, 0.02 / N, d);
    float core = exp(-d * N * 16.0) * edgeMask;
    float tw = 0.58 + 0.42 * sin(t * (2.4 + r.y * 4.8) + r.z * 32.0);
    float3 tint = lerp(float3(0.68, 0.88, 1.25), float3(1.22, 1.00, 0.70), r.y);
    return tint * (core * tw * bright);
}

float3 renderChristmasBackdrop(float3 ro, float3 rd, float t) {
    float atmo = uEnvFlag;
    float auroraStr = (atmo > 0.5 && atmo < 1.5) ? max(uClearBursts[0].w, 0.85) : ((atmo < 0.5) ? 0.22 : 0.12);

    // 1. Pure OLED Midnight Black Sky
    float h = clamp(rd.y * 0.5 + 0.5, 0.0, 1.0);
    float3 skyBot = (atmo > 1.5) ? float3(0.008, 0.014, 0.036) : float3(0.004, 0.007, 0.018);
    float3 skyMid = float3(0.0015, 0.003, 0.009);
    float3 skyTop = float3(0.0004, 0.0008, 0.003);
    float3 col = lerp(skyBot, skyMid, smoothstep(0.46, 0.64, h));
    col = lerp(col, skyTop, smoothstep(0.64, 0.94, h));

    if (rd.y > -0.05) {
        // 3 Crisp Pinpoint Star Layers (zero square-cell clipping!)
        col += starLayer(rd,  55.0, 0.86, t,  1.3, 1.35);
        col += starLayer(rd, 110.0, 0.89, t, 17.7, 0.95);
        col += starLayer(rd, 190.0, 0.91, t, 43.1, 0.65);

        // Delicate Milky Way winter mist
        float band = exp(-pow(rd.y * 0.88 - rd.x * 0.34 - 0.22, 2.0) * 16.0);
        float neb = 0.5 + 0.5 * fastNoise3(rd * 6.0 + float3(0.0, 0.0, t * 0.01));
        col += float3(0.012, 0.020, 0.044) * band * neb;

        // Shimmering Winter Aurora Borealis ribbons
        float auWave = sin(rd.x * 5.8 + t * 0.28 + fastNoise3(rd * 3.6 + t * 0.09) * 1.9);
        float auMask = smoothstep(0.08, 0.36, rd.y) * smoothstep(0.84, 0.32, rd.y);
        float auCurtain = pow(max(0.0, 0.58 + 0.42 * auWave), 3.2) * auMask;
        float3 auCol = lerp(float3(0.06, 0.96, 0.52), float3(0.42, 0.28, 1.10), 0.5 + 0.5 * sin(rd.x * 3.2 - t * 0.20));
        col += auCol * auCurtain * (0.28 * auroraStr);

        // Detailed Glowing Full Moon in eye-level upper sky
        float3 moonDir = normalize(float3(-0.30, 0.24, -0.92));
        float mDot = dot(rd, moonDir);
        float moonDisk = smoothstep(0.9964, 0.9974, mDot);
        float3 mLocal = rd - moonDir * mDot;
        float maria = 0.80 + 0.20 * fbm3(mLocal * 95.0 + float3(2.1, 4.3, 1.7));
        float limb = smoothstep(0.9964, 0.9985, mDot) * 0.30 + 0.70;
        float moonHalo = pow(max(0.0, mDot), 42.0) * 0.38 + pow(max(0.0, mDot), 9.0) * 0.07;
        float3 moonTint = (atmo > 1.5) ? float3(0.92, 0.98, 1.22) : float3(1.18, 1.08, 0.88);
        col += moonTint * moonHalo * (atmo > 1.5 ? 1.35 : 1.0);
        col = lerp(col, moonTint * maria * limb * 1.45, moonDisk);
    }

    // 2. Dark Obsidian Alpine Ridge Silhouette with silver moon-rim
    float ridgeH = 0.025 + 0.052 * abs(sin(rd.x * 4.2 + 0.5)) + 0.026 * cos(rd.x * 9.5);
    if (rd.y < ridgeH && rd.y > -0.05) {
        float mMask = smoothstep(ridgeH, ridgeH - 0.009, rd.y);
        float rim = exp(-abs(rd.y - ridgeH) * 180.0) * 0.14;
        float3 mCol = float3(0.004, 0.008, 0.018) + float3(0.24, 0.36, 0.62) * rim;
        col = lerp(col, mCol, mMask * 0.94);
    }

    // 3. Deep Velvet Midnight Snow Terrain matching SnowHillY(x, z)
    float tGround = -1.0;
    float denomSlope = rd.y + 0.13 * rd.z;
    if (denomSlope < -0.004) {
        float tSlope = (-7.52 - (ro.y + 0.13 * ro.z)) / denomSlope;
        if (tSlope > 0.0 && (ro.z + rd.z * tSlope) <= -4.0) tGround = tSlope;
    }
    if (tGround < 0.0 && rd.y < -0.008) {
        float tFlat = (-7.00 - ro.y) / rd.y;
        if (tFlat > 0.0 && (ro.z + rd.z * tFlat) > -4.0) tGround = tFlat;
    }

    if (tGround > 0.0 && tGround < 155.0) {
        float3 gp = ro + rd * tGround;
        float drift = 0.5 + 0.5 * sin(gp.x * 0.11 + gp.z * 0.09);
        float tex = fastNoise3(float3(gp.xz * 0.55, 1.4));
        float sparkle = pow(max(0.0, fastNoise3(float3(gp.xz * 5.5 + t * 0.18, 3.2))), 16.0);
        float fade = exp(-tGround * 0.012);

        float3 snowShadow = float3(0.010, 0.016, 0.034);
        float3 snowLit    = float3(0.042, 0.062, 0.112);
        float3 snow = lerp(snowShadow, snowLit, 0.30 + 0.40 * drift + 0.20 * tex);
        snow += float3(0.85, 0.96, 1.25) * sparkle * 0.55;

        // Cozy warm festive light reflection on snow around central plaza
        float plazaGlow = exp(-dot(gp.xz - float2(0.0, -3.2), gp.xz - float2(0.0, -3.2)) * 0.022);
        snow += float3(0.95, 0.52, 0.14) * plazaGlow * 0.16;

        float mist = smoothstep(50.0, 145.0, tGround) * 0.72;
        col = lerp(col, snow, 0.96 * fade);
        col = lerp(col, skyBot, mist);
    }
    return col;
}

float4 main(PSIn i) : SV_Target {
    float2 ndc = float2(i.uv.x * 2.0 - 1.0, (1.0 - i.uv.y) * 2.0 - 1.0);
    float aspect = uResolution.x / max(uResolution.y, 1.0);
    float3 rd = normalize(uCamForward + uCamRight * (ndc.x * aspect * 0.72) + uCamUp * (ndc.y * 0.72));
    float3 col = renderChristmasBackdrop(uCamPos, rd, uTime);
    float alpha = 1.0;
    if (uTransition < 0.999 && uPrevTheme != uTheme) {
        float tr = smoothstep(0.0, 1.0, uTransition);
        alpha = (uTheme == 20) ? tr : (1.0 - tr);
    }
    return float4(sanitizeColor(col), alpha);
}
