@echo off
setlocal EnableExtensions EnableDelayedExpansion

set "ROOT=%~dp0"
if "%ROOT:~-1%"=="\" set "ROOT=%ROOT:~0,-1%"
set "SRC_DIR=%ROOT%\src"
set "BUILD_DIR=%ROOT%\build"
set "LAST_EXE="

:: Direct CLI argument mode:
:: build.bat gl-debug | gl-release | gl-single | gl-scr | dx11-debug | dx11-release | dx11-single | dx11-scr | all | bench | smoke | run | clean
if "%~1"=="" goto :interactive_start

set "ARG=%~1"
if /I "%ARG%"=="clean" goto :do_clean_cli
call :init_env
if errorlevel 1 exit /b 1

if /I "%ARG%"=="gl-debug"     goto :cli_gl_debug
if /I "%ARG%"=="gl-release"   goto :cli_gl_release
if /I "%ARG%"=="gl-single"    goto :cli_gl_single
if /I "%ARG%"=="gl-scr"       goto :cli_gl_scr
if /I "%ARG%"=="dx11-debug"   goto :cli_dx11_debug
if /I "%ARG%"=="dx11-release" goto :cli_dx11_release
if /I "%ARG%"=="dx11-single"  goto :cli_dx11_single
if /I "%ARG%"=="dx11-scr"     goto :cli_dx11_scr
if /I "%ARG%"=="all"          goto :cli_all
if /I "%ARG%"=="bench"        goto :cli_bench
if /I "%ARG%"=="smoke"        goto :cli_bench
if /I "%ARG%"=="run"          goto :cli_run

echo Unknown argument: %~1
echo Usage: build.bat [gl-debug^|gl-release^|gl-single^|gl-scr^|dx11-debug^|dx11-release^|dx11-single^|dx11-scr^|all^|bench^|run^|clean]
exit /b 1

:cli_gl_debug
call :build_gl_debug
exit /b %errorlevel%

:cli_gl_release
call :build_gl_release
exit /b %errorlevel%

:cli_gl_single
call :build_gl_single
exit /b %errorlevel%

:cli_gl_scr
call :build_gl_scr
exit /b %errorlevel%

:cli_dx11_debug
call :build_dx11_debug
exit /b %errorlevel%

:cli_dx11_release
call :build_dx11_release
exit /b %errorlevel%

:cli_dx11_single
call :build_dx11_single
exit /b %errorlevel%

:cli_dx11_scr
call :build_dx11_scr
exit /b %errorlevel%

:cli_all
call :build_all
exit /b %errorlevel%

:cli_bench
call :run_bench
exit /b %errorlevel%

:cli_run
call :run_latest
exit /b %errorlevel%

:interactive_start
call :init_env
if errorlevel 1 (
    pause
    exit /b 1
)

:menu
cls
echo ============================================================================
echo   Aetherium 3D - Dual-Backend Native SDK Build Menu (OpenGL 4.3 + DX11)
echo ============================================================================
echo   Compiler : MSVC x64 (D:\Program Files\Microsoft Visual Studio)
echo   SDK      : Windows Kits 10 (%SDK_VER%)
echo ----------------------------------------------------------------------------
echo   --- OpenGL 4.3 Backend (GLSL 430 + Balanced 80K + Render Scale) ---
echo   [1] Build GL43 Debug EXE      -^> build\debug\Aetherium3D_GL_d.exe
echo   [2] Build GL43 Release EXE    -^> build\release\Aetherium3D_GL.exe
echo   [3] Build GL43 Single EXE     -^> build\single\Aetherium3D_GL_Standalone.exe
echo   [4] Build GL43 Screensaver    -^> build\scr\Aetherium3D_GL.scr
echo.
echo   --- DirectX 11 Backend (HLSL SM5 + FLIP_DISCARD + Zero External DLL) ---
echo   [5] Build DX11 Debug EXE      -^> build\debug\Aetherium3D_DX11_d.exe
echo   [6] Build DX11 Release EXE    -^> build\release\Aetherium3D_DX11.exe
echo   [7] Build DX11 Single EXE     -^> build\single\Aetherium3D_DX11_Standalone.exe
echo   [8] Build DX11 Screensaver    -^> build\scr\Aetherium3D_DX11.scr
echo.
echo   --- Batch / Benchmark / Tools ---
echo   [9] Build ALL 8 Targets       (GL43 + DX11: Debug/Release/Single/SCR)
echo   [B] Side-by-Side GPU Bench    (Compare GL43 vs DX11 ms/FPS across 22 themes)
echo   [R] Run Latest Built EXE
echo   [C] Clean Build Folder
echo   [0] Exit
echo ============================================================================
set "CHOICE="
set /p "CHOICE=Select an option [0-9, B, R, C]: "

