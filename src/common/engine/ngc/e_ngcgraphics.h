#ifndef COMMON_ENGINE_NGC_E_NGCGRAPHICS_H
#define COMMON_ENGINE_NGC_E_NGCGRAPHICS_H

#include "common/engine/graphics/e_graphics_enums.h"
#include "common/engine/graphics/e_graphics.h"

class EDL;
class EMovie;
class ERC;
class ERenderSurface;
class EShader;
class ETexture;
class EVec3;

class EGraphics;

class ENgcGraphics : public EGraphics
{
public:
    ENgcGraphics()
    {
        _pGfx = this;
        if (m_shadowMapTexture)
        {
            if (NeedFlushToDestroy(m_shadowMapTexture))
            {
                _pGfx->Flush();
            }
            _pGfx->Destroy(m_shadowMapTexture);
            m_shadowMapTexture = NULL;
        }
    }
    virtual ~ENgcGraphics();
    virtual bool Init();
    virtual void EndFrame();
    virtual void SetBackgroundColor(const EVec3& color, int alpha, bool clear);
    virtual ETexture* GetShadowMapTexture() { return m_shadowMapTexture; }
    virtual void DrawCensorRects(ERC* prc);
    virtual void Destroy(ERenderSurface* pSurf);
    virtual void GetScreenShot(const char*);
    virtual void ProcessFrameEffects();
    virtual EDL* AllocDL(RCMode);
    virtual void FreeDL(EDL* pdl, RCMode);
    virtual ERC* AllocRC(RCMode mode);
    virtual void FreeRC(ERC* prc, RCMode mode);
    virtual ETexture* AllocTexture();
    virtual void FreeTexture(ETexture* pTexture);
    virtual EShader* AllocShader();
    virtual void FreeShader(EShader* pShader);
    virtual ERenderSurface* AllocRenderSurface();
    virtual void FreeRenderSurface(ERenderSurface* p);
    virtual EMovie* AllocMovie();
    virtual void FreeMovie(EMovie* p);
    void InitShadowSurface();
    void PrepareFrameBufferToRenderShadow(ERC* prc);
    void CopyFrameBufferToShadowTexture(ERC*);

private:
    ETexture* m_shadowMapTexture;

    friend class ENgcRC;

    EShader* m_pClearZShader;
};

struct ENgcPerfStat
{
    unsigned int count;
    unsigned int cycles;
    unsigned int statid;
    char text[50];
};
static const int kNumPerf0Stats = 12;
extern ENgcPerfStat _ngcPerf0Stats[kNumPerf0Stats];
extern int _ngcPerf0StatCount;
extern bool _ngcPerfStatsEnabled;
extern ENgcGraphics _ngcGfx;

#endif
