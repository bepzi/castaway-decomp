#include "common/engine/ps2/e_ps2graphics.h"
#include <eekernel.h>
#include <eeregs.h>
#include <libdev.h>
#include <libdma.h>
#include <libgraph.h>
#include <string.h>
#include "common/base/core/e_debug.h"
#include "common/base/core/e_math.h"
#include "common/base/ppmalloc/eageneralallocator.h"
#include "common/engine/core/e_app.h"
#include "common/engine/core/e_engine.h"
#include "common/engine/graphics/e_3dwindow.h"
#include "common/engine/graphics/e_rendersurface.h"
#include "common/engine/graphics/e_shaderdef.h"
#include "common/engine/graphics/e_texturedef.h"
#include "common/engine/manager/e_shaderman.h"
#include "common/engine/ps2/e_ps2dl.h"
#include "common/engine/ps2/e_ps2immediaterc.h"
#include "common/engine/ps2/e_ps2movie.h"
#include "common/engine/ps2/e_ps2packet.h"
#include "common/engine/ps2/e_ps2renderer.h"
#include "common/engine/ps2/e_ps2rendersurface.h"
#include "common/engine/ps2/e_ps2retainedrc.h"
#include "common/engine/ps2/e_ps2shader.h"
#include "common/engine/ps2/e_ps2texture.h"
#include "common/engine/ps2/e_ps2vu1.h"
#include "common/engine/utility/tgawriter.h"

static const unsigned int kVramSize = 0x400000;
static const int kDisplayWidth = 640;
static const int kDisplayHeightNtsc = 448;
static const int kDisplayHeightPal = 512;
static const int kDisplayPages = 80;
static const int kMovieDisplayPages = 160;
static const int kRasterCenter = 2048;
static const int kDisplayUnitsPerPixel = 3;
static const int kScreenShotAlignment = 128;
static const unsigned int kDeviceTimeout = 0x10000;
static const int kBackgroundWidthLog2 = 3;
static const int kBackgroundSizeLog2 = 6;
static const int kBackgroundImageSize = 1 << kBackgroundSizeLog2;
static const int kBackgroundPaletteSize = 256;

#define GIF_FIFO_REGISTER(reg, value) (((u_long128)(reg) << 64) | (u_long128)(value))

template <class T>
static inline uint64_t ToRegister(const T& fields)
{ return *(const uint64_t*)&fields; }

static inline int ToSubpixels(int pixels) { return pixels << 4; }

EGraphics* _pGfx = NULL;
EPs2Graphics _ps2Gfx;
EPs2DisplayRegisters _ps2Display;

static unsigned char s_backgroundImage[kBackgroundImageSize][kBackgroundImageSize] __attribute__((aligned(16))) = {
    { 0x51, 0x57, 0x74, 0x7f, 0x7e, 0x77, 0x67, 0x51 }, { 0x53, 0x59, 0x78, 0x81, 0x84, 0x79, 0x68, 0x52 },
    { 0x63, 0x69, 0x7c, 0x05, 0x06, 0x7e, 0x6d, 0x62 }, { 0x54, 0x6e, 0x84, 0x0d, 0x0d, 0x85, 0x71, 0x55 },
    { 0x56, 0x71, 0x03, 0x10, 0x10, 0x06, 0x74, 0x5d }, { 0x5e, 0x77, 0x08, 0x1a, 0x1c, 0x0d, 0x79, 0x5e },
    { 0x61, 0x79, 0x0f, 0x17, 0x18, 0x12, 0x80, 0x5a }, { 0x66, 0x7f, 0x11, 0x26, 0x26, 0x1a, 0x84, 0x66 },
    { 0x68, 0x84, 0x15, 0x29, 0x28, 0x16, 0x03, 0x6a }, { 0x6c, 0x03, 0x22, 0x30, 0x32, 0x20, 0x0a, 0x6c },
    { 0x6f, 0x07, 0x27, 0x1f, 0x36, 0x2b, 0x0e, 0x6f }, { 0x72, 0x0e, 0x28, 0x3d, 0x3b, 0x2f, 0x10, 0x71 },
    { 0x76, 0x10, 0x30, 0x44, 0x44, 0x33, 0x19, 0x74 }, { 0x78, 0x19, 0x35, 0x49, 0x49, 0x37, 0x15, 0x7d },
    { 0x7b, 0x1d, 0x3a, 0x9e, 0x9d, 0x3b, 0x18, 0x7b }, { 0x80, 0x17, 0x3e, 0x97, 0x98, 0x40, 0x21, 0x80 },
    { 0x82, 0x25, 0x42, 0xa3, 0xa3, 0x49, 0x2b, 0x83 }, { 0x01, 0x2a, 0x4a, 0xa6, 0xa7, 0x9c, 0x2e, 0x02 },
    { 0x03, 0x28, 0x9f, 0xab, 0xac, 0x96, 0x30, 0x05 }, { 0x06, 0x2f, 0x97, 0xb0, 0x8c, 0x99, 0x34, 0x09 },
    { 0x0a, 0x31, 0x9a, 0x8f, 0x90, 0xa4, 0x50, 0x08 }, { 0x0d, 0x33, 0xa4, 0x92, 0x94, 0xa7, 0x39, 0x0d },
    { 0x0e, 0x36, 0xa7, 0x8b, 0xb2, 0xad, 0x3b, 0x0b }, { 0x0f, 0x39, 0xaa, 0xb4, 0xb6, 0xae, 0x3f, 0x0f },
    { 0x10, 0x3d, 0xae, 0xb5, 0xb7, 0xb1, 0x44, 0x12 }, { 0x13, 0x3e, 0xb0, 0xb9, 0xba, 0x8d, 0x43, 0x1b },
    { 0x19, 0x44, 0x8c, 0xbb, 0xbd, 0x8e, 0x48, 0x19 }, { 0x1c, 0x45, 0x8f, 0xbd, 0xc0, 0x88, 0x4f, 0x1a },
    { 0x1c, 0x42, 0x91, 0xc3, 0xc2, 0x89, 0x4b, 0x1c }, { 0x1d, 0x42, 0x92, 0xc2, 0xc5, 0x8a, 0x9c, 0x1e },
    { 0x1d, 0x43, 0x88, 0xc5, 0xc4, 0x87, 0x9d, 0x1d }, { 0x1d, 0x48, 0x89, 0xc4, 0xcb, 0xb2, 0x9d, 0x15 },
    { 0x15, 0x48, 0x88, 0xc7, 0xca, 0xb3, 0x9d, 0x16 }, { 0x15, 0x47, 0x89, 0xc8, 0xcc, 0xb2, 0x95, 0x16 },
    { 0x15, 0x48, 0x94, 0xc8, 0xcd, 0xb3, 0xa0, 0x1e }, { 0x1e, 0x48, 0x89, 0xc7, 0xc9, 0xb3, 0x9d, 0x1e },
    { 0x1d, 0x48, 0x88, 0xc6, 0xc8, 0xb2, 0x9f, 0x1e }, { 0x1d, 0x42, 0x92, 0xc5, 0xc6, 0x87, 0x9f, 0x14 },
    { 0x1d, 0x41, 0x91, 0xc1, 0xc2, 0x8a, 0x9c, 0x1c }, { 0x1c, 0x41, 0x90, 0xbf, 0xc3, 0x93, 0x4e, 0x1c },
    { 0x1a, 0x44, 0x8d, 0xbe, 0xbf, 0x91, 0x46, 0x1a }, { 0x11, 0x3f, 0x8c, 0xbb, 0xbc, 0x8f, 0x43, 0x19 },
    { 0x12, 0x3c, 0xaf, 0xb8, 0xb9, 0x8c, 0x42, 0x13 }, { 0x10, 0x38, 0xac, 0xb6, 0xb5, 0xb0, 0x45, 0x10 },
    { 0x0b, 0x37, 0xa9, 0xb3, 0xb4, 0xac, 0x3e, 0x0b }, { 0x0e, 0x34, 0xa1, 0x94, 0x87, 0xa9, 0x3d, 0x0e },
    { 0x0c, 0x32, 0xa3, 0x8e, 0x86, 0xa1, 0x39, 0x0c }, { 0x07, 0x31, 0x98, 0x8c, 0x8d, 0xa2, 0x1f, 0x07 },
    { 0x05, 0x2e, 0xa0, 0xae, 0xaf, 0x97, 0x32, 0x06 }, { 0x02, 0x2d, 0x4d, 0xa9, 0xa8, 0x9d, 0x2f, 0x02 },
    { 0x84, 0x26, 0x48, 0xa5, 0xa1, 0x4c, 0x28, 0x84 }, { 0x7f, 0x18, 0x3f, 0x9a, 0x9b, 0x43, 0x2c, 0x7f },
    { 0x7a, 0x15, 0x3b, 0x96, 0x96, 0x3e, 0x24, 0x7c }, { 0x79, 0x1a, 0x36, 0x4c, 0x4d, 0x3a, 0x16, 0x79 },
    { 0x77, 0x12, 0x32, 0x42, 0x43, 0x35, 0x1c, 0x77 }, { 0x73, 0x0b, 0x2f, 0x3e, 0x3e, 0x31, 0x13, 0x73 },
    { 0x71, 0x0c, 0x2b, 0x37, 0x39, 0x28, 0x0f, 0x70 }, { 0x6d, 0x05, 0x23, 0x33, 0x34, 0x2c, 0x0c, 0x64 },
    { 0x6b, 0x01, 0x17, 0x2f, 0x2f, 0x18, 0x06, 0x6b }, { 0x67, 0x82, 0x1c, 0x2b, 0x2b, 0x1d, 0x85, 0x65 },
    { 0x58, 0x7b, 0x12, 0x24, 0x25, 0x13, 0x82, 0x59 }, { 0x5f, 0x7d, 0x0d, 0x1d, 0x1e, 0x0b, 0x7b, 0x60 },
    { 0x5b, 0x73, 0x04, 0x12, 0x19, 0x08, 0x78, 0x5c }, { 0x55, 0x6f, 0x00, 0x0b, 0x0b, 0x02, 0x75, 0x55 },
};