if "%CHOICE%"=="1" goto :menu_gl_debug
if "%CHOICE%"=="2" goto :menu_gl_release
if "%CHOICE%"=="3" goto :menu_gl_single
if "%CHOICE%"=="4" goto :menu_gl_scr
if "%CHOICE%"=="5" goto :menu_dx11_debug
if "%CHOICE%"=="6" goto :menu_dx11_release
if "%CHOICE%"=="7" goto :menu_dx11_single
if "%CHOICE%"=="8" goto :menu_dx11_scr
if "%CHOICE%"=="9" goto :menu_all
if /I "%CHOICE%"=="B" goto :menu_bench
if /I "%CHOICE%"=="R" goto :menu_run
if /I "%CHOICE%"=="C" goto :menu_clean
if "%CHOICE%"=="0" exit /b 0
goto :menu

:menu_gl_debug
call :build_gl_debug & pause & goto :menu
:menu_gl_release
call :build_gl_release & pause & goto :menu
:menu_gl_single
call :build_gl_single & pause & goto :menu
:menu_gl_scr
call :build_gl_scr & pause & goto :menu
:menu_dx11_debug
call :build_dx11_debug & pause & goto :menu
:menu_dx11_release
call :build_dx11_release & pause & goto :menu
:menu_dx11_single
call :build_dx11_single & pause & goto :menu
:menu_dx11_scr
call :build_dx11_scr & pause & goto :menu
:menu_all
call :build_all & pause & goto :menu
:menu_bench
call :run_bench & pause & goto :menu
:menu_run
call :run_latest & pause & goto :menu
:menu_clean
call :do_clean & pause & goto :menu

:do_clean_cli
call :do_clean
exit /b 0

:do_clean
echo.
echo [Clean] Removing "%BUILD_DIR%" ...
if exist "%BUILD_DIR%" rmdir /s /q "%BUILD_DIR%"
set "LAST_EXE="
set "DX11_SHADERS_BUILT="
echo [Clean] Done.
exit /b 0

:init_env
if defined VC_ENV_READY exit /b 0

set "VCVARS="
if exist "D:\Program Files\Microsoft Visual Studio\18\Community\VC\Auxiliary\Build\vcvars64.bat" (
    set "VCVARS=D:\Program Files\Microsoft Visual Studio\18\Community\VC\Auxiliary\Build\vcvars64.bat"
)
if not defined VCVARS (
    for %%V in (2022 2019 18) do (
        for %%E in (Community Professional Enterprise BuildTools) do (
            if exist "D:\Program Files\Microsoft Visual Studio\%%V\%%E\VC\Auxiliary\Build\vcvars64.bat" (
                set "VCVARS=D:\Program Files\Microsoft Visual Studio\%%V\%%E\VC\Auxiliary\Build\vcvars64.bat"
            )
            if not defined VCVARS if exist "C:\Program Files\Microsoft Visual Studio\%%V\%%E\VC\Auxiliary\Build\vcvars64.bat" (
                set "VCVARS=C:\Program Files\Microsoft Visual Studio\%%V\%%E\VC\Auxiliary\Build\vcvars64.bat"
            )
        )
    )
)

