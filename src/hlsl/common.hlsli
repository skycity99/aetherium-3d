static const float PI = 3.14159265359;
static const float TAU = 6.28318530718;

float glmod(float x, float y) { return x - y * floor(x / y); }
float2 glmod(float2 x, float2 y) { return x - y * floor(x / y); }
float3 glmod(float3 x, float3 y) { return x - y * floor(x / y); }
float4 glmod(float4 x, float4 y) { return x - y * floor(x / y); }

float2 rot2mul(float a, float2 p) {
    float c = cos(a);
    float s = sin(a);
    return float2(c * p.x + s * p.y, -s * p.x + c * p.y);
}

float hash11(float p) {
    p = frac(p * 0.1031);
    p *= p + 33.33;
    p *= p + p;
    return frac(p);
}

float hash21(float2 p) {
    float3 p3 = frac(float3(p.x, p.y, p.x) * 0.1031);
    p3 += dot(p3, p3.yzx + 33.33);
    return frac((p3.x + p3.y) * p3.z);
}

float3 hash31(float p) {
    float3 p3 = frac(float3(p, p, p) * float3(0.1031, 0.1030, 0.0973));
    p3 += dot(p3, p3.yzx + 33.33);
    return frac((p3.xxy + p3.yzz) * p3.zyx);
}

float3 hash33(float3 p3) {
    p3 = frac(p3 * float3(0.1031, 0.1030, 0.0973));
    p3 += dot(p3, p3.yxz + 33.33);
    return frac((p3.xxy + p3.yxx) * p3.zyx);
}

float snoise(float3 v) {
    const float2 C = float2(1.0 / 6.0, 1.0 / 3.0);
    const float4 D = float4(0.0, 0.5, 1.0, 2.0);
    float3 i  = floor(v + dot(v, C.yyy));
    float3 x0 = v - i + dot(i, C.xxx);
    float3 g = step(x0.yzx, x0.xyz);
    float3 l = 1.0 - g;
    float3 i1 = min(g.xyz, l.zxy);
    float3 i2 = max(g.xyz, l.zxy);
    float3 x1 = x0 - i1 + C.xxx;
    float3 x2 = x0 - i2 + C.yyy;
    float3 x3 = x0 - D.yyy;
    i = glmod(i, float3(289.0, 289.0, 289.0));
    float4 p = glmod(((i.z + float4(0.0, i1.z, i2.z, 1.0)) * 34.0 + 1.0) * (i.z + float4(0.0, i1.z, i2.z, 1.0)), float4(289.0, 289.0, 289.0, 289.0));
    p = glmod(((p + i.y + float4(0.0, i1.y, i2.y, 1.0)) * 34.0 + 1.0) * (p + i.y + float4(0.0, i1.y, i2.y, 1.0)), float4(289.0, 289.0, 289.0, 289.0));
    p = glmod(((p + i.x + float4(0.0, i1.x, i2.x, 1.0)) * 34.0 + 1.0) * (p + i.x + float4(0.0, i1.x, i2.x, 1.0)), float4(289.0, 289.0, 289.0, 289.0));
    float3 ns = 0.142857142857 * D.wyz - D.xzx;
    float4 j = p - 49.0 * floor(p * ns.z * ns.z);
    float4 x_ = floor(j * ns.z);
    float4 y_ = floor(j - 7.0 * x_);
    float4 x = x_ * ns.x + ns.yyyy;
    float4 y = y_ * ns.x + ns.yyyy;
    float4 h = 1.0 - abs(x) - abs(y);
    float4 b0 = float4(x.xy, y.xy);
    float4 b1 = float4(x.zw, y.zw);
    float4 s0 = floor(b0) * 2.0 + 1.0;
    float4 s1 = floor(b1) * 2.0 + 1.0;
    float4 sh = -step(h, float4(0.0, 0.0, 0.0, 0.0));
    float4 a0 = b0.xzyw + s0.xzyw * sh.xxyy;
    float4 a1 = b1.xzyw + s1.xzyw * sh.zzww;
    float3 p0 = float3(a0.xy, h.x);
    float3 p1 = float3(a0.zw, h.y);
    float3 p2 = float3(a1.xy, h.z);
    float3 p3 = float3(a1.zw, h.w);
    float4 norm = 1.79284291400159 - 0.85373472095314 * float4(dot(p0,p0), dot(p1,p1), dot(p2,p2), dot(p3,p3));
    p0 *= norm.x; p1 *= norm.y; p2 *= norm.z; p3 *= norm.w;
    float4 m = max(0.6 - float4(dot(x0,x0), dot(x1,x1), dot(x2,x2), dot(x3,x3)), 0.0);
    m = m * m;
    return 42.0 * dot(m * m, float4(dot(p0,x0), dot(p1,x1), dot(p2,x2), dot(p3,x3)));
}