static unsigned int s_backgroundPalette[kBackgroundPaletteSize] __attribute__((aligned(16))) = {
    0x80a76a41, 0x80a86a40, 0x80a86b41, 0x80a86c41, 0x80a96d41, 0x80a86c41, 0x80a96d41, 0x80a96e41, 0x80ac7343,
    0x80ad7443, 0x80ad7343, 0x80ad7443, 0x80ae7743, 0x80af7843, 0x80af7844, 0x80b07944, 0x80aa6f42, 0x80a96d42,
    0x80aa6e42, 0x80ab7142, 0x80aa6f42, 0x80ab7042, 0x80ab7042, 0x80ac7243, 0x80b07a44, 0x80ad7543, 0x80ae7543,
    0x80ad7443, 0x80ae7643, 0x80ae7743, 0x80af7744, 0x80b68546, 0x80b17b45, 0x80b17c45, 0x80b17a44, 0x80b17b44,
    0x80b07a44, 0x80b17b44, 0x80b27c44, 0x80b27c45, 0x80b58246, 0x80b58246, 0x80b58346, 0x80b68446, 0x80b68446,
    0x80b78546, 0x80b78646, 0x80b78646, 0x80b37f45, 0x80b47f45, 0x80b27d45, 0x80b27e45, 0x80b27d44, 0x80b37d45,
    0x80b48046, 0x80b48145, 0x80b88846, 0x80b88747, 0x80b88747, 0x80b98847, 0x80b98947, 0x80b98847, 0x80b98a47,
    0x80b98b47, 0x80bb8b47, 0x80ba8c47, 0x80bb8d48, 0x80bb8d48, 0x80ba8b48, 0x80ba8b48, 0x80bc8f48, 0x80bb8e48,
    0x80b78547, 0x80974b3b, 0x80974c3b, 0x80974c3b, 0x8099503c, 0x809a513c, 0x809b523c, 0x809d573d, 0x80bc8e48,
    0x80bc8f48, 0x80bc9048, 0x80bc9048, 0x80bc9048, 0x80bd9048, 0x80bc9049, 0x80bc8f49, 0x809d573e, 0x809d583d,
    0x809c563d, 0x809b533c, 0x809b533c, 0x809a523d, 0x809c543d, 0x809c553d, 0x809c553d, 0x809d563d, 0x80984f3c,
    0x80984f3c, 0x80a05d3e, 0x809e593e, 0x809e583e, 0x809e593e, 0x80a15f3f, 0x80a25f3f, 0x80a2603f, 0x80a2613f,
    0x80a3613f, 0x80a2613f, 0x80a36140, 0x80a36240, 0x809f5a3e, 0x809f5a3e, 0x809f5a3e, 0x809f5b3e, 0x80a05c3e,
    0x80a05d3e, 0x80a05d3f, 0x80a15e3f, 0x80a46340, 0x80a46440, 0x80a56640, 0x80a56540, 0x80a56640, 0x80a36340,
    0x80a66840, 0x80a66740, 0x80a66640, 0x80a76941, 0x80a66840, 0x80a76841, 0x80a76941, 0x80a76a41, 0x80c7a44c,
    0x80c9a74d, 0x80c7a24c, 0x80c7a34c, 0x80c8a44c, 0x80c8a54c, 0x80c9a54c, 0x80bd9249, 0x80be9349, 0x80bf9449,
    0x80c8a54c, 0x80c8a54d, 0x80c9a64d, 0x80c9a64d, 0x80c5a04c, 0x80c6a14c, 0x80c7a34c, 0x80c6a24c, 0x80bf9549,
    0x80bf9549, 0x80c09649, 0x80c0964a, 0x80bd9149, 0x80bd9249, 0x80bd9148, 0x80bd9148, 0x80be9249, 0x80c1994a,
    0x80c0974a, 0x80c1974a, 0x80c1984a, 0x80c1984a, 0x80c2994a, 0x80c29a4a, 0x80c59f4b, 0x80c59f4c, 0x80caa84d,
    0x80caa84d, 0x80caa94d, 0x80cbab4e, 0x80cbaa4e, 0x80ccac4e, 0x80c39c4a, 0x80c39b4a, 0x80c39c4b, 0x80c39c4b,
    0x80c49d4b, 0x80c39c4b, 0x80c49e4b, 0x80c49e4b, 0x80ccac4e, 0x80cdad4e, 0x80ceae4e, 0x80ceae4e, 0x80ceaf4e,
    0x80cfb04f, 0x80cfb04f, 0x80cfb14f, 0x80d0b24f, 0x80d0b34f, 0x80d1b44f, 0x80d0b34f, 0x80d2b750, 0x80d1b650,
    0x80d1b64f, 0x80d3b750, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000,
    0x00000000, 0x80d3b850, 0x80d3b950, 0x80d3b950, 0x80d3b850, 0x80d4b950, 0x80d3b951, 0x00000000, 0x00000000,
    0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000,
    0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000,
    0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000,
    0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000,
    0x00000000, 0x00000000, 0x00000000, 0x00000000,
};

extern char _screenShotMemory[];
extern char _screenShotMemorySize[];

EPs2Graphics::EPs2Graphics()
{
    _pGfx = this;
    m_unknown716 = kDisplayWidth;
    m_unknown720 = kDisplayHeightNtsc;
    m_unknown704 = 0;
    m_unknown708 = 1;
    m_unknown712 = 1;
    m_displayFormat = E_PS2_FB_16BIT;
    m_drawFormat = E_PS2_FB_32BIT;
    m_xScreen = kDisplayWidth;
    m_yScreen = kDisplayHeightNtsc;
    m_zFormat = E_PS2_Z_24BIT;

    m_pDisplayBlock = NULL;
    m_pDrawBlock = NULL;
    m_pDepthBlock = NULL;
    m_pTextureBlock = NULL;
    m_pMipMapBlock = NULL;
    m_pDisplayTexture = NULL;
    m_pDrawTexture = NULL;
    m_pDepthTexture = NULL;
    m_pDepthColorTexture = NULL;

    m_unknown832 = 0;
    m_pZClearShader = NULL;
    m_currentCensor = 0;
    m_frameBufferClearPending = false;
    m_movieMode = false;
    m_alphaPlaneMode = E_PS2_ALPHA_PLANE_NONE;
    m_alphaPlaneDepth = 0.8f;
    m_numAlphaPlanes = 0;

    for (int i = 0; i < kNumAlphaPlanes; i++)
    {
        m_alphaPlanes[i].color = EVec4(0.7f, 0.7f, 0.7f, 0.07f);
    }
    m_alphaPlanes[0].depth = 0.8f;
    m_alphaPlanes[1].depth = 0.85f;
    m_alphaPlanes[2].depth = 0.87f;
    m_alphaPlanes[3].depth = 0.88f;
    m_alphaPlanes[4].depth = 0.89f;

    m_maxCensorCells = 8;
    m_pScreenShotPixels = NULL;
    m_pScreenShotWriter = NULL;
    m_pScreenShotAllocator = NULL;
}

EPs2Graphics::~EPs2Graphics()
{
    if (m_pZClearShader)
    {
        Destroy(m_pZClearShader);
        m_pZClearShader = NULL;
    }

    // POTENTIAL RETAIL BUG: sets the pointer instead of clearing it
    _pGfx = this;

    m_vram.Free(m_pDisplayBlock, true);
    m_vram.Free(m_pDrawBlock, true);
    m_vram.Free(m_pDepthBlock, true);
    m_vram.Free(m_pMipMapBlock, true);
    m_vram.Free(m_pTextureBlock, true);
}

ERC* EPs2Graphics::Open(RCMode mode)
{
    if (mode == RC_IMMEDIATE)
    {
        _ps2ImmediateRC.Init(mode);
        m_pRCImmediate = &_ps2ImmediateRC;
        return &_ps2ImmediateRC;
    }

    ERC* pRC = new EPs2RetainedRC;
    pRC->Init(RC_RETAINED);
    return pRC;
}

EDL* EPs2Graphics::Close(ERC* pRC)
{
    if (pRC == m_pRCImmediate)
    {
        m_pRCImmediate = NULL;
        _ps2ImmediateRC.Terminate();
        Execute(NULL, true);
        return NULL;
    }

    pRC->Terminate();
    pRC->m_pdl->Validate();
    EDL* pDL = pRC->m_pdl;
    delete pRC;
    return pDL;
}

bool EPs2Graphics::Init()
{
    if (!EGraphics::Init())
    {
        return false;
    }

    *GIF_MODE = (*GIF_MODE | GIF_MODE_IMT_M) & ~GIF_MODE_M3R_M;
    m_vram.Init(0, kVramSize);
    SetupFrameBuffers(true);
    _ps2Renderer.Init();
    _ps2Vu1Programs.Init();
    if (!EPs2Texture::InitClass())
    {
        return false;
    }

    EPs2Shader::InitClass();
    CreateZClearShader();
    return true;
}

