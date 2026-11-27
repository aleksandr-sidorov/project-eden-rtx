#define _CRT_SECURE_NO_WARNINGS
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <cmath>
#include <mutex>
#include <unordered_map>
#include <unordered_set>
#include <vector>
#include <string>
#include <algorithm>

// Minimal Direct3D 8 ABI definitions (no external DX8 SDK required; DWORD/UINT come from windows.h)

struct D3DMATRIX {
    float m[4][4];
};

struct D3DVIEWPORT8 {
    DWORD X;
    DWORD Y;
    DWORD Width;
    DWORD Height;
    float MinZ;
    float MaxZ;
};

struct D3DPRESENT_PARAMETERS8 {
    UINT BackBufferWidth;
    UINT BackBufferHeight;
    DWORD BackBufferFormat;
    UINT BackBufferCount;
    DWORD MultiSampleType;
    DWORD SwapEffect;
    HWND hDeviceWindow;
    BOOL Windowed;
    BOOL EnableAutoDepthStencil;
    DWORD AutoDepthStencilFormat;
    DWORD Flags;
    UINT FullScreen_RefreshRateInHz;
    UINT FullScreen_PresentationInterval;
};

static constexpr DWORD D3DFVF_XYZ           = 0x002;
static constexpr DWORD D3DFVF_XYZRHW        = 0x004;
static constexpr DWORD D3DFVF_NORMAL        = 0x010;
static constexpr DWORD D3DFVF_PSIZE         = 0x020;
static constexpr DWORD D3DFVF_DIFFUSE       = 0x040;
static constexpr DWORD D3DFVF_SPECULAR      = 0x080;
static constexpr DWORD D3DFVF_TEXCOUNT_MASK = 0xF00;
static constexpr DWORD D3DFVF_TEXCOUNT_SHIFT= 8;

static constexpr DWORD D3DTS_VIEW           = 2;
static constexpr DWORD D3DTS_PROJECTION     = 3;
static constexpr DWORD D3DTS_WORLD          = 256;

static constexpr DWORD D3DRS_ZENABLE          = 7;
static constexpr DWORD D3DRS_ZWRITEENABLE     = 14;
static constexpr DWORD D3DRS_ALPHATESTENABLE  = 15;
static constexpr DWORD D3DRS_SRCBLEND         = 19;
static constexpr DWORD D3DRS_DESTBLEND        = 20;
static constexpr DWORD D3DRS_CULLMODE         = 22;
static constexpr DWORD D3DRS_ZFUNC            = 23;
static constexpr DWORD D3DRS_ALPHABLENDENABLE = 27;
static constexpr DWORD D3DRS_FOGENABLE        = 28;
static constexpr DWORD D3DRS_STENCILENABLE    = 52;
static constexpr DWORD D3DRS_LIGHTING         = 137;
static constexpr DWORD D3DRS_COLORWRITEENABLE = 168;

static constexpr DWORD D3DUSAGE_WRITEONLY     = 0x00000008;
static constexpr DWORD D3DFMT_A8R8G8B8        = 21;
static constexpr DWORD D3DFMT_X8R8G8B8        = 22;
static constexpr DWORD D3DFMT_INDEX16         = 101;
static constexpr DWORD D3DFMT_INDEX32         = 102;
static constexpr DWORD D3DPOOL_MANAGED        = 1;

struct D3DDISPLAYMODE8 {
    UINT  Width;
    UINT  Height;
    UINT  RefreshRate;
    DWORD Format;
};

struct D3DADAPTER_IDENTIFIER8 {
    char          Driver[512];
    char          Description[512];
    LARGE_INTEGER DriverVersion;
    DWORD         VendorId;
    DWORD         DeviceId;
    DWORD         SubSysId;
    DWORD         Revision;
    GUID          DeviceIdentifier;
    DWORD         WHQLLevel;
};
static_assert(offsetof(D3DADAPTER_IDENTIFIER8, VendorId) == 0x408, "D3DADAPTER_IDENTIFIER8::VendorId ABI mismatch");
static_assert(offsetof(D3DADAPTER_IDENTIFIER8, DeviceId) == 0x40C, "D3DADAPTER_IDENTIFIER8::DeviceId ABI mismatch");
static_assert(offsetof(D3DADAPTER_IDENTIFIER8, DeviceIdentifier) == 0x418, "D3DADAPTER_IDENTIFIER8::DeviceIdentifier ABI mismatch");

static constexpr DWORD D3DTSS_COLOROP         = 1;
static constexpr DWORD D3DTSS_COLORARG1       = 2;
static constexpr DWORD D3DTSS_ALPHAOP         = 4;
static constexpr DWORD D3DTSS_ALPHAARG1       = 5;
static constexpr DWORD D3DTOP_DISABLE         = 1;
static constexpr DWORD D3DTOP_SELECTARG1      = 2;
static constexpr DWORD D3DTOP_MODULATE        = 4;
static constexpr DWORD D3DTA_TEXTURE          = 2;

struct D3DLOCKED_RECT {
    INT   Pitch;
    void* pBits;
};

static constexpr DWORD D3DPT_POINTLIST     = 1;
static constexpr DWORD D3DPT_LINELIST      = 2;
static constexpr DWORD D3DPT_LINESTRIP     = 3;
static constexpr DWORD D3DPT_TRIANGLELIST  = 4;
static constexpr DWORD D3DPT_TRIANGLESTRIP = 5;
static constexpr DWORD D3DPT_TRIANGLEFAN   = 6;

// Function pointer typedefs matching IDirect3D8 / IDirect3DDevice8 / VB / IB COM ABI
typedef void*   (WINAPI *PFN_Direct3DCreate8)(UINT SDKVersion);
typedef HRESULT (STDMETHODCALLTYPE *PFN_D3D8_GetAdapterIdentifier)(void* self, UINT Adapter, DWORD Flags, D3DADAPTER_IDENTIFIER8* pIdentifier);
typedef UINT    (STDMETHODCALLTYPE *PFN_D3D8_GetAdapterModeCount)(void* self, UINT Adapter);
typedef HRESULT (STDMETHODCALLTYPE *PFN_D3D8_EnumAdapterModes)(void* self, UINT Adapter, UINT Mode, D3DDISPLAYMODE8* pMode);
typedef HRESULT (STDMETHODCALLTYPE *PFN_D3D8_GetAdapterDisplayMode)(void* self, UINT Adapter, D3DDISPLAYMODE8* pMode);

typedef ULONG   (STDMETHODCALLTYPE *PFN_Release)(void* self);
typedef HRESULT (STDMETHODCALLTYPE *PFN_CreateDevice)(void* self, UINT Adapter, DWORD DeviceType, HWND hFocusWindow, DWORD BehaviorFlags, D3DPRESENT_PARAMETERS8* pPP, void** ppDev);
typedef HRESULT (STDMETHODCALLTYPE *PFN_Reset)(void* self, D3DPRESENT_PARAMETERS8* pPP);
typedef HRESULT (STDMETHODCALLTYPE *PFN_Present)(void* self, const RECT* pSrc, const RECT* pDst, HWND hWndOverride, const RGNDATA* pDirty);
typedef HRESULT (STDMETHODCALLTYPE *PFN_CreateTexture)(void* self, UINT Width, UINT Height, UINT Levels, DWORD Usage, DWORD Format, DWORD Pool, void** ppTexture);
typedef HRESULT (STDMETHODCALLTYPE *PFN_CreateVertexBuffer)(void* self, UINT Length, DWORD Usage, DWORD FVF, DWORD Pool, void** ppVB);
typedef HRESULT (STDMETHODCALLTYPE *PFN_CreateIndexBuffer)(void* self, UINT Length, DWORD Usage, DWORD Format, DWORD Pool, void** ppIB);
typedef HRESULT (STDMETHODCALLTYPE *PFN_Clear)(void* self, DWORD Count, const void* pRects, DWORD Flags, DWORD Color, float Z, DWORD Stencil);
typedef HRESULT (STDMETHODCALLTYPE *PFN_SetTransform)(void* self, DWORD State, const D3DMATRIX* pMatrix);
typedef HRESULT (STDMETHODCALLTYPE *PFN_SetViewport)(void* self, const D3DVIEWPORT8* pViewport);
typedef HRESULT (STDMETHODCALLTYPE *PFN_SetRenderState)(void* self, DWORD State, DWORD Value);
typedef HRESULT (STDMETHODCALLTYPE *PFN_SetTexture)(void* self, DWORD Stage, void* pTexture);
typedef HRESULT (STDMETHODCALLTYPE *PFN_SetTextureStageState)(void* self, DWORD Stage, DWORD Type, DWORD Value);
typedef HRESULT (STDMETHODCALLTYPE *PFN_DrawPrimitive)(void* self, DWORD PrimType, UINT StartVertex, UINT PrimCount);
typedef HRESULT (STDMETHODCALLTYPE *PFN_DrawIndexedPrimitive)(void* self, DWORD PrimType, UINT MinIndex, UINT NumVertices, UINT StartIndex, UINT PrimCount);
typedef HRESULT (STDMETHODCALLTYPE *PFN_DrawPrimitiveUP)(void* self, DWORD PrimType, UINT PrimCount, const void* pData, UINT Stride);
typedef HRESULT (STDMETHODCALLTYPE *PFN_DrawIndexedPrimitiveUP)(void* self, DWORD PrimType, UINT MinVertIdx, UINT NumVerts, UINT PrimCount, const void* pIdxData, DWORD IdxFmt, const void* pVertData, UINT Stride);
typedef HRESULT (STDMETHODCALLTYPE *PFN_SetVertexShader)(void* self, DWORD Handle);
typedef HRESULT (STDMETHODCALLTYPE *PFN_SetStreamSource)(void* self, UINT StreamNumber, void* pVB, UINT Stride);
typedef HRESULT (STDMETHODCALLTYPE *PFN_SetIndices)(void* self, void* pIB, UINT BaseVertexIndex);

typedef HRESULT (STDMETHODCALLTYPE *PFN_BufLock)(void* self, UINT OffsetToLock, UINT SizeToLock, uint8_t** ppbData, DWORD Flags);
typedef HRESULT (STDMETHODCALLTYPE *PFN_BufUnlock)(void* self);
typedef HRESULT (STDMETHODCALLTYPE *PFN_TexLockRect)(void* self, UINT Level, D3DLOCKED_RECT* pLockedRect, const RECT* pRect, DWORD Flags);
typedef HRESULT (STDMETHODCALLTYPE *PFN_TexUnlockRect)(void* self, UINT Level);

// Globals
static HMODULE g_hSelf = nullptr;
static HMODULE g_hRealD3D8 = nullptr;
static PFN_Direct3DCreate8 g_pfnDirect3DCreate8 = nullptr;

static std::mutex g_mtx;
static std::unordered_set<void*> g_hookedVtables;

static PFN_CreateDevice            g_origCreateDevice = nullptr;
static PFN_Reset                   g_origReset = nullptr;
static PFN_Present                 g_origPresent = nullptr;
static PFN_CreateTexture           g_origCreateTexture = nullptr;
static PFN_CreateVertexBuffer      g_origCreateVB = nullptr;
static PFN_CreateIndexBuffer       g_origCreateIB = nullptr;
static PFN_Clear                   g_origClear = nullptr;
static PFN_SetTransform            g_origSetTransform = nullptr;
static PFN_SetViewport             g_origSetViewport = nullptr;
static PFN_SetRenderState          g_origSetRenderState = nullptr;
static PFN_SetTexture              g_origSetTexture = nullptr;
static PFN_SetTextureStageState    g_origSetTextureStageState = nullptr;
static PFN_DrawPrimitive           g_origDrawPrimitive = nullptr;
static PFN_DrawIndexedPrimitive    g_origDrawIndexedPrimitive = nullptr;
static PFN_DrawPrimitiveUP         g_origDrawPrimitiveUP = nullptr;
static PFN_DrawIndexedPrimitiveUP  g_origDrawIndexedPrimitiveUP = nullptr;
static PFN_SetVertexShader         g_origSetVertexShader = nullptr;
static PFN_SetStreamSource         g_origSetStreamSource = nullptr;
static PFN_SetIndices              g_origSetIndices = nullptr;

static PFN_Release   g_origVBRelease = nullptr;
static PFN_BufLock   g_origVBLock    = nullptr;
static PFN_BufUnlock g_origVBUnlock  = nullptr;

static PFN_Release   g_origIBRelease = nullptr;
static PFN_BufLock   g_origIBLock    = nullptr;
static PFN_BufUnlock g_origIBUnlock  = nullptr;

struct ShadowBuffer {
    std::vector<uint8_t> data;
    DWORD formatOrFvf = 0; // FVF for VB, Format (INDEX16/INDEX32) for IB
    uint8_t* lockedPtr = nullptr;
    UINT lockedOffset = 0;
    UINT lockedSize = 0;
    bool isLocked = false;
};

static std::unordered_map<void*, ShadowBuffer> g_vbMap;
static std::unordered_map<void*, ShadowBuffer> g_ibMap;

static D3DMATRIX g_identity = {{{1,0,0,0},{0,1,0,0},{0,0,1,0},{0,0,0,1}}};

// Device tracked state (single-threaded renderer + mutex guarded where needed)
static D3DMATRIX g_world = g_identity;
static D3DMATRIX g_view  = g_identity;
static D3DMATRIX g_proj  = g_identity;
static D3DMATRIX g_realFrameView = g_identity;
static D3DMATRIX g_realFrameInvView = g_identity;
static float     g_realFrameViewDet = 1.0f;
static bool      g_hasRealFrameView = false;
static bool      g_viewIsIdentity = false;
static D3DMATRIX g_last3DView = g_identity;
static D3DMATRIX g_last3DProj = g_identity;
static D3DMATRIX g_last3DInvVP = g_identity;
static bool      g_hasValid3DCamera = false;
static bool      g_invVPDirty = true;

