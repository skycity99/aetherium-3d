#include "gl_loader.h"
#include <cstdio>

typedef BOOL (WINAPI* PFNWGLCHOOSEPIXELFORMATARBPROC)(
    HDC hdc, const int* piAttribIList, const FLOAT* pfAttribFList,
    UINT nMaxFormats, int* piFormats, UINT* nNumFormats);
typedef HGLRC (WINAPI* PFNWGLCREATECONTEXTATTRIBSARBPROC)(
    HDC hDC, HGLRC hShareContext, const int* attribList);
typedef BOOL (WINAPI* PFNWGLSWAPINTERVALEXTPROC)(int interval);

static PFNWGLCHOOSEPIXELFORMATARBPROC wglChoosePixelFormatARB = nullptr;
static PFNWGLCREATECONTEXTATTRIBSARBPROC wglCreateContextAttribsARB = nullptr;
static PFNWGLSWAPINTERVALEXTPROC wglSwapIntervalEXT = nullptr;

PFNGLCREATESHADERPROC glCreateShader = nullptr;
PFNGLSHADERSOURCEPROC glShaderSource = nullptr;
PFNGLCOMPILESHADERPROC glCompileShader = nullptr;
PFNGLGETSHADERIVPROC glGetShaderiv = nullptr;
PFNGLGETSHADERINFOLOGPROC glGetShaderInfoLog = nullptr;
PFNGLDELETESHADERPROC glDeleteShader = nullptr;

PFNGLCREATEPROGRAMPROC glCreateProgram = nullptr;
PFNGLATTACHSHADERPROC glAttachShader = nullptr;
PFNGLLINKPROGRAMPROC glLinkProgram = nullptr;
PFNGLGETPROGRAMIVPROC glGetProgramiv = nullptr;
PFNGLGETPROGRAMINFOLOGPROC glGetProgramInfoLog = nullptr;
PFNGLDELETEPROGRAMPROC glDeleteProgram = nullptr;
PFNGLUSEPROGRAMPROC glUseProgram = nullptr;

PFNGLGETUNIFORMLOCATIONPROC glGetUniformLocation = nullptr;
PFNGLUNIFORM1IPROC glUniform1i = nullptr;
PFNGLUNIFORM1UIPROC glUniform1ui = nullptr;
PFNGLUNIFORM1FPROC glUniform1f = nullptr;
PFNGLUNIFORM2FPROC glUniform2f = nullptr;
PFNGLUNIFORM3FPROC glUniform3f = nullptr;
PFNGLUNIFORM4FPROC glUniform4f = nullptr;
PFNGLUNIFORM3FVPROC glUniform3fv = nullptr;
PFNGLUNIFORMMATRIX4FVPROC glUniformMatrix4fv = nullptr;

PFNGLDISPATCHCOMPUTEPROC glDispatchCompute = nullptr;
PFNGLMEMORYBARRIERPROC glMemoryBarrier = nullptr;

PFNGLGENBUFFERSPROC glGenBuffers = nullptr;
PFNGLDELETEBUFFERSPROC glDeleteBuffers = nullptr;
PFNGLBINDBUFFERPROC glBindBuffer = nullptr;
PFNGLBUFFERDATAPROC glBufferData = nullptr;
PFNGLBUFFERSUBDATAPROC glBufferSubData = nullptr;
PFNGLBINDBUFFERBASEPROC glBindBufferBase = nullptr;

PFNGLGENVERTEXARRAYSPROC glGenVertexArrays = nullptr;
PFNGLDELETEVERTEXARRAYSPROC glDeleteVertexArrays = nullptr;
PFNGLBINDVERTEXARRAYPROC glBindVertexArray = nullptr;
PFNGLVERTEXATTRIBPOINTERPROC glVertexAttribPointer = nullptr;
PFNGLENABLEVERTEXATTRIBARRAYPROC glEnableVertexAttribArray = nullptr;

PFNGLACTIVETEXTUREPROC glActiveTexture = nullptr;

PFNGLGENFRAMEBUFFERSPROC glGenFramebuffers = nullptr;
PFNGLDELETEFRAMEBUFFERSPROC glDeleteFramebuffers = nullptr;
PFNGLBINDFRAMEBUFFERPROC glBindFramebuffer = nullptr;
PFNGLFRAMEBUFFERTEXTURE2DPROC glFramebufferTexture2D = nullptr;
PFNGLCHECKFRAMEBUFFERSTATUSPROC glCheckFramebufferStatus = nullptr;

PFNGLDEBUGMESSAGECALLBACKPROC glDebugMessageCallback = nullptr;
PFNGLDEBUGMESSAGECONTROLPROC glDebugMessageControl = nullptr;