if not defined VCVARS (
    echo [ERROR] Could not find vcvars64.bat on D:\ or C:\.
    exit /b 1
)

set "SDK_VER="
if exist "D:\Windows Kits\10\Include\10.0.26100.0\um\d3d11.h" (
    set "SDK_VER=10.0.26100.0"
)

echo [Env] Initializing MSVC x64 from "!VCVARS!" ...
if defined SDK_VER (
    call "!VCVARS!" %SDK_VER% >nul
) else (
    call "!VCVARS!" >nul
)
if errorlevel 1 (
    echo [ERROR] Failed to initialize vcvars64 environment.
    exit /b 1
)
if not defined SDK_VER set "SDK_VER=%WindowsSDKVersion%"
set "VC_ENV_READY=1"
exit /b 0

:compile_gl
:: Args: %1=label %2=outPath %3=objDir %4=cflags %5=ldflags
set "T_LABEL=%~1"
set "T_OUT=%~2"
set "T_OBJ=%~3"
set "T_CFLAGS=%~4"
set "T_LDFLAGS=%~5"

echo.
echo ============================================================================
echo [Build GL43] !T_LABEL!
echo              Output: !T_OUT!
echo ============================================================================

for %%D in ("!T_OUT!") do set "T_OUTDIR=%%~dpD"
if not exist "!T_OUTDIR!" mkdir "!T_OUTDIR!"
if not exist "!T_OBJ!" mkdir "!T_OBJ!"

cl /nologo /utf-8 /std:c++17 /EHsc /W4 /WX- /DUNICODE /D_UNICODE ^
    /I"%SRC_DIR%" /Fo"!T_OBJ!/" /Fd"!T_OBJ!/vc.pdb" ^
    !T_CFLAGS! ^
    "%SRC_DIR%\main.cpp" "%SRC_DIR%\popup_menu.cpp" "%SRC_DIR%\gl_loader.cpp" "%SRC_DIR%\engine_common.cpp" "%SRC_DIR%\engine.cpp" "%SRC_DIR%\hud.cpp" "%SRC_DIR%\tetris_scene.cpp" "%SRC_DIR%\snake_scene.cpp" "%SRC_DIR%\audio_reactive.cpp" "%SRC_DIR%\aquarium_scene.cpp" "%SRC_DIR%\garden_scene.cpp" "%SRC_DIR%\christmas_scene.cpp" "%SRC_DIR%\breakout_scene.cpp" ^
    /Fe"!T_OUT!" ^
    /link !T_LDFLAGS! user32.lib gdi32.lib opengl32.lib dwmapi.lib shell32.lib ole32.lib

if errorlevel 1 goto :compile_fail
set "LAST_EXE=!T_OUT!"
echo [SUCCESS] Built "!T_OUT!"
exit /b 0

:fxc_compile
:: Args: %1=profile %2=entry %3=varName %4=srcFile %5=outHeader
"%FXC_EXE%" /nologo /O3 /T %~1 /E %~2 /Vn %~3 /I"%SRC_DIR%\hlsl" /Fh "%BUILD_DIR%\dx11_gen\%~5" "%SRC_DIR%\hlsl\%~4"
if errorlevel 1 exit /b 1
exit /b 0

:compile_dx11_shaders
if defined DX11_SHADERS_BUILT exit /b 0

set "FXC_EXE=fxc.exe"
where fxc.exe >nul 2>&1
if errorlevel 1 (
    if exist "D:\Windows Kits\10\bin\10.0.26100.0\x64\fxc.exe" (
        set "FXC_EXE=D:\Windows Kits\10\bin\10.0.26100.0\x64\fxc.exe"
    ) else (
        echo [ERROR] Could not locate Windows SDK fxc.exe.
        exit /b 1
    )
)

