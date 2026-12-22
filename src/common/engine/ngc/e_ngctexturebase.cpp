#include "common/engine/ngc/e_ngctexturebase.h"

int _ngcTexCount;
int _ngcTexMem;

ENgcTextureBase::~ENgcTextureBase()
{
    int dummyX;
    int dummyY;
    int bytes = ComputeMipLevelOffset(m_textureDef.mipMapLevels > 1 ? m_textureDef.mipMapLevels : 1, dummyX, dummyY);
    _ngcTexCount--;
    _ngcTexMem -= bytes;

    if (m_pCopyData)
    {
        MainHeap()->Free(m_pCopyData);
    }
    _textureman.Free(m_pImage);
    _textureman.Free(m_pPalette);

    m_pCopyData = NULL;
    m_pImage = NULL;
    m_pPalette = NULL;
}

void ENgcTextureBase::FlushImageMemoryRange(bool sync)
{
    int dummyX;
    int dummyY;
    int bytes = ComputeMipLevelOffset(m_textureDef.mipMapLevels > 1 ? m_textureDef.mipMapLevels : 1, dummyX, dummyY);
    if (sync)
    {
        DCFlushRange(m_pImage, bytes);
    }
    else
    {
        DCFlushRangeNoSync(m_pImage, bytes);
    }
}

bool ENgcTextureBase::Lock()
{
    m_lockCount++;
    return true;
}

void ENgcTextureBase::Unlock() { m_lockCount--; }

void ENgcTextureBase::Invalidate() {}

#pragma push
#pragma auto_inline off
bool ENgcTextureBase::Create(const ETextureDef& td)
{
    m_init = false;
    if (!ETexture::Create(td))
    {
        return false;
    }

    int dummyX;
    int dummyY;
    int bytes = ComputeMipLevelOffset(m_textureDef.mipMapLevels > 1 ? m_textureDef.mipMapLevels : 1, dummyX, dummyY);
    _ngcTexCount++;
    _ngcTexMem += bytes;

    m_pImage = (unsigned char*)_textureman.Alloc(bytes, 32);
    if (~m_textureDef.flags & E_TEXDEF_SWIZZLED)
    {
        m_pCopyData = (unsigned char*)MainHeap()->MallocAlignedWrapper(bytes, 32, 0, 0);
    }

    if (m_texFormat - GX_TF_C4 <= GX_TF_C14X2 - GX_TF_C4)
    {
        m_pPalette = (unsigned char*)_textureman.Alloc(
            (m_textureDef.paletteSize * m_textureDef.bitsPerPaletteEntry + 7) / 8, 32);
    }
    return true;
}
#pragma pop

static _GXTlut NgcNextTlut()
{
    static _GXTlut sTlut;
    _GXTlut tlut = sTlut;
    sTlut = (_GXTlut)((tlut + 1) % GX_BIGTLUT0);
    return tlut;
}

void ENgcTextureBase::Select(int, int texturecount)
{
    if (!m_init)
    {
        m_init = true;
        if (m_pPalette)
        {
            m_tlutName = NgcNextTlut();
            GXInitTlutObj(&m_tlutObj, m_pPalette, GX_TL_RGB5A3, m_textureDef.paletteSize);
            GXInitTexObjCI(&m_texObj, m_pImage, m_textureDef.xsize, m_textureDef.ysize, m_texFormat, m_sWrap, m_tWrap,
                           0, m_tlutName);
        }
        else
        {
            GXInitTexObj(&m_texObj, m_pImage, m_textureDef.xsize, m_textureDef.ysize, (GXTexFmt)m_texFormat, m_sWrap,
                         m_tWrap, m_textureDef.flags & E_TEXDEF_MIPMAP);
        }

        if (m_textureDef.flags & E_TEXDEF_MIPMAP)
        {
            static float lodBias;
            GXTexFilter filter = GX_LIN_MIP_LIN;
            if (m_pPalette)
            {
                filter = GX_LIN_MIP_NEAR;
            }
            int maxLod = m_textureDef.mipMapLevels - 1;
            GXInitTexObjLOD(&m_texObj, filter, GX_LINEAR, 0.0f, maxLod > 0 ? maxLod : 0, lodBias, GX_FALSE, GX_TRUE,
                            GX_ANISO_4);
        }
        else
        {
            GXInitTexObjLOD(&m_texObj, GX_LINEAR, GX_LINEAR, 0.0f, 0.0f, 0.0f, GX_FALSE, GX_FALSE, GX_ANISO_1);
        }
    }

    if (m_pPalette)
    {
        m_tlutName = NgcNextTlut();
        GXInitTexObjTlut(&m_texObj, m_tlutName);
        GXLoadTlut(&m_tlutObj, m_tlutName);
    }

    GXLoadTexObj(&m_texObj, (GXTexMapID)texturecount);
}

bool ENgcTextureBase::UpdateBegin(ETextureUpdateType type)
{
    m_Mutex.Acquire(ESyncObject::kWaitForever);
    m_updateType = type;
    return true;
}