void EPs2Graphics::CreateZClearShader()
{
    EShaderDef sd;
    sd.geometryModes = 0;
    sd.rp[0].blendSettings = E_BLEND_SETTINGS(E_BLEND_ZERO, E_BLEND_ZERO, E_BLENDALPHA_FIX, E_BLEND_DST);
    sd.rp[0].blendFix = 0;
    sd.rp[0].passFlags = E_PASS_ZWRITE;
    sd.rp[0].alphaTestThreshold = 0.0f;
    sd.rp[0].rasterModes = E_RASTER_ALPHABLEND;
    m_pZClearShader = CreateShader(sd);
}

void EPs2Graphics::Shutdown() { _ps2Renderer.Shutdown(); }

void EPs2Graphics::DoSetupFrameBuffer(int buffer)
{
    EGraphics::DoSetupFrameBuffer(buffer);
    m_frameBufferClearPending = true;
}

void EPs2Graphics::DoSwapBuffer(int buffer)
{
    int page = m_displayBasePage + buffer * (_ps2Renderer.m_movieMode ? kMovieDisplayPages : kDisplayPages);
    _ps2Display.dispfb1.FBP = page;
    _ps2Display.circuit2.dispfb.FBP = page;

    *GS_PMODE = ToRegister(_ps2Display.circuit2.pmode);
    *GS_SMODE2 = ToRegister(_ps2Display.circuit2.smode2);
    *GS_DISPFB1 = ToRegister(_ps2Display.dispfb1);
    *GS_DISPFB2 = ToRegister(_ps2Display.circuit2.dispfb);

    tGS_DISPLAY1 display1 = _ps2Display.display1;
    display1.DX += m_xOffset * kDisplayUnitsPerPixel;
    display1.DY -= m_yOffset;
    *GS_DISPLAY1 = ToRegister(display1);

    tGS_DISPLAY2 display2 = _ps2Display.circuit2.display;
    display2.DX += m_xOffset * kDisplayUnitsPerPixel;
    display2.DY -= m_yOffset;
    *GS_DISPLAY2 = ToRegister(display2);
}

float EPs2Graphics::GetNearZVal()
{
    switch (m_zFormat)
    {
        case E_PS2_Z_16BIT:
            return 65535.0f;
        case E_PS2_Z_DEFAULT:
        case E_PS2_Z_24BIT:
            return 65535.0f;
        case E_PS2_Z_32BIT:
            return 16777215.0f;
    }
    return 1.0f;
}

void EPs2Graphics::GetFrameFormatInfo(int format, int& psm, int& bytesPerPixel)
{
    if (format == E_PS2_FB_DEFAULT)
    {
        format = m_drawFormat;
    }

    switch (format)
    {
        case E_PS2_FB_16BIT:
            if (m_zFormat == E_PS2_Z_24BIT)
            {
                psm = SCE_GS_PSMCT16S;
            }
            else
            {
                psm = SCE_GS_PSMCT16S;
            }
            bytesPerPixel = 2;
            break;
        case E_PS2_FB_24BIT:
            psm = SCE_GS_PSMCT24;
            bytesPerPixel = 4;
            break;
        case E_PS2_FB_DEFAULT:
        case E_PS2_FB_32BIT:
            psm = SCE_GS_PSMCT32;
            bytesPerPixel = 4;
            break;
        case E_PS2_FB_DEPTH:
            if (m_zFormat == E_PS2_Z_24BIT)
            {
                psm = SCE_GS_PSMZ24;
                bytesPerPixel = 4;
            }
            else
            {
                if (m_drawFormat == E_PS2_FB_32BIT)
                {
                    psm = SCE_GS_PSMZ16S;
                }
                else
                {
                    psm = SCE_GS_PSMZ16;
                }
                bytesPerPixel = 2;
            }
            break;
    }
}

void EPs2Graphics::InitDisplay()
{
    static const int kImageBlock = 0x3480;
    static const int kPaletteBlock = kImageBlock + EPs2VramManager::kBlocksPerPage;
    static const int kImageBufferWidth = 2;
    static const int kPaletteRowSize = 16;
    static const int kPacketSize = 16;
    static const int kPacketDataSize = 12;
    static const unsigned int kDepth = 16;

    int videoMode;
    if (_iVideoMode == E_VIDEO_MODE_PAL)
    {
        m_displayHeight = kDisplayHeightPal;
        videoMode = SCE_GS_PAL;
    }
    else
    {
        m_displayHeight = kDisplayHeightNtsc;
        videoMode = SCE_GS_NTSC;
    }

    sceDmaReset(1);
    sceGsResetPath();
    sceGsResetGraph(0, SCE_GS_INTERLACE, videoMode, SCE_GS_FIELD);

    *GIF_FIFO = GIF_FIFO_REGISTER(SCE_GIF_PACKED_AD, SCE_GIF_SET_TAG(5, 1, 0, 0, SCE_GIF_PACKED, 1));
    *GIF_FIFO = GIF_FIFO_REGISTER(SCE_GS_PRMODECONT, 1);
    *GIF_FIFO = GIF_FIFO_REGISTER(SCE_GS_DIMX, SCE_GS_SET_DIMX(4, 2, 5, 3, 0, 6, 1, 7, 5, 3, 4, 2, 1, 7, 0, 6));
    *GIF_FIFO = GIF_FIFO_REGISTER(SCE_GS_COLCLAMP, 1);
    *GIF_FIFO = GIF_FIFO_REGISTER(SCE_GS_PABE, 0);
    *GIF_FIFO = GIF_FIFO_REGISTER(SCE_GS_TEXA, SCE_GS_SET_TEXA(0, 0, EPs2Texture::kMaxAlpha));

    sceGsDBuff doubleBuffer;
    sceGsSetDefDBuff(&doubleBuffer, SCE_GS_PSMCT16S, kDisplayWidth, m_displayHeight, 0, SCE_GS_PSMZ24, 0);

    sceGsLoadImage image;
    sceGsSetDefLoadImage(&image, kImageBlock, kImageBufferWidth, SCE_GS_PSMT8, 0, 0, kBackgroundImageSize,
                         kBackgroundImageSize);
    FlushCache(WRITEBACK_DCACHE);
    sceGsExecLoadImage(&image, (u_long128*)s_backgroundImage);
    sceGsSyncPath(0, 0);

    sceGsSetDefLoadImage(&image, kPaletteBlock, 1, SCE_GS_PSMCT32, 0, 0, kPaletteRowSize, kPaletteRowSize);
    FlushCache(WRITEBACK_DCACHE);
    sceGsExecLoadImage(&image, (u_long128*)s_backgroundPalette);
    sceGsSyncPath(0, 0);

    EPs2Quadword packet[kPacketSize];

    packet[0].quadword = 0;
    packet[0].words[0] = kDmaTagCnt | kPacketDataSize;
    packet[1].Set(SCE_GIF_SET_TAG(4, 0, 0, 0, SCE_GIF_PACKED, 1), SCE_GIF_PACKED_AD);
    packet[2].Set(0, SCE_GS_TEXFLUSH);
    packet[3].Set(SCE_GS_SET_TEX0(kImageBlock, kImageBufferWidth, SCE_GS_PSMT8, kBackgroundWidthLog2,
                                  kBackgroundSizeLog2, 1, SCE_GS_MODULATE, kPaletteBlock, SCE_GS_PSMCT32, 0, 0, 1),
                  SCE_GS_TEX0_1);
    packet[4].Set(SCE_GS_SET_TEX1(0, 0, SCE_GS_LINEAR, SCE_GS_LINEAR, 0, 0, 0), SCE_GS_TEX1_1);
    packet[5].Set(SCE_GS_SET_CLAMP(SCE_GS_CLAMP, SCE_GS_CLAMP, 0, 0, 0, 0), SCE_GS_CLAMP_1);
    packet[6].Set(
        SCE_GIF_SET_TAG(1, 1, 1, SCE_GS_SET_PRIM(SCE_GS_PRIM_SPRITE, 0, 1, 0, 0, 0, 0, 0, 0), SCE_GIF_PACKED, 6),
        kVertexRegisters | (kVertexRegisters << 12));

    packet[10].words[0] = 0;
    packet[10].words[1] = 0;
    packet[7].words[2] = kFloatOne;
    packet[7].words[3] = 0;
    packet[8].words[0] = EPs2Texture::kFullColor;
    packet[8].words[1] = EPs2Texture::kFullColor;
    packet[8].words[2] = EPs2Texture::kFullColor;
    packet[8].words[3] = EPs2Texture::kFullColor;
    packet[9].words[0] = ToSubpixels(kRasterCenter - kDisplayWidth / 2);
    packet[9].words[1] = ToSubpixels(kRasterCenter - m_displayHeight / 2);
    packet[9].words[2] = kDepth;
    packet[9].words[3] = 0;
    packet[7].words[0] = kFloatOne;
    packet[7].words[1] = kFloatOne;
    packet[10].words[2] = kFloatOne;
    packet[10].words[3] = 0;
    packet[11].words[0] = EPs2Texture::kFullColor;
    packet[11].words[1] = EPs2Texture::kFullColor;
    packet[11].words[2] = EPs2Texture::kFullColor;
    packet[11].words[3] = EPs2Texture::kFullColor;
    packet[12].words[0] = ToSubpixels(kRasterCenter + kDisplayWidth / 2);
    packet[12].words[1] = ToSubpixels(kRasterCenter + m_displayHeight / 2);
    packet[12].words[2] = kDepth;
    packet[12].words[3] = 0;

    packet[kPacketDataSize + 1].quadword = 0;
    packet[kPacketDataSize + 1].words[0] = kDmaTagEnd;

    sceDmaChan* pChannel = sceDmaGetChan(SCE_DMA_GIF);
    FlushCache(WRITEBACK_DCACHE);
    sceGsSwapDBuff(&doubleBuffer, 0);
    sceDmaSend(pChannel, packet);
    sceGsSyncPath(0, 0);
    sceGsSwapDBuff(&doubleBuffer, 1);
}