static D3DVIEWPORT8 g_vp = {0, 0, 1920, 1080, 0.0f, 1.0f};
static DWORD g_rsZEnable = 1;
static DWORD g_rsZWriteEnable = 1;
static DWORD g_rsAlphaTest = 0;
static DWORD g_rsAlphaBlend = 0;
static DWORD g_rsSrcBlend = 2;
static DWORD g_rsDstBlend = 1;
static DWORD g_rsCullMode = 3;
static DWORD g_rsZFunc = 4;
static DWORD g_rsStencilEnable = 0;
static DWORD g_rsLighting = 1;
static DWORD g_rsColorWriteEnable = 0xF;
static DWORD g_currentFVF = 0;
static void* g_stream0VB = nullptr;
static UINT  g_stream0Stride = 0;
static void* g_indicesIB = nullptr;
static UINT  g_baseVertexIndex = 0;
static void* g_tex0 = nullptr;
static void* g_tex1 = nullptr;
static DWORD g_tss0ColorOp = D3DTOP_MODULATE;
static DWORD g_tss0ColorArg1 = D3DTA_TEXTURE;
static DWORD g_tss0AlphaOp = D3DTOP_SELECTARG1;
static DWORD g_tss0AlphaArg1 = D3DTA_TEXTURE;
static void* g_mirrorTex = nullptr;
static void* g_mirrorTexDev = nullptr;

static bool  g_skipMirrorPassEnabled = true;  // Toggle live with F7 (skips 2001 stencil-mirror 2nd camera pass)
static bool  g_fixIdentityViewEnabled = true; // Toggle live with F8 (remaps view-space characters into world space)
static bool  g_unprojectEnabled = true;       // Toggle live with F9 (un-projects 3D XYZRHW into world space)
static bool  g_dumpThisFrame = false;         // Trigger live with F10 (and auto once after 3D starts)
static bool  g_didAutoDump = false;
static bool  g_didMirrorDump1 = false;
static bool  g_didMirrorDump2 = false;
static uint32_t g_mirrorFramesSeen = 0;
static bool  g_inMirrorPass = false;
static bool  g_inMirrorIdView = false;
static bool  g_seenStencilClearThisFrame = false;
static bool  g_hasMirrorPlaneThisFrame = false;
static float g_mirrorPlaneNx = 0.0f;
static float g_mirrorPlaneNy = 0.0f;
static float g_mirrorPlaneNz = 1.0f;
static float g_mirrorPlaneD  = 0.0f;
static std::unordered_map<uint64_t, uint32_t> g_pass1DrawCounts;
static uint32_t g_3dFramesSeen = 0;
static uint32_t g_frameNum = 0;
static uint32_t g_rhwTotalFrame = 0;
static uint32_t g_rhwUnprojFrame = 0;
static uint32_t g_rhwUiFrame = 0;
static uint32_t g_xyzTotalFrame = 0;
static uint32_t g_idViewRemapFrame = 0;
static uint32_t g_mirrorSkipFrame = 0;
static uint32_t g_mirrorExtraFrame = 0;
static uint32_t g_dumpLinesThisFrame = 0;
static bool  g_f7WasDown = false;
static bool  g_f8WasDown = false;
static bool  g_f9WasDown = false;
static bool  g_f10WasDown = false;
static D3DMATRIX g_lastLoggedView = {};
static bool  g_hasLoggedView = false;

static FILE* g_logFile = nullptr;

// Reusable scratch buffers to avoid per-draw allocations
static std::vector<uint8_t> g_tmpVerts;
static std::vector<uint16_t> g_tmpIdx16;
static std::vector<uint32_t> g_tmpIdx32;

static void openLogIfNeeded() {
    if (g_logFile) return;
    char dir[MAX_PATH] = {};
    GetModuleFileNameA(g_hSelf, dir, MAX_PATH);
    char* slash = strrchr(dir, '\\');
    if (slash) *slash = '\0';
    std::string logPath = std::string(dir) + "\\rtx-remix\\logs\\eden_d3d8_shim.log";
    g_logFile = fopen(logPath.c_str(), "w");
    if (!g_logFile) {
        logPath = std::string(dir) + "\\eden_d3d8_shim.log";
        g_logFile = fopen(logPath.c_str(), "w");
    }
    if (g_logFile) {
        fprintf(g_logFile, "=== Project Eden D3D8 World-Space, Mirror & XYZRHW Shim ===\n");
        fprintf(g_logFile, "Hotkeys: F7 = Toggle Stencil-Mirror skip | F8 = Toggle Identity-View->World fix | F9 = Toggle 3D XYZRHW un-projection | F10 = Dump frame trace\n");
        fflush(g_logFile);
    }
}

static void logf(const char* fmt, ...) {
    openLogIfNeeded();
    if (!g_logFile) return;
    va_list ap;
    va_start(ap, fmt);
    vfprintf(g_logFile, fmt, ap);
    va_end(ap);
    fflush(g_logFile);
}

static D3DMATRIX mul4x4(const D3DMATRIX& a, const D3DMATRIX& b) {
    D3DMATRIX r = {};
    for (int i = 0; i < 4; ++i) {
        for (int j = 0; j < 4; ++j) {
            r.m[i][j] = a.m[i][0]*b.m[0][j] + a.m[i][1]*b.m[1][j] + a.m[i][2]*b.m[2][j] + a.m[i][3]*b.m[3][j];
        }
    }
    return r;
}

static bool invert4x4(const D3DMATRIX& src, D3DMATRIX& dst) {
    // Gauss-Jordan elimination in double precision for numerical stability with large Core Design coordinates
    double a[4][8];
    for (int i = 0; i < 4; ++i) {
        for (int j = 0; j < 4; ++j) {
            a[i][j] = (double)src.m[i][j];
            a[i][j + 4] = (i == j) ? 1.0 : 0.0;
        }
    }
    for (int col = 0; col < 4; ++col) {
        int pivot = col;
        double best = fabs(a[col][col]);
        for (int row = col + 1; row < 4; ++row) {
            double v = fabs(a[row][col]);
            if (v > best) { best = v; pivot = row; }
        }
        if (best < 1e-12) return false;
        if (pivot != col) {
            for (int k = 0; k < 8; ++k) std::swap(a[col][k], a[pivot][k]);
        }
        double invP = 1.0 / a[col][col];
        for (int k = 0; k < 8; ++k) a[col][k] *= invP;
        for (int row = 0; row < 4; ++row) {
            if (row == col) continue;
            double factor = a[row][col];
            if (factor == 0.0) continue;
            for (int k = 0; k < 8; ++k) a[row][k] -= factor * a[col][k];
        }
    }
    for (int i = 0; i < 4; ++i)
        for (int j = 0; j < 4; ++j)
            dst.m[i][j] = (float)a[i][j + 4];
    return true;
}

static bool isPerspectiveProj(const D3DMATRIX& p) {
    // Standard D3D perspective projection has m[2][3] != 0 (typically +1 or -1) and m[3][3] == 0
    return (fabsf(p.m[2][3]) > 0.1f) && (fabsf(p.m[3][3]) < 0.01f) &&
           (fabsf(p.m[0][0]) > 1e-4f) && (fabsf(p.m[1][1]) > 1e-4f);
}

static float det3x3(const D3DMATRIX& m) {
    return m.m[0][0] * (m.m[1][1] * m.m[2][2] - m.m[1][2] * m.m[2][1])
         - m.m[0][1] * (m.m[1][0] * m.m[2][2] - m.m[1][2] * m.m[2][0])
         + m.m[0][2] * (m.m[1][0] * m.m[2][1] - m.m[1][1] * m.m[2][0]);
}

static bool isColorNoOpBlend() {
    // D3DBLEND_ZERO (1) + D3DBLEND_ONE (2): writes zero color to backbuffer (used purely for stencil/Z-clear mirror setup)
    return g_rsAlphaBlend != 0 && g_rsSrcBlend == 1 && g_rsDstBlend == 2;
}

static uint64_t makeDrawKey(DWORD fvf, UINT primCount, void* t0, void* t1, const D3DMATRIX& world) {
    uint64_t h = 14695981039346656037ULL;
    auto mix = [&](uint64_t v) { h ^= v; h *= 1099511628211ULL; };
    mix((uint64_t)fvf);
    mix((uint64_t)primCount);
    mix((uint64_t)(uintptr_t)t0);
    mix((uint64_t)(uintptr_t)t1);
    mix((uint64_t)(int64_t)llroundf(world.m[3][0] * 2.0f));
    mix((uint64_t)(int64_t)llroundf(world.m[3][1] * 2.0f));
    mix((uint64_t)(int64_t)llroundf(world.m[3][2] * 2.0f));
    return h;
}

static bool isIdentityMatrix(const D3DMATRIX& m) {
    for (int i = 0; i < 4; ++i) {
        for (int j = 0; j < 4; ++j) {
            float expected = (i == j) ? 1.0f : 0.0f;
            if (fabsf(m.m[i][j] - expected) > 1e-3f) return false;
        }
    }
    return true;
}

static void restoreWorldView(void* self) {
    if (g_viewIsIdentity && g_fixIdentityViewEnabled && g_hasRealFrameView) {
        D3DMATRIX remapped = mul4x4(g_world, g_realFrameInvView);
        g_origSetTransform(self, D3DTS_WORLD, &remapped);
        g_origSetTransform(self, D3DTS_VIEW, &g_realFrameView);
    } else if (g_skipMirrorPassEnabled && g_hasRealFrameView && g_seenStencilClearThisFrame) {
        g_origSetTransform(self, D3DTS_WORLD, &g_world);
        g_origSetTransform(self, D3DTS_VIEW, &g_realFrameView);
    } else {
        g_origSetTransform(self, D3DTS_WORLD, &g_world);
        g_origSetTransform(self, D3DTS_VIEW, &g_view);
    }
}

static UINT primToVertexCount(DWORD primType, UINT primCount) {
    switch (primType) {
        case D3DPT_POINTLIST:     return primCount;
        case D3DPT_LINELIST:      return primCount * 2;
        case D3DPT_LINESTRIP:     return primCount + 1;
        case D3DPT_TRIANGLELIST:  return primCount * 3;
        case D3DPT_TRIANGLESTRIP: return primCount + 2;
        case D3DPT_TRIANGLEFAN:   return primCount + 2;
        default: return 0;
    }
}

static bool patchVtableSlot(void** vtable, size_t idx, void* hookFn, void** outOrig) {
    if (vtable[idx] == hookFn) return false;
    DWORD oldProt = 0;
    if (!VirtualProtect(&vtable[idx], sizeof(void*), PAGE_EXECUTE_READWRITE, &oldProt)) {
        return false;
    }
    if (outOrig && !*outOrig) {
        *outOrig = vtable[idx];
    }
    vtable[idx] = hookFn;
    VirtualProtect(&vtable[idx], sizeof(void*), oldProt, &oldProt);
    return true;
}

// --- VertexBuffer / IndexBuffer Shadow Hooks ---

static ULONG STDMETHODCALLTYPE Hook_VBRelease(void* self) {
    ULONG ref = g_origVBRelease(self);
    if (ref == 0) {
        std::lock_guard<std::mutex> lk(g_mtx);
        g_vbMap.erase(self);
        if (g_stream0VB == self) g_stream0VB = nullptr;
    }
    return ref;
}

static HRESULT STDMETHODCALLTYPE Hook_VBLock(void* self, UINT offset, UINT size, uint8_t** ppbData, DWORD flags) {
    HRESULT hr = g_origVBLock(self, offset, size, ppbData, flags);
    if (SUCCEEDED(hr) && ppbData && *ppbData) {
        std::lock_guard<std::mutex> lk(g_mtx);
        auto it = g_vbMap.find(self);
        if (it != g_vbMap.end()) {
            auto& sb = it->second;
            UINT total = (UINT)sb.data.size();
            UINT actualOff = (offset < total) ? offset : total;
            UINT actualSz = (size == 0) ? (total - actualOff) : (std::min)(size, total - actualOff);
            sb.lockedPtr = *ppbData;
            sb.lockedOffset = actualOff;
            sb.lockedSize = actualSz;
            sb.isLocked = true;
        }
    }
    return hr;
}

static HRESULT STDMETHODCALLTYPE Hook_VBUnlock(void* self) {
    {
        std::lock_guard<std::mutex> lk(g_mtx);
        auto it = g_vbMap.find(self);
        if (it != g_vbMap.end() && it->second.isLocked) {
            auto& sb = it->second;
            if (sb.lockedPtr && sb.lockedSize > 0 && sb.lockedOffset + sb.lockedSize <= sb.data.size()) {
                memcpy(sb.data.data() + sb.lockedOffset, sb.lockedPtr, sb.lockedSize);
            }
            sb.isLocked = false;
            sb.lockedPtr = nullptr;
        }
    }
    return g_origVBUnlock(self);
}

static ULONG STDMETHODCALLTYPE Hook_IBRelease(void* self) {
    ULONG ref = g_origIBRelease(self);
    if (ref == 0) {
        std::lock_guard<std::mutex> lk(g_mtx);
        g_ibMap.erase(self);
        if (g_indicesIB == self) g_indicesIB = nullptr;
    }
    return ref;
}

static HRESULT STDMETHODCALLTYPE Hook_IBLock(void* self, UINT offset, UINT size, uint8_t** ppbData, DWORD flags) {
    HRESULT hr = g_origIBLock(self, offset, size, ppbData, flags);
    if (SUCCEEDED(hr) && ppbData && *ppbData) {
        std::lock_guard<std::mutex> lk(g_mtx);
        auto it = g_ibMap.find(self);
        if (it != g_ibMap.end()) {
            auto& sb = it->second;
            UINT total = (UINT)sb.data.size();
            UINT actualOff = (offset < total) ? offset : total;
            UINT actualSz = (size == 0) ? (total - actualOff) : (std::min)(size, total - actualOff);
            sb.lockedPtr = *ppbData;
            sb.lockedOffset = actualOff;
            sb.lockedSize = actualSz;
            sb.isLocked = true;
        }
    }
    return hr;
}