float fastNoise3(float3 p) {
    float3 i = floor(p);
    float3 f = frac(p);
    f = f * f * (3.0 - 2.0 * f);
    float n000 = frac(sin(dot(i + float3(0,0,0), float3(127.1, 311.7, 74.7))) * 43758.5453);
    float n100 = frac(sin(dot(i + float3(1,0,0), float3(127.1, 311.7, 74.7))) * 43758.5453);
    float n010 = frac(sin(dot(i + float3(0,1,0), float3(127.1, 311.7, 74.7))) * 43758.5453);
    float n110 = frac(sin(dot(i + float3(1,1,0), float3(127.1, 311.7, 74.7))) * 43758.5453);
    float n001 = frac(sin(dot(i + float3(0,0,1), float3(127.1, 311.7, 74.7))) * 43758.5453);
    float n101 = frac(sin(dot(i + float3(1,0,1), float3(127.1, 311.7, 74.7))) * 43758.5453);
    float n011 = frac(sin(dot(i + float3(0,1,1), float3(127.1, 311.7, 74.7))) * 43758.5453);
    float n111 = frac(sin(dot(i + float3(1,1,1), float3(127.1, 311.7, 74.7))) * 43758.5453);
    float nx00 = lerp(n000, n100, f.x);
    float nx10 = lerp(n010, n110, f.x);
    float nx01 = lerp(n001, n101, f.x);
    float nx11 = lerp(n011, n111, f.x);
    return lerp(lerp(nx00, nx10, f.y), lerp(nx01, nx11, f.y), f.z) * 2.0 - 1.0;
}

float fbm3(float3 p) {
    float v = 0.0;
    float a = 0.55;
    for (int i = 0; i < 3; ++i) {
        v += a * fastNoise3(p);
        p = p * 2.03 + float3(17.1, 31.7, 11.3);
        a *= 0.48;
    }
    return v;
}

float3 curlNoise(float3 p) {
    const float e = 0.14;
    float n0 = fastNoise3(p);
    float nx = fastNoise3(p + float3(e, 0.0, 0.0));
    float ny = fastNoise3(p + float3(0.0, e, 0.0));
    float nz = fastNoise3(p + float3(0.0, 0.0, e));
    return normalize(float3(ny - nz, nz - nx, nx - ny) + float3(n0 * 0.05, 1e-5, 0.0));
}

float3 evalPalette(float t, float3 c0, float3 c1, float3 c2, float3 c3) {
    float p = frac(t) * 4.0;
    float f = smoothstep(0.0, 1.0, frac(p));
    float3 col;
    if (p < 1.0)      col = lerp(c0, c1, f);
    else if (p < 2.0) col = lerp(c1, c2, f);
    else if (p < 3.0) col = lerp(c2, c3, f);
    else              col = lerp(c3, c0, f);
    float mn = min(col.r, min(col.g, col.b));
    float mx = max(col.r, max(col.g, col.b));
    col = max(col - float3(mn * 0.85, mn * 0.85, mn * 0.85), float3(0.0, 0.0, 0.0));
    float newMx = max(col.r, max(col.g, col.b));
    if (newMx > 1e-4) col *= (mx / newMx);
    return col * 1.28;
}

float3 sanitizeColor(float3 c) {
    if (any(isnan(c) || isinf(c))) return float3(0.0, 0.0, 0.0);
    return clamp(c, float3(0.0, 0.0, 0.0), float3(16.0, 16.0, 16.0));
}

float2 tunnelPath(float z, float t, float4 paramsA) {
    float freq = 0.095 + 0.03 * paramsA.z;
    float ampX = 2.2 + 0.9 * paramsA.x;
    float ampY = 1.8 + 0.7 * paramsA.y;
    return float2(
        sin(z * freq + t * 0.85) * ampX + cos(z * freq * 0.45 - t * 0.55) * 1.1,
        cos(z * freq * 0.82 - t * 0.72) * ampY + sin(z * freq * 0.37 + t * 0.48) * 0.9
    );
}