void EPs2Graphics::ResetDevices()
{
    sceDevVif0Reset();
    sceDevVif1Reset();
    sceDevVu0Reset();
    sceDevVu1Reset();
    sceDevGifReset();
}

void EPs2Graphics::SetupFrameBuffers(bool init)
{
    static const unsigned int kDisplayBufferSize = 0xA0000;
    static const unsigned int kMipMapBufferSize = 0x5A000;
    static const unsigned int kTextureBufferSize = 0xB6000;
    static const int kTextureDefSize = 512;
    static const int kMergeAlpha = 128;
    static const int kNumSyncs = 20;

    if (!init)
    {
        sceGsSyncV(4);
        *GS_PMODE = 0;
    }

    if (m_pDisplayBlock)
    {
        m_vram.Free(m_pDisplayBlock, true);
    }
    if (m_pDrawBlock)
    {
        m_vram.Free(m_pDrawBlock, true);
    }
    if (m_pDepthBlock)
    {
        m_vram.Free(m_pDepthBlock, true);
    }
    if (m_pMipMapBlock)
    {
        m_vram.Free(m_pMipMapBlock, true);
    }
    if (m_pTextureBlock)
    {
        m_vram.Free(m_pTextureBlock, true);
    }
    m_vram.DiscardAll();
    m_vram.UpdateLargestAvailable();

    EPs2VramDef def;
    int psm;
    int bytesPerPixel;

    GetFrameFormatInfo(m_displayFormat, psm, bytesPerPixel);
    m_displayPsm = psm;
    def.size = kDisplayBufferSize;
    def.name = "*display buffer*";
    m_pDisplayBlock = m_vram.Alloc(def);
    m_displayBasePage = m_pDisplayBlock->address / EPs2VramManager::kPageSize;

    GetFrameFormatInfo(m_drawFormat, psm, bytesPerPixel);
    m_drawPsm = psm;
    def.size = m_xScreen * m_yScreen * bytesPerPixel;
    def.name = "*draw buffer*";
    m_pDrawBlock = m_vram.Alloc(def);
    m_drawBasePage = m_pDrawBlock->address / EPs2VramManager::kPageSize;

    GetDepthFormatInfo(m_zFormat, psm, bytesPerPixel);
    m_depthPsm = psm;
    def.size = m_xScreen * m_yScreen * bytesPerPixel;
    def.name = "*depth buffer*";
    m_pDepthBlock = m_vram.Alloc(def);
    m_depthBasePage = m_pDepthBlock->address / EPs2VramManager::kPageSize;

    def.size = kMipMapBufferSize;
    def.name = "*mip-map buffer*";
    m_pMipMapBlock = m_vram.Alloc(def);
    m_mipMapBasePage = m_pMipMapBlock->address / EPs2VramManager::kPageSize;

    def.size = kTextureBufferSize;
    def.name = "*texture*";
    m_pTextureBlock = m_vram.Alloc(def);
    m_textureBaseBlock = m_pTextureBlock->address / EPs2VramManager::kBlockSize;
    m_vram.UpdateLargestAvailable();

    if (init)
    {
        ResetDevices();
    }

    if (_iVideoMode == E_VIDEO_MODE_PAL)
    {
        m_displayHeight = kDisplayHeightPal;
    }
    else
    {
        m_displayHeight = kDisplayHeightNtsc;
    }

    sceGsDispEnv displayEnv;
    sceGsSetDefDispEnv(&displayEnv, m_displayPsm, m_xScreen, m_displayHeight, 0, 0);

    _ps2Display.circuit2.pmode = displayEnv.pmode;
    _ps2Display.circuit2.pmode.ALP = kMergeAlpha;
    _ps2Display.circuit2.pmode.EN1 = 1;
    _ps2Display.circuit2.pmode.EN2 = 1;
    _ps2Display.circuit2.smode2 = displayEnv.smode2;

    _ps2Display.dispfb1 = displayEnv.dispfb;
    _ps2Display.display1 = displayEnv.display;
    _ps2Display.circuit2.dispfb = displayEnv.dispfb;
    _ps2Display.circuit2.dispfb.DBY = 1;
    _ps2Display.circuit2.display = displayEnv.display;
    _ps2Display.circuit2.display.DH--;
    _ps2Display.circuit2.bgcolor = displayEnv.bgcolor;

    _ps2Display.dispfb1.FBP = m_displayBasePage;
    _ps2Display.circuit2.dispfb.FBP = m_displayBasePage;
    _ps2Display.circuit2.dispfb.DBY = 1;

    if (m_pDisplayTexture)
    {
        EGraphics::Destroy(m_pDisplayTexture);
    }
    if (m_pDrawTexture)
    {
        EGraphics::Destroy(m_pDrawTexture);
    }
    if (m_pDepthTexture)
    {
        EGraphics::Destroy(m_pDepthTexture);
    }
    if (m_pDepthColorTexture)
    {
        EGraphics::Destroy(m_pDepthColorTexture);
    }

    GetFrameFormatInfo(m_displayFormat, psm, bytesPerPixel);

    ETextureDef td;
    td.xsize = kTextureDefSize;
    td.ysize = kTextureDefSize;
    td.bitsPerImagePixel = bytesPerPixel * 8;
    td.flags = E_TEXDEF_RENDER_TARGET | E_TEXDEF_POINT_FILTER;
    td.name = "*display buffer*";
    m_pDisplayTexture = (EPs2Texture*)CreateTexture(td);

    GetFrameFormatInfo(m_drawFormat, psm, bytesPerPixel);
    td.bitsPerImagePixel = bytesPerPixel * 8;
    td.name = "*draw buffer*";
    m_pDrawTexture = (EPs2Texture*)CreateTexture(td);

    GetDepthFormatInfo(m_zFormat, psm, bytesPerPixel);
    td.bitsPerImagePixel = bytesPerPixel * 8;
    td.name = "*depth buffer*";
    m_pDepthColorTexture = (EPs2Texture*)CreateTexture(td);

    td.imageFormat = E_TEX_IMAGE_ZBUFFER;
    td.name = "*depth buffer*";
    m_pDepthTexture = (EPs2Texture*)CreateTexture(td);

    m_pDisplayTexture->SetFrameBufferAddress(m_pDisplayBlock->address / EPs2VramManager::kBlockSize, m_xScreen,
                                             m_displayHeight);
    m_pDrawTexture->SetFrameBufferAddress(m_pDrawBlock->address / EPs2VramManager::kBlockSize, m_xScreen, m_yScreen);
    m_pDepthTexture->SetFrameBufferAddress(m_pDepthBlock->address / EPs2VramManager::kBlockSize, m_xScreen, m_yScreen);
    m_pDepthColorTexture->SetFrameBufferAddress(m_pDepthBlock->address / EPs2VramManager::kBlockSize, m_xScreen,
                                                m_yScreen);

    FlushCache(WRITEBACK_DCACHE);
    for (int i = 0; i < kNumSyncs; i++)
    {
        sceGsSyncV(0);
    }
    m_vram.DebugPrint();
}

ETexture* EPs2Graphics::GetFrameBufferTexture(int buffer)
{
    if (buffer == E_PS2_DRAW_BUFFER)
    {
        return m_pDrawTexture;
    }
    if (buffer == E_PS2_DISPLAY_BUFFER)
    {
        return m_pDisplayTexture;
    }
    return m_pDrawTexture;
}

unsigned int EPs2Graphics::GetFrameBufferBlock(int buffer)
{ return ((EPs2Texture*)GetFrameBufferTexture(buffer))->m_imageBlock; }

ETexture* EPs2Graphics::GetDepthBufferTexture() { return m_pDepthTexture; }

void EPs2Graphics::SetMovieMode(bool enable) { m_movieMode = enable; }

void EPs2Graphics::GetOutputRect(TRect<float>& rect, int buffer)
{
    float width;
    float height;
    if (buffer == E_PS2_DISPLAY_BUFFER)
    {
        width = kDisplayWidth;
        height = m_displayHeight;
    }
    else
    {
        width = m_xScreen;
        height = m_yScreen;
    }

    float halfWidth = width * 0.5f;
    float halfHeight = height * 0.5f;
    rect.Set(kRasterCenter - halfWidth, kRasterCenter - halfHeight, halfWidth + kRasterCenter,
             halfHeight + kRasterCenter);
}

float EPs2Graphics::GetScreenAspect() { return 4.0f / 3.0f; }

ERC* EPs2Graphics::AllocRC(RCMode) { return NULL; }

void EPs2Graphics::FreeRC(ERC* pRC, RCMode) {}

EDL* EPs2Graphics::AllocDL(RCMode mode)
{ return new (DMAHeap()->MallocAlignedWrapper(sizeof(EPs2DL), 16, 0, 0)) EPs2DL; }

void EPs2Graphics::FreeDL(EDL* pDL, RCMode mode)
{
    LockDeletes();
    ((EPs2DL*)pDL)->Release();
    UnlockDeletes();
}

ETexture* EPs2Graphics::AllocTexture() { return new EPs2Texture; }

void EPs2Graphics::FreeTexture(ETexture* pTexture)
{
    LockDeletes();
    ((EPs2Texture*)pTexture)->Release();
    UnlockDeletes();
}

