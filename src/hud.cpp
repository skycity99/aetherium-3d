#include "hud.h"
#include "font8x8.h"
#include "shaders.h"
#include <cstdio>
#include <cstring>

namespace {

GLuint CompileGLShader(GLenum type, const char* const* parts, int count) {
    GLuint s = glCreateShader(type);
    glShaderSource(s, count, parts, nullptr);
    glCompileShader(s);
    GLint ok = 0;
    glGetShaderiv(s, GL_COMPILE_STATUS, &ok);
    if (!ok) {
        GLint len = 0;
        glGetShaderiv(s, GL_INFO_LOG_LENGTH, &len);
        std::string log(len > 1 ? len : 1, '\0');
        glGetShaderInfoLog(s, len, nullptr, &log[0]);
        std::fprintf(stderr, "[HUD Shader Error]\n%s\n", log.c_str());
        glDeleteShader(s);
        return 0;
    }
    return s;
}

} // namespace

bool HudRenderer::Init() {
    if (!CompileShaderProgram()) return false;
    BuildFontTexture();

    glGenVertexArrays(1, &mVao);
    glGenBuffers(1, &mVbo);

    glBindVertexArray(mVao);
    glBindBuffer(GL_ARRAY_BUFFER, mVbo);
    glBufferData(GL_ARRAY_BUFFER, 65536, nullptr, GL_DYNAMIC_DRAW);

    glEnableVertexAttribArray(0);
    glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, sizeof(Vertex), reinterpret_cast<void*>(offsetof(Vertex, x)));
    glEnableVertexAttribArray(1);
    glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, sizeof(Vertex), reinterpret_cast<void*>(offsetof(Vertex, u)));
    glEnableVertexAttribArray(2);
    glVertexAttribPointer(2, 4, GL_FLOAT, GL_FALSE, sizeof(Vertex), reinterpret_cast<void*>(offsetof(Vertex, r)));

    glBindVertexArray(0);
    return true;
}

void HudRenderer::Shutdown() {
    if (mVbo) glDeleteBuffers(1, &mVbo);
    if (mVao) glDeleteVertexArrays(1, &mVao);
    if (mFontTex) glDeleteTextures(1, &mFontTex);
    if (mProgram) glDeleteProgram(mProgram);
    mVbo = mVao = mFontTex = mProgram = 0;
}

bool HudRenderer::CompileShaderProgram() {
    const char* vsParts[] = { shaders::kGLSLHeader, shaders::kHudVS };
    const char* fsParts[] = { shaders::kGLSLHeader, shaders::kHudFS };

    GLuint vs = CompileGLShader(GL_VERTEX_SHADER, vsParts, 2);
    GLuint fs = CompileGLShader(GL_FRAGMENT_SHADER, fsParts, 2);
    if (!vs || !fs) {
        if (vs) glDeleteShader(vs);
        if (fs) glDeleteShader(fs);
        return false;
    }

    mProgram = glCreateProgram();
    glAttachShader(mProgram, vs);
    glAttachShader(mProgram, fs);
    glLinkProgram(mProgram);
    glDeleteShader(vs);
    glDeleteShader(fs);

    GLint ok = 0;
    glGetProgramiv(mProgram, GL_LINK_STATUS, &ok);
    if (!ok) {
        glDeleteProgram(mProgram);
        mProgram = 0;
        return false;
    }

    mLocResolution = glGetUniformLocation(mProgram, "uResolution");
    mLocFontTex = glGetUniformLocation(mProgram, "uFontTex");
    return true;
}

void HudRenderer::BuildFontTexture() {
    // 16x6 grid of 8x8 glyphs = 128x48 pixels
    constexpr int texW = 128;
    constexpr int texH = 48;
    std::vector<uint8_t> pixels(texW * texH, 0);

    for (int idx = 0; idx < 95; ++idx) {
        int gx = (idx % 16) * 8;
        int gy = (idx / 16) * 8;
        for (int row = 0; row < 8; ++row) {
            uint8_t bits = kFont8x8[idx][row];
            for (int col = 0; col < 8; ++col) {
                uint8_t on = (bits & (0x80u >> col)) ? 255 : 0;
                pixels[(gy + row) * texW + (gx + col)] = on;
            }
        }
    }

    glGenTextures(1, &mFontTex);
    glBindTexture(GL_TEXTURE_2D, mFontTex);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_R8, texW, texH, 0, GL_RED, GL_UNSIGNED_BYTE, pixels.data());
    glBindTexture(GL_TEXTURE_2D, 0);
}

void HudRenderer::AddRect(float x, float y, float w, float h, float r, float g, float b, float a) {
    Vertex v0{x, y, -1.0f, -1.0f, r, g, b, a};
    Vertex v1{x + w, y, -1.0f, -1.0f, r, g, b, a};
    Vertex v2{x + w, y + h, -1.0f, -1.0f, r, g, b, a};
    Vertex v3{x, y + h, -1.0f, -1.0f, r, g, b, a};
    mVertices.push_back(v0); mVertices.push_back(v1); mVertices.push_back(v2);
    mVertices.push_back(v0); mVertices.push_back(v2); mVertices.push_back(v3);
}

void HudRenderer::AddText(float x, float y, float scale, const std::string& text, float r, float g, float b, float a) {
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

void HudRenderer::Render(int width, int height, const HudInfo& info, float accentR, float accentG, float accentB) {
    if (!mProgram || width < 64 || height < 64) return;

    mVertices.clear();
    float s = (height >= 950) ? 2.0f : 1.5f;
    float pad = 12.0f;
    float panelW = 470.0f * (s / 1.5f);
    float lineH = 11.5f * s;
    float numLines = (info.isTetris || info.isFireworks || info.isSnake || info.isAquarium || info.isKaleidoscope || info.isGarden || info.isChristmas || info.isBreakout) ? 6.2f : 5.2f;
    float panelH = pad * 2.0f + lineH * numLines;

    // Top-left translucent glass panel + colored accent bar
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

    // Bottom hotkey bar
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

    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glUseProgram(mProgram);
    glUniform2f(mLocResolution, static_cast<float>(width), static_cast<float>(height));

    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, mFontTex);
    glUniform1i(mLocFontTex, 0);

    glBindVertexArray(mVao);
    glBindBuffer(GL_ARRAY_BUFFER, mVbo);

    size_t uploadBytes = mVertices.size() * sizeof(Vertex);
    if (uploadBytes <= 65536) {
        glBufferSubData(GL_ARRAY_BUFFER, 0, static_cast<GLsizeiptr>(uploadBytes), mVertices.data());
        glDrawArrays(GL_TRIANGLES, 0, static_cast<GLsizei>(mVertices.size()));
    }

    glBindVertexArray(0);
    glDisable(GL_BLEND);
}