static HRESULT STDMETHODCALLTYPE Hook_IBUnlock(void* self) {
    {
        std::lock_guard<std::mutex> lk(g_mtx);
        auto it = g_ibMap.find(self);
        if (it != g_ibMap.end() && it->second.isLocked) {
            auto& sb = it->second;
            if (sb.lockedPtr && sb.lockedSize > 0 && sb.lockedOffset + sb.lockedSize <= sb.data.size()) {
                memcpy(sb.data.data() + sb.lockedOffset, sb.lockedPtr, sb.lockedSize);
            }
            sb.isLocked = false;
            sb.lockedPtr = nullptr;
        }
    }
    return g_origIBUnlock(self);
}

// --- Un-projection Core ---

struct RhwStats {
    float minSx = 1e30f, maxSx = -1e30f;
    float minSy = 1e30f, maxSy = -1e30f;
    float minSz = 1e30f, maxSz = -1e30f;
    float minRhw = 1e30f, maxRhw = -1e30f;
    bool valid = false;
};

static RhwStats analyzeRhwVertices(const uint8_t* base, UINT count, UINT stride) {
    RhwStats st;
    if (!base || count == 0 || stride < 16) return st;
    st.valid = true;
    for (UINT i = 0; i < count; ++i) {
        const float* v = reinterpret_cast<const float*>(base + i * stride);
        if (v[0] < st.minSx) st.minSx = v[0];
        if (v[0] > st.maxSx) st.maxSx = v[0];
        if (v[1] < st.minSy) st.minSy = v[1];
        if (v[1] > st.maxSy) st.maxSy = v[1];
        if (v[2] < st.minSz) st.minSz = v[2];
        if (v[2] > st.maxSz) st.maxSz = v[2];
        if (v[3] < st.minRhw) st.minRhw = v[3];
        if (v[3] > st.maxRhw) st.maxRhw = v[3];
    }
    return st;
}

static bool classifyAs3D(const RhwStats& st) {
    if (!g_unprojectEnabled || !g_hasValid3DCamera || !st.valid) return false;
    if (g_rsZEnable == 0) return false;
    // Perspective 3D vertices in D3D8 have positive rhw != 1.0 (or varying rhw/sz in depth range)
    if (st.minRhw <= 1e-6f || !std::isfinite(st.minRhw) || !std::isfinite(st.maxRhw)) return false;
    // 2D UI quads typically use rhw == 1.0 (or 0.0) and constant sz == 0.0 (or 0.999+)
    bool rhwIsOne = (fabsf(st.minRhw - 1.0f) < 1e-3f && fabsf(st.maxRhw - 1.0f) < 1e-3f);
    bool szIsFlatZero = (st.minSz >= -1e-4f && st.maxSz <= 1e-4f);
    if (rhwIsOne && szIsFlatZero) return false;
    if (rhwIsOne && fabsf(st.maxSz - st.minSz) < 1e-5f) return false;
    return true;
}

static bool ensureInvVP() {
    if (!g_hasValid3DCamera) return false;
    if (g_invVPDirty) {
        D3DMATRIX vp = mul4x4(g_last3DView, g_last3DProj);
        if (!invert4x4(vp, g_last3DInvVP)) {
            return false;
        }
        g_invVPDirty = false;
    }
    return true;
}

static void unprojectVertices(const uint8_t* srcBase, UINT count, UINT srcStride, std::vector<uint8_t>& outVerts, UINT& outStride) {
    outStride = srcStride - 4; // drop rhw float (4 bytes), keep XYZ + remaining attributes
    outVerts.resize((size_t)count * outStride);
    const UINT tailBytes = (srcStride > 16) ? (srcStride - 16) : 0;

    const double vx = (double)g_vp.X;
    const double vy = (double)g_vp.Y;
    const double vw = (g_vp.Width > 0) ? (double)g_vp.Width : 1920.0;
    const double vh = (g_vp.Height > 0) ? (double)g_vp.Height : 1080.0;
    const double minZ = (double)g_vp.MinZ;
    const double dz = ((double)g_vp.MaxZ - minZ);
    const double invDz = (fabs(dz) > 1e-9) ? (1.0 / dz) : 1.0;

    const D3DMATRIX& inv = g_last3DInvVP;

    for (UINT i = 0; i < count; ++i) {
        const uint8_t* sp = srcBase + (size_t)i * srcStride;
        uint8_t* dp = outVerts.data() + (size_t)i * outStride;
        const float* sv = reinterpret_cast<const float*>(sp);
        float* dv = reinterpret_cast<float*>(dp);

        double xNdc = ((double)sv[0] - vx) / vw * 2.0 - 1.0;
        double yNdc = 1.0 - ((double)sv[1] - vy) / vh * 2.0;
        double zNdc = ((double)sv[2] - minZ) * invDz;
        double wClip = 1.0 / (double)sv[3];

        double xc = xNdc * wClip;
        double yc = yNdc * wClip;
        double zc = zNdc * wClip;
        double wc = wClip;

        double xw = xc * inv.m[0][0] + yc * inv.m[1][0] + zc * inv.m[2][0] + wc * inv.m[3][0];
        double yw = xc * inv.m[0][1] + yc * inv.m[1][1] + zc * inv.m[2][1] + wc * inv.m[3][1];
        double zw = xc * inv.m[0][2] + yc * inv.m[1][2] + zc * inv.m[2][2] + wc * inv.m[3][2];
        double ww = xc * inv.m[0][3] + yc * inv.m[1][3] + zc * inv.m[2][3] + wc * inv.m[3][3];

        if (fabs(ww) > 1e-12) {
            double invW = 1.0 / ww;
            dv[0] = (float)(xw * invW);
            dv[1] = (float)(yw * invW);
            dv[2] = (float)(zw * invW);
        } else {
            dv[0] = (float)xw;
            dv[1] = (float)yw;
            dv[2] = (float)zw;
        }

        if (tailBytes > 0) {
            memcpy(dp + 12, sp + 16, tailBytes);
        }
    }
}

static void record3DCameraIfApplicable() {
    if ((g_currentFVF & D3DFVF_XYZ) && !(g_currentFVF & D3DFVF_XYZRHW)) {
        if (isPerspectiveProj(g_proj) && g_hasRealFrameView) {
            if (!g_hasValid3DCamera ||
                memcmp(&g_last3DView, &g_realFrameView, sizeof(D3DMATRIX)) != 0 ||
                memcmp(&g_last3DProj, &g_proj, sizeof(D3DMATRIX)) != 0) {
                g_last3DView = g_realFrameView;
                g_last3DProj = g_proj;
                g_hasValid3DCamera = true;
                g_invVPDirty = true;
            }
        }
    }
}

// --- IDirect3DDevice8 Hooks ---

static HRESULT STDMETHODCALLTYPE Hook_Reset(void* self, D3DPRESENT_PARAMETERS8* pPP) {
    HRESULT hr = g_origReset(self, pPP);
    if (SUCCEEDED(hr) && pPP && pPP->BackBufferWidth > 0 && pPP->BackBufferHeight > 0) {
        g_vp = {0, 0, pPP->BackBufferWidth, pPP->BackBufferHeight, 0.0f, 1.0f};
    }
    return hr;
}

static HRESULT STDMETHODCALLTYPE Hook_Present(void* self, const RECT* pSrc, const RECT* pDst, HWND hWnd, const RGNDATA* pDirty) {
    if (g_dumpThisFrame) {
        logf("--- End Frame %u: XYZ=%u, idViewRemaps=%u, mirrorSkips=%u, mirrorExtras=%u, RHW total=%u, unprojected3D=%u, keptUI=%u (vp=%ux%u, hasCam=%d) ---\n",
             g_frameNum, g_xyzTotalFrame, g_idViewRemapFrame, g_mirrorSkipFrame, g_mirrorExtraFrame, g_rhwTotalFrame, g_rhwUnprojFrame, g_rhwUiFrame,
             g_vp.Width, g_vp.Height, (int)g_hasValid3DCamera);
        g_dumpThisFrame = false;
    }

    ++g_frameNum;
    if (g_hasValid3DCamera) ++g_3dFramesSeen;

    // Hotkey F7: toggle stencil-mirror pass skip live
    bool f7 = (GetAsyncKeyState(VK_F7) & 0x8000) != 0;
    if (f7 && !g_f7WasDown) {
        g_skipMirrorPassEnabled = !g_skipMirrorPassEnabled;
        logf("[Frame %u] F7 pressed: Stencil-Mirror pass skip = %s\n", g_frameNum, g_skipMirrorPassEnabled ? "ON" : "OFF");
    }
    g_f7WasDown = f7;

    // Hotkey F8: toggle Identity-View -> World-Space remapping live
    bool f8 = (GetAsyncKeyState(VK_F8) & 0x8000) != 0;
    if (f8 && !g_f8WasDown) {
        g_fixIdentityViewEnabled = !g_fixIdentityViewEnabled;
        logf("[Frame %u] F8 pressed: Identity-View->World fix = %s\n", g_frameNum, g_fixIdentityViewEnabled ? "ON" : "OFF");
    }
    g_f8WasDown = f8;

    // Hotkey F9: toggle un-projection live
    bool f9 = (GetAsyncKeyState(VK_F9) & 0x8000) != 0;
    if (f9 && !g_f9WasDown) {
        g_unprojectEnabled = !g_unprojectEnabled;
        logf("[Frame %u] F9 pressed: 3D XYZRHW un-projection = %s\n", g_frameNum, g_unprojectEnabled ? "ON" : "OFF");
    }
    g_f9WasDown = f9;

    // Hotkey F10: dump next frame stats
    bool f10 = (GetAsyncKeyState(VK_F10) & 0x8000) != 0;
    if (f10 && !g_f10WasDown) {
        g_dumpThisFrame = true;
    }
    g_f10WasDown = f10;

    // Auto-dump once ~3 seconds into 3D rendering so we always have baseline diagnostics
    if (!g_didAutoDump && g_3dFramesSeen == 180) {
        g_didAutoDump = true;
        g_dumpThisFrame = true;
    }
    if (g_seenStencilClearThisFrame) {
        ++g_mirrorFramesSeen;
        if (!g_didMirrorDump1 && g_mirrorFramesSeen == 10) {
            g_didMirrorDump1 = true;
            g_dumpThisFrame = true;
        } else if (!g_didMirrorDump2 && g_mirrorFramesSeen == 150) {
            g_didMirrorDump2 = true;
            g_dumpThisFrame = true;
        }
    }

    if (g_dumpThisFrame) {
        logf("--- Begin Frame %u (mirrorSkip=%s, idViewFix=%s, unproj=%s, vp=%u,%u %ux%u z=[%.3f..%.3f]) ---\n",
             g_frameNum, g_skipMirrorPassEnabled ? "ON" : "OFF", g_fixIdentityViewEnabled ? "ON" : "OFF",
             g_unprojectEnabled ? "ON" : "OFF",
             g_vp.X, g_vp.Y, g_vp.Width, g_vp.Height, g_vp.MinZ, g_vp.MaxZ);
        if (g_hasValid3DCamera) {
            logf("  3D Proj: [%.3f, %.3f, %.3f, %.3f] [%.3f, %.3f, %.3f, %.3f] [%.3f, %.3f, %.3f, %.3f] [%.3f, %.3f, %.3f, %.3f]\n",
                 g_last3DProj.m[0][0], g_last3DProj.m[0][1], g_last3DProj.m[0][2], g_last3DProj.m[0][3],
                 g_last3DProj.m[1][0], g_last3DProj.m[1][1], g_last3DProj.m[1][2], g_last3DProj.m[1][3],
                 g_last3DProj.m[2][0], g_last3DProj.m[2][1], g_last3DProj.m[2][2], g_last3DProj.m[2][3],
                 g_last3DProj.m[3][0], g_last3DProj.m[3][1], g_last3DProj.m[3][2], g_last3DProj.m[3][3]);
        }
    }
    g_rhwTotalFrame = 0;
    g_rhwUnprojFrame = 0;
    g_rhwUiFrame = 0;
    g_xyzTotalFrame = 0;
    g_idViewRemapFrame = 0;
    g_mirrorSkipFrame = 0;
    g_mirrorExtraFrame = 0;
    g_dumpLinesThisFrame = 0;
    g_hasLoggedView = false;
    g_inMirrorPass = false;
    g_inMirrorIdView = false;
    g_seenStencilClearThisFrame = false;
    g_hasMirrorPlaneThisFrame = false;
    g_pass1DrawCounts.clear();

    return g_origPresent(self, pSrc, pDst, hWnd, pDirty);
}

static HRESULT STDMETHODCALLTYPE Hook_CreateVertexBuffer(void* self, UINT length, DWORD usage, DWORD fvf, DWORD pool, void** ppVB) {
    // Strip D3DUSAGE_WRITEONLY so CPU shadow memcpy on Unlock is fast cached RAM
    DWORD cleanUsage = usage & ~D3DUSAGE_WRITEONLY;
    HRESULT hr = g_origCreateVB(self, length, cleanUsage, fvf, pool, ppVB);
    if (SUCCEEDED(hr) && ppVB && *ppVB) {
        // Track buffers that might hold XYZRHW (explicit XYZRHW or untyped FVF==0) plus 0x1c2 (mirror surface diagnostics)
        if (fvf == 0 || (fvf & D3DFVF_XYZRHW) || fvf == 0x1c2) {
            void** vtbl = *reinterpret_cast<void***>(*ppVB);
            std::lock_guard<std::mutex> lk(g_mtx);
            if (g_hookedVtables.insert(vtbl).second) {
                patchVtableSlot(vtbl, 2,  (void*)Hook_VBRelease, (void**)&g_origVBRelease);
                patchVtableSlot(vtbl, 11, (void*)Hook_VBLock,    (void**)&g_origVBLock);
                patchVtableSlot(vtbl, 12, (void*)Hook_VBUnlock,  (void**)&g_origVBUnlock);
            }
            ShadowBuffer sb;
            sb.data.resize(length, 0);
            sb.formatOrFvf = fvf;
            g_vbMap[*ppVB] = std::move(sb);
        }
    }
    return hr;
}

