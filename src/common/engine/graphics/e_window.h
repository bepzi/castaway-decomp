#ifndef COMMON_ENGINE_GRAPHICS_E_WINDOW_H
#define COMMON_ENGINE_GRAPHICS_E_WINDOW_H

#include <stddef.h>
#include "common/base/e_standard_heap.h"
#include "common/base/core/e_rect.h"
#include "common/base/core/e_mat4.h"
#include "common/base/core/e_vec2.h"

class E3DWindow;
class ERC;
class ERenderSurface;
class ETypeInfo;
class EVec3;

enum EVideoMode
{
    E_VIDEO_MODE_NTSC = 0,
    E_VIDEO_MODE_PAL = 1
};

extern const int _iVideoMode;

class EWindow
{
public:
    static const int kDefaultRenderSurface = 5;

    virtual ~EWindow();
    virtual void Select(ERC* prc);
    void* operator new(size_t size) { return MainHeap()->MallocAlignedWrapper(size, 16, 0, 0); }
    void operator delete(void* p) { MainHeap()->Free(p); }
    void SetRect(const TRect<float>& rect)
    {
        SetInputCoordinates(rect);
        SetOutputCoordinates(rect);
        SetClip(rect);
    }
    void SetCoordinates(const TRect<float>& rIn, const TRect<float>& rOut)
    {
        SetInputCoordinates(rIn);
        SetOutputCoordinates(rOut);
    }
    void OutToIn(const EVec2& vOut, EVec2& vIn)
    {
        vIn.x = (vOut.x - m_mWindow[3][0]) / m_mWindow[0][0];
        vIn.y = (vOut.y - m_mWindow[3][1]) / m_mWindow[1][1];
    }
    EWindow();
    EWindow(const TRect<float>& rect);
    static void ScaleForScreenshot(bool bEnable, int scaleX, int scaleY, int offsetX, int offsetY);
    static void ScaleOutputRectForScreenshot(TRect<float>* r);
    static void UnscaleOutputRectForScreenshot(TRect<float>* r);
    void OutToIn(float x, float y, float& xIn, float& yIn)
    {
        xIn = (x - m_mWindow[3][0]) / m_mWindow[0][0];
        yIn = (y - m_mWindow[3][1]) / m_mWindow[1][1];
    }
    void InToOut(const EVec2& vIn, EVec2& vOut)
    {
        vOut.x = vIn.x * m_mWindow[0][0] + m_mWindow[3][0];
        vOut.y = vIn.y * m_mWindow[1][1] + m_mWindow[3][1];
    }
    void InToOut(float x, float y, float& xOut, float& yOut)
    {
        xOut = x * m_mWindow[0][0] + m_mWindow[3][0];
        yOut = y * m_mWindow[1][1] + m_mWindow[3][1];
    }
    void InToOutSize(float width, float height, float& widthOut, float& heightOut)
    {
        widthOut = width * m_mWindow[0][0];
        heightOut = height * m_mWindow[1][1];
    }
    void InToOutSize(const EVec2& vIn, EVec2& vOut)
    {
        vOut.x = vIn.x * m_mWindow[0][0];
        vOut.y = vIn.y * m_mWindow[1][1];
    }
    bool IsOutputRectSet() const { return !m_outputRectNeedsSetting; }
    static EWindow* GetCurrentWindow() { return m_pCurrentWindow; }
    static E3DWindow* GetCurrent3DWindow() { return m_pCurrent3DWindow; }
    virtual void WindowMatrixChanged() {}
    virtual void InputCoordinatesChanged() {}
    virtual void OutputCoordinatesChanged() {}
    virtual void SetRenderSurface(ERenderSurface* pSurface, int which);
    virtual E3DWindow* Cast3DWindow() { return NULL; }
    void CalcWindowMat();
    void CalcClip();
    void CalcClipIn();
    void SetClip(const TRect<float>& rClip);
    void SetInputCoordinates(const TRect<float>& rIn);
    void SetOutputCoordinates(const TRect<float>& rOut);

    EMat4 m_mWindow;
    TRect<float> m_rIn;
    TRect<float> m_rOut;
    TRect<float> m_rClipIn;
    TRect<float> m_rClipOut;
    TRect<float> m_rClipOutClamped;
    ERenderSurface* m_pRenderSurface;
    int m_whichRenderSurface;
    bool m_outputRectNeedsSetting;

    static EWindow* m_pCurrentWindow;
    static E3DWindow* m_pCurrent3DWindow;
    static EVec3 m_globalScale;
    static EVec3 m_globalOffset;
};

extern ETypeInfo* gpTypeInfo_EAnimNodeDataPos;
extern ETypeInfo* gpTypeInfo_EFontCharacter;
extern ETypeInfo* gpTypeInfo_EFontPage;
extern ETypeInfo* gpTypeInfo_EFontSize;
extern ETypeInfo* gpTypeInfo_EFontData;
extern ETypeInfo* gpTypeInfo_EMorphWeightChannelNodeDataPos;

#endif