namespace {

void* LoadGLProc(HMODULE openglMod, const char* name) {
    void* p = reinterpret_cast<void*>(wglGetProcAddress(name));
    if (p == nullptr || p == reinterpret_cast<void*>(0x1) ||
        p == reinterpret_cast<void*>(0x2) || p == reinterpret_cast<void*>(0x3) ||
        p == reinterpret_cast<void*>(-1)) {
        p = reinterpret_cast<void*>(GetProcAddress(openglMod, name));
    }
    return p;
}

template <typename T>
bool LoadRequired(HMODULE mod, const char* name, T& fn, std::string& missing) {
    fn = reinterpret_cast<T>(LoadGLProc(mod, name));
    if (!fn) {
        if (!missing.empty()) missing += ", ";
        missing += name;
        return false;
    }
    return true;
}

void APIENTRY GLDebugCallback(
    GLenum source, GLenum type, GLuint id, GLenum severity,
    GLsizei /*length*/, const GLchar* message, const void* /*userParam*/) {
    if (severity == GL_DEBUG_SEVERITY_NOTIFICATION) return;
    (void)source;
    std::fprintf(stderr, "[GL Debug][type=0x%X id=%u sev=0x%X] %s\n", type, id, severity, message);
}

bool LoadAllGLFunctions(std::string& outError) {
    HMODULE mod = GetModuleHandleW(L"opengl32.dll");
    if (!mod) mod = LoadLibraryW(L"opengl32.dll");

    std::string missing;
    LoadRequired(mod, "glCreateShader", glCreateShader, missing);
    LoadRequired(mod, "glShaderSource", glShaderSource, missing);
    LoadRequired(mod, "glCompileShader", glCompileShader, missing);
    LoadRequired(mod, "glGetShaderiv", glGetShaderiv, missing);
    LoadRequired(mod, "glGetShaderInfoLog", glGetShaderInfoLog, missing);
    LoadRequired(mod, "glDeleteShader", glDeleteShader, missing);

    LoadRequired(mod, "glCreateProgram", glCreateProgram, missing);
    LoadRequired(mod, "glAttachShader", glAttachShader, missing);
    LoadRequired(mod, "glLinkProgram", glLinkProgram, missing);
    LoadRequired(mod, "glGetProgramiv", glGetProgramiv, missing);
    LoadRequired(mod, "glGetProgramInfoLog", glGetProgramInfoLog, missing);
    LoadRequired(mod, "glDeleteProgram", glDeleteProgram, missing);
    LoadRequired(mod, "glUseProgram", glUseProgram, missing);

    LoadRequired(mod, "glGetUniformLocation", glGetUniformLocation, missing);
    LoadRequired(mod, "glUniform1i", glUniform1i, missing);
    LoadRequired(mod, "glUniform1ui", glUniform1ui, missing);
    LoadRequired(mod, "glUniform1f", glUniform1f, missing);
    LoadRequired(mod, "glUniform2f", glUniform2f, missing);
    LoadRequired(mod, "glUniform3f", glUniform3f, missing);
    LoadRequired(mod, "glUniform4f", glUniform4f, missing);
    LoadRequired(mod, "glUniform3fv", glUniform3fv, missing);
    LoadRequired(mod, "glUniformMatrix4fv", glUniformMatrix4fv, missing);

    LoadRequired(mod, "glDispatchCompute", glDispatchCompute, missing);
    LoadRequired(mod, "glMemoryBarrier", glMemoryBarrier, missing);

    LoadRequired(mod, "glGenBuffers", glGenBuffers, missing);
    LoadRequired(mod, "glDeleteBuffers", glDeleteBuffers, missing);
    LoadRequired(mod, "glBindBuffer", glBindBuffer, missing);
    LoadRequired(mod, "glBufferData", glBufferData, missing);
    LoadRequired(mod, "glBufferSubData", glBufferSubData, missing);
    LoadRequired(mod, "glBindBufferBase", glBindBufferBase, missing);

    LoadRequired(mod, "glGenVertexArrays", glGenVertexArrays, missing);
    LoadRequired(mod, "glDeleteVertexArrays", glDeleteVertexArrays, missing);
    LoadRequired(mod, "glBindVertexArray", glBindVertexArray, missing);
    LoadRequired(mod, "glVertexAttribPointer", glVertexAttribPointer, missing);
    LoadRequired(mod, "glEnableVertexAttribArray", glEnableVertexAttribArray, missing);

    LoadRequired(mod, "glActiveTexture", glActiveTexture, missing);

    LoadRequired(mod, "glGenFramebuffers", glGenFramebuffers, missing);
    LoadRequired(mod, "glDeleteFramebuffers", glDeleteFramebuffers, missing);
    LoadRequired(mod, "glBindFramebuffer", glBindFramebuffer, missing);
    LoadRequired(mod, "glFramebufferTexture2D", glFramebufferTexture2D, missing);
    LoadRequired(mod, "glCheckFramebufferStatus", glCheckFramebufferStatus, missing);

    // Optional debug procs
    glDebugMessageCallback = reinterpret_cast<PFNGLDEBUGMESSAGECALLBACKPROC>(LoadGLProc(mod, "glDebugMessageCallback"));
    glDebugMessageControl = reinterpret_cast<PFNGLDEBUGMESSAGECONTROLPROC>(LoadGLProc(mod, "glDebugMessageControl"));

    if (!missing.empty()) {
        outError = "Missing required OpenGL 4.3 functions: " + missing;
        return false;
    }
    return true;
}

bool BootstrapWGL(HINSTANCE hInst, std::string& outError) {
    const wchar_t* dummyClass = L"AetheriumDummyGLClass";
    WNDCLASSEXW wc{};
    wc.cbSize = sizeof(wc);
    wc.style = CS_OWNDC;
    wc.lpfnWndProc = DefWindowProcW;
    wc.hInstance = hInst;
    wc.lpszClassName = dummyClass;
    RegisterClassExW(&wc);

    HWND dummyWnd = CreateWindowExW(
        0, dummyClass, L"", WS_OVERLAPPEDWINDOW,
        0, 0, 1, 1, nullptr, nullptr, hInst, nullptr);
    if (!dummyWnd) {
        outError = "Failed to create dummy window for WGL bootstrap.";
        UnregisterClassW(dummyClass, hInst);
        return false;
    }

    HDC dummyDC = GetDC(dummyWnd);
    PIXELFORMATDESCRIPTOR pfd{};
    pfd.nSize = sizeof(pfd);
    pfd.nVersion = 1;
    pfd.dwFlags = PFD_DRAW_TO_WINDOW | PFD_SUPPORT_OPENGL | PFD_DOUBLEBUFFER;
    pfd.iPixelType = PFD_TYPE_RGBA;
    pfd.cColorBits = 32;
    pfd.cAlphaBits = 8;
    pfd.cDepthBits = 24;
    pfd.cStencilBits = 8;
    pfd.iLayerType = PFD_MAIN_PLANE;

    int pf = ChoosePixelFormat(dummyDC, &pfd);
    if (!pf || !SetPixelFormat(dummyDC, pf, &pfd)) {
        outError = "Dummy SetPixelFormat failed.";
        ReleaseDC(dummyWnd, dummyDC);
        DestroyWindow(dummyWnd);
        UnregisterClassW(dummyClass, hInst);
        return false;
    }

    HGLRC dummyRC = wglCreateContext(dummyDC);
    if (!dummyRC || !wglMakeCurrent(dummyDC, dummyRC)) {
        outError = "Dummy wglCreateContext/wglMakeCurrent failed.";
        if (dummyRC) wglDeleteContext(dummyRC);
        ReleaseDC(dummyWnd, dummyDC);
        DestroyWindow(dummyWnd);
        UnregisterClassW(dummyClass, hInst);
        return false;
    }

    wglChoosePixelFormatARB = reinterpret_cast<PFNWGLCHOOSEPIXELFORMATARBPROC>(
        wglGetProcAddress("wglChoosePixelFormatARB"));
    wglCreateContextAttribsARB = reinterpret_cast<PFNWGLCREATECONTEXTATTRIBSARBPROC>(
        wglGetProcAddress("wglCreateContextAttribsARB"));
    wglSwapIntervalEXT = reinterpret_cast<PFNWGLSWAPINTERVALEXTPROC>(
        wglGetProcAddress("wglSwapIntervalEXT"));

    wglMakeCurrent(nullptr, nullptr);
    wglDeleteContext(dummyRC);
    ReleaseDC(dummyWnd, dummyDC);
    DestroyWindow(dummyWnd);
    UnregisterClassW(dummyClass, hInst);

    if (!wglCreateContextAttribsARB) {
        outError = "wglCreateContextAttribsARB not supported on this GPU driver.";
        return false;
    }
    return true;
}

} // namespace

