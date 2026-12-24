#ifndef COMMON_ENGINE_PS2_E_PS2GRAPHICS_H
#define COMMON_ENGINE_PS2_E_PS2GRAPHICS_H

#include <eestruct.h>
#include <libgraph.h>
#include "common/base/core/e_mutex.h"
#include "common/base/core/e_vec4.h"
#include "common/engine/graphics/e_graphics.h"
#include "common/engine/ps2/e_ps2vrammanager.h"

class EPs2Texture;
class TGAWriter;

namespace EA
{
    namespace Allocator
    {
        class GeneralAllocator;
    }
} // namespace EA

enum EPs2FrameBuffer
{
    E_PS2_UNKNOWN_BUFFER0 = 0,
    E_PS2_UNKNOWN_BUFFER1 = 1,
    E_PS2_UNKNOWN_BUFFER2 = 2,
    E_PS2_DEPTH_BUFFER = 3,
    E_PS2_UNKNOWN_BUFFER4 = 4,
    E_PS2_DRAW_BUFFER = 5,
    E_PS2_DISPLAY_BUFFER = 6
};

enum EPs2FrameBufferFormat
{
    E_PS2_FB_DEFAULT = -1,
    E_PS2_FB_16BIT = 0,
    E_PS2_FB_32BIT = 1,
    E_PS2_FB_24BIT = 2,
    E_PS2_FB_DEPTH = 3
};

enum EPs2ZFormat
{
    E_PS2_Z_DEFAULT = -1,
    E_PS2_Z_16BIT = 0,
    E_PS2_Z_24BIT = 1,
    E_PS2_Z_32BIT = 2
};

enum EPs2AlphaPlaneMode
{
    E_PS2_ALPHA_PLANE_NONE = 0,
    E_PS2_ALPHA_PLANE_DEPTH = 1,
    E_PS2_ALPHA_PLANE_LAYERS = 2
};

struct EPs2DisplayRegisters
{
    sceGsDispEnv circuit2;
    tGS_DISPFB1 dispfb1;
    tGS_DISPLAY1 display1;
} __attribute__((aligned(16)));

struct EPs2AlphaPlane
{
    EVec4 color;
    float depth;
};

class EPs2Graphics : public EGraphics
{
    friend class EPs2Shader;

public:
    static const int kNumAlphaPlanes = 5;