EShader* EPs2Graphics::AllocShader() { return new EPs2Shader; }

void EPs2Graphics::FreeShader(EShader* pShader) { delete pShader; }

ERenderSurface* EPs2Graphics::AllocRenderSurface() { return new EPs2RenderSurface; }

void EPs2Graphics::FreeRenderSurface(ERenderSurface* pSurf) { delete pSurf; }

void EPs2Graphics::Destroy(EShader* pShader)
{
    if (pShader)
    {
        EGraphics::Destroy(pShader);
    }
}

EMovie* EPs2Graphics::AllocMovie() { return new EPs2Movie; }

void EPs2Graphics::FreeMovie(EMovie* pMovie) { delete pMovie; }

void EPs2Graphics::GetBufferInfo(int buffer,
                                 int& width,
                                 int& height,
                                 int& basePage,
                                 int& psm,
                                 int& zBasePage,
                                 int& zPsm)
{
    switch (buffer)
    {
        case E_PS2_UNKNOWN_BUFFER0:
        case E_PS2_UNKNOWN_BUFFER1:
        case E_PS2_UNKNOWN_BUFFER2:
        case E_PS2_UNKNOWN_BUFFER4:
        case E_PS2_DRAW_BUFFER:
        default:
            basePage = m_drawBasePage;
            psm = m_drawPsm;
            width = m_xScreen;
            height = m_yScreen;
            break;
        case E_PS2_DISPLAY_BUFFER:
            basePage = m_pDisplayTexture->m_imageBlock / EPs2VramManager::kBlocksPerPage;
            psm = m_displayPsm;
            width = kDisplayWidth;
            height = m_displayHeight;
            break;
        case E_PS2_DEPTH_BUFFER:
            basePage = m_depthBasePage;
            if (m_depthPsm == SCE_GS_PSMZ24)
            {
                psm = SCE_GS_PSMCT24;
            }
            else
            {
                psm = SCE_GS_PSMCT16S;
            }
            width = m_xScreen;
            height = m_yScreen;
            break;
    }

    zBasePage = m_depthBasePage;
    zPsm = m_depthPsm;
}

static inline unsigned int GetVpuStat()
{
    unsigned int status;
    __asm__ __volatile__("cfc2 %0, $vi29" : "=r"(status));
    return status;
}

static inline void DebugPrint(const char* pszMessage) {}

static inline bool HasTimedOut(unsigned int& timeout) { return timeout++ > kDeviceTimeout; }

bool EPs2Graphics::WaitForVif1()
{
    unsigned int timeout = 0;
    while (*D1_CHCR & D_CHCR_STR_M)
    {
        if (HasTimedOut(timeout))
        {
            DebugPrint("WaitVifAndGif: DMA Ch.1 does not terminate\n");
            return false;
        }
    }

    while (*VIF1_STAT & (VIF1_STAT_FQC_M | VIF1_STAT_VPS_M))
    {
        if (HasTimedOut(timeout))
        {
            DebugPrint("WaitVifAndGif: VIF1 does not terminate\n");
            return false;
        }
    }

    for (unsigned int vpuStat = GetVpuStat(); vpuStat & VPU_STAT_VBS1_M; vpuStat = GetVpuStat())
    {
        if (HasTimedOut(timeout))
        {
            DebugPrint("WaitVifAndGif: VU1 does not terminate\n");
            return false;
        }
    }
    return true;
}

bool EPs2Graphics::WaitVifAndGif()
{
    unsigned int timeout = 0;
    if (!WaitForVif1())
    {
        return false;
    }

    while (*D2_CHCR & D_CHCR_STR_M)
    {
        if (HasTimedOut(timeout))
        {
            DebugPrint("WaitVifAndGif: DMA Ch.2 does not terminate\n");
            return false;
        }
    }

    while (*GIF_STAT & GIF_STAT_APATH_M)
    {
        if (HasTimedOut(timeout))
        {
            DebugPrint("WaitVifAndGif: GIF does not terminate\n");
            return false;
        }
    }
    return true;
}

static inline void ResetGsPath()
{
    *GS_CSR = GS_CSR_RESET_M;
    *GS_BUSDIR = 0;
    *GIF_CTRL = GIF_CTRL_RST_M;
    *VIF1_FBRST = VIF1_FBRST_RST_M;
}

int EPs2Graphics::StoreImage(sceGsStoreImage* pImage, u_long128* pData)
{
    static u_long128 s_enablePath3 = SCE_VIF1_SET_MSKPATH3(0);
    static const int kQuadwordMask = kQuadwordSize - 1;
    static const unsigned int kDmaBlockMask = 7;
    static const int kSizeMask = 0xfff;
    static const int kPsmMask = 0x3f;

    unsigned int timeout = 0;
    int numDmaQuadwords = 0;
    int numFifoQuadwords = 0;
    int numBytes = 0;
    int numPaddingQuadwords = 0;
    int width = pImage->trxreg & kSizeMask;
    int height = (pImage->trxreg >> 32) & kSizeMask;
    uint64_t psm = (pImage->bitbltbuf >> 24) & kPsmMask;
    int paddedHeight = 0;
    int size;
    int numQuadwords;

    switch (psm)
    {
        case SCE_GS_PSMCT32:
        case SCE_GS_PSMZ32:
            size = width * height * 4;
            numBytes = size & kQuadwordMask;
            numFifoQuadwords = (size >> kQuadwordShift) & kDmaBlockMask;
            numDmaQuadwords = (size >> kQuadwordShift) & ~kDmaBlockMask;
            if (numBytes == 0)
            {
                paddedHeight = height;
                numPaddingQuadwords = 0;
            }
            else
            {
                paddedHeight = (height + 3) & ~3U;
                numQuadwords = (width * paddedHeight * 4) >> kQuadwordShift;
                numPaddingQuadwords = numQuadwords - numDmaQuadwords - numFifoQuadwords - 1;
            }
            break;
        case SCE_GS_PSMCT24:
        case SCE_GS_PSMZ24:
            size = width * height * 3;
            numBytes = size & kQuadwordMask;
            numFifoQuadwords = (size >> kQuadwordShift) & kDmaBlockMask;
            numDmaQuadwords = (size >> kQuadwordShift) & ~kDmaBlockMask;
            if (numBytes == 0)
            {
                paddedHeight = height;
                numPaddingQuadwords = 0;
            }
            else
            {
                paddedHeight = (height + 15) & ~15U;
                numQuadwords = (width * paddedHeight * 3) >> kQuadwordShift;
                numPaddingQuadwords = numQuadwords - numDmaQuadwords - numFifoQuadwords - 1;
            }
            break;
        case SCE_GS_PSMCT16:
        case SCE_GS_PSMCT16S:
        case SCE_GS_PSMZ16:
        case SCE_GS_PSMZ16S:
            size = width * height * 2;
            numBytes = size & kQuadwordMask;
            numFifoQuadwords = (size >> kQuadwordShift) & kDmaBlockMask;
            numDmaQuadwords = (size >> kQuadwordShift) & ~kDmaBlockMask;
            if (numBytes == 0)
            {
                paddedHeight = height;
                numPaddingQuadwords = 0;
            }
            else
            {
                paddedHeight = (height + 7) & ~7U;
                numQuadwords = (width * paddedHeight * 2) >> kQuadwordShift;
                numPaddingQuadwords = numQuadwords - numDmaQuadwords - numFifoQuadwords - 1;
            }
            break;
        case SCE_GS_PSMT8:
        case SCE_GS_PSMT8H:
            size = width * height;
            numBytes = size & kQuadwordMask;
            numFifoQuadwords = (size >> kQuadwordShift) & kDmaBlockMask;
            numDmaQuadwords = (size >> kQuadwordShift) & ~kDmaBlockMask;
            if (numBytes == 0)
            {
                paddedHeight = height;
                numPaddingQuadwords = 0;
            }
            else
            {
                paddedHeight = (height + 7) & ~7U;
                numQuadwords = (width * paddedHeight) >> kQuadwordShift;
                numPaddingQuadwords = numQuadwords - numDmaQuadwords - numFifoQuadwords - 1;
            }
            break;
    }

    if (numBytes)
    {
        uint64_t* pTrxreg = (uint64_t*)((unsigned int)&pImage->trxreg | kUncached);
        *pTrxreg = SCE_GS_SET_TRXREG(pImage->trxreg & kSizeMask, paddedHeight);
    }

    while (*D1_CHCR & D_CHCR_STR_M)
    {
        if (HasTimedOut(timeout))
        {
            scePrintf("sceGsExecStoreImage: DMA Ch.1 does not terminate\r\n");
            return -1;
        }
    }

    unsigned long imr = sceGsPutIMR(sceGsGetIMR() | GS_IMR_FINISHMSK_M);
    *GS_CSR = GS_CSR_FINISH_M;

    *D1_QWC = sizeof(sceGsStoreImage) / sizeof(u_long128);
    *D1_MADR = (unsigned int)pImage & kPhysicalAddressMask;
    *D1_CHCR = D_CHCR_STR_M | D_CHCR_DIR_M;

    while (*D1_CHCR & D_CHCR_STR_M)
    {
        if (HasTimedOut(timeout))
        {
            scePrintf("sceGsExecStoreImage: DMA Ch.1 does not terminate\r\n");
            return -1;
        }
    }

    while (!(*GS_CSR & GS_CSR_FINISH_M))
    {
        if (HasTimedOut(timeout))
        {
            scePrintf("sceGsExecStoreImage: GS does not terminate\r\n");
            *VIF1_FIFO = s_enablePath3;
            return -1;
        }
    }

    *VIF1_STAT = VIF1_STAT_FDR_M;
    *GS_BUSDIR = 1;

    if (numDmaQuadwords)
    {
        *D1_QWC = numDmaQuadwords;
        *D1_MADR = (unsigned int)pData & kPhysicalAddressMask;
        *D1_CHCR = D_CHCR_STR_M;
        while (*D1_CHCR & D_CHCR_STR_M)
        {
            if (HasTimedOut(timeout))
            {
                scePrintf("sceGsExecStoreImage: DMA Ch.1 (GS->MEM) does not terminate\r\n");
                ResetGsPath();
                return -1;
            }
        }
    }

    int i;
    for (i = 0; i < numFifoQuadwords; i++)
    {
        while (!(*VIF1_STAT & VIF1_STAT_FQC_M))
        {
            if (HasTimedOut(timeout))
            {
                scePrintf("sceGsExecStoreImage: Enough data does not reach VIF1\n");
                ResetGsPath();
                return -1;
            }
        }
        pData[numDmaQuadwords + i] = *VIF1_FIFO;
    }

    if (numBytes)
    {
        while (!(*VIF1_STAT & VIF1_STAT_FQC_M))
        {
            if (HasTimedOut(timeout))
            {
                scePrintf("sceGsExecStoreImage: Enough data does not reach VIF1\n");
                ResetGsPath();
                return -1;
            }
        }

        union
        {
            u_long128 quadword;
            unsigned char bytes[sizeof(u_long128)];
        };
        quadword = *VIF1_FIFO;
        for (i = 0; i < numBytes; i++)
        {
            ((unsigned char*)&pData[numDmaQuadwords + numFifoQuadwords])[i] = bytes[i];
        }

        for (i = 0; i < numPaddingQuadwords; i++)
        {
            while (!(*VIF1_STAT & VIF1_STAT_FQC_M))
            {
                if (HasTimedOut(timeout))
                {
                    scePrintf("sceGsExecStoreImage: Enough data does not reach VIF1\n");
                    ResetGsPath();
                    return -1;
                }
            }
            quadword = *VIF1_FIFO;
        }
    }

    *VIF1_STAT = 0;
    *GS_BUSDIR = 0;
    sceGsPutIMR(imr);
    *GS_CSR = GS_CSR_FINISH_M;
    *VIF1_FIFO = s_enablePath3;
    return 0;
}