set "DX11_GEN=%BUILD_DIR%\dx11_gen"
if not exist "%DX11_GEN%" mkdir "%DX11_GEN%"
echo.
echo [FXC] Precompiling 22 HLSL SM 5.0 shaders into "%DX11_GEN%" ...

call :fxc_compile vs_5_0 main         g_vsFullscreen   fullscreen_vs.hlsl  vs_fullscreen.h   || exit /b 1
call :fxc_compile ps_5_0 main         g_psEnv          env_ps.hlsl         ps_env.h          || exit /b 1
call :fxc_compile ps_5_0 main         g_psKaleidoscope kaleidoscope_ps.hlsl ps_kaleidoscope.h || exit /b 1
call :fxc_compile ps_5_0 main         g_psGardenBg     garden_bg_ps.hlsl   ps_garden_bg.h    || exit /b 1
call :fxc_compile ps_5_0 main         g_psChristmasBg  christmas_bg_ps.hlsl ps_christmas_bg.h || exit /b 1
call :fxc_compile cs_5_0 main         g_csParticle   particle_cs.hlsl   cs_particle.h   || exit /b 1
call :fxc_compile vs_5_0 VSMain       g_vsParticle   particle.hlsl      vs_particle.h   || exit /b 1
call :fxc_compile ps_5_0 PSMain       g_psParticle   particle.hlsl      ps_particle.h   || exit /b 1
call :fxc_compile vs_5_0 VSMain       g_vsCube       cube.hlsl          vs_cube.h       || exit /b 1
call :fxc_compile ps_5_0 PSMain       g_psCube       cube.hlsl          ps_cube.h       || exit /b 1
call :fxc_compile vs_5_0 VSMain       g_vsAquarium   aquarium.hlsl      vs_aquarium.h   || exit /b 1
call :fxc_compile ps_5_0 PSMain       g_psAquarium   aquarium.hlsl      ps_aquarium.h   || exit /b 1
call :fxc_compile vs_5_0 VSMain       g_vsGarden     garden.hlsl        vs_garden.h     || exit /b 1
call :fxc_compile ps_5_0 PSMain       g_psGarden     garden.hlsl        ps_garden.h     || exit /b 1
call :fxc_compile vs_5_0 VSMain       g_vsChristmas  christmas.hlsl     vs_christmas.h  || exit /b 1
call :fxc_compile ps_5_0 PSMain       g_psChristmas  christmas.hlsl     ps_christmas.h  || exit /b 1
call :fxc_compile ps_5_0 PSTrailDecay g_psTrailDecay post.hlsl          ps_trail_decay.h || exit /b 1
call :fxc_compile ps_5_0 PSBrightExtract g_psBright  post.hlsl          ps_bright.h     || exit /b 1
call :fxc_compile ps_5_0 PSBlur       g_psBlur       post.hlsl          ps_blur.h       || exit /b 1
call :fxc_compile ps_5_0 PSComposite  g_psComposite  post.hlsl          ps_composite.h  || exit /b 1
call :fxc_compile vs_5_0 VSMain       g_vsHud        hud.hlsl           vs_hud.h        || exit /b 1
call :fxc_compile ps_5_0 PSMain       g_psHud        hud.hlsl           ps_hud.h        || exit /b 1

set "DX11_SHADERS_BUILT=1"
echo [FXC] All 22 DX11 shader headers ready.
exit /b 0

:compile_dx11
:: Args: %1=label %2=outPath %3=objDir %4=cflags %5=ldflags
set "T_LABEL=%~1"
set "T_OUT=%~2"
set "T_OBJ=%~3"
set "T_CFLAGS=%~4"
set "T_LDFLAGS=%~5"

call :compile_dx11_shaders
if errorlevel 1 goto :compile_fail