static HRESULT STDMETHODCALLTYPE Hook_CreateIndexBuffer(void* self, UINT length, DWORD usage, DWORD format, DWORD pool, void** ppIB) {
    DWORD cleanUsage = usage & ~D3DUSAGE_WRITEONLY;
    HRESULT hr = g_origCreateIB(self, length, cleanUsage, format, pool, ppIB);
    if (SUCCEEDED(hr) && ppIB && *ppIB) {
        void** vtbl = *reinterpret_cast<void***>(*ppIB);
        std::lock_guard<std::mutex> lk(g_mtx);
        if (g_hookedVtables.insert(vtbl).second) {
            patchVtableSlot(vtbl, 2,  (void*)Hook_IBRelease, (void**)&g_origIBRelease);
            patchVtableSlot(vtbl, 11, (void*)Hook_IBLock,    (void**)&g_origIBLock);
            patchVtableSlot(vtbl, 12, (void*)Hook_IBUnlock,  (void**)&g_origIBUnlock);
        }
        ShadowBuffer sb;
        sb.data.resize(length, 0);
        sb.formatOrFvf = format;
        g_ibMap[*ppIB] = std::move(sb);
    }
    return hr;
}

static HRESULT STDMETHODCALLTYPE Hook_Clear(void* self, DWORD count, const void* pRects, DWORD flags, DWORD color, float z, DWORD stencil) {
    if (flags & 0x2) {
        g_inMirrorPass = false;
        g_inMirrorIdView = false;
        g_pass1DrawCounts.clear();
    }
    if (flags & 0x4) {
        g_seenStencilClearThisFrame = true;
    }
    if (g_dumpThisFrame && g_dumpLinesThisFrame < 400) {
        ++g_dumpLinesThisFrame;
        logf("  CLEAR flags=0x%x color=0x%08x z=%.3f count=%u\n", flags, color, z, count);
    }
    return g_origClear(self, count, pRects, flags, color, z, stencil);
}

static HRESULT STDMETHODCALLTYPE Hook_SetTransform(void* self, DWORD state, const D3DMATRIX* pMatrix) {
    if (pMatrix) {
        if (state == D3DTS_WORLD) {
            g_world = *pMatrix;
            if (g_inMirrorPass && g_skipMirrorPassEnabled) {
                return S_OK;
            }
            if (g_viewIsIdentity && g_fixIdentityViewEnabled && g_hasRealFrameView) {
                D3DMATRIX remapped = mul4x4(g_world, g_realFrameInvView);
                return g_origSetTransform(self, state, &remapped);
            }
        } else if (state == D3DTS_VIEW) {
            g_view = *pMatrix;
            bool isId = isIdentityMatrix(*pMatrix);
            if (!isId) {
                float det = det3x3(*pMatrix);
                // Planar stencil-mirror camera runs AFTER a stencil clear (flags & 0x4) and flips view handedness (det * realDet < 0)
                bool isOppositeHandedness = g_hasRealFrameView && (det * g_realFrameViewDet < -0.1f);
                if (g_skipMirrorPassEnabled && g_seenStencilClearThisFrame &&
                    (isOppositeHandedness || g_rsStencilEnable != 0)) {
                    g_inMirrorPass = true;
                    g_inMirrorIdView = false;
                    if (g_dumpThisFrame && g_dumpLinesThisFrame < 400 &&
                        (!g_hasLoggedView || memcmp(&g_lastLoggedView, pMatrix, sizeof(D3DMATRIX)) != 0)) {
                        ++g_dumpLinesThisFrame;
                        g_lastLoggedView = *pMatrix;
                        g_hasLoggedView = true;
                        logf("  SET_VIEW  [MIRROR det=%.2f realDet=%.2f stEn=%u t=(%.1f, %.1f, %.1f) -> SKIPPED]\n",
                             det, g_realFrameViewDet, g_rsStencilEnable, pMatrix->m[3][0], pMatrix->m[3][1], pMatrix->m[3][2]);
                    }
                    // Keep RTX Remix locked on the real camera!
                    return S_OK;
                }
                g_inMirrorPass = false;
                g_inMirrorIdView = false;
                bool viewChanged = !g_hasRealFrameView || (memcmp(&g_realFrameView, pMatrix, sizeof(D3DMATRIX)) != 0);
                if (viewChanged) {
                    D3DMATRIX inv;
                    if (invert4x4(*pMatrix, inv)) {
                        g_realFrameView = *pMatrix;
                        g_realFrameInvView = inv;
                        g_realFrameViewDet = det;
                        g_hasRealFrameView = true;
                    }
                }
                if (isPerspectiveProj(g_proj) && g_hasRealFrameView) {
                    if (!g_hasValid3DCamera ||
                        memcmp(&g_last3DView, &g_realFrameView, sizeof(D3DMATRIX)) != 0 ||
                        memcmp(&g_last3DProj, &g_proj, sizeof(D3DMATRIX)) != 0) {
                        g_last3DView = g_realFrameView;
                        g_last3DProj = g_proj;
                        g_hasValid3DCamera = true;
                        g_invVPDirty = true;
                    }
                }
                if (g_dumpThisFrame && g_dumpLinesThisFrame < 400 &&
                    (!g_hasLoggedView || memcmp(&g_lastLoggedView, pMatrix, sizeof(D3DMATRIX)) != 0)) {
                    ++g_dumpLinesThisFrame;
                    g_lastLoggedView = *pMatrix;
                    g_hasLoggedView = true;
                    logf("  SET_VIEW  det=%.2f t=(%.1f, %.1f, %.1f) r0=(%.2f,%.2f,%.2f)\n",
                         det, pMatrix->m[3][0], pMatrix->m[3][1], pMatrix->m[3][2],
                         pMatrix->m[0][0], pMatrix->m[0][1], pMatrix->m[0][2]);
                }
                if (g_viewIsIdentity) {
                    g_viewIsIdentity = false;
                    // Restore raw world matrix now that we are back in world-space camera mode
                    g_origSetTransform(self, D3DTS_WORLD, &g_world);
                }
                return g_origSetTransform(self, state, pMatrix);
            } else {
                if (g_inMirrorPass && g_skipMirrorPassEnabled) {
                    g_inMirrorIdView = true;
                    return S_OK;
                }
                // Project Eden sets VIEW=Identity for CPU-skinned characters whose vertices are pre-transformed into view space.
                // Remap them back to true 3D world space: WORLD' = WORLD * inv(V_cam), VIEW' = V_cam
                // so every draw call in the frame shares ONE consistent world-space camera!
                if (g_fixIdentityViewEnabled && g_hasRealFrameView) {
                    g_viewIsIdentity = true;
                    ++g_idViewRemapFrame;
                    if (g_dumpThisFrame && g_dumpLinesThisFrame < 400 &&
                        (!g_hasLoggedView || memcmp(&g_lastLoggedView, pMatrix, sizeof(D3DMATRIX)) != 0)) {
                        ++g_dumpLinesThisFrame;
                        g_lastLoggedView = *pMatrix;
                        g_hasLoggedView = true;
                        logf("  SET_VIEW  [IDENTITY -> REMAPPED TO WORLD SPACE]\n");
                    }
                    D3DMATRIX remappedWorld = mul4x4(g_world, g_realFrameInvView);
                    g_origSetTransform(self, D3DTS_WORLD, &remappedWorld);
                    return g_origSetTransform(self, D3DTS_VIEW, &g_realFrameView);
                } else {
                    g_viewIsIdentity = false;
                    if (g_dumpThisFrame && g_dumpLinesThisFrame < 400 &&
                        (!g_hasLoggedView || memcmp(&g_lastLoggedView, pMatrix, sizeof(D3DMATRIX)) != 0)) {
                        ++g_dumpLinesThisFrame;
                        g_lastLoggedView = *pMatrix;
                        g_hasLoggedView = true;
                        logf("  SET_VIEW  [IDENTITY RAW]\n");
                    }
                    return g_origSetTransform(self, state, pMatrix);
                }
            }
        } else if (state == D3DTS_PROJECTION) {
            g_proj = *pMatrix;
            if (isPerspectiveProj(g_proj) && g_hasRealFrameView) {
                g_last3DView = g_realFrameView;
                g_last3DProj = g_proj;
                g_hasValid3DCamera = true;
                g_invVPDirty = true;
            }
            if (g_dumpThisFrame && g_dumpLinesThisFrame < 400) {
                ++g_dumpLinesThisFrame;
                logf("  SET_PROJ  [00]=%.3f [11]=%.3f [22]=%.4f [23]=%.3f [32]=%.3f [33]=%.3f\n",
                     pMatrix->m[0][0], pMatrix->m[1][1], pMatrix->m[2][2],
                     pMatrix->m[2][3], pMatrix->m[3][2], pMatrix->m[3][3]);
            }
        }
    }
    return g_origSetTransform(self, state, pMatrix);
}

static HRESULT STDMETHODCALLTYPE Hook_SetViewport(void* self, const D3DVIEWPORT8* pViewport) {
    if (pViewport) {
        g_vp = *pViewport;
        if (g_dumpThisFrame && g_dumpLinesThisFrame < 400) {
            ++g_dumpLinesThisFrame;
            logf("  SET_VP    %u,%u %ux%u z=[%.3f..%.3f]\n",
                 pViewport->X, pViewport->Y, pViewport->Width, pViewport->Height,
                 pViewport->MinZ, pViewport->MaxZ);
        }
    }
    return g_origSetViewport(self, pViewport);
}

static HRESULT STDMETHODCALLTYPE Hook_SetRenderState(void* self, DWORD state, DWORD value) {
    switch (state) {
        case D3DRS_ZENABLE:          g_rsZEnable = value; break;
        case D3DRS_ZWRITEENABLE:     g_rsZWriteEnable = value; break;
        case D3DRS_ALPHATESTENABLE:  g_rsAlphaTest = value; break;
        case D3DRS_SRCBLEND:         g_rsSrcBlend = value; break;
        case D3DRS_DESTBLEND:        g_rsDstBlend = value; break;
        case D3DRS_CULLMODE:         g_rsCullMode = value; break;
        case D3DRS_ZFUNC:            g_rsZFunc = value; break;
        case D3DRS_ALPHABLENDENABLE: g_rsAlphaBlend = value; break;
        case D3DRS_STENCILENABLE:
            if (g_rsStencilEnable != 0 && value == 0 && g_inMirrorPass) {
                // Exiting stencil mirror pass: restore real camera matrices
                g_inMirrorPass = false;
                g_inMirrorIdView = false;
                if (g_hasRealFrameView) {
                    g_origSetTransform(self, D3DTS_VIEW, &g_realFrameView);
                    g_origSetTransform(self, D3DTS_WORLD, &g_world);
                }
            }
            g_rsStencilEnable = value;
            break;
        case D3DRS_LIGHTING:         g_rsLighting = value; break;
        case D3DRS_COLORWRITEENABLE: g_rsColorWriteEnable = value; break;
    }
    return g_origSetRenderState(self, state, value);
}

static void* ensureMirrorTexture(void* dev) {
    if (g_mirrorTex && g_mirrorTexDev == dev) return g_mirrorTex;
    if (g_mirrorTex) {
        void** tvtbl = *reinterpret_cast<void***>(g_mirrorTex);
        reinterpret_cast<PFN_Release>(tvtbl[2])(g_mirrorTex);
        g_mirrorTex = nullptr;
        g_mirrorTexDev = nullptr;
    }
    if (!g_origCreateTexture) return nullptr;
    void* tex = nullptr;
    HRESULT hr = g_origCreateTexture(dev, 4, 4, 1, 0, D3DFMT_A8R8G8B8, D3DPOOL_MANAGED, &tex);
    if (FAILED(hr) || !tex) return nullptr;
    void** tvtbl = *reinterpret_cast<void***>(tex);
    auto pfnLock = reinterpret_cast<PFN_TexLockRect>(tvtbl[16]);
    auto pfnUnlock = reinterpret_cast<PFN_TexUnlockRect>(tvtbl[17]);
    D3DLOCKED_RECT lr = {};
    if (SUCCEEDED(pfnLock(tex, 0, &lr, nullptr, 0)) && lr.pBits) {
        for (int y = 0; y < 4; ++y) {
            uint32_t* row = reinterpret_cast<uint32_t*>(reinterpret_cast<uint8_t*>(lr.pBits) + y * lr.Pitch);
            for (int x = 0; x < 4; ++x) {
                // Uniform crisp mirror silver with a subtle deterministic pixel fingerprint so its Remix hash is 100% unique
                row[x] = (x == 0 && y == 0) ? 0xFFECEFF3u : 0xFFF0F4F8u;
            }
        }
        pfnUnlock(tex, 0);
    }
    g_mirrorTex = tex;
    g_mirrorTexDev = dev;
    logf("Created 4x4 sentinel mirror texture: %p\n", g_mirrorTex);
    return g_mirrorTex;
}

static HRESULT STDMETHODCALLTYPE Hook_SetTexture(void* self, DWORD stage, void* pTexture) {
    if (stage == 0) g_tex0 = pTexture;
    else if (stage == 1) g_tex1 = pTexture;
    return g_origSetTexture(self, stage, pTexture);
}

static HRESULT STDMETHODCALLTYPE Hook_SetTextureStageState(void* self, DWORD stage, DWORD type, DWORD value) {
    if (stage == 0) {
        if (type == D3DTSS_COLOROP)        g_tss0ColorOp = value;
        else if (type == D3DTSS_COLORARG1) g_tss0ColorArg1 = value;
        else if (type == D3DTSS_ALPHAOP)   g_tss0AlphaOp = value;
        else if (type == D3DTSS_ALPHAARG1) g_tss0AlphaArg1 = value;
    }
    return g_origSetTextureStageState(self, stage, type, value);
}

