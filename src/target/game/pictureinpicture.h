#ifndef TARGET_GAME_PICTUREINPICTURE_H
#define TARGET_GAME_PICTUREINPICTURE_H

#include <stddef.h>
#include "common/base/e_standard_heap.h"

#include "common/base/core/e_rect.h"
#include "common/engine/graphics/e_3dwindow.h"

class E3DWindow;
class ERC;
class ERFont;
class ERShader;
class EVec2;
class EVec4;
class cXObject;

class EPictureInPicture
{
public:
    virtual ~EPictureInPicture();
    virtual void DoPictureInPicture(bool inTurnOn,
                                    cXObject* inObject,
                                    bool,
                                    int inMSTimeout,
                                    int inZoom,
                                    int inSize,
                                    bool,
                                    bool justCenter,
                                    const unsigned short* inText,
                                    bool slowDownGame);
    void* operator new(size_t size) { return MainHeap()->MallocAlignedWrapper(size, 16, 0, 0); }
    void operator delete(void* p) { MainHeap()->Free(p); }
    bool IsPipActive() { return m_IsPiPActive; }
    bool SlowDownGame() { return m_SlowDownGame; }
    E3DWindow* GetWin() { return &m_Window; }
    EPictureInPicture();
    void Update();
    void Draw(ERC* prc);
    TRect<float> GetPIPRect();
    float ClampToPixelX(float x);
    float ClampToPixelY(float y);
    void SetZoomAndSize(int zoom, int size);
    void resetPiP();
    void setupPortal();

protected:
    bool m_IsPiPActive;
    cXObject* m_pLastObject;
    int m_Zoom;
    int m_Size;
    unsigned short m_DisplayText[128];
    bool m_IsThereACaption;
    float m_TimeAccumulator;
    float m_Duration;
    unsigned char m_InfiniteDuration;
    bool m_SlowDownGame;
    E3DWindow m_Window;
    ERFont* m_pFont;
    signed short m_ObjectId;
    ERShader* m_pFrameShaderTL;
    ERShader* m_pFrameShaderTR;
    ERShader* m_pFrameShaderBL;
    ERShader* m_pFrameShaderBR;
    ERShader* m_pFrameShaderTop;
    ERShader* m_pFrameShaderBottom;
    ERShader* m_pFrameShaderLeft;
    ERShader* m_pFrameShaderRight;
};

extern EVec2 _defULTextureCoord;
extern EVec2 _defLRTextureCoord;

#endif