echo.
echo ============================================================================
echo [Build DX11] !T_LABEL!
echo              Output: !T_OUT!
echo ============================================================================

for %%D in ("!T_OUT!") do set "T_OUTDIR=%%~dpD"
if not exist "!T_OUTDIR!" mkdir "!T_OUTDIR!"
if not exist "!T_OBJ!" mkdir "!T_OBJ!"

cl /nologo /utf-8 /std:c++17 /EHsc /W4 /WX- /DUNICODE /D_UNICODE /DAETHERIUM_DX11 ^
    /I"%SRC_DIR%" /I"%BUILD_DIR%" /Fo"!T_OBJ!/" /Fd"!T_OBJ!/vc.pdb" ^
    !T_CFLAGS! ^
    "%SRC_DIR%\main.cpp" "%SRC_DIR%\popup_menu.cpp" "%SRC_DIR%\engine_common.cpp" "%SRC_DIR%\dx11_engine.cpp" "%SRC_DIR%\dx11_hud.cpp" "%SRC_DIR%\tetris_scene.cpp" "%SRC_DIR%\snake_scene.cpp" "%SRC_DIR%\audio_reactive.cpp" "%SRC_DIR%\aquarium_scene.cpp" "%SRC_DIR%\garden_scene.cpp" "%SRC_DIR%\christmas_scene.cpp" "%SRC_DIR%\breakout_scene.cpp" ^
    /Fe"!T_OUT!" ^
    /link !T_LDFLAGS! user32.lib gdi32.lib d3d11.lib dxgi.lib dwmapi.lib shell32.lib ole32.lib

if errorlevel 1 goto :compile_fail
set "LAST_EXE=!T_OUT!"
echo [SUCCESS] Built "!T_OUT!"
exit /b 0

:compile_fail
echo [FAILED] !T_LABEL!
exit /b 1

:build_gl_debug
call :compile_gl "GL43 Debug EXE (Console + Symbols)" "%BUILD_DIR%\debug\Aetherium3D_GL_d.exe" "%BUILD_DIR%\obj\gl_debug" "/MDd /Zi /Od /DDEBUG /D_DEBUG /D_CONSOLE" "/SUBSYSTEM:CONSOLE /DEBUG"
exit /b %errorlevel%

:build_gl_release
call :compile_gl "GL43 Release EXE (O2 + LTCG)" "%BUILD_DIR%\release\Aetherium3D_GL.exe" "%BUILD_DIR%\obj\gl_release" "/MD /O2 /GL /DNDEBUG" "/SUBSYSTEM:WINDOWS /LTCG /OPT:REF /OPT:ICF"
exit /b %errorlevel%

:build_gl_single
call :compile_gl "GL43 Single Standalone EXE (/MT Static CRT)" "%BUILD_DIR%\single\Aetherium3D_GL_Standalone.exe" "%BUILD_DIR%\obj\gl_single" "/MT /O2 /GL /DNDEBUG" "/SUBSYSTEM:WINDOWS /LTCG /OPT:REF /OPT:ICF"
exit /b %errorlevel%

:build_gl_scr
call :compile_gl "GL43 Windows Screensaver (.scr /MT)" "%BUILD_DIR%\scr\Aetherium3D_GL.scr" "%BUILD_DIR%\obj\gl_scr" "/MT /O2 /GL /DNDEBUG" "/SUBSYSTEM:WINDOWS /LTCG /OPT:REF /OPT:ICF"
exit /b %errorlevel%

:build_dx11_debug
call :compile_dx11 "DX11 Debug EXE (Console + Symbols)" "%BUILD_DIR%\debug\Aetherium3D_DX11_d.exe" "%BUILD_DIR%\obj\dx11_debug" "/MDd /Zi /Od /DDEBUG /D_DEBUG /D_CONSOLE" "/SUBSYSTEM:CONSOLE /DEBUG"
exit /b %errorlevel%

