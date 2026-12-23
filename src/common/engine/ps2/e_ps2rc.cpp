#include "common/engine/ps2/e_ps2rc.h"
#include "common/engine/ps2/e_ps2dl.h"
#include "common/engine/ps2/e_ps2texture.h"
#include <eestruct.h>

static const int kDefaultSurfaceWidth = 640;
static const int kDefaultSurfaceHeight = 448;
static const int kSurfaceUndefined = -1;

static const uint64_t kDefaultAlpha =
    SCE_GS_SET_ALPHA(SCE_GS_ALPHA_CS, SCE_GS_ALPHA_CD, SCE_GS_ALPHA_AS, SCE_GS_ALPHA_CD, 128);
static const uint64_t kDefaultTest = SCE_GS_SET_TEST(0, SCE_GS_ALPHA_GEQUAL, 128, 0, 0, 1, 1, SCE_GS_DEPTH_GREATER);

void EPs2RC::InitState()
{
    m_hardware.modes.geometryModes = 0;
    m_hardware.modes.rasterModes[0] = E_RASTER_GOURAUD;
    m_hardware.modes.rasterModes[1] = E_RASTER_GOURAUD | E_RASTER_CONTEXT2;
    m_hardware.modes.texCoordSources[0] = E_TCSRC_POSITION;
    m_hardware.modes.texCoordSources[1] = E_TCSRC_POSITION;
    m_hardware.modes.alpha = 1.0f;

    for (int i = 0; i < E_MAX_RENDER_PASSES; i++)
    {
        m_hardware.contexts[i].tex0.value = 0;
        m_hardware.contexts[i].tex0.address = SCE_GS_TEX0_1 + i;
        m_hardware.contexts[i].clamp.value = 0;
        m_hardware.contexts[i].clamp.address = SCE_GS_CLAMP_1 + i;
        m_hardware.contexts[i].tex1.value = SCE_GS_SET_TEX1(0, 0, SCE_GS_LINEAR, SCE_GS_LINEAR, 0, 0, 0);
        m_hardware.contexts[i].tex1.address = SCE_GS_TEX1_1 + i;
        m_hardware.contexts[i].xyOffset.value = 0;
        m_hardware.contexts[i].xyOffset.address = SCE_GS_XYOFFSET_1 + i;
        m_hardware.contexts[i].scissor.value = 0;
        m_hardware.contexts[i].scissor.address = SCE_GS_SCISSOR_1 + i;
        m_hardware.contexts[i].alpha.value = kDefaultAlpha;
        m_hardware.contexts[i].alpha.address = SCE_GS_ALPHA_1 + i;
        m_hardware.contexts[i].test.value = kDefaultTest;
        m_hardware.contexts[i].test.address = SCE_GS_TEST_1 + i;
        m_hardware.contexts[i].fba.value = 0;
        m_hardware.contexts[i].fba.address = SCE_GS_FBA_1 + i;
        m_hardware.contexts[i].frame.value = SCE_GS_SET_FRAME(0, kDefaultSurfaceWidth / kPixelsPerBufferWidth, 0, 0);
        m_hardware.contexts[i].frame.address = SCE_GS_FRAME_1 + i;
        m_hardware.contexts[i].zBuf.value = SCE_GS_SET_ZBUF(0, SCE_GS_PSMZ24, 1);
        m_hardware.contexts[i].zBuf.address = SCE_GS_ZBUF_1 + i;
    }

    m_hardware.common.mipTbp1.value = ~(uint64_t)0;
    m_hardware.common.mipTbp1.address = SCE_GS_MIPTBP1_1;
    m_hardware.common.mipTbp2.value = ~(uint64_t)0;
    m_hardware.common.mipTbp2.address = SCE_GS_MIPTBP2_1;
    m_hardware.common.dither.value = 0;
    m_hardware.common.dither.address = SCE_GS_DTHE;
    m_dirtyFlags |= kDirtyPass0 | kDirtyPass1 | kDirtyCommonRegisters | kDirtyModes;

    m_render.passes[0].alphaTest = kDefaultTest & kAlphaTestMask;
    m_render.passes[0].pTexture = NULL;
    m_render.passes[0].pLoadedTexture = NULL;
    m_render.passes[1].alphaTest = kDefaultTest & kAlphaTestMask;
    m_render.passes[1].pTexture = NULL;
    m_render.passes[1].pLoadedTexture = NULL;
    m_render.stencilTest = 0;
    m_render.surfaceWidth = kDefaultSurfaceWidth;
    m_render.surfaceHeight = kDefaultSurfaceHeight;
    m_render.pSurface = NULL;
    m_render.whichSurface = kSurfaceUndefined;
    m_render.mipBias[0] = 0.0f;
    m_render.mipBias[1] = 0.0f;
    m_render.alpha = 0.0f;
    m_render.unknown24 = 0;
    m_numSavedStates = 0;
}

void EPs2RC::Texture(ETexture* pTexture, int renderPass)
{
    if (pTexture)
    {
        m_hardware.modes.rasterModes[renderPass] |= E_RASTER_TEXTURE;
    }
    else
    {
        m_hardware.modes.rasterModes[renderPass] &= ~E_RASTER_TEXTURE;
    }

    m_render.passes[renderPass].pTexture = (EPs2Texture*)pTexture;
    m_dirtyFlags |= kDirtyTextures | kDirtyModes;
}

void EPs2RC::EnableGeometryModes(unsigned int modeFlags)
{
    m_hardware.modes.geometryModes |= modeFlags & ~E_GEOMETRY_UNKNOWN15;
    m_dirtyFlags |= kDirtyModes;
}

void EPs2RC::DisableGeometryModes(unsigned int modeFlags)
{
    m_hardware.modes.geometryModes &= ~modeFlags;
    m_dirtyFlags |= kDirtyModes;
}

void EPs2RC::SetGeometryModes(unsigned int modeFlags)
{
    m_hardware.modes.geometryModes = modeFlags & ~E_GEOMETRY_UNKNOWN15;
    m_dirtyFlags |= kDirtyModes;
}

void EPs2RC::EnableRasterModes(unsigned int modeFlags, int renderPass)
{
    m_hardware.modes.rasterModes[renderPass] |= modeFlags;
    m_dirtyFlags |= kDirtyModes;
}

void EPs2RC::DisableRasterModes(unsigned int modeFlags, int renderPass)
{
    m_hardware.modes.rasterModes[renderPass] &= ~modeFlags | E_RASTER_CONTEXT2;
    m_dirtyFlags |= kDirtyModes;
}

void EPs2RC::SetRasterModes(unsigned int modeFlags, int renderPass)
{
    if (renderPass > 0)
    {
        modeFlags |= E_RASTER_CONTEXT2;
    }
    m_hardware.modes.rasterModes[renderPass] = modeFlags;
    m_dirtyFlags |= kDirtyModes;
}

void EPs2RC::SaveState()
{
    m_savedStates[m_numSavedStates].hardware = m_hardware;
    m_savedStates[m_numSavedStates].render = m_render;
    m_numSavedStates++;
}

void EPs2RC::RestoreState()
{
    m_numSavedStates--;
    m_hardware = m_savedStates[m_numSavedStates].hardware;
    m_render = m_savedStates[m_numSavedStates].render;
    m_dirtyFlags |= kDirtyAll;
}
