#pragma once

#include "gl_loader.h"
#include <string>
#include <vector>

struct HudInfo {
    int themeIndex = 0;
    int themeCount = 8;
    const char* themeName = "";
    const char* paletteName = "";
    float fps = 0.0f;
    uint32_t particleCount = 150000;
    bool autoCycle = true;
    bool paused = false;
    bool vsync = true;
    int trailLevel = 2;   // 0..3
    int bloomLevel = 1;   // 0..2
    uint32_t seed = 1;

    // Theme 9 (Hyper Tetris AI) live telemetry
    bool isTetris = false;
    int tetrisLines = 0;
    int tetrisCombo = 0;
    int tetrisConcurrent = 6;
    const char* tetrisColorMode = "";
    const char* tetrisFxLevel = "CLASSIC";

    // Theme 15 (3D Neon Fireworks) telemetry
    bool isFireworks = false;
    int fwShellCount = 44;
    const char* fwStyleName = "";
    const char* fwColorMode = "";
    const char* fwTempoName = "";

    // Theme 16 (3D AI Snake Battle) & Theme 18 (Cyber Neon Aquarium) & WASAPI Audio status
    bool isSnake = false;
    int snakeCount = 6;
    int snakeScore = 0;
    const char* snakeColorMode = "";
    bool isAquarium = false;
    int aqFishCount = 0;
    int aqKelpCount = 0;
    int aqPredatorCount = 7;
    int aqJellyCount = 22;
    int aqEatenCount = 0;
    const char* aqTankName = "REEF 1.8x";
    const char* aqColorMode = "";
    bool aqNightMode = true;
    bool isKaleidoscope = false;
    const char* kalStyleName = "";
    int kalFolds = 8;
    const char* kalPaceName = "";
    const char* kalColorMode = "";
    bool isGarden = false;
    int gardenFlowers = 95;
    int gardenButterflies = 32;
    int gardenBees = 20;
    const char* gardenAtmoName = "";
    const char* gardenWindName = "";
    bool isChristmas = false;
    int xmasTrees = 35;
    int xmasCabins = 4;
    int xmasAnimals = 30;
    const char* xmasAtmoName = "";
    const char* xmasSnowName = "";
    bool isBreakout = false;
    int breakoutBalls = 5;
    int breakoutBricks = 0;
    int breakoutStage = 1;
    int breakoutScore = 0;
    const char* breakoutColorMode = "";
    const char* breakoutPaceName = "";
    const char* breakoutDensityName = "24x12 MIX";
    const char* breakoutBuffText = "";
    bool breakoutEndlessDrop = true;
    bool audioReactive = true;
    bool audioLive = false;

    const char* backendName = "GL";
    int renderScalePct = 75;
    const char* perfProfile = "BAL";
    const char* camAutoName = "CINE";
    const char* hdrModeName = "SDR";
};

class HudRenderer {
public:
    bool Init();
    void Shutdown();

    void Render(int width, int height, const HudInfo& info, float accentR, float accentG, float accentB);

private:
    struct Vertex {
        float x, y;
        float u, v;
        float r, g, b, a;
    };

    void AddRect(float x, float y, float w, float h, float r, float g, float b, float a);
    void AddText(float x, float y, float scale, const std::string& text, float r, float g, float b, float a);
    bool CompileShaderProgram();
    void BuildFontTexture();

    GLuint mProgram = 0;
    GLuint mVao = 0;
    GLuint mVbo = 0;
    GLuint mFontTex = 0;
    GLint mLocResolution = -1;
    GLint mLocFontTex = -1;
    std::vector<Vertex> mVertices;
};