static HRESULT STDMETHODCALLTYPE Hook_SetVertexShader(void* self, DWORD handle) {
    g_currentFVF = handle;
    return g_origSetVertexShader(self, handle);
}

static HRESULT STDMETHODCALLTYPE Hook_SetStreamSource(void* self, UINT stream, void* pVB, UINT stride) {
    if (stream == 0) {
        g_stream0VB = pVB;
        g_stream0Stride = stride;
    }
    return g_origSetStreamSource(self, stream, pVB, stride);
}

static HRESULT STDMETHODCALLTYPE Hook_SetIndices(void* self, void* pIB, UINT baseVertexIndex) {
    g_indicesIB = pIB;
    g_baseVertexIndex = baseVertexIndex;
    return g_origSetIndices(self, pIB, baseVertexIndex);
}

static HRESULT STDMETHODCALLTYPE Hook_DrawPrimitive(void* self, DWORD primType, UINT startVertex, UINT primCount) {
    if (g_skipMirrorPassEnabled && g_seenStencilClearThisFrame) {
        if (isColorNoOpBlend() || ((g_currentFVF & D3DFVF_XYZ) && (g_inMirrorPass || g_rsStencilEnable != 0))) {
            ++g_mirrorSkipFrame;
            if (g_dumpThisFrame && g_dumpLinesThisFrame < 400) {
                ++g_dumpLinesThisFrame;
                logf("  DP  [SKIP-MIRROR] pt=%u prims=%u fvf=0x%x aB=%u(%u/%u) cull=%u stEn=%u\n",
                     primType, primCount, g_currentFVF, g_rsAlphaBlend, g_rsSrcBlend, g_rsDstBlend, g_rsCullMode, g_rsStencilEnable);
            }
            return S_OK;
        }
    }
    record3DCameraIfApplicable();
    if (!(g_currentFVF & D3DFVF_XYZRHW) || primCount == 0 || !g_stream0VB || g_stream0Stride < 16) {
        return g_origDrawPrimitive(self, primType, startVertex, primCount);
    }

    ++g_rhwTotalFrame;
    UINT vCount = primToVertexCount(primType, primCount);
    const uint8_t* srcPtr = nullptr;
    size_t vbBytes = 0;
    {
        std::lock_guard<std::mutex> lk(g_mtx);
        auto it = g_vbMap.find(g_stream0VB);
        if (it != g_vbMap.end()) {
            vbBytes = it->second.data.size();
            if ((size_t)(startVertex + vCount) * g_stream0Stride <= vbBytes) {
                srcPtr = it->second.data.data() + (size_t)startVertex * g_stream0Stride;
            }
        }
    }
    if (!srcPtr || vCount == 0) {
        ++g_rhwUiFrame;
        return g_origDrawPrimitive(self, primType, startVertex, primCount);
    }

    RhwStats st = analyzeRhwVertices(srcPtr, vCount, g_stream0Stride);
    bool is3D = classifyAs3D(st);
    if (g_dumpThisFrame) {
        logf("  DP  [%s] pt=%u prims=%u fvf=0x%x stride=%u zEn=%u zWr=%u aB=%u(%u/%u) aT=%u cull=%u stEn=%u sx=[%.1f..%.1f] sy=[%.1f..%.1f] sz=[%.5f..%.5f] rhw=[%.6f..%.6f] t0=%p\n",
             is3D ? "3D" : "UI", primType, primCount, g_currentFVF, g_stream0Stride,
             g_rsZEnable, g_rsZWriteEnable, g_rsAlphaBlend, g_rsSrcBlend, g_rsDstBlend, g_rsAlphaTest, g_rsCullMode, g_rsStencilEnable,
             st.minSx, st.maxSx, st.minSy, st.maxSy, st.minSz, st.maxSz, st.minRhw, st.maxRhw, g_tex0);
    }
    if (!is3D || !ensureInvVP()) {
        ++g_rhwUiFrame;
        return g_origDrawPrimitive(self, primType, startVertex, primCount);
    }

    ++g_rhwUnprojFrame;
    UINT newStride = 0;
    unprojectVertices(srcPtr, vCount, g_stream0Stride, g_tmpVerts, newStride);

    DWORD newFVF = (g_currentFVF & ~D3DFVF_XYZRHW) | D3DFVF_XYZ;
    g_origSetTransform(self, D3DTS_WORLD, &g_identity);
    g_origSetTransform(self, D3DTS_VIEW, &g_last3DView);
    g_origSetTransform(self, D3DTS_PROJECTION, &g_last3DProj);
    g_origSetRenderState(self, D3DRS_LIGHTING, 0);
    g_origSetVertexShader(self, newFVF);

    HRESULT hr = g_origDrawPrimitiveUP(self, primType, primCount, g_tmpVerts.data(), newStride);

    // Restore D3D8 state (DrawPrimitiveUP unbinds stream 0)
    g_origSetVertexShader(self, g_currentFVF);
    g_origSetRenderState(self, D3DRS_LIGHTING, g_rsLighting);
    restoreWorldView(self);
    g_origSetTransform(self, D3DTS_PROJECTION, &g_proj);
    g_origSetStreamSource(self, 0, g_stream0VB, g_stream0Stride);
    return hr;
}

static HRESULT STDMETHODCALLTYPE Hook_DrawPrimitiveUP(void* self, DWORD primType, UINT primCount, const void* pData, UINT stride) {
    record3DCameraIfApplicable();
    if (!(g_currentFVF & D3DFVF_XYZRHW) || primCount == 0 || !pData || stride < 16) {
        return g_origDrawPrimitiveUP(self, primType, primCount, pData, stride);
    }

    ++g_rhwTotalFrame;
    UINT vCount = primToVertexCount(primType, primCount);
    const uint8_t* srcPtr = reinterpret_cast<const uint8_t*>(pData);
    RhwStats st = analyzeRhwVertices(srcPtr, vCount, stride);
    bool is3D = classifyAs3D(st);
    if (g_dumpThisFrame) {
        logf("  DPUP[%s] pt=%u prims=%u fvf=0x%x stride=%u zEn=%u zWr=%u aB=%u(%u/%u) aT=%u cull=%u sx=[%.1f..%.1f] sy=[%.1f..%.1f] sz=[%.5f..%.5f] rhw=[%.6f..%.6f] t0=%p\n",
             is3D ? "3D" : "UI", primType, primCount, g_currentFVF, stride,
             g_rsZEnable, g_rsZWriteEnable, g_rsAlphaBlend, g_rsSrcBlend, g_rsDstBlend, g_rsAlphaTest, g_rsCullMode,
             st.minSx, st.maxSx, st.minSy, st.maxSy, st.minSz, st.maxSz, st.minRhw, st.maxRhw, g_tex0);
    }
    if (!is3D || !ensureInvVP()) {
        ++g_rhwUiFrame;
        return g_origDrawPrimitiveUP(self, primType, primCount, pData, stride);
    }

    ++g_rhwUnprojFrame;
    UINT newStride = 0;
    unprojectVertices(srcPtr, vCount, stride, g_tmpVerts, newStride);

    DWORD newFVF = (g_currentFVF & ~D3DFVF_XYZRHW) | D3DFVF_XYZ;
    g_origSetTransform(self, D3DTS_WORLD, &g_identity);
    g_origSetTransform(self, D3DTS_VIEW, &g_last3DView);
    g_origSetTransform(self, D3DTS_PROJECTION, &g_last3DProj);
    g_origSetRenderState(self, D3DRS_LIGHTING, 0);
    g_origSetVertexShader(self, newFVF);

    HRESULT hr = g_origDrawPrimitiveUP(self, primType, primCount, g_tmpVerts.data(), newStride);

    g_origSetVertexShader(self, g_currentFVF);
    g_origSetRenderState(self, D3DRS_LIGHTING, g_rsLighting);
    restoreWorldView(self);
    g_origSetTransform(self, D3DTS_PROJECTION, &g_proj);
    return hr;
}

