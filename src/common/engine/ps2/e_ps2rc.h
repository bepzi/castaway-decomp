#ifndef COMMON_ENGINE_PS2_E_PS2RC_H
#define COMMON_ENGINE_PS2_E_PS2RC_H

#include <EABase/eabase.h>
#include "common/engine/graphics/e_rc.h"
#include "common/engine/graphics/e_shaderdef.h"

class EPs2Shader;
class EPs2Texture;

enum EPs2DirtyFlag
{
    kDirtyPass0 = 1 << 0,
    kDirtyPass1 = 1 << 1,
    kDirtyCommonRegisters = 1 << 2,
    kDirtyModes = 1 << 3,
    kDirtyAlpha = 1 << 4,
    kDirtyTextures = 1 << 5
};

static const int kDirtyAll = 0xff;

static const unsigned short kAlphaTestMask = 0x3fff;

static const int kPixelsPerBufferWidth = 64;

struct EPs2GsTex0
{
    unsigned int low;
    int high;
};

struct EPs2GsClamp
{ unsigned char wrapModes; };

struct EPs2GsTex1
{
    union
    {
        unsigned int filter;
        unsigned short mipMapFlags;
    };
    int mipBias;
};

struct EPs2GsXyOffset
{
    unsigned int x;
    unsigned int y;
};

struct EPs2GsScissor
{
    unsigned short left;
    unsigned short right;
    unsigned short top;
    unsigned short bottom;
};

struct EPs2GsAlpha
{
    unsigned int blend;
    int fix;
};

struct EPs2GsTest
{
    unsigned short alphaTest;
    unsigned short depthTest;
};

struct EPs2GsFba
{ unsigned char setAlphaBit; };

struct EPs2GsFrame
{
    unsigned int buffer;
    unsigned int writeMask;
};

struct EPs2GsZBuf
{
    union
    {
        unsigned int buffer;
        unsigned short base;
    };
    int writeDisabled;
};

template <class T>
struct EPs2GsRegister
{
    union
    {
        uint64_t value;
        T fields;
    };
    uint64_t address;
};

struct EPs2ContextRegisters
{
    EPs2GsRegister<EPs2GsTex0> tex0;
    EPs2GsRegister<EPs2GsClamp> clamp;
    EPs2GsRegister<EPs2GsTex1> tex1;
    EPs2GsRegister<EPs2GsXyOffset> xyOffset;
    EPs2GsRegister<EPs2GsScissor> scissor;
    EPs2GsRegister<EPs2GsAlpha> alpha;
    EPs2GsRegister<EPs2GsTest> test;
    EPs2GsRegister<EPs2GsFba> fba;
    EPs2GsRegister<EPs2GsFrame> frame;
    EPs2GsRegister<EPs2GsZBuf> zBuf;
};

struct EPs2CommonRegisters
{
    EPs2GsRegister<uint64_t> mipTbp1;
    EPs2GsRegister<uint64_t> mipTbp2;
    EPs2GsRegister<uint64_t> dither;
};

struct EPs2Modes
{
    unsigned int geometryModes;
    unsigned int rasterModes[E_MAX_RENDER_PASSES];
    int texCoordSources[E_MAX_RENDER_PASSES];
    int unknown20;
    int unknown24;
    float alpha;
};

struct EPs2HardwareState
{
    EPs2ContextRegisters contexts[E_MAX_RENDER_PASSES];
    EPs2CommonRegisters common;
    EPs2Modes modes;
} __attribute__((aligned(16)));

struct EPs2PassState
{
    unsigned short alphaTest;
    unsigned char blendFix;
    EPs2Texture* pTexture;
    EPs2Texture* pLoadedTexture;
};

struct EPs2RenderState
{
    unsigned short stencilTest;
    unsigned short surfaceWidth;
    unsigned short surfaceHeight;
    ERenderSurface* pSurface;
    int whichSurface;
    float mipBias[E_MAX_RENDER_PASSES];
    int unknown24;
    float alpha;
    EPs2PassState passes[E_MAX_RENDER_PASSES];
};

struct EPs2SavedState
{
    EPs2HardwareState hardware;
    EPs2RenderState render;
};

class EPs2RC : public ERC
{
    friend class EPs2Shader;

public:
    static const int kMaxSavedStates = 2;

    EPs2RC() : m_dirtyFlags(0), m_pShader(NULL) {}
    virtual ~EPs2RC() {}
    virtual void Texture(ETexture* pTexture, int renderPass);
    virtual void EnableGeometryModes(unsigned int modeFlags);
    virtual void DisableGeometryModes(unsigned int modeFlags);
    virtual void SetGeometryModes(unsigned int modeFlags);
    virtual void EnableRasterModes(unsigned int modeFlags, int renderPass);
    virtual void DisableRasterModes(unsigned int modeFlags, int renderPass);
    virtual void SetRasterModes(unsigned int modeFlags, int renderPass);
    virtual void SaveState();
    virtual void RestoreState();
    virtual void Unknown92(const EVec3* pColors) = 0;
    void InitState();

    EPs2HardwareState m_hardware;
    int m_dirtyFlags;
    EPs2RenderState m_render;
    EPs2Shader* m_pShader;
    EPs2SavedState m_savedStates[kMaxSavedStates];
    int m_numSavedStates;
};

#endif
