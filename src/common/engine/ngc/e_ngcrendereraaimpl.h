#ifndef COMMON_ENGINE_NGC_E_NGCRENDERERAAIMPL_H
#define COMMON_ENGINE_NGC_E_NGCRENDERERAAIMPL_H

#include <revolution/GX/GXFrameBuf.h>

class NGCRendererAAImpl
{
public:
    static const unsigned char kVerticalFilterOn[7];
    static const unsigned char kAASamplePatternOn[12][2];

public:
    NGCRendererAAImpl(_GXRenderModeObj& renderMode, unsigned char*& xFrameBuffer);
    ~NGCRendererAAImpl();
    void Init();
    void* GetPreviousFrameBuffer(int* pWidth, int* pHeight);
    bool EnablePrevFrameCopy(bool enable);
    bool ForceDisableAA(bool disable);
    int GetNumberOfFullScenePasses();
    void BeginFullScenePass(int);
    void EndFullScenePass(int);
    void EndFrame();

    static unsigned char kVerticalFilterOff[7];
    static unsigned long ANTIALIASING_SCREEN_OVERLAP;
    static unsigned char garbageBuffer[];

private:
    bool m_bCopyPrevFrame;
    bool m_forceDisabled;
    _GXRenderModeObj& m_renderMode;
    unsigned char*& m_xFrameBuffer;
    void* m_prevFrameTexMem;
};

#endif