static HRESULT STDMETHODCALLTYPE Hook_DrawIndexedPrimitive(void* self, DWORD primType, UINT minIndex, UINT numVertices, UINT startIndex, UINT primCount) {
    if (g_skipMirrorPassEnabled && g_seenStencilClearThisFrame) {
        bool isNoOp = isColorNoOpBlend();
        // The 3D XYZ stencil-mask polygon drawn right after CLEAR(STENCIL) IS the actual physical mirror surface!
        // Instead of leaving an open hole in the bathroom wall, render it as an opaque 3D mesh with our unique sentinel texture
        // so RTX Remix can replace its material hash with a real path-traced mirror (metallic=1, roughness=0)!
        if (isNoOp && !g_inMirrorPass && (g_currentFVF & D3DFVF_XYZ) && !(g_currentFVF & D3DFVF_XYZRHW)) {
            void* mtex = ensureMirrorTexture(self);
            // Compute world-space plane of the mirror surface so we can skip Core Design's coplanar 2001 mirror-glass XYZRHW overlay
            // (which otherwise Z-fights with our path-traced mirror every frame).
            float minVz = 1e30f, maxVz = -1e30f, minVx = 1e30f, maxVx = -1e30f, minVy = 1e30f, maxVy = -1e30f;
            {
                std::lock_guard<std::mutex> lk(g_mtx);
                auto vit = g_vbMap.find(g_stream0VB);
                auto iit = g_ibMap.find(g_indicesIB);
                if (vit != g_vbMap.end() && g_stream0Stride >= 12) {
                    const uint8_t* vd = vit->second.data.data();
                    size_t vsz = vit->second.data.size();
                    if (g_dumpThisFrame) {
                        D3DMATRIX wv = mul4x4(g_world, g_realFrameView);
                        for (UINT i = 0; i < numVertices; ++i) {
                            size_t off = (size_t)(g_baseVertexIndex + minIndex + i) * g_stream0Stride;
                            if (off + 12 > vsz) break;
                            const float* p = reinterpret_cast<const float*>(vd + off);
                            float vx = p[0]*wv.m[0][0] + p[1]*wv.m[1][0] + p[2]*wv.m[2][0] + wv.m[3][0];
                            float vy = p[0]*wv.m[0][1] + p[1]*wv.m[1][1] + p[2]*wv.m[2][1] + wv.m[3][1];
                            float vz = p[0]*wv.m[0][2] + p[1]*wv.m[1][2] + p[2]*wv.m[2][2] + wv.m[3][2];
                            if (vx < minVx) minVx = vx; if (vx > maxVx) maxVx = vx;
                            if (vy < minVy) minVy = vy; if (vy > maxVy) maxVy = vy;
                            if (vz < minVz) minVz = vz; if (vz > maxVz) maxVz = vz;
                        }
                    }
                    if (iit != g_ibMap.end() && primType == D3DPT_TRIANGLELIST && primCount > 0) {
                        const uint8_t* id = iit->second.data.data();
                        size_t isz = iit->second.data.size();
                        bool is32 = (iit->second.formatOrFvf == D3DFMT_INDEX32);
                        size_t elemSz = is32 ? 4 : 2;
                        double bestLen2 = 0.0;
                        double bnx = 0.0, bny = 0.0, bnz = 1.0, bd = 0.0;
                        auto xformWorld = [&](UINT vIdx, double out[3]) -> bool {
                            size_t off = (size_t)(g_baseVertexIndex + vIdx) * g_stream0Stride;
                            if (off + 12 > vsz) return false;
                            const float* p = reinterpret_cast<const float*>(vd + off);
                            out[0] = p[0]*g_world.m[0][0] + p[1]*g_world.m[1][0] + p[2]*g_world.m[2][0] + g_world.m[3][0];
                            out[1] = p[0]*g_world.m[0][1] + p[1]*g_world.m[1][1] + p[2]*g_world.m[2][1] + g_world.m[3][1];
                            out[2] = p[0]*g_world.m[0][2] + p[1]*g_world.m[1][2] + p[2]*g_world.m[2][2] + g_world.m[3][2];
                            return true;
                        };
                        for (UINT t = 0; t < primCount; ++t) {
                            size_t ioff = (size_t)(startIndex + t * 3) * elemSz;
                            if (ioff + 3 * elemSz > isz) break;
                            UINT i0 = is32 ? reinterpret_cast<const uint32_t*>(id + ioff)[0] : reinterpret_cast<const uint16_t*>(id + ioff)[0];
                            UINT i1 = is32 ? reinterpret_cast<const uint32_t*>(id + ioff)[1] : reinterpret_cast<const uint16_t*>(id + ioff)[1];
                            UINT i2 = is32 ? reinterpret_cast<const uint32_t*>(id + ioff)[2] : reinterpret_cast<const uint16_t*>(id + ioff)[2];
                            double p0[3], p1[3], p2[3];
                            if (!xformWorld(i0, p0) || !xformWorld(i1, p1) || !xformWorld(i2, p2)) continue;
                            double e1[3] = {p1[0]-p0[0], p1[1]-p0[1], p1[2]-p0[2]};
                            double e2[3] = {p2[0]-p0[0], p2[1]-p0[1], p2[2]-p0[2]};
                            double cx = e1[1]*e2[2] - e1[2]*e2[1];
                            double cy = e1[2]*e2[0] - e1[0]*e2[2];
                            double cz = e1[0]*e2[1] - e1[1]*e2[0];
                            double len2 = cx*cx + cy*cy + cz*cz;
                            if (len2 > bestLen2) {
                                bestLen2 = len2;
                                double invL = 1.0 / sqrt(len2);
                                bnx = cx * invL; bny = cy * invL; bnz = cz * invL;
                                bd = -(bnx*p0[0] + bny*p0[1] + bnz*p0[2]);
                            }
                        }
                        if (bestLen2 > 1e-6) {
                            g_mirrorPlaneNx = (float)bnx;
                            g_mirrorPlaneNy = (float)bny;
                            g_mirrorPlaneNz = (float)bnz;
                            g_mirrorPlaneD  = (float)bd;
                            g_hasMirrorPlaneThisFrame = true;
                        }
                    }
                }
            }
            if (g_dumpThisFrame && g_dumpLinesThisFrame < 400) {
                ++g_dumpLinesThisFrame;
                logf("  DIP [MIRROR-SURFACE] pt=%u prims=%u fvf=0x%x cull=%u cw=0x%x zF=%u mtex=%p vx=[%.1f..%.1f] vy=[%.1f..%.1f] vz=[%.1f..%.1f] plane=(%.3f,%.3f,%.3f,%.1f)\n",
                     primType, primCount, g_currentFVF, g_rsCullMode, g_rsColorWriteEnable, g_rsZFunc, mtex, minVx, maxVx, minVy, maxVy, minVz, maxVz,
                     g_mirrorPlaneNx, g_mirrorPlaneNy, g_mirrorPlaneNz, g_mirrorPlaneD);
            }
            g_origSetRenderState(self, D3DRS_COLORWRITEENABLE, 0xF);
            g_origSetRenderState(self, D3DRS_CULLMODE, 1); // D3DCULL_NONE (double-sided)
            g_origSetRenderState(self, D3DRS_ALPHABLENDENABLE, 0);
            g_origSetRenderState(self, D3DRS_ALPHATESTENABLE, 0);
            g_origSetRenderState(self, D3DRS_ZENABLE, 1);
            g_origSetRenderState(self, D3DRS_ZWRITEENABLE, 1);
            g_origSetRenderState(self, D3DRS_ZFUNC, 4); // D3DCMP_LESSEQUAL
            g_origSetRenderState(self, D3DRS_STENCILENABLE, 0);
            g_origSetRenderState(self, D3DRS_LIGHTING, 0);
            if (mtex) {
                g_origSetTexture(self, 0, mtex);
                g_origSetTexture(self, 1, nullptr);
                if (g_origSetTextureStageState) {
                    g_origSetTextureStageState(self, 0, D3DTSS_COLOROP, D3DTOP_SELECTARG1);
                    g_origSetTextureStageState(self, 0, D3DTSS_COLORARG1, D3DTA_TEXTURE);
                    g_origSetTextureStageState(self, 0, D3DTSS_ALPHAOP, D3DTOP_SELECTARG1);
                    g_origSetTextureStageState(self, 0, D3DTSS_ALPHAARG1, D3DTA_TEXTURE);
                }
            }
            HRESULT hr = g_origDrawIndexedPrimitive(self, primType, minIndex, numVertices, startIndex, primCount);
            if (mtex) {
                if (g_origSetTextureStageState) {
                    g_origSetTextureStageState(self, 0, D3DTSS_COLOROP, g_tss0ColorOp);
                    g_origSetTextureStageState(self, 0, D3DTSS_COLORARG1, g_tss0ColorArg1);
                    g_origSetTextureStageState(self, 0, D3DTSS_ALPHAOP, g_tss0AlphaOp);
                    g_origSetTextureStageState(self, 0, D3DTSS_ALPHAARG1, g_tss0AlphaArg1);
                }
                g_origSetTexture(self, 0, g_tex0);
                g_origSetTexture(self, 1, g_tex1);
            }
            g_origSetRenderState(self, D3DRS_LIGHTING, g_rsLighting);
            g_origSetRenderState(self, D3DRS_STENCILENABLE, g_rsStencilEnable);
            g_origSetRenderState(self, D3DRS_ZFUNC, g_rsZFunc);
            g_origSetRenderState(self, D3DRS_ZWRITEENABLE, g_rsZWriteEnable);
            g_origSetRenderState(self, D3DRS_ZENABLE, g_rsZEnable);
            g_origSetRenderState(self, D3DRS_ALPHATESTENABLE, g_rsAlphaTest);
            g_origSetRenderState(self, D3DRS_ALPHABLENDENABLE, g_rsAlphaBlend);
            g_origSetRenderState(self, D3DRS_CULLMODE, g_rsCullMode);
            g_origSetRenderState(self, D3DRS_COLORWRITEENABLE, g_rsColorWriteEnable);
            return hr;
        }
        bool skipMirror = g_inMirrorPass || ((g_currentFVF & D3DFVF_XYZ) && g_rsStencilEnable != 0);
        // Anti-culling for real path-traced mirror reflections:
        // Project Eden CPU-frustum-culls behind-the-camera dynamic objects (e.g. the spinning bathroom vent fan!) from Pass 1,
        // only submitting them in Pass 2 (V_mirror) with their TRUE world-space D3DTS_WORLD matrices.
        // Deduplicate against Pass 1 so we skip already-drawn meshes (zero Z-fighting), while submitting
        // behind-the-camera-only meshes in real world space so our path-traced mirror reflects them accurately!
        if (!isNoOp && g_inMirrorPass && !g_inMirrorIdView && g_hasRealFrameView &&
            (g_currentFVF & D3DFVF_XYZ) && !(g_currentFVF & D3DFVF_XYZRHW)) {
            uint64_t key = makeDrawKey(g_currentFVF, primCount, g_tex0, g_tex1, g_world);
            auto it = g_pass1DrawCounts.find(key);
            if (it != g_pass1DrawCounts.end() && it->second > 0) {
                --(it->second);
                ++g_mirrorSkipFrame;
                return S_OK;
            }
            // This mesh was frustum-culled in Pass 1 — submit it in real world space with restored winding!
            ++g_mirrorExtraFrame;
            DWORD restoredCull = (g_rsCullMode == 3) ? 2 : ((g_rsCullMode == 2) ? 3 : g_rsCullMode);
            if (g_dumpThisFrame && g_dumpLinesThisFrame < 400) {
                ++g_dumpLinesThisFrame;
                float wx = g_world.m[3][0], wy = g_world.m[3][1], wz = g_world.m[3][2];
                float vx = wx*g_realFrameView.m[0][0] + wy*g_realFrameView.m[1][0] + wz*g_realFrameView.m[2][0] + g_realFrameView.m[3][0];
                float vy = wx*g_realFrameView.m[0][1] + wy*g_realFrameView.m[1][1] + wz*g_realFrameView.m[2][1] + g_realFrameView.m[3][1];
                float vz = wx*g_realFrameView.m[0][2] + wy*g_realFrameView.m[1][2] + wz*g_realFrameView.m[2][2] + g_realFrameView.m[3][2];
                logf("  DIP [MIRROR-EXTRA] pt=%u prims=%u fvf=0x%x aB=%u(%u/%u) cull=%u->%u wT=(%.1f,%.1f,%.1f) vO=(%.1f,%.1f,%.1f) t0=%p\n",
                     primType, primCount, g_currentFVF, g_rsAlphaBlend, g_rsSrcBlend, g_rsDstBlend,
                     g_rsCullMode, restoredCull, wx, wy, wz, vx, vy, vz, g_tex0);
            }
            g_origSetTransform(self, D3DTS_WORLD, &g_world);
            g_origSetTransform(self, D3DTS_VIEW, &g_realFrameView);
            g_origSetRenderState(self, D3DRS_STENCILENABLE, 0);
            g_origSetRenderState(self, D3DRS_CULLMODE, restoredCull);
            HRESULT hr = g_origDrawIndexedPrimitive(self, primType, minIndex, numVertices, startIndex, primCount);
            g_origSetRenderState(self, D3DRS_CULLMODE, g_rsCullMode);
            g_origSetRenderState(self, D3DRS_STENCILENABLE, g_rsStencilEnable);
            return hr;
        }
        if (isNoOp || skipMirror) {
            ++g_mirrorSkipFrame;
            if (g_dumpThisFrame && g_dumpLinesThisFrame < 400 && (isNoOp || (g_currentFVF & D3DFVF_XYZRHW))) {
                ++g_dumpLinesThisFrame;
                logf("  DIP [SKIP-%s] pt=%u prims=%u fvf=0x%x aB=%u(%u/%u) cull=%u stEn=%u\n",
                     isNoOp ? "NOOP" : "MIRROR-RHW",
                     primType, primCount, g_currentFVF, g_rsAlphaBlend, g_rsSrcBlend, g_rsDstBlend, g_rsCullMode, g_rsStencilEnable);
            }
            return S_OK;
        }
    }
    record3DCameraIfApplicable();
    if (!(g_currentFVF & D3DFVF_XYZRHW) || primCount == 0 || !g_stream0VB || !g_indicesIB || g_stream0Stride < 16) {
        if (g_currentFVF & D3DFVF_XYZ) {
            ++g_xyzTotalFrame;
            if (!g_seenStencilClearThisFrame && !g_viewIsIdentity) {
                g_pass1DrawCounts[makeDrawKey(g_currentFVF, primCount, g_tex0, g_tex1, g_world)]++;
            }
            if (g_dumpThisFrame && g_dumpLinesThisFrame < 400) {
                ++g_dumpLinesThisFrame;
                float wx = g_world.m[3][0], wy = g_world.m[3][1], wz = g_world.m[3][2];
                float vx = wx*g_realFrameView.m[0][0] + wy*g_realFrameView.m[1][0] + wz*g_realFrameView.m[2][0] + g_realFrameView.m[3][0];
                float vy = wx*g_realFrameView.m[0][1] + wy*g_realFrameView.m[1][1] + wz*g_realFrameView.m[2][1] + g_realFrameView.m[3][1];
                float vz = wx*g_realFrameView.m[0][2] + wy*g_realFrameView.m[1][2] + wz*g_realFrameView.m[2][2] + g_realFrameView.m[3][2];
                logf("  DIP [XYZ%s] pt=%u prims=%u fvf=0x%x zEn=%u zWr=%u aB=%u(%u/%u) aT=%u cull=%u stEn=%u wT=(%.1f,%.1f,%.1f) vO=(%.1f,%.1f,%.1f) t0=%p t1=%p\n",
                     g_viewIsIdentity ? "|IDV" : "",
                     primType, primCount, g_currentFVF, g_rsZEnable, g_rsZWriteEnable,
                     g_rsAlphaBlend, g_rsSrcBlend, g_rsDstBlend, g_rsAlphaTest, g_rsCullMode, g_rsStencilEnable,
                     wx, wy, wz, vx, vy, vz, g_tex0, g_tex1);
            }
        }
        return g_origDrawIndexedPrimitive(self, primType, minIndex, numVertices, startIndex, primCount);
    }

    ++g_rhwTotalFrame;
    UINT idxCount = primToVertexCount(primType, primCount);
    if (idxCount == 0) {
        ++g_rhwUiFrame;
        return g_origDrawIndexedPrimitive(self, primType, minIndex, numVertices, startIndex, primCount);
    }

    // Grab shadow VB & IB pointers
    const uint8_t* vbData = nullptr;
    size_t vbBytes = 0;
    const uint8_t* ibData = nullptr;
    size_t ibBytes = 0;
    DWORD ibFmt = D3DFMT_INDEX16;
    {
        std::lock_guard<std::mutex> lk(g_mtx);
        auto vit = g_vbMap.find(g_stream0VB);
        auto iit = g_ibMap.find(g_indicesIB);
        if (vit != g_vbMap.end() && iit != g_ibMap.end()) {
            vbData = vit->second.data.data();
            vbBytes = vit->second.data.size();
            ibData = iit->second.data.data();
            ibBytes = iit->second.data.size();
            ibFmt = iit->second.formatOrFvf;
        }
    }

    UINT idxElemSize = (ibFmt == D3DFMT_INDEX32) ? 4 : 2;
    if (!vbData || !ibData || (size_t)(startIndex + idxCount) * idxElemSize > ibBytes) {
        ++g_rhwUiFrame;
        return g_origDrawIndexedPrimitive(self, primType, minIndex, numVertices, startIndex, primCount);
    }

    // Compute exact referenced vertex range from the index slice
    UINT actualMin = 0xFFFFFFFFu, actualMax = 0;
    if (ibFmt == D3DFMT_INDEX16) {
        const uint16_t* idx16 = reinterpret_cast<const uint16_t*>(ibData) + startIndex;
        for (UINT i = 0; i < idxCount; ++i) {
            UINT v = idx16[i];
            if (v < actualMin) actualMin = v;
            if (v > actualMax) actualMax = v;
        }
    } else {
        const uint32_t* idx32 = reinterpret_cast<const uint32_t*>(ibData) + startIndex;
        for (UINT i = 0; i < idxCount; ++i) {
            UINT v = idx32[i];
            if (v < actualMin) actualMin = v;
            if (v > actualMax) actualMax = v;
        }
    }

    UINT baseMin = g_baseVertexIndex + actualMin;
    UINT baseMax = g_baseVertexIndex + actualMax;
    UINT spanCount = (baseMax >= baseMin) ? (baseMax - baseMin + 1) : 0;
    if (spanCount == 0 || (size_t)(baseMax + 1) * g_stream0Stride > vbBytes) {
        ++g_rhwUiFrame;
        return g_origDrawIndexedPrimitive(self, primType, minIndex, numVertices, startIndex, primCount);
    }

    const uint8_t* srcBase = vbData + (size_t)baseMin * g_stream0Stride;
    RhwStats st = analyzeRhwVertices(srcBase, spanCount, g_stream0Stride);
    bool is3D = classifyAs3D(st);
    if (g_dumpThisFrame) {
        logf("  DIP [%s] pt=%u prims=%u vSpan=%u fvf=0x%x stride=%u zEn=%u zWr=%u aB=%u(%u/%u) aT=%u cull=%u sx=[%.1f..%.1f] sy=[%.1f..%.1f] sz=[%.5f..%.5f] rhw=[%.6f..%.6f] t0=%p\n",
             is3D ? "3D" : "UI", primType, primCount, spanCount, g_currentFVF, g_stream0Stride,
             g_rsZEnable, g_rsZWriteEnable, g_rsAlphaBlend, g_rsSrcBlend, g_rsDstBlend, g_rsAlphaTest, g_rsCullMode,
             st.minSx, st.maxSx, st.minSy, st.maxSy, st.minSz, st.maxSz, st.minRhw, st.maxRhw, g_tex0);
    }
    if (!is3D || !ensureInvVP()) {
        ++g_rhwUiFrame;
        return g_origDrawIndexedPrimitive(self, primType, minIndex, numVertices, startIndex, primCount);
    }

    ++g_rhwUnprojFrame;
    UINT newStride = 0;
    unprojectVertices(srcBase, spanCount, g_stream0Stride, g_tmpVerts, newStride);

    // Skip coplanar transparent mirror-glass glaze overlays lying directly on our path-traced mirror plane
    // (otherwise their screen-clipped XYZRHW quads Z-fight violently with the mirror every frame).
    if (g_skipMirrorPassEnabled && g_hasMirrorPlaneThisFrame && g_rsAlphaBlend != 0 && g_rsZWriteEnable == 0 && newStride >= 12) {
        float maxDist = 0.0f;
        for (UINT i = 0; i < spanCount; ++i) {
            const float* p = reinterpret_cast<const float*>(g_tmpVerts.data() + (size_t)i * newStride);
            float d = fabsf(g_mirrorPlaneNx * p[0] + g_mirrorPlaneNy * p[1] + g_mirrorPlaneNz * p[2] + g_mirrorPlaneD);
            if (d > maxDist) maxDist = d;
        }
        if (maxDist < 1.5f) {
            ++g_mirrorSkipFrame;
            if (g_dumpThisFrame) {
                logf("  DIP [SKIP-MIRROR-OVERLAY] prims=%u vSpan=%u maxPlaneDist=%.4f t0=%p\n",
                     primCount, spanCount, maxDist, g_tex0);
            }
            return S_OK;
        }
    }

    const void* outIdxPtr = nullptr;
    if (ibFmt == D3DFMT_INDEX16) {
        g_tmpIdx16.resize(idxCount);
        const uint16_t* idx16 = reinterpret_cast<const uint16_t*>(ibData) + startIndex;
        for (UINT i = 0; i < idxCount; ++i) g_tmpIdx16[i] = (uint16_t)(idx16[i] - actualMin);
        outIdxPtr = g_tmpIdx16.data();
    } else {
        g_tmpIdx32.resize(idxCount);
        const uint32_t* idx32 = reinterpret_cast<const uint32_t*>(ibData) + startIndex;
        for (UINT i = 0; i < idxCount; ++i) g_tmpIdx32[i] = idx32[i] - actualMin;
        outIdxPtr = g_tmpIdx32.data();
    }

    DWORD newFVF = (g_currentFVF & ~D3DFVF_XYZRHW) | D3DFVF_XYZ;
    g_origSetTransform(self, D3DTS_WORLD, &g_identity);
    g_origSetTransform(self, D3DTS_VIEW, &g_last3DView);
    g_origSetTransform(self, D3DTS_PROJECTION, &g_last3DProj);
    g_origSetRenderState(self, D3DRS_LIGHTING, 0);
    g_origSetVertexShader(self, newFVF);

    HRESULT hr = g_origDrawIndexedPrimitiveUP(self, primType, 0, spanCount, primCount,
                                              outIdxPtr, ibFmt, g_tmpVerts.data(), newStride);

    // Restore D3D8 state (DrawIndexedPrimitiveUP unbinds stream 0 and indices!)
    g_origSetVertexShader(self, g_currentFVF);
    g_origSetRenderState(self, D3DRS_LIGHTING, g_rsLighting);
    restoreWorldView(self);
    g_origSetTransform(self, D3DTS_PROJECTION, &g_proj);
    g_origSetStreamSource(self, 0, g_stream0VB, g_stream0Stride);
    g_origSetIndices(self, g_indicesIB, g_baseVertexIndex);
    return hr;
}

