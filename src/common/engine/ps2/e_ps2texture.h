#ifndef COMMON_ENGINE_PS2_E_PS2TEXTURE_H
#define COMMON_ENGINE_PS2_E_PS2TEXTURE_H

#include <EABase/eabase.h>
#include "common/engine/graphics/e_texture.h"

class EVec4;

struct EPs2TextureTransfer
{
    unsigned short numQuadwords;
    unsigned short width;
    unsigned short height;
    unsigned char bufferWidth;
    unsigned char pixelFormat;
};

class EPs2Texture : public ETexture
{
public:
    static const int kPaletteSize8Bit = 256;
    static const int kPaletteSize4Bit = 16;
    static const int kPaletteBlocks = 4;
    static const int kFullColor = 128;
    static const int kMaxAlpha = 128;
    static const int kFrameBufferTextureLog2Size = 10;
    static const int kFrameBufferTextureSize = 1 << kFrameBufferTextureLog2Size;

    EPs2Texture();
    virtual ~EPs2Texture();
    void* operator new(size_t size) { return _textureman.Alloc(size, 16); }
    void operator delete(void* p) { _textureman.Free(p); }
    static unsigned char* AllocData(int size, int alignment)
    { return (unsigned char*)_textureman.Alloc(size, alignment); }
    static void FreeData(void* pData) { _textureman.Free(pData); }
    virtual bool Lock() { return false; }
    virtual void Unlock() {}
    virtual void Invalidate() {}
    virtual void Select(int) {}
    virtual bool UpdateBegin(ETextureUpdateType type);
    virtual void* UpdateMipLevel(int level, int& width, int& height);
    virtual void* UpdatePalette();
    virtual void UpdateEnd();
    virtual bool Create(const ETextureDef& td);
    virtual bool GetUploadSize(int& width, int& height, int bitsPerPixel);
    virtual int GetDataSize();
    void SetVramAddress(unsigned int block, int width, int height);
    void SetFrameBufferAddress(unsigned int block, int width, int height);
    void SetDepthAlpha(bool enable);
    void CreateAlphaRamp(const EVec4& color, float exponent, float depth);
    void Release();

    static bool InitClass();
    static void DeletePendingTextures();
    static uint64_t GetLastPendingBatch();

    unsigned char* m_pImageData;
    unsigned char* m_pPaletteData;
    int m_uploadSize;
    int m_vramSize;
    int m_totalSize;
    ETextureUpdateType m_updateType;
    unsigned int m_imageBlock;
    unsigned int m_paletteBlock;
    uint64_t m_tex0;
    uint64_t m_textureBatch;
    unsigned char m_clamp;
    unsigned char m_filter;
    unsigned char m_needsUpload;
    unsigned char m_canMipMap;
    unsigned char m_bufferWidth;
    unsigned char m_log2Width;
    unsigned char m_log2Height;
    unsigned char m_hasPalette;
    unsigned int m_numBlocks;
    EPs2Texture* m_pNextToSend;
    EPs2Texture* m_pNextPending;
    EPs2TextureTransfer m_imageTransfer;
    EPs2TextureTransfer m_paletteTransfer;
    bool m_uploadAs32Bit;
    unsigned char* m_pPaletteTransferData;

protected:
    void FreeData();
    bool GetVramSize(int& width, int& height, int bitsPerPixel);
    int AllocPalette(int bitsPerImagePixel, int bitsPerEntry, int numEntries);
    int GetImagePsm();
    int GetPalettePsm();
    void SetupImageTransfer(int width, int height, int size);
    void PrepareImage();
    static void SwizzlePalette(unsigned int* pPalette);

    static EPs2Texture* s_pPending;
};

#endif
