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

bool ERenderSurface::SetSizeAndFormat(int xsize, int ysize, int format)
{
    m_rsd.xsize = xsize;
    m_rsd.ysize = ysize;
    m_rsd.format = format;
    return true;
}

void ERenderSurface::GetOutputRect(TRect<float>& r) { r.Set(0.0f, 0.0f, m_rsd.xsize - 1, m_rsd.ysize - 1); }