namespace gl_loader {

bool CreateModernGLContext(HWND hwnd, HDC& outDC, HGLRC& outRC, bool debugContext, std::string& outError) {
    outDC = nullptr;
    outRC = nullptr;

    HINSTANCE hInst = GetModuleHandleW(nullptr);
    if (!BootstrapWGL(hInst, outError)) {
        return false;
    }

    outDC = GetDC(hwnd);
    if (!outDC) {
        outError = "GetDC failed for target window.";
        return false;
    }

    int pixelFormat = 0;
    UINT numFormats = 0;
    if (wglChoosePixelFormatARB) {
        const int pixelAttribs[] = {
            WGL_DRAW_TO_WINDOW_ARB, GL_TRUE,
            WGL_SUPPORT_OPENGL_ARB, GL_TRUE,
            WGL_DOUBLE_BUFFER_ARB, GL_TRUE,
            WGL_ACCELERATION_ARB, WGL_FULL_ACCELERATION_ARB,
            WGL_PIXEL_TYPE_ARB, WGL_TYPE_RGBA_ARB,
            WGL_COLOR_BITS_ARB, 32,
            WGL_ALPHA_BITS_ARB, 8,
            WGL_DEPTH_BITS_ARB, 24,
            WGL_STENCIL_BITS_ARB, 8,
            0
        };
        wglChoosePixelFormatARB(outDC, pixelAttribs, nullptr, 1, &pixelFormat, &numFormats);
    }

    PIXELFORMATDESCRIPTOR pfd{};
    pfd.nSize = sizeof(pfd);
    pfd.nVersion = 1;
    pfd.dwFlags = PFD_DRAW_TO_WINDOW | PFD_SUPPORT_OPENGL | PFD_DOUBLEBUFFER;
    pfd.iPixelType = PFD_TYPE_RGBA;
    pfd.cColorBits = 32;
    pfd.cAlphaBits = 8;
    pfd.cDepthBits = 24;
    pfd.cStencilBits = 8;
    pfd.iLayerType = PFD_MAIN_PLANE;

    if (numFormats == 0 || pixelFormat == 0) {
        pixelFormat = ChoosePixelFormat(outDC, &pfd);
    }
    if (!pixelFormat || !SetPixelFormat(outDC, pixelFormat, &pfd)) {
        outError = "SetPixelFormat failed on target window.";
        ReleaseDC(hwnd, outDC);
        outDC = nullptr;
        return false;
    }

    int flags = debugContext ? WGL_CONTEXT_DEBUG_BIT_ARB : 0;
    const int ctxAttribs[] = {
        WGL_CONTEXT_MAJOR_VERSION_ARB, 4,
        WGL_CONTEXT_MINOR_VERSION_ARB, 3,
        WGL_CONTEXT_PROFILE_MASK_ARB, WGL_CONTEXT_CORE_PROFILE_BIT_ARB,
        WGL_CONTEXT_FLAGS_ARB, flags,
        0
    };

    outRC = wglCreateContextAttribsARB(outDC, nullptr, ctxAttribs);
    if (!outRC) {
        outError = "Failed to create OpenGL 4.3 Core Profile context.";
        ReleaseDC(hwnd, outDC);
        outDC = nullptr;
        return false;
    }

    if (!wglMakeCurrent(outDC, outRC)) {
        outError = "wglMakeCurrent failed on OpenGL 4.3 context.";
        wglDeleteContext(outRC);
        ReleaseDC(hwnd, outDC);
        outRC = nullptr;
        outDC = nullptr;
        return false;
    }

    if (!LoadAllGLFunctions(outError)) {
        DestroyModernGLContext(hwnd, outDC, outRC);
        outDC = nullptr;
        outRC = nullptr;
        return false;
    }

    GLint major = 0, minor = 0;
    glGetIntegerv(GL_MAJOR_VERSION, &major);
    glGetIntegerv(GL_MINOR_VERSION, &minor);
    if (major < 4 || (major == 4 && minor < 3)) {
        char buf[128];
        std::snprintf(buf, sizeof(buf), "OpenGL 4.3+ required, got %d.%d.", major, minor);
        outError = buf;
        DestroyModernGLContext(hwnd, outDC, outRC);
        outDC = nullptr;
        outRC = nullptr;
        return false;
    }

    if (debugContext && glDebugMessageCallback) {
        glEnable(GL_DEBUG_OUTPUT);
        glEnable(GL_DEBUG_OUTPUT_SYNCHRONOUS);
        glDebugMessageCallback(GLDebugCallback, nullptr);
        if (glDebugMessageControl) {
            glDebugMessageControl(GL_DONT_CARE, GL_DONT_CARE, GL_DEBUG_SEVERITY_NOTIFICATION, 0, nullptr, GL_FALSE);
        }
    }

    return true;
}

void DestroyModernGLContext(HWND hwnd, HDC dc, HGLRC rc) {
    wglMakeCurrent(nullptr, nullptr);
    if (rc) wglDeleteContext(rc);
    if (dc && hwnd) ReleaseDC(hwnd, dc);
}

void SetVSync(bool enabled) {
    if (wglSwapIntervalEXT) {
        wglSwapIntervalEXT(enabled ? 1 : 0);
    }
}

} // namespace gl_loader
