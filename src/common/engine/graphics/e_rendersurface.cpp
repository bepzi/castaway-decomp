#include "common/engine/graphics/e_rendersurface.h"

ERenderSurface::ERenderSurface()
{
    m_rsd.ysize = -1;
    m_rsd.xsize = -1;
}

ERenderSurface::~ERenderSurface() {}

bool ERenderSurface::Create(const ERenderSurfaceDef& rsd)
{
    m_rsd = rsd;
    return true;
}

unsigned int ERenderSurface::GetXSize() { return m_rsd.xsize; }

unsigned int ERenderSurface::GetYSize() { return m_rsd.ysize; }

void ERenderSurface::SetFlags(unsigned int p0) { m_rsd.flags = p0; }

void ERenderSurface::GetOutputRect(TRect<float>& r)
{
    float h = m_rsd.ysize - 1;
    float w = m_rsd.xsize - 1;
    r.left = 0.0f;
    r.top = 0.0f;
    r.right = w;
    r.bottom = h;
}