static HRESULT STDMETHODCALLTYPE Hook_CreateDevice(
    void* self, UINT adapter, DWORD deviceType, HWND hFocusWindow,
    DWORD behaviorFlags, D3DPRESENT_PARAMETERS8* pPP, void** ppDev)
{
    HRESULT hr = g_origCreateDevice(self, adapter, deviceType, hFocusWindow, behaviorFlags, pPP, ppDev);
    if (SUCCEEDED(hr) && ppDev && *ppDev) {
        if (pPP && pPP->BackBufferWidth > 0 && pPP->BackBufferHeight > 0) {
            g_vp = {0, 0, pPP->BackBufferWidth, pPP->BackBufferHeight, 0.0f, 1.0f};
        }
        void** vtbl = *reinterpret_cast<void***>(*ppDev);
        std::lock_guard<std::mutex> lk(g_mtx);
        if (g_hookedVtables.insert(vtbl).second) {
            patchVtableSlot(vtbl, 14, (void*)Hook_Reset,                 (void**)&g_origReset);
            patchVtableSlot(vtbl, 15, (void*)Hook_Present,               (void**)&g_origPresent);
            g_origCreateTexture = reinterpret_cast<PFN_CreateTexture>(vtbl[20]);
            patchVtableSlot(vtbl, 23, (void*)Hook_CreateVertexBuffer,    (void**)&g_origCreateVB);
            patchVtableSlot(vtbl, 24, (void*)Hook_CreateIndexBuffer,     (void**)&g_origCreateIB);
            patchVtableSlot(vtbl, 36, (void*)Hook_Clear,                 (void**)&g_origClear);
            patchVtableSlot(vtbl, 37, (void*)Hook_SetTransform,          (void**)&g_origSetTransform);
            patchVtableSlot(vtbl, 40, (void*)Hook_SetViewport,           (void**)&g_origSetViewport);
            patchVtableSlot(vtbl, 50, (void*)Hook_SetRenderState,        (void**)&g_origSetRenderState);
            patchVtableSlot(vtbl, 61, (void*)Hook_SetTexture,            (void**)&g_origSetTexture);
            patchVtableSlot(vtbl, 63, (void*)Hook_SetTextureStageState,  (void**)&g_origSetTextureStageState);
            patchVtableSlot(vtbl, 70, (void*)Hook_DrawPrimitive,         (void**)&g_origDrawPrimitive);
            patchVtableSlot(vtbl, 71, (void*)Hook_DrawIndexedPrimitive,  (void**)&g_origDrawIndexedPrimitive);
            patchVtableSlot(vtbl, 72, (void*)Hook_DrawPrimitiveUP,       (void**)&g_origDrawPrimitiveUP);
            patchVtableSlot(vtbl, 76, (void*)Hook_SetVertexShader,       (void**)&g_origSetVertexShader);
            patchVtableSlot(vtbl, 83, (void*)Hook_SetStreamSource,       (void**)&g_origSetStreamSource);
            patchVtableSlot(vtbl, 85, (void*)Hook_SetIndices,            (void**)&g_origSetIndices);
            // Save DrawIndexedPrimitiveUP directly (we call it without needing to hook it)
            g_origDrawIndexedPrimitiveUP = reinterpret_cast<PFN_DrawIndexedPrimitiveUP>(vtbl[73]);
        }
        logf("IDirect3DDevice8 hooked! BackBuffer=%ux%u\n", g_vp.Width, g_vp.Height);
    }
    return hr;
}

static bool loadBackend() {
    if (g_pfnDirect3DCreate8) return true;
    char path[MAX_PATH] = {};
    GetModuleFileNameA(g_hSelf, path, MAX_PATH);
    char* slash = strrchr(path, '\\');
    if (slash) strcpy(slash + 1, "d3d8to9.dll");
    else strcpy(path, "d3d8to9.dll");
    g_hRealD3D8 = LoadLibraryA(path);
    if (!g_hRealD3D8) return false;
    g_pfnDirect3DCreate8 = reinterpret_cast<PFN_Direct3DCreate8>(GetProcAddress(g_hRealD3D8, "Direct3DCreate8"));
    return g_pfnDirect3DCreate8 != nullptr;
}

static int g_regHookCount = 0;
static void queryRemixAdapterInfo(void* d3d8);

extern "C" void* WINAPI Direct3DCreate8(UINT SDKVersion) {
    if (!loadBackend()) return nullptr;
    logf("Direct3DCreate8(SDK=%u): ADVAPI32 registry isolation hooks active (%d/6)\n", SDKVersion, g_regHookCount);
    void* d3d8 = g_pfnDirect3DCreate8(SDKVersion);
    if (d3d8) {
        queryRemixAdapterInfo(d3d8);
        void** vtbl = *reinterpret_cast<void***>(d3d8);
        std::lock_guard<std::mutex> lk(g_mtx);
        if (g_hookedVtables.insert(vtbl).second) {
            patchVtableSlot(vtbl, 15, (void*)Hook_CreateDevice, (void**)&g_origCreateDevice);
        }
    }
    return d3d8;
}

// --- In-Memory Registry Overrides for Remix Isolation ---
// Both vanilla Project Eden and RTX Remix read HKCU\Software\Core Design\Project Eden\1.0\GfxHardware.
// Important engine details (verified from Eden.exe):
//  1. Eden.exe opens HKCU\...\GfxHardware BEFORE LoadLibraryA("d3d8") and caches its HKEY handle.
//  2. Eden.exe reads "GfxCard" (a 32-hex adapter GUID) from that cached handle and compares it against
//     IDirect3D8::GetAdapterIdentifier(0). Vanilla D3D8 and DXVK/Remix report DIFFERENT adapter GUIDs!
//     If "GfxCard" holds vanilla's GUID, Eden.exe bails out before reading HAL 888 and falls back to 1024x768 + DrawFog=1.
//  3. When loading HAL 888 settings, Eden.exe validates VendorID, DeviceID, and (Width, Height, Pixel, Refresh)
//     against EnumAdapterModes before reading DrawFog, TEXTURE_LIGHTMAP, etc.
// By dynamically querying Remix's adapter GUID/IDs/1080p refresh rate in Direct3DCreate8 and intercepting
// Eden.exe's ADVAPI32 registry calls in memory, Remix always gets clean 1920x1080 path-tracing-safe settings
// while vanilla's GfxCard and Windows Registry settings remain 100% untouched!

typedef LONG (WINAPI *PFN_RegOpenKeyA)(HKEY, LPCSTR, PHKEY);
typedef LONG (WINAPI *PFN_RegCreateKeyA)(HKEY, LPCSTR, PHKEY);
typedef LONG (WINAPI *PFN_RegCreateKeyExA)(HKEY, LPCSTR, DWORD, LPSTR, DWORD, REGSAM, LPSECURITY_ATTRIBUTES, PHKEY, LPDWORD);
typedef LONG (WINAPI *PFN_RegQueryValueExA)(HKEY, LPCSTR, LPDWORD, LPDWORD, LPBYTE, LPDWORD);
typedef LONG (WINAPI *PFN_RegSetValueExA)(HKEY, LPCSTR, DWORD, DWORD, const BYTE*, DWORD);
typedef LONG (WINAPI *PFN_RegCloseKey)(HKEY);

static PFN_RegOpenKeyA      g_origRegOpenKeyA      = nullptr;
static PFN_RegCreateKeyA    g_origRegCreateKeyA    = nullptr;
static PFN_RegCreateKeyExA  g_origRegCreateKeyExA  = nullptr;
static PFN_RegQueryValueExA g_origRegQueryValueExA = nullptr;
static PFN_RegSetValueExA   g_origRegSetValueExA   = nullptr;
static PFN_RegCloseKey      g_origRegCloseKey      = nullptr;

static std::mutex g_regMtx;
static std::unordered_set<HKEY> g_edenGfxKeys;
static bool  g_regHooksInstalled = false;
static bool  g_hasRemixAdapterInfo = false;
static char  g_remixAdapterGuidHex[33] = {};
static DWORD g_remixVendorId = 0;
static DWORD g_remixDeviceId = 0;
static bool  g_has1080pMode = false;
static DWORD g_remixBestRefresh = 0;

static void queryRemixAdapterInfo(void* d3d8) {
    if (!d3d8) return;
    void** vtbl = *reinterpret_cast<void***>(d3d8);
    auto pfnGetIdent = reinterpret_cast<PFN_D3D8_GetAdapterIdentifier>(vtbl[5]);
    auto pfnGetCount = reinterpret_cast<PFN_D3D8_GetAdapterModeCount>(vtbl[6]);
    auto pfnEnumMode = reinterpret_cast<PFN_D3D8_EnumAdapterModes>(vtbl[7]);
    auto pfnGetDisp  = reinterpret_cast<PFN_D3D8_GetAdapterDisplayMode>(vtbl[8]);

    D3DADAPTER_IDENTIFIER8 ident = {};
    if (FAILED(pfnGetIdent(d3d8, 0, 0, &ident))) return;

    char guidHex[33] = {};
    const uint8_t* rawGuid = reinterpret_cast<const uint8_t*>(&ident.DeviceIdentifier);
    for (int i = 0; i < 16; ++i) {
        sprintf(guidHex + i * 2, "%02X", rawGuid[i]);
    }
    guidHex[32] = '\0';

    D3DDISPLAYMODE8 disp = {};
    UINT desktopHz = 0;
    if (SUCCEEDED(pfnGetDisp(d3d8, 0, &disp))) {
        desktopHz = disp.RefreshRate;
    }

    UINT modeCount = pfnGetCount(d3d8, 0);
    bool found1080p = false;
    UINT bestHz = 0;
    for (UINT i = 0; i < modeCount; ++i) {
        D3DDISPLAYMODE8 m = {};
        if (SUCCEEDED(pfnEnumMode(d3d8, 0, i, &m))) {
            if (m.Width == 1920 && m.Height == 1080 && m.Format == D3DFMT_X8R8G8B8) {
                if (!found1080p) {
                    found1080p = true;
                    bestHz = m.RefreshRate;
                }
                if (desktopHz > 0 && m.RefreshRate == desktopHz) {
                    bestHz = m.RefreshRate;
                    break;
                }
                if (m.RefreshRate > bestHz) {
                    bestHz = m.RefreshRate;
                }
            }
        }
    }

    {
        std::lock_guard<std::mutex> lk(g_regMtx);
        memcpy(g_remixAdapterGuidHex, guidHex, sizeof(g_remixAdapterGuidHex));
        g_remixVendorId = ident.VendorId;
        g_remixDeviceId = ident.DeviceId;
        g_has1080pMode = found1080p;
        g_remixBestRefresh = bestHz;
        g_hasRemixAdapterInfo = true;
    }

    logf("  Remix adapter detected: GUID=%s VendorID=0x%04X(%u) DeviceID=0x%04X(%u) 1920x1080=%s@%uHz (desktop=%uHz, modes=%u)\n",
         guidHex, ident.VendorId, ident.VendorId, ident.DeviceId, ident.DeviceId,
         found1080p ? "yes" : "no", bestHz, desktopHz, modeCount);
}