void* ENgcTextureBase::UpdateMipLevel(int mipLevel, int& pitchX, int& pitchY)
{
    unsigned char* src;
    if (m_textureDef.flags & E_TEXDEF_SWIZZLED)
    {
        src = m_pImage;
    }
    else if (m_pCopyData)
    {
        src = m_pCopyData;
    }
    else if (m_updateType != E_TEXUPDATE_READWRITE)
    {
        int dummyX;
        int dummyY;
        int bytes =
            ComputeMipLevelOffset(m_textureDef.mipMapLevels > 1 ? m_textureDef.mipMapLevels : 1, dummyX, dummyY);
        m_pCopyData = (unsigned char*)MainHeap()->MallocAlignedWrapper(bytes, 32, 0, 0);
        src = m_pCopyData;
    }
    else
    {
        src = m_pImage;
    }

    void* offset = src + ComputeMipLevelOffset(mipLevel, pitchX, pitchY);
    pitchX = (pitchX * m_textureDef.bitsPerImagePixel + 7) / 8;
    return offset;
}

void* ENgcTextureBase::UpdatePalette() { return m_pPalette; }

void ENgcTextureBase::UpdateEnd()
{
    int dummyX;
    int dummyY;
    int paddedWidth;
    int paddedHeight;

    if (m_updateType != E_TEXUPDATE_PALETTE)
    {
        if (m_textureDef.flags & E_TEXDEF_TILE_S)
        {
            m_sWrap = GX_REPEAT;
        }
        else
        {
            m_sWrap = GX_CLAMP;
        }

        if (m_textureDef.flags & E_TEXDEF_TILE_T)
        {
            m_tWrap = GX_REPEAT;
        }
        else
        {
            m_tWrap = GX_CLAMP;
        }

        if (!(m_textureDef.flags & E_TEXDEF_SWIZZLED))
        {
            if (m_updateType != E_TEXUPDATE_READONLY)
            {
                for (int i = 0; i < (m_textureDef.mipMapLevels > 1 ? m_textureDef.mipMapLevels : 1); i++)
                {
                    ComputeMipLevelOffset(i, paddedWidth, paddedHeight);
                    SwizzleImage(m_pCopyData, paddedWidth, paddedHeight, m_pImage);
                }
            }

            if (!(m_textureDef.flags & E_TEXDEF_KEEP_COPY) && m_pCopyData)
            {
                MainHeap()->Free(m_pCopyData);
                m_pCopyData = NULL;
            }
        }

        DCFlushRange(m_pImage, ComputeMipLevelOffset(m_textureDef.mipMapLevels > 1 ? m_textureDef.mipMapLevels : 1,
                                                     dummyX, dummyY));
    }

    if (m_pPalette)
    {
        DCFlushRange(m_pPalette, (m_textureDef.paletteSize * m_textureDef.bitsPerPaletteEntry + 7) / 8);
    }
    m_Mutex.Release();
}

int ENgcTextureBase::ComputeMipLevelOffset(int mipLevel, int& pitchX, int& pitchY)
{
    int xsize = m_textureDef.xsize;
    int ysize = m_textureDef.ysize;
    int offset;

    pitchX = (xsize + (m_pixelsPerTileRow - 1)) & ~(m_pixelsPerTileRow - 1);
    pitchY = (ysize + (m_pixelsPerTileCol - 1)) & ~(m_pixelsPerTileCol - 1);
    offset = 0;

    int bpp = m_textureDef.bitsPerImagePixel;
    if (bpp == 24)
        bpp = 32;

    for (int i = 0; i < mipLevel; i++)
    {
        int bytes = (pitchX * pitchY * bpp + 7) / 8;
        bytes = ROUND_UP(bytes, 32);
        offset += bytes;
        xsize >>= 1;
        ysize >>= 1;
        pitchX = (xsize + (m_pixelsPerTileRow - 1)) & ~(m_pixelsPerTileRow - 1);
        pitchY = (ysize + (m_pixelsPerTileCol - 1)) & ~(m_pixelsPerTileCol - 1);
    }
    return offset;
}

int ENgcTextureBase::GetTEVStageCount() { return 1; }

int ENgcTextureBase::GetTEXCount() { return 1; }

void ENgcTextureBase::ClearSwizzleFlag()
{
    if (m_textureDef.flags & E_TEXDEF_SWIZZLED)
    {
        int dx;
        int dy;
        int imageBytes = ComputeMipLevelOffset(m_textureDef.mipMapLevels > 1 ? m_textureDef.mipMapLevels : 1, dx, dy);
        if (!m_pCopyData)
        {
            m_pCopyData = (unsigned char*)MainHeap()->MallocAlignedWrapper(imageBytes, 32, 0, 0);
        }

        UpdateBegin(E_TEXUPDATE_DISCARD);
        int paddedWidth;
        int paddedHeight;
        for (int i = 0; i < (m_textureDef.mipMapLevels > 1 ? m_textureDef.mipMapLevels : 1); i++)
        {
            int offset = ComputeMipLevelOffset(i, paddedWidth, paddedHeight);
            UnswizzleImage(m_pImage + offset, paddedWidth, paddedHeight, m_pCopyData + offset);
        }
        UpdateEnd();
    }

    m_textureDef.flags &= ~E_TEXDEF_SWIZZLED;
}

void ENgcTextureBase::ClearTileFlags()
{
    m_textureDef.flags &= ~E_TEXDEF_TILE_MASK;
    m_sWrap = GX_CLAMP;
    m_tWrap = GX_CLAMP;
}
