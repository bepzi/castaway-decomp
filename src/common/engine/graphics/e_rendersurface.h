#ifndef COMMON_ENGINE_GRAPHICS_E_RENDERSURFACE_H
#define COMMON_ENGINE_GRAPHICS_E_RENDERSURFACE_H

#include "common/base/core/e_vec3.h"
#include "common/base/core/e_rect.h"

struct ERenderSurfaceDef;
class ETexture;
class EVec3;

enum ERenderSurfaceFlag
{
    E_RSD_DEPTH = 1 << 0,
    E_RSD_CLEAR = 1 << 1,
    E_RSD_KEEP_IMAGE = 1 << 2,
    E_RSD_POINT_FILTER = 1 << 3,
    E_RSD_UNKNOWN8 = 1 << 8
};

enum ERenderSurfaceFormat
{
    E_RSD_FORMAT_16BIT = 0,
    E_RSD_FORMAT_32BIT = 1
};

struct ERenderSurfaceDef
{
    ERenderSurfaceDef()
    {
        ysize = 0x40;
        xsize = 0x40;
        flags = E_RSD_DEPTH | E_RSD_CLEAR;
        format = E_RSD_FORMAT_32BIT;
        zformat = 1;
        bgColor = EVec3(0.0f);
    }

    int xsize;
    int ysize;
    unsigned int flags;
    EVec3 bgColor;
    int format;
    int zformat;
};

class ERenderSurface
{
public:
    virtual ~ERenderSurface();
    virtual bool Create(const ERenderSurfaceDef& rsd);
    virtual void GetOutputRect(TRect<float>& r);
    virtual void SetBackgroundColor(const EVec3&) = 0;
    virtual unsigned int GetXSize();
    virtual unsigned int GetYSize();
    virtual void SetFlags(unsigned int);
    virtual unsigned int GetFlags() { return m_rsd.flags; }
    virtual void GetImageData(void*) = 0;
    virtual bool CopyToTexture(ETexture* destTexture) = 0;
    virtual ETexture* GetTexture() = 0;
    virtual void Select() = 0;
    ERenderSurface();
    bool SetSizeAndFormat(int xsize, int ysize, int format);

protected:
    friend class ENgcRenderer;

    ERenderSurfaceDef m_rsd;
};

#endif
