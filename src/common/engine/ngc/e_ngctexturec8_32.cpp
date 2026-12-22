#include "common/engine/ngc/e_ngctexturec8_32.h"
#include "common/engine/ngc/e_ngctextureutil.h"
#include <revolution/GX/GXTexture.h>
#include "common/engine/ngc/e_ngctexturebase_enums.h"
#include "common/engine/ngc/e_ngctexturebase.h"
#include "common/engine/ngc/_gxtlutobj.h"

ENgcTextureC8_32::ENgcTextureC8_32()
    : ENgcTextureBase(GX_TF_C8, kPixelsPerTileRow, kPixelsPerTileCol)
    , m_pPaletteRG(NULL)
    , m_pPaletteBA(NULL)
    , m_pUpdatePalette(NULL)
{
}

ENgcTextureC8_32::~ENgcTextureC8_32()
{
    if (!(m_textureDef.flags & E_TEXDEF_SWIZZLED))
    {
        _textureman.Free(m_pPaletteRG);
        _textureman.Free(m_pPaletteBA);
    }
    if (m_pUpdatePalette)
    {
        MainHeap()->Free(m_pUpdatePalette);
        m_pUpdatePalette = NULL;
    }
}

bool ENgcTextureC8_32::Create(const ETextureDef& td)
{
    bool status = ENgcTextureBase::Create(td);
    if (status)
    {
        if (m_textureDef.flags & E_TEXDEF_SWIZZLED)
        {
            m_pPaletteRG = m_pPalette;
            m_pPaletteBA = m_pPalette + td.paletteSize * 2;
        }
        else
        {
            m_pPaletteRG = (unsigned char*)_textureman.Alloc(td.paletteSize * 2, 32);
            m_pPaletteBA = (unsigned char*)_textureman.Alloc(td.paletteSize * 2, 32);
        }
    }

    return status;
}

void ENgcTextureC8_32::SwizzleImage(unsigned char* src, int width, int height, unsigned char* dst)
{ ENgcTextureUtil::SwizzleToC8(src, width, height, dst); }

void ENgcTextureC8_32::UnswizzleImage(unsigned char* src, int width, int height, unsigned char* dst)
{ ENgcTextureUtil::SwizzleFromC8(src, width, height, dst); }

void* ENgcTextureC8_32::UpdatePaletteDeswizzled()
{
    m_pUpdatePalette = (unsigned long*)MainHeap()->MallocAlignedWrapper(
        m_textureDef.paletteSize * sizeof(*m_pUpdatePalette), 32, 0, 0);
    if (m_pUpdatePalette)
    {
        for (size_t i = 0; i < m_textureDef.paletteSize; i++)
        {
            m_pUpdatePalette[i] = (m_pPaletteRG[i * 2] << 16) | (m_pPaletteRG[i * 2 + 1] << 24) | m_pPaletteBA[i * 2] |
                                  (m_pPaletteBA[i * 2 + 1] << 8);
        }
    }
    return m_pUpdatePalette;
}

void ENgcTextureC8_32::UpdateEnd()
{
    if (m_updateType != E_TEXUPDATE_READONLY)
    {
        if (m_pUpdatePalette || !(m_textureDef.flags & E_TEXDEF_SWIZZLED))
        {
            unsigned char* color;
            for (size_t i = 0; i < m_textureDef.paletteSize; i++)
            {
                if (m_pUpdatePalette)
                {
                    color = (unsigned char*)&m_pUpdatePalette[i];
                }
                else
                {
                    color = &m_pPalette[i * 4];
                }

                m_pPaletteRG[i * 2] = color[1];
                m_pPaletteRG[i * 2 + 1] = color[0];
                m_pPaletteBA[i * 2] = color[3];
                m_pPaletteBA[i * 2 + 1] = color[2];
            }

            if (m_pUpdatePalette)
            {
                MainHeap()->Free(m_pUpdatePalette);
                m_pUpdatePalette = NULL;
            }
        }

        DCFlushRange(m_pPaletteRG, m_textureDef.paletteSize * 2);
        DCFlushRange(m_pPaletteBA, m_textureDef.paletteSize * 2);
    }

    if (m_pUpdatePalette)
    {
        MainHeap()->Free(m_pUpdatePalette);
        m_pUpdatePalette = NULL;
    }

    ENgcTextureBase::UpdateEnd();
}

void ENgcTextureC8_32::Select(int, int texturecount)
{
    if (!m_init)
    {
        m_init = true;
        m_tlutName = NgcNextTlut();
        GXInitTlutObj(&m_tlutObj, m_pPaletteRG, GX_TL_IA8, m_textureDef.paletteSize);
        GXInitTexObjCI(&m_texObj, m_pImage, m_textureDef.xsize, m_textureDef.ysize, m_texFormat, m_sWrap, m_tWrap, 0,
                       m_tlutName);

        m_tlutName2 = NgcNextTlut();
        GXInitTlutObj(&m_tlutObj2, m_pPaletteBA, GX_TL_IA8, m_textureDef.paletteSize);
        GXInitTexObjCI(&m_texObj2, m_pImage, m_textureDef.xsize, m_textureDef.ysize, m_texFormat, m_sWrap, m_tWrap, 0,
                       m_tlutName2);

        if (m_textureDef.flags & E_TEXDEF_MIPMAP)
        {
            GXInitTexObjLOD(&m_texObj, GX_LIN_MIP_NEAR, GX_LINEAR, 0.0f,
                            m_textureDef.mipMapLevels - 1 > 0 ? m_textureDef.mipMapLevels - 1 : 0, 0.0f, GX_FALSE,
                            GX_FALSE, GX_ANISO_1);
            GXInitTexObjLOD(&m_texObj2, GX_LIN_MIP_NEAR, GX_LINEAR, 0.0f,
                            m_textureDef.mipMapLevels - 1 > 0 ? m_textureDef.mipMapLevels - 1 : 0, 0.0f, GX_FALSE,
                            GX_FALSE, GX_ANISO_1);
        }
        else
        {
            GXInitTexObjLOD(&m_texObj, GX_LINEAR, GX_LINEAR, 0.0f, 0.0f, 0.0f, GX_FALSE, GX_FALSE, GX_ANISO_1);
            GXInitTexObjLOD(&m_texObj2, GX_LINEAR, GX_LINEAR, 0.0f, 0.0f, 0.0f, GX_FALSE, GX_FALSE, GX_ANISO_1);
        }
    }

    m_tlutName = NgcNextTlut();
    m_tlutName2 = NgcNextTlut();
    GXInitTexObjTlut(&m_texObj, m_tlutName);
    GXLoadTlut(&m_tlutObj, m_tlutName);
    GXInitTexObjTlut(&m_texObj2, m_tlutName2);
    GXLoadTlut(&m_tlutObj2, m_tlutName2);
    GXLoadTexObj(&m_texObj, (GXTexMapID)texturecount);
    GXLoadTexObj(&m_texObj2, (GXTexMapID)(texturecount + 1));
}

int ENgcTextureC8_32::GetTEVStageCount() { return 2; }

int ENgcTextureC8_32::GetTEXCount() { return 2; }
