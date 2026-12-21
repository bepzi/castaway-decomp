#ifndef COMMON_ENGINE_NGC_E_NGCRENDERSURFACE_H
#define COMMON_ENGINE_NGC_E_NGCRENDERSURFACE_H

#include "common/base/core/e_rect.h"
#include "common/engine/graphics/e_rendersurface.h"

class ENgcTexture;
struct ERenderSurfaceDef;
class ETexture;
class EVec3;

class ENgcRenderSurface : public ERenderSurface
{
public:
    virtual ~ENgcRenderSurface();
    virtual bool Create(const ERenderSurfaceDef& rsd);
    virtual void GetOutputRect(TRect<float>& r);
    virtual void SetBackgroundColor(const EVec3& c);
    virtual void GetImageData(void* p);
    virtual bool CopyToTexture(ETexture* destTexture);
    virtual ETexture* GetTexture();
    virtual void Select();
    virtual void Deselect();
    ENgcRenderSurface();
    void DestroySubtextures();

protected:
    bool m_isSelected;
    ENgcTexture* m_pTexture;
};

#endif
