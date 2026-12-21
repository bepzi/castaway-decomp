#ifndef TARGET_GAME_LOADINGSCREEN_H
#define TARGET_GAME_LOADINGSCREEN_H

#include <stddef.h>
#include "common/base/e_standard_heap.h"

#include "target/game/aptstring.h"
#include "target/game/simulator/utility/bstring2.h"
#include "common/engine/graphics/e_3dwindow.h"

class ERC;
class ERShader;
class TIRTarget;

class CLoadingScreen
{
public:
    static const int kNumFeet = 14;

    enum eLoadingScreenMode
    {
        eLoadingScreenMode_to_main = 0,
        eLoadingScreenMode_to_main_with_iris = 1,
        eLoadingScreenMode_to_pregame = 2,
        eLoadingScreenMode_to_cas = 3,
        eLoadingScreenMode_to_freeplay = 4,
        eLoadingScreenMode_to_caf = 5,
        eLoadingScreenMode_to_lot = 6,
        eLoadingScreenMode_to_lot_with_iris = 7,
        eLoadingScreenMode_from_cas = 8,

        eLoadingScreenMode_LAST
    };

public:
    virtual ~CLoadingScreen();
    void* operator new(size_t size) { return MainHeap()->MallocAlignedWrapper(size, 16, 0, 0); }
    CLoadingScreen(CLoadingScreen::eLoadingScreenMode mode, const char*);
    static const char* ModeToText(CLoadingScreen::eLoadingScreenMode mode);
    void InitAsync();
    void Update(float dt);
    void DrawTopmost(ERC* prc, float alpha);
    const unsigned short* GetLoadString();
    void operator delete(void* p) { MainHeap()->Free(p); }

    CLoadingScreen::eLoadingScreenMode GetMode() const { return m_mode; }

    static int m_messageNumber;

private:
    E3DWindow m_win;
    bool m_bDrawEnable;
    CLoadingScreen::eLoadingScreenMode m_mode;
    ERShader* m_pBgShader;
    ERShader* m_pLeftFootShader;
    ERShader* m_pRightFootShader;
    TIRTarget* m_pIrisTransition;
    bool m_bLoadingText;
    int m_updateState;
    int m_tileAnimOffset;
    AptParagraph m_paragraph;
    BString2 m_text;
    bool m_alphaOne;
    bool m_hintMessageEnable;
    int m_timeOfBirth;
    float m_totalFeetTime;
    int m_currentFoot;
    float m_feetAlphas[kNumFeet];
};

#endif