static bool containsInsensitive(const char* hay, const char* needle) {
    if (!hay || !needle) return false;
    size_t nlen = strlen(needle);
    if (nlen == 0) return true;
    for (const char* p = hay; *p; ++p) {
        if (_strnicmp(p, needle, nlen) == 0) return true;
    }
    return false;
}

static bool lookupRemixRegistryOverride(const char* valueName, DWORD& outVal) {
    if (!valueName) return false;
    if (g_hasRemixAdapterInfo) {
        if (_stricmp(valueName, "VendorID") == 0) { outVal = g_remixVendorId; return true; }
        if (_stricmp(valueName, "DeviceID") == 0) { outVal = g_remixDeviceId; return true; }
    }
    if (g_has1080pMode) {
        if (_stricmp(valueName, "Width")   == 0) { outVal = 1920; return true; }
        if (_stricmp(valueName, "Height")  == 0) { outVal = 1080; return true; }
        if (_stricmp(valueName, "Pixel")   == 0) { outVal = 32;   return true; }
        if (_stricmp(valueName, "Refresh") == 0) { outVal = g_remixBestRefresh; return true; }
    }
    struct Entry { const char* name; DWORD value; };
    static const Entry kOverrides[] = {
        { "HWTNL",                        1 },
        { "OPTIONAL_DYNAMICLIGHTS",       1 },
        { "LastFrameEffects",             0 },
        { "TEXTURE_LIGHTMAP",             0 },
        { "TEXTURE_BUMP",                 0 },
        { "TEXTURE_ENVIROMENT",           0 }, // Core Design's original spelling in Eden.exe
        { "TEXTURE_CHARACTER_BUMP",       0 },
        { "TEXTURE_CHARACTER_ENVIROMENT", 0 },
        { "LEVELS",                       0 }, // Full-resolution textures (no mip downsample)
        { "Aspect_16_9",                  0 }, // Native Hor+ widescreen (avoids thin stretched characters)
        { "CharacterReduction",           65535 },
        { "DrawFog",                      0 }, // Disables 2-pass coplanar Z-fighting fog overlay
    };
    for (const auto& e : kOverrides) {
        if (_stricmp(valueName, e.name) == 0) {
            outVal = e.value;
            return true;
        }
    }
    return false;
}

static LONG serveStringOverride(const char* valueName, const char* strVal, LPDWORD lpType, LPBYTE lpData, LPDWORD lpcbData) {
    DWORD needed = static_cast<DWORD>(strlen(strVal) + 1);
    if (lpType) *lpType = REG_SZ;
    if (lpData) {
        if (lpcbData && *lpcbData < needed) {
            *lpcbData = needed;
            return ERROR_MORE_DATA;
        }
        memcpy(lpData, strVal, needed);
        logf("  REG [OVERRIDE-READ] %s = \"%s\"\n", valueName, strVal);
    }
    if (lpcbData) *lpcbData = needed;
    return ERROR_SUCCESS;
}

static void trackIfGfxKey(HKEY parent, LPCSTR subKey, HKEY result) {
    if (!result) return;
    std::lock_guard<std::mutex> lk(g_regMtx);
    bool parentTracked = (g_edenGfxKeys.find(parent) != g_edenGfxKeys.end());
    bool matchesGuid = g_hasRemixAdapterInfo && subKey && containsInsensitive(subKey, g_remixAdapterGuidHex);
    if (parentTracked || matchesGuid || containsInsensitive(subKey, "GfxHardware") || containsInsensitive(subKey, "HAL ")) {
        g_edenGfxKeys.insert(result);
    }
}

static LONG WINAPI Hook_RegOpenKeyA(HKEY hKey, LPCSTR lpSubKey, PHKEY phkResult) {
    LONG rc = g_origRegOpenKeyA(hKey, lpSubKey, phkResult);
    if (rc == ERROR_SUCCESS && phkResult) {
        trackIfGfxKey(hKey, lpSubKey, *phkResult);
    }
    return rc;
}

static LONG WINAPI Hook_RegCreateKeyA(HKEY hKey, LPCSTR lpSubKey, PHKEY phkResult) {
    LONG rc = g_origRegCreateKeyA(hKey, lpSubKey, phkResult);
    if (rc == ERROR_SUCCESS && phkResult) {
        trackIfGfxKey(hKey, lpSubKey, *phkResult);
    }
    return rc;
}

static LONG WINAPI Hook_RegCreateKeyExA(
    HKEY hKey, LPCSTR lpSubKey, DWORD Reserved, LPSTR lpClass, DWORD dwOptions,
    REGSAM samDesired, LPSECURITY_ATTRIBUTES lpSecurityAttributes, PHKEY phkResult, LPDWORD lpdwDisposition)
{
    LONG rc = g_origRegCreateKeyExA(hKey, lpSubKey, Reserved, lpClass, dwOptions, samDesired, lpSecurityAttributes, phkResult, lpdwDisposition);
    if (rc == ERROR_SUCCESS && phkResult) {
        trackIfGfxKey(hKey, lpSubKey, *phkResult);
    }
    return rc;
}

static LONG WINAPI Hook_RegCloseKey(HKEY hKey) {
    {
        std::lock_guard<std::mutex> lk(g_regMtx);
        g_edenGfxKeys.erase(hKey);
    }
    return g_origRegCloseKey(hKey);
}

static LONG WINAPI Hook_RegQueryValueExA(HKEY hKey, LPCSTR lpValueName, LPDWORD lpReserved, LPDWORD lpType, LPBYTE lpData, LPDWORD lpcbData) {
    if (lpValueName && _stricmp(lpValueName, "GfxCard") == 0) {
        char guidCopy[33] = {};
        bool haveGuid = false;
        {
            std::lock_guard<std::mutex> lk(g_regMtx);
            if (g_hasRemixAdapterInfo) {
                // Eden.exe opens HKCU\...\GfxHardware before loading d3d8.dll, so record its HKEY here.
                g_edenGfxKeys.insert(hKey);
                memcpy(guidCopy, g_remixAdapterGuidHex, sizeof(guidCopy));
                haveGuid = true;
            }
        }
        if (haveGuid) {
            return serveStringOverride(lpValueName, guidCopy, lpType, lpData, lpcbData);
        }
    }

    bool isGfx = false;
    {
        std::lock_guard<std::mutex> lk(g_regMtx);
        isGfx = (g_edenGfxKeys.find(hKey) != g_edenGfxKeys.end());
    }
    if (isGfx && lpValueName && _stricmp(lpValueName, "D3DDevice") == 0) {
        return serveStringOverride(lpValueName, "HAL 888", lpType, lpData, lpcbData);
    }

    DWORD overrideVal = 0;
    if (isGfx && lookupRemixRegistryOverride(lpValueName, overrideVal)) {
        if (lpType) *lpType = REG_DWORD;
        if (lpData) {
            if (lpcbData && *lpcbData < sizeof(DWORD)) {
                *lpcbData = sizeof(DWORD);
                return ERROR_MORE_DATA;
            }
            memcpy(lpData, &overrideVal, sizeof(DWORD));
            logf("  REG [OVERRIDE-READ] %s = %u\n", lpValueName, overrideVal);
        }
        if (lpcbData) *lpcbData = sizeof(DWORD);
        return ERROR_SUCCESS;
    }
    return g_origRegQueryValueExA(hKey, lpValueName, lpReserved, lpType, lpData, lpcbData);
}

static LONG WINAPI Hook_RegSetValueExA(HKEY hKey, LPCSTR lpValueName, DWORD Reserved, DWORD dwType, const BYTE* lpData, DWORD cbData) {
    if (lpValueName && _stricmp(lpValueName, "GfxCard") == 0) {
        // Never overwrite vanilla Project Eden's active GfxCard adapter GUID in HKCU
        logf("  REG [BLOCKED-WRITE] GfxCard (preserving vanilla HKCU)\n");
        return ERROR_SUCCESS;
    }
    bool isGfx = false;
    {
        std::lock_guard<std::mutex> lk(g_regMtx);
        isGfx = (g_edenGfxKeys.find(hKey) != g_edenGfxKeys.end());
    }
    DWORD dummy = 0;
    if (isGfx && lpValueName && (_stricmp(lpValueName, "D3DDevice") == 0 || lookupRemixRegistryOverride(lpValueName, dummy))) {
        // Keep Remix's graphics overrides in memory so vanilla HKCU registry settings stay untouched
        return ERROR_SUCCESS;
    }
    return g_origRegSetValueExA(hKey, lpValueName, Reserved, dwType, lpData, cbData);
}

static bool patchIATEntry(HMODULE hMod, const char* dllName, const char* fnName, void* hookFn, void** outOrig) {
    if (!hMod) return false;
    uint8_t* base = reinterpret_cast<uint8_t*>(hMod);
    auto* dos = reinterpret_cast<IMAGE_DOS_HEADER*>(base);
    if (dos->e_magic != IMAGE_DOS_SIGNATURE) return false;
    auto* nt = reinterpret_cast<IMAGE_NT_HEADERS*>(base + dos->e_lfanew);
    if (nt->Signature != IMAGE_NT_SIGNATURE) return false;
    auto& dir = nt->OptionalHeader.DataDirectory[IMAGE_DIRECTORY_ENTRY_IMPORT];
    if (dir.VirtualAddress == 0 || dir.Size == 0) return false;

    auto* desc = reinterpret_cast<IMAGE_IMPORT_DESCRIPTOR*>(base + dir.VirtualAddress);
    for (; desc->Name != 0; ++desc) {
        const char* curDll = reinterpret_cast<const char*>(base + desc->Name);
        if (_stricmp(curDll, dllName) != 0) continue;
        auto* origThunk = reinterpret_cast<IMAGE_THUNK_DATA*>(base + (desc->OriginalFirstThunk ? desc->OriginalFirstThunk : desc->FirstThunk));
        auto* iatThunk  = reinterpret_cast<IMAGE_THUNK_DATA*>(base + desc->FirstThunk);
        for (; origThunk->u1.AddressOfData != 0; ++origThunk, ++iatThunk) {
            if (IMAGE_SNAP_BY_ORDINAL(origThunk->u1.Ordinal)) continue;
            auto* ibn = reinterpret_cast<IMAGE_IMPORT_BY_NAME*>(base + origThunk->u1.AddressOfData);
            if (strcmp(reinterpret_cast<const char*>(ibn->Name), fnName) == 0) {
                DWORD oldProt = 0;
                if (!VirtualProtect(&iatThunk->u1.Function, sizeof(void*), PAGE_READWRITE, &oldProt)) return false;
                if (outOrig && !*outOrig) {
                    *outOrig = reinterpret_cast<void*>(iatThunk->u1.Function);
                }
                iatThunk->u1.Function = reinterpret_cast<ULONG_PTR>(hookFn);
                VirtualProtect(&iatThunk->u1.Function, sizeof(void*), oldProt, &oldProt);
                return true;
            }
        }
    }
    return false;
}

static void installRegistryHooks() {
    if (g_regHooksInstalled) return;
    g_regHooksInstalled = true;
    HMODULE hExe = GetModuleHandleA(nullptr);
    int count = 0;
    if (patchIATEntry(hExe, "ADVAPI32.dll", "RegOpenKeyA",      (void*)Hook_RegOpenKeyA,      (void**)&g_origRegOpenKeyA))      ++count;
    if (patchIATEntry(hExe, "ADVAPI32.dll", "RegCreateKeyA",    (void*)Hook_RegCreateKeyA,    (void**)&g_origRegCreateKeyA))    ++count;
    if (patchIATEntry(hExe, "ADVAPI32.dll", "RegCreateKeyExA",  (void*)Hook_RegCreateKeyExA,  (void**)&g_origRegCreateKeyExA))  ++count;
    if (patchIATEntry(hExe, "ADVAPI32.dll", "RegQueryValueExA", (void*)Hook_RegQueryValueExA, (void**)&g_origRegQueryValueExA)) ++count;
    if (patchIATEntry(hExe, "ADVAPI32.dll", "RegSetValueExA",   (void*)Hook_RegSetValueExA,   (void**)&g_origRegSetValueExA))   ++count;
    if (patchIATEntry(hExe, "ADVAPI32.dll", "RegCloseKey",      (void*)Hook_RegCloseKey,      (void**)&g_origRegCloseKey))      ++count;
    g_regHookCount = count;
}

BOOL WINAPI DllMain(HINSTANCE hinst, DWORD reason, LPVOID) {
    if (reason == DLL_PROCESS_ATTACH) {
        g_hSelf = hinst;
        DisableThreadLibraryCalls(hinst);
        installRegistryHooks();
    } else if (reason == DLL_PROCESS_DETACH) {
        if (g_logFile) {
            fclose(g_logFile);
            g_logFile = nullptr;
        }
    }
    return TRUE;
}