bool EPs2Graphics::InitScreenShotAllocator()
{
    if (m_pScreenShotAllocator)
    {
        return true;
    }

    void* pMemory = _screenShotMemory;
    size_t size = (size_t)_screenShotMemorySize;
    if (size)
    {
        m_pScreenShotAllocator = new EA::Allocator::GeneralAllocator(NULL, 0, true, false, NULL, NULL);
        m_pScreenShotAllocator->Init(pMemory, size, true, false, NULL, NULL);
        return true;
    }
    return false;
}

void EPs2Graphics::GetFrameImage(unsigned int* pPixels, int block, int size, int psm)
{
    GetVramImage(pPixels, block, m_xScreen, m_yScreen / 2, psm);
    GetVramImage(pPixels + size / 2 / sizeof(unsigned int), block + size / 2 / EPs2VramManager::kBlockSize, m_xScreen,
                 m_yScreen / 2, psm);
}

void EPs2Graphics::ScreenToRaster(int x, int y, EVec2& raster)
{
    raster.x = x + (kRasterCenter - m_xScreen / 2);
    raster.y = y + (kRasterCenter - m_yScreen / 2);
}

void EPs2Graphics::GetScissorRect(TRect<float>* pRect, TRect<float>& rect, TRect<float>& offset)
{
    pRect->left = rect.left - offset.left;
    pRect->top = rect.top - offset.top - 1.0f;
    pRect->right = rect.right - offset.left;
    pRect->bottom = rect.bottom - offset.top - 1.0f;
}

void EPs2Graphics::GetVramImage(void* pData, short block, short width, short height, short psm)
{
    static const int kBufferWidthShift = 6;

    int bufferWidth = width >> kBufferWidthShift;
    sceGsStoreImage image;
    sceGsSetDefStoreImage(&image, block, bufferWidth > 0 ? bufferWidth : 1, psm, 0, 0, width, height);
    FlushCache(WRITEBACK_DCACHE);

    _ps2Renderer.Suspend();
    WaitVifAndGif();
    if (StoreImage(&image, (u_long128*)pData))
    {
        EA_DEBUG_BREAK();
    }
    _ps2Renderer.Resume();
}

void EPs2Graphics::BeginScreenShot(const char* fn, int tilesX, int tilesY)
{
    if (!InitScreenShotAllocator())
    {
        return;
    }

    if (m_pScreenShotPixels)
    {
        m_pScreenShotAllocator->Free(m_pScreenShotPixels);
    }
    m_pScreenShotPixels = (unsigned int*)m_pScreenShotAllocator->MallocAligned(
        m_xScreen * tilesX * m_yScreen * sizeof(unsigned int), kScreenShotAlignment, 0, 0);

    if (!m_pScreenShotWriter)
    {
        m_pScreenShotWriter = new TGAWriter;
    }
    TGA_INFO& info = m_pScreenShotWriter->GetInfo();
    info.width = m_xScreen * tilesX;
    info.height = m_yScreen * tilesY;
    m_pScreenShotWriter->OpenTGA(fn, info);
}

void EPs2Graphics::CaptureScreenShotTile(const char* fn, int x, int y, int tilesX, int tilesY, bool bWriteFile)
{
    static const int kPixelSize = sizeof(unsigned int);
    static const int kBlockSize = EPs2VramManager::kBlockSize;

    if (!InitScreenShotAllocator())
    {
        return;
    }
    if (bWriteFile && !fn)
    {
        return;
    }
    // POTENTIAL RETAIL BUG: BeginScreenShot creates the writer, but isn't reached without one
    if (!m_pScreenShotWriter)
    {
        return;
    }

    if (bWriteFile)
    {
        BeginScreenShot(fn, 1, 1);
    }
    if (!m_pScreenShotPixels)
    {
        return;
    }

    int block = m_pDrawBlock->address / EPs2VramManager::kBlockSize;
    int numPixels = m_xScreen * m_yScreen;
    int psm;
    int bytesPerPixel;
    GetFrameFormatInfo(m_drawFormat, psm, bytesPerPixel);
    int size = numPixels * bytesPerPixel;
    if (bytesPerPixel == kPixelSize)
    {
        unsigned int* pPixels = (unsigned int*)m_pScreenShotAllocator->MallocAligned(size, kScreenShotAlignment, 0, 0);
        if (pPixels)
        {
            GetVramImage(pPixels, block, m_xScreen, m_yScreen / 2, psm);
            GetVramImage(pPixels + size / 2 / kPixelSize, block + size / 2 / kBlockSize, m_xScreen, m_yScreen / 2, psm);

            for (int row = 0; row < m_yScreen; row++)
            {
                int nextTile = y + 1;
                int rowSize = tilesX * m_xScreen;
                int tileOffset = (tilesY - nextTile) * (m_yScreen * rowSize);
                unsigned char* pDest = (unsigned char*)&m_pScreenShotPixels[tileOffset + row * rowSize + x * m_xScreen];
                for (int column = 0; column < m_xScreen; column++)
                {
                    int nextRow = row + 1;
                    unsigned int pixel = pPixels[(m_yScreen - nextRow) * m_xScreen + column];
                    *pDest++ = pixel;
                    *pDest++ = pixel >> 8;
                    *pDest++ = pixel >> 16;
                    *pDest++ = 255;
                }
            }
            m_pScreenShotAllocator->Free(pPixels);
        }
    }

    FlushCache(WRITEBACK_DCACHE);
    if (bWriteFile)
    {
        WriteScreenShotRow(1, 1);
        EndScreenShot();
    }
}

void EPs2Graphics::GetScreenShot(const char* fn) { CaptureScreenShotTile(fn, 0, 0, 1, 1, true); }

void EPs2Graphics::WriteScreenShotRow(int tilesX, int tilesY)
{
    if (m_pScreenShotWriter && m_pScreenShotPixels)
    {
        m_pScreenShotWriter->WriteTGARows(m_pScreenShotPixels, m_xScreen * tilesX, m_yScreen);
    }
}

void EPs2Graphics::EndScreenShot()
{
    if (m_pScreenShotWriter)
    {
        m_pScreenShotWriter->CloseTGA();
        delete m_pScreenShotWriter;
        m_pScreenShotWriter = NULL;
    }
    if (m_pScreenShotPixels && m_pScreenShotAllocator)
    {
        m_pScreenShotAllocator->Free(m_pScreenShotPixels);
        m_pScreenShotPixels = NULL;
    }
}

void EPs2Graphics::GrabFrameBufferChunk32(int x, int y, int width, int height, unsigned int* pPixels, int* pSize)
{
    static const int kPageHeight = 32;
    static const int kBlocksPerPageRow = 320;

    if (y & (kPageHeight - 1))
    {
        return;
    }
    if (!InitScreenShotAllocator())
    {
        return;
    }

    Flush();
    int maxSize = *pSize;
    *pSize = 0;

    int psm;
    int bytesPerPixel;
    GetFrameFormatInfo(m_drawFormat, psm, bytesPerPixel);
    int block = m_pDrawBlock->address / EPs2VramManager::kBlockSize;
    int size = m_xScreen * height * bytesPerPixel;
    if (bytesPerPixel != 4)
    {
        return;
    }

    unsigned int* pImage = (unsigned int*)m_pScreenShotAllocator->MallocAligned(size, kScreenShotAlignment, 0, 0);
    if (!pImage)
    {
        return;
    }

    GetVramImage(pImage, y / kPageHeight * kBlocksPerPageRow + block, m_xScreen, height, psm);

    int offset = 0;
    unsigned int* pRow = pImage;
    int rowSize = width * sizeof(unsigned int);
    for (int row = 0; row < height; row++, pRow += m_xScreen)
    {
        if (offset + rowSize <= maxSize)
        {
            memcpy(pPixels + offset / 4, pRow + x, rowSize);
            *pSize += rowSize;
            offset += rowSize;
        }
        else
        {
            break;
        }
    }
    m_pScreenShotAllocator->Free(pImage);
}