    EPs2Graphics();
    virtual ~EPs2Graphics();
    virtual bool Init();
    virtual void Shutdown();
    virtual void BeginFrame();
    virtual void EndFrame();
    virtual void Flush();
    virtual float GetFarZVal() { return 0.0f; }
    virtual int GetLargestAvailableTextureMemoryBlock() { return m_vram.GetLargestAvailable(); }
    virtual void DiscardAllVram() { m_vram.DiscardAll(); }
    void UpdateLargestAvailableTextureMemoryBlock() { m_vram.UpdateLargestAvailable(); }
    EPs2VramBlock* AllocVram(const EPs2VramDef& def) { return m_vram.Alloc(def); }
    void FreeVram(EPs2VramBlock* pBlock, bool lock) { m_vram.Free(pBlock, lock); }
    void LockVram() { m_vram.Lock(); }
    void UnlockVram() { m_vram.Unlock(); }
    void LockDeletes() { m_deleteMutex.Lock(); }
    void UnlockDeletes() { m_deleteMutex.Unlock(); }
    void FlushAndWait(uint64_t textureBatch, uint64_t frame);
    virtual bool NeedFlushToDestroy(EDL*) { return false; }
    virtual bool NeedFlushToDestroy(ETexture*) { return false; }
    virtual bool NeedFlushToDestroy(ERenderSurface*) { return true; }
    virtual bool NeedFlushToDestroy(EMovie*) { return false; }
    virtual bool NeedFlushToDestroy(EShader*) { return false; }
    virtual ETexture* GetShadowMapTexture();
    virtual ERenderSurface* GetShadowMapRenderSurface();
    virtual void GetOutputRect(TRect<float>& rect, int);
    virtual void GetScissorRect(TRect<float>* pRect, TRect<float>& rect, TRect<float>&);
    virtual void DrawCensorRects(ERC* prc);
    virtual ERC* Open(RCMode mode);
    virtual EDL* Close(ERC* pRC);
    virtual ETexture* GetFrameBufferTexture(int);
    virtual ETexture* GetDepthBufferTexture();
    virtual void Execute(EDL* pDL, bool bWait);
    virtual ETexture* CreateTexture(const ETextureDef& tsd);
    virtual void Destroy(ETexture* pTexture);
    virtual void Destroy(EShader* pShader);
    virtual void* AllocVertexData(size_t size);
    virtual void FreeVertexData(void* data);
    virtual float GetNearZVal();
    virtual float GetScreenAspect();
    virtual void GetScreenShot(const char* fn);
    virtual void GrabFrameBufferChunk32(int, int, int, int, unsigned int*, int*);
    virtual void DeselectTextures();
    virtual void ClearStencilBuffer();
    virtual void DoSwapBuffer(int);
    virtual EVec2 GetFrameBufferTextureCoordinate(EVec2 v);
    virtual void DoSetupFrameBuffer(int);
    virtual EDL* AllocDL(RCMode mode);
    virtual void FreeDL(EDL* pDL, RCMode mode);
    virtual ERC* AllocRC(RCMode mode);
    virtual void FreeRC(ERC* pRC, RCMode mode);
    virtual ETexture* AllocTexture();
    virtual void FreeTexture(ETexture* pTexture);
    virtual EShader* AllocShader();
    virtual void FreeShader(EShader* pShader);
    virtual ERenderSurface* AllocRenderSurface();
    virtual void FreeRenderSurface(ERenderSurface* pSurf);
    virtual EMovie* AllocMovie();
    virtual void FreeMovie(EMovie* pMovie);
    void* AllocFrameData(size_t size, int alignment);
    void FreeFrameData(void*& pData);
    void BeginScreenShot(const char* fn, int tilesX, int tilesY);
    void CaptureScreenShotTile(const char* fn, int x, int y, int tilesX, int tilesY, bool bWriteFile);
    void WriteScreenShotRow(int tilesX, int tilesY);
    void EndScreenShot();
    void DrawAlphaPlane(ERC* prc);
    void InitDisplay();
    void SetMovieMode(bool enable);
    void GetFrameFormatInfo(int format, int& psm, int& bytesPerPixel);
    void GetDepthFormatInfo(int format, int& psm, int& bytesPerPixel)
    {
        switch (format)
        {
            case E_PS2_Z_16BIT:
                if (m_drawFormat == E_PS2_FB_32BIT)
                {
                    psm = SCE_GS_PSMZ16S;
                }
                else
                {
                    psm = SCE_GS_PSMZ16;
                }
                bytesPerPixel = 2;
                break;
            case E_PS2_Z_DEFAULT:
            case E_PS2_Z_24BIT:
                psm = SCE_GS_PSMZ24;
                bytesPerPixel = 4;
                break;
            case E_PS2_Z_32BIT:
                psm = SCE_GS_PSMZ32;
                bytesPerPixel = 4;
                break;
        }
    }
    int GetFrameSize(int format, int width, int height)
    {
        int psm;
        int bytesPerPixel;
        GetFrameFormatInfo(format, psm, bytesPerPixel);
        return width * height * bytesPerPixel;
    }
    int GetFramePitch(int format, int width)
    {
        int psm;
        int bytesPerPixel;
        GetFrameFormatInfo(format, psm, bytesPerPixel);
        return width * bytesPerPixel;
    }
    void LockVramBlock(EPs2VramBlock* pBlock) { m_vram.LockBlock(pBlock); }
    void UnlockVramBlock(EPs2VramBlock* pBlock) { m_vram.UnlockBlock(pBlock); }
    void GetBufferInfo(int buffer, int& width, int& height, int& basePage, int& psm, int& zBasePage, int& zPsm);
    unsigned int GetFrameBufferBlock(int buffer);
    void ScreenToRaster(int x, int y, EVec2& raster);
    void ResetDevices();
    bool WaitForVif1();
    bool WaitVifAndGif();
    static int StoreImage(sceGsStoreImage* pImage, u_long128* pData);
    void GetVramImage(void* pData, short block, short width, short height, short psm);
    void GetFrameImage(unsigned int* pPixels, int block, int size, int psm);
    static void DeletePendingObjects();

protected:
    void SetupFrameBuffers(bool init);
    void CreateZClearShader();
    bool InitScreenShotAllocator();
    void DrawDepthAlphaPlane(ERC* prc, EVec4 color);
    void DrawAlphaPlanes(ERC* prc);
    void UnknownBeginDisplayCopy();
    void UnknownEndDisplayCopy();

public:
    int m_unknown704;
    int m_unknown708;
    int m_unknown712;
    int m_unknown716;
    int m_unknown720;
    EShader* m_pZClearShader;
    int m_unknown728;
    ERenderSurface* m_pShadowMapRenderSurface;
    EPs2VramManager m_vram;
    int m_unknown832;
    bool m_frameBufferClearPending;
    EPs2VramBlock* m_pDisplayBlock;
    EPs2VramBlock* m_pDrawBlock;
    EPs2VramBlock* m_pDepthBlock;
    EPs2VramBlock* m_pMipMapBlock;
    EPs2VramBlock* m_pTextureBlock;
    unsigned int m_displayBasePage;
    unsigned int m_drawBasePage;
    unsigned int m_depthBasePage;
    unsigned int m_mipMapBasePage;
    unsigned int m_textureBaseBlock;
    int m_displayFormat;
    int m_drawFormat;
    int m_zFormat;
    int m_displayPsm;
    int m_drawPsm;
    int m_depthPsm;
    EPs2Texture* m_pDisplayTexture;
    EPs2Texture* m_pDrawTexture;
    EPs2Texture* m_pDepthTexture;
    EPs2Texture* m_pDepthColorTexture;
    bool m_movieMode;
    int m_displayHeight;
    EMutex m_deleteMutex;
    int m_maxCensorCells;
    int m_alphaPlaneMode;
    float m_alphaPlaneDepth;
    int m_numAlphaPlanes;
    EPs2AlphaPlane m_alphaPlanes[kNumAlphaPlanes];
    unsigned int* m_pScreenShotPixels;
    TGAWriter* m_pScreenShotWriter;
    EA::Allocator::GeneralAllocator* m_pScreenShotAllocator;
};

extern EPs2Graphics _ps2Gfx;
extern EPs2DisplayRegisters _ps2Display;

#endif