:build_dx11_release
call :compile_dx11 "DX11 Release EXE (O2 + LTCG)" "%BUILD_DIR%\release\Aetherium3D_DX11.exe" "%BUILD_DIR%\obj\dx11_release" "/MD /O2 /GL /DNDEBUG" "/SUBSYSTEM:WINDOWS /LTCG /OPT:REF /OPT:ICF"
exit /b %errorlevel%

:build_dx11_single
call :compile_dx11 "DX11 Single Standalone EXE (/MT Static CRT)" "%BUILD_DIR%\single\Aetherium3D_DX11_Standalone.exe" "%BUILD_DIR%\obj\dx11_single" "/MT /O2 /GL /DNDEBUG" "/SUBSYSTEM:WINDOWS /LTCG /OPT:REF /OPT:ICF"
exit /b %errorlevel%

:build_dx11_scr
call :compile_dx11 "DX11 Windows Screensaver (.scr /MT)" "%BUILD_DIR%\scr\Aetherium3D_DX11.scr" "%BUILD_DIR%\obj\dx11_scr" "/MT /O2 /GL /DNDEBUG" "/SUBSYSTEM:WINDOWS /LTCG /OPT:REF /OPT:ICF"
exit /b %errorlevel%

:build_all
call :build_gl_debug
if errorlevel 1 exit /b 1
call :build_gl_release
if errorlevel 1 exit /b 1
call :build_gl_single
if errorlevel 1 exit /b 1
call :build_gl_scr
if errorlevel 1 exit /b 1
call :build_dx11_debug
if errorlevel 1 exit /b 1
call :build_dx11_release
if errorlevel 1 exit /b 1
call :build_dx11_single
if errorlevel 1 exit /b 1
call :build_dx11_scr
if errorlevel 1 exit /b 1
echo.
echo [ALL 8 TARGETS BUILT SUCCESSFULLY]
dir /b "%BUILD_DIR%\debug" "%BUILD_DIR%\release" "%BUILD_DIR%\single" "%BUILD_DIR%\scr"
exit /b 0

:run_bench
if not exist "%BUILD_DIR%\debug\Aetherium3D_GL_d.exe" (
    call :build_gl_debug
    if errorlevel 1 exit /b 1
)
if not exist "%BUILD_DIR%\debug\Aetherium3D_DX11_d.exe" (
    call :build_dx11_debug
    if errorlevel 1 exit /b 1
)
echo.
echo ============================================================================
echo [Benchmark 1/2] OpenGL 4.3 GPU Smoke Test + Frame Timings (22 Themes)
echo ============================================================================
"%BUILD_DIR%\debug\Aetherium3D_GL_d.exe" --smoke-test
if errorlevel 1 exit /b 1
echo.
echo ============================================================================
echo [Benchmark 2/2] DirectX 11 GPU Smoke Test + Frame Timings (22 Themes)
echo ============================================================================
"%BUILD_DIR%\debug\Aetherium3D_DX11_d.exe" --smoke-test
exit /b %errorlevel%

:run_latest
if defined LAST_EXE if exist "%LAST_EXE%" (
    if /I "%LAST_EXE:~-4%"==".scr" (
        echo [Launch] "%LAST_EXE%" /s
        start "" "%LAST_EXE%" /s
    ) else (
        echo [Launch] "%LAST_EXE%"
        start "" "%LAST_EXE%"
    )
    exit /b 0
)
if exist "%BUILD_DIR%\single\Aetherium3D_DX11_Standalone.exe" (
    start "" "%BUILD_DIR%\single\Aetherium3D_DX11_Standalone.exe"
    exit /b 0
)
if exist "%BUILD_DIR%\single\Aetherium3D_GL_Standalone.exe" (
    start "" "%BUILD_DIR%\single\Aetherium3D_GL_Standalone.exe"
    exit /b 0
)
echo [Info] No compiled binary found yet. Please build a target first.
exit /b 1