static const int kRandMultiplier = 1103515245;
static const int kRandIncrement = 12345;
static const int kRandRange = 32768;

static inline float SeedToFraction(int seed) { return seed / 65536 % kRandRange * (1.0f / kRandRange); }

void EPs2Graphics::DrawCensorRects(ERC* prc)
{
    static const int kCensorSurfaceSize = 128;
    static const int kMinCensorCells = 2;

    for (int c = 0; c < m_currentCensor; c++)
    {
        float depth = ECLAMP(m_rgCensorUpperLeft[c].z, 0.0f, 1.0f);
        float centerX = (m_rgCensorUpperLeft[c].x + m_rgCensorLowerRight[c].x) * 0.5f;
        float centerY = (m_rgCensorUpperLeft[c].y + m_rgCensorLowerRight[c].y) * 0.5f;
        float width = (m_rgCensorLowerRight[c].x - m_rgCensorUpperLeft[c].x) * m_xScreen;
        float height = (m_rgCensorLowerRight[c].y - m_rgCensorUpperLeft[c].y) * m_yScreen;
        EVec2 lowerRight = m_rgCensorLowerRight[c];
        EVec2 upperLeft = m_rgCensorUpperLeft[c];

        if (width > kCensorSurfaceSize)
        {
            width = kCensorSurfaceSize;
            lowerRight.x = centerX + width / (2.0f * m_xScreen);
            upperLeft.x = centerX - width / (2.0f * m_xScreen);
        }
        if (height > kCensorSurfaceSize)
        {
            height = kCensorSurfaceSize;
            float halfHeight = height / (2.0f * m_yScreen);
            lowerRight.y = centerY + halfHeight;
            upperLeft.y = centerY - halfHeight;
        }
        if (lowerRight.y > 1.0f)
        {
            lowerRight.y = 1.0f;
            height = (1.0f - upperLeft.y) * m_yScreen;
        }
        if (lowerRight.x > 1.0f)
        {
            lowerRight.x = 1.0f;
            width = (1.0f - upperLeft.x) * m_xScreen;
        }
        if (upperLeft.y < 0.0f)
        {
            upperLeft.y = 0.0f;
            height = lowerRight.y * m_yScreen;
        }
        if (upperLeft.x < 0.0f)
        {
            upperLeft.x = 0.0f;
            width = lowerRight.x * m_xScreen;
        }

        EVec2 sourceUpperLeft(upperLeft.x * m_xScreen / EPs2Texture::kFrameBufferTextureSize,
                              upperLeft.y * m_yScreen / EPs2Texture::kFrameBufferTextureSize);
        EVec2 sourceLowerRight(lowerRight.x * m_xScreen / EPs2Texture::kFrameBufferTextureSize,
                               lowerRight.y * m_yScreen / EPs2Texture::kFrameBufferTextureSize);
        EVec2 copyUpperLeft(0.0f, 0.0f);
        EVec2 copyLowerRight(width / kCensorSurfaceSize, height / kCensorSurfaceSize);

        ERenderSurfaceDef rsd;
        rsd.xsize = kCensorSurfaceSize;
        rsd.ysize = kCensorSurfaceSize;
        rsd.flags = E_RSD_CLEAR | E_RSD_POINT_FILTER | E_RSD_UNKNOWN8;
        rsd.format = E_RSD_FORMAT_32BIT;
        rsd.bgColor = EVec3(0.0f);

        EWindow* pOldWindow = EWindow::m_pCurrentWindow;
        ERenderSurface* pSurface = _pGfx->CreateRenderSurface(rsd);
        {
            EWindow window;
            window.SetRenderSurface(pSurface, EWindow::kDefaultRenderSurface);
            window.Select(prc);
            ETexture* pTexture = GetFrameBufferTexture(E_PS2_DRAW_BUFFER);
            prc->Texture(pTexture, 0);
            prc->SetGeometryModes(0);
            prc->SetRasterModes(E_RASTER_TEXTURE, 0);
            prc->SetBlendMode(E_BLEND_ZERO, E_BLEND_ZERO, E_BLENDALPHA_FIX, E_BLEND_DST, 0.0f, 0);
            prc->AlphaTest(false, E_ALPHATEST_GEQUAL, 0.5f, 0);
            prc->SetCombineMode(E_COMBINE_REPLACE, 0);
            prc->ZTest(true, E_ZTEST_ALWAYS, 0, 0);
            prc->Rect(copyUpperLeft, copyLowerRight, sourceUpperLeft, sourceLowerRight, EVec4(1.0f, 1.0f, 1.0f, 1.0f),
                      1.0f);
        }

        pOldWindow->Select(prc);
        prc->Texture(pSurface->GetTexture(), 0);
        prc->SetGeometryModes(0);
        prc->SetRasterModes(E_RASTER_TEXTURE, 0);
        prc->SetBlendMode(E_BLEND_ZERO, E_BLEND_ZERO, E_BLENDALPHA_FIX, E_BLEND_DST, 0.0f, 0);
        prc->AlphaTest(false, E_ALPHATEST_GEQUAL, 0.5f, 0);
        prc->SetCombineMode(E_COMBINE_MODULATE, 0);
        prc->ZTest(true, E_ZTEST_LEQUAL, 0, 0);

        float left = upperLeft.x;
        float top = upperLeft.y;
        float totalWidth = lowerRight.x - left;
        if (totalWidth < 0.0f)
        {
            totalWidth = -totalWidth;
        }
        float totalHeight = lowerRight.y - top;
        if (totalHeight < 0.0f)
        {
            totalHeight = -totalHeight;
        }
        int cellsX = (int)(totalWidth * 100.0f);
        int cellsY = (int)(totalHeight * 100.0f);
        if (cellsX < kMinCensorCells)
        {
            cellsX = kMinCensorCells;
        }
        else if (cellsX > m_maxCensorCells)
        {
            cellsX = m_maxCensorCells;
        }
        if (cellsY < kMinCensorCells)
        {
            cellsY = kMinCensorCells;
        }
        else if (cellsY > m_maxCensorCells)
        {
            cellsY = m_maxCensorCells;
        }

        float cellWidth = (lowerRight.x - upperLeft.x) / cellsX;
        float cellHeight = (lowerRight.y - upperLeft.y) / cellsY;
        float textureLeft = copyUpperLeft.x;
        float textureTop = copyUpperLeft.y;
        float textureWidth = (copyLowerRight.x - textureLeft) / cellsX;
        float textureHeight = (copyLowerRight.y - textureTop) / cellsY;
        for (int y = 0; y < cellsY; y++)
        {
            for (int x = 0; x < cellsX; x++)
            {
                EVec2 cellUpperLeft(left + cellWidth * x, top + cellHeight * y);
                EVec2 cellLowerRight(cellUpperLeft.x + cellWidth, cellUpperLeft.y + cellHeight);
                EVec2 textureUpperLeft(textureLeft + textureWidth * x, textureTop + textureHeight * y);
                EVec2 textureLowerRight(textureUpperLeft.x + textureWidth, textureUpperLeft.y + textureHeight);

                int seed = (int)(_pClockMan->GetSec(&_sysclock) * 1000.0f);
                seed = seed * kRandMultiplier + kRandIncrement;
                float randomX = SeedToFraction(seed);
                seed = seed * kRandMultiplier + kRandIncrement;
                float randomY = SeedToFraction(seed);
                EVec2 textureCoord(textureUpperLeft.x + (textureLowerRight.x - textureUpperLeft.x) * randomX,
                                   textureUpperLeft.y + (textureLowerRight.y - textureUpperLeft.y) * randomY);
                prc->Rect(cellUpperLeft, cellLowerRight, textureCoord, textureCoord, EVec4(1.5f, 1.5f, 1.5f, 2.0f),
                          depth);
            }
        }
        _pGfx->Destroy(pSurface);
    }
    m_currentCensor = 0;
}

void EPs2Graphics::ClearStencilBuffer() {}

ETexture* EPs2Graphics::GetShadowMapTexture() { return m_pShadowMapRenderSurface->GetTexture(); }

ERenderSurface* EPs2Graphics::GetShadowMapRenderSurface() { return m_pShadowMapRenderSurface; }

