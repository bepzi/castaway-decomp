#ifndef COMMON_ENGINE_PS2_E_PS2RENDERSURFACE_H
#define COMMON_ENGINE_PS2_E_PS2RENDERSURFACE_H

#include "common/base/e_standard_heap.h"
#include "common/engine/graphics/e_rendersurface.h"
#include "common/engine/ps2/e_ps2texture.h"

struct EPs2VramBlock;

class EPs2RenderSurface : public ERenderSurface
{
public:
    static const int kNoBasePage = -1;

    EPs2RenderSurface();
    virtual ~EPs2RenderSurface();
    void* operator new(size_t size) { return MainHeap()->MallocAlignedWrapper(size, 16, 0, 0); }
    void operator delete(void* p) { MainHeap()->Free(p); }
    virtual bool Create(const ERenderSurfaceDef& rsd);
    virtual void GetOutputRect(TRect<float>& r);
    virtual void SetBackgroundColor(const EVec3& color);
    virtual void SetFlags(unsigned int flags);
    virtual void GetImageData(void* pData);
    virtual bool CopyToTexture(ETexture* pTexture);
    virtual ETexture* GetTexture() { return m_pTexture; }
    virtual void Select() {}
    virtual bool Create(const ERenderSurfaceDef& rsd, int basePage);
    void GetBufferInfo(int& width, int& height, int& basePage, int& psm, int& zBasePage, int& zPsm);
    void GetClearInfo(bool& clearColor, unsigned int& color, bool& clearDepth, float& depth);

protected:
    void Release();
    void SetupVram();
    bool SetSize(int width, int height, int format);
    void FreeVram();

    EPs2VramBlock* m_pFrameBlock;
    EPs2VramBlock* m_pDepthBlock;
    EPs2Texture* m_pTexture;
    unsigned int m_backgroundColor;
    int m_framePsm;
    int m_depthPsm;
    bool m_hasFixedAddress;
    int m_fixedBasePage;
};

#endif