void EPs2Graphics::BeginFrame()
{
    m_frameBufferClear = m_frameBufferClearRequest;
    if (m_movieMode != _ps2Renderer.m_movieMode)
    {
        _ps2Renderer.QueueSetupFrameBuffer();
        _ps2Renderer.Suspend();
        _ps2Renderer.m_movieMode = m_movieMode;
        if (m_movieMode)
        {
            _ps2Display.dispfb1.PSM = SCE_GS_PSMCT32;
            _ps2Display.circuit2.dispfb.PSM = SCE_GS_PSMCT32;
            *GIF_MODE &= ~(GIF_MODE_M3R_M | GIF_MODE_IMT_M);
        }
        else
        {
            _ps2Display.dispfb1.PSM = SCE_GS_PSMCT16S;
            _ps2Display.circuit2.dispfb.PSM = SCE_GS_PSMCT16S;
            *GIF_MODE = (*GIF_MODE | GIF_MODE_IMT_M) & ~GIF_MODE_M3R_M;
        }

        tGS_PMODE pmode = _ps2Display.circuit2.pmode;
        pmode.EN1 = 0;
        pmode.EN2 = 0;
        *GS_PMODE = ToRegister(pmode);
        _ps2Renderer.Resume();
    }

    m_unknown728 = 0;
    if (!_ps2Renderer.m_movieMode)
    {
        DoSetupFrameBuffer(E_PS2_DRAW_BUFFER);
    }
    EWindow::m_pCurrentWindow = NULL;
    m_insideBeginEnd = true;
}

static unsigned int s_frameDataUsed = 0;
static unsigned int s_frameDataPeakUsed = 0;
static const char* s_pszRemovedCode = "Removed code.";

void EPs2Graphics::EndFrame()
{
    if (s_frameDataUsed > s_frameDataPeakUsed)
    {
        s_frameDataPeakUsed = s_frameDataUsed;
    }
    s_frameDataUsed = 0;

    DeselectTextures();
    m_insideBeginEnd = false;
    if (!_ps2Renderer.m_movieMode)
    {
        _ps2Renderer.QueueSetupFrameBuffer();
        _ps2Renderer.SetupFrameBuffer();

        E3DWindow window;
        ERC* prc = Open(RC_IMMEDIATE);
        prc->ZTest(false, E_ZTEST_ALWAYS, 1, 0);
        prc->EnableRasterModes(0, 0);
        prc->AlphaTest(false, E_ALPHATEST_GEQUAL, 0.5f, 0);
        prc->SetCombineMode(E_COMBINE_MODULATE, 0);
        UnknownBeginDisplayCopy();

        EPs2Texture* pTexture = (EPs2Texture*)GetFrameBufferTexture(E_PS2_DRAW_BUFFER);
        uint64_t tex0 = pTexture->m_tex0;
        unsigned char filter = pTexture->m_filter;
        if (m_displayHeight == m_yScreen)
        {
            pTexture->m_filter = 0;
        }
        else
        {
            pTexture->m_filter = SCE_GS_SET_TEX1(0, 0, SCE_GS_LINEAR, SCE_GS_LINEAR, 0, 0, 0);
        }
        pTexture->m_tex0 &= ~kUseTextureAlpha;

        window.SetRenderSurface(NULL, E_PS2_DISPLAY_BUFFER);
        window.Select(prc);
        prc->Texture(pTexture, 0);
        EVec2 textureUpperLeft = GetFrameBufferTextureCoordinate(EVec2(0.0f, 0.0f));
        EVec2 textureLowerRight = GetFrameBufferTextureCoordinate(EVec2(1.0f, 1.0f));
        prc->ZTest(false, E_ZTEST_ALWAYS, 1, 0);
        prc->SetBlendMode(E_BLEND_SRC, E_BLEND_DST, E_BLENDALPHA_SRC, E_BLEND_DST, 0.0f, 0);
        prc->Rect(EVec2(0.0f, 0.0f), EVec2(1.0f, 1.0f), textureUpperLeft, textureLowerRight,
                  EVec4(1.0f, 1.0f, 1.0f, 1.0f), 0.0f);

        pTexture->m_tex0 = tex0;
        pTexture->m_filter = filter;
        Close(prc);
        UnknownEndDisplayCopy();
        _ps2Renderer.QueueSwapBuffer();
    }
    _ps2Renderer.QueueCompletionEvent(_pEngine->m_frameEvent);
}

void EPs2Graphics::DrawDepthAlphaPlane(ERC* prc, EVec4 color)
{
    static float s_alphaRampDepth;

    EPs2ImmediateRC* pRC = (EPs2ImmediateRC*)prc;
    EPs2Texture* pDepthTexture = (EPs2Texture*)GetDepthBufferTexture();
    EPs2Texture* pTexture = (EPs2Texture*)GetFrameBufferTexture(E_PS2_DRAW_BUFFER);
    pRC->CopyDepthToAlpha(pDepthTexture, pTexture, pDepthTexture, m_xScreen, m_yScreen);
    prc->ZTest(false, E_ZTEST_LESS, 1, 0);
    prc->AlphaTest(false, E_ALPHATEST_GEQUAL, 0.5f, 0);
    prc->SetBlendMode(E_BLEND_DST, E_BLEND_SRC, E_BLENDALPHA_SRC, E_BLEND_SRC, 0.0f, 0);
    prc->EnableRasterModes(E_RASTER_ALPHABLEND, 0);
    prc->Texture(pTexture, 0);

    if (pRC->m_fogChanged || s_alphaRampDepth != m_alphaPlaneDepth)
    {
        s_alphaRampDepth = m_alphaPlaneDepth;
        EVec4 fogColor = pRC->GetFogColor();
        pTexture->CreateAlphaRamp(EVec4(fogColor), pRC->GetFogValue(), m_alphaPlaneDepth);
        pRC->m_fogChanged = false;
    }
    pTexture->SetDepthAlpha(true);
    pRC->DrawFullScreenTexture();
    pTexture->SetDepthAlpha(false);
}

void EPs2Graphics::DrawAlphaPlanes(ERC* prc)
{
    if (!m_numAlphaPlanes)
    {
        return;
    }

    prc->Texture(NULL, 0);
    prc->ZTest(true, E_ZTEST_LESS, 1, 0);
    prc->AlphaTest(false, E_ALPHATEST_GEQUAL, 0.5f, 0);
    prc->SetBlendMode(E_BLEND_SRC, E_BLEND_DST, E_BLENDALPHA_SRC, E_BLEND_DST, 0.0f, 0);
    prc->EnableRasterModes(E_RASTER_ALPHABLEND, 0);
    for (int i = 0; i < m_numAlphaPlanes; i++)
    {
        prc->Rect(EVec2(0.0f, 0.0f), EVec2(1.0f, 1.0f), EVec2(0.0f, 0.0f), EVec2(0.0f, 0.0f), m_alphaPlanes[i].color,
                  m_alphaPlanes[i].depth);
    }
}

void EPs2Graphics::DrawAlphaPlane(ERC* prc)
{
    EPs2ImmediateRC* pRC = (EPs2ImmediateRC*)prc;
    if (pRC->GetFogValue() != 0.0f)
    {
        if (m_alphaPlaneMode == E_PS2_ALPHA_PLANE_DEPTH)
        {
            DrawDepthAlphaPlane(prc, pRC->GetFogColor());
        }
        else if (m_alphaPlaneMode == E_PS2_ALPHA_PLANE_LAYERS)
        {
            DrawAlphaPlanes(prc);
        }
    }
}

static inline bool IsMainThread() { return _pApp->IsCallingThread(); }

inline void EPs2Graphics::FlushAndWait(uint64_t textureBatch, uint64_t frame)
{
    _ps2ImmediateRC.Flush();
    _ps2Renderer.WaitForCompletion(textureBatch, frame);
}

void EPs2Graphics::Flush()
{
    if (!IsMainThread())
    {
        return;
    }

    LockDeletes();
    uint64_t textureBatch = EPs2Texture::GetLastPendingBatch();
    uint64_t displayListFrame = EPs2DL::GetLastPendingFrame();
    FlushAndWait(textureBatch, displayListFrame);

    EPs2Texture::DeletePendingTextures();
    EPs2DL::DeletePending();
    UnlockDeletes();
}

void EPs2Graphics::DeletePendingObjects()
{
    _ps2Gfx.LockDeletes();
    EPs2Texture::DeletePendingTextures();
    EPs2DL::DeletePending();
    _ps2Gfx.UnlockDeletes();
}

ETexture* EPs2Graphics::CreateTexture(const ETextureDef& tsd)
{
    ETexture* pTexture = AllocTexture();
    if (pTexture)
    {
        m_nTextures++;
        if (pTexture->Create(tsd))
        {
            return pTexture;
        }
        Destroy(pTexture);
    }
    return NULL;
}

void EPs2Graphics::Destroy(ETexture* pTexture)
{
    if (pTexture && _pRend)
    {
        FreeTexture(pTexture);
        m_nTextures--;
    }
}

void EPs2Graphics::DeselectTextures() {}

void EPs2Graphics::Execute(EDL* pDL, bool bWait) { _ps2Renderer.EndFrame(); }

EVec2 EPs2Graphics::GetFrameBufferTextureCoordinate(EVec2 v)
{
    float x = v.x / EPs2Texture::kFrameBufferTextureSize;
    float y = v.y / EPs2Texture::kFrameBufferTextureSize;
    return EVec2(x * m_xScreen, y * m_yScreen);
}

void EPs2Graphics::UnknownBeginDisplayCopy() {}

void EPs2Graphics::UnknownEndDisplayCopy() {}

void* EPs2Graphics::AllocVertexData(size_t size)
{
    DebugPrint(s_pszRemovedCode);
    return NULL;
}

void EPs2Graphics::FreeVertexData(void* data) { DebugPrint(s_pszRemovedCode); }

void* EPs2Graphics::AllocFrameData(size_t size, int alignment)
{
    void* pData = DMAHeap()->MallocAlignedWrapper(size, alignment, 0, 0);
    if (pData)
    {
        s_frameDataUsed += size;
    }
    return pData;
}

void EPs2Graphics::FreeFrameData(void*& pData)
{
    if (pData)
    {
        DMAHeap()->Free(pData);
        pData = NULL;
    }
}
