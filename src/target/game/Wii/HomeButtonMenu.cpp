#include "common/base/e_standard_heap.h"
#include "target/game/Wii/homebuttonmenu.h"
#include "target/game/Wii/TRCWiiCoreHandlers.h"
#include "common/engine/core/e_audio.h"
#include "common/engine/ngc/e_ngcrenderstatecache.h"
#include "target/game/Wii/TRCWiiHomeButton.h"
#include "common/engine/manager/e_ctrlmanager.h"
#include "common/engine/ngc/e_ngcmovie.h"
#include "common/engine/graphics/e_graphics.h"
#include "common/engine/ngc/e_ngcrenderer.h"
#include "common/engine/ngc/e_ngcaudio.h"
#include "target/game/simulator/core/globs.h"
#include "common/engine/ngc/e_ngcengine.h"
#include "common/engine/effects/ngc/frameeffectsngc.h"
#include <revolution/VI/vi.h>
#include "target/game/simulator/core/gamesound.h"
#include "common/engine/wii/e_wiictrlmanager.h"
#include "common/engine/ngc/xfont.h"

PetsHomeButton _wiiHomeButton;

PetsHomeButton::PetsHomeButton() : pHomeButton(NULL) {}

PetsHomeButton::~PetsHomeButton()
{
    TRCHomeButton::Destroy(pHomeButton);
    pHomeButton = NULL;
}

static void* HBAllocFuncAlign(const char*, int size, int align);
static void* HBAllocFunc(const char*, int size);
static unsigned char HBFreeFunc(void* ptr);

bool PetsHomeButton::Init()
{
    TRCWiiInit initParams;
    initParams.pAllocAlignFunc = (void* (*)(char*, int, int))HBAllocFuncAlign;
    initParams.pAllocFunc = (void* (*)(char*, int))HBAllocFunc;
    initParams.pFreeFunc = HBFreeFunc;
    pHomeButton = TRCHomeButton::Create(&initParams);
    if (!pHomeButton->Init("data/HomeButton2", TRCHomeButton::INPUT_KPAD))
    {
        TRCHomeButton::Destroy(pHomeButton);
        pHomeButton = NULL;
        return true;
    }
    return false;
}

void PetsHomeButton::PostRenderRestoreStates()
{
    GXSetTevSwapModeTable(GX_TEV_SWAP1, GX_CH_RED, GX_CH_ALPHA, GX_CH_ALPHA, GX_CH_ALPHA);
    GXSetTevSwapModeTable(GX_TEV_SWAP2, GX_CH_BLUE, GX_CH_BLUE, GX_CH_BLUE, GX_CH_ALPHA);
}

void PauseAllSounds(bool bPause)
{
    if (bPause)
    {
        if (GetSoundPlayer())
        {
            GetSoundPlayer()->PauseMusic();
            GetSoundPlayer()->PauseSounds();
        }

        if (_pActualAudio)
        {
            _pActualAudio->PauseFX();
            _pActualAudio->PauseMusic();
            _pActualAudio->Flush(true);
            _pActualAudio->Update();
            _pActualAudio->Update();
        }

        ENgcMovie::PauseSound(true);
        gAudioEnabled = 0;
    }
    else
    {
        gAudioEnabled = 1;
        if (GetSoundPlayer())
        {
            GetSoundPlayer()->ResumeSounds();
            GetSoundPlayer()->ResumeMusic();
        }

        if (_pActualAudio)
        {
            _pActualAudio->ResumeMusic();
            _pActualAudio->ResumeFX();
        }
        ENgcMovie::PauseSound(false);
    }
}

void PetsHomeButton::UpdateDraw(bool bHomeButtonPressed)
{
    if (!pHomeButton || pHomeButton->IsEnabled())
    {
        return;
    }

    bool bBanIconActive = pHomeButton->IsBanIconActive();
    if (bHomeButtonPressed)
    {
        pHomeButton->StartUpHomeMenu(_pGfx->GetWiiWideScreen());
    }

    pHomeButton->Update();
    if (bBanIconActive || pHomeButton->IsBanIconActive())
    {
        _ngcRenderer.GetRenderStateCache()->Invalidate();
        _ngcRenderer.GetRenderStateCache()->Apply(false);
        PostRenderRestoreStates();
    }
}

void PetsHomeButton::PostFrameUpdate(bool bHomeButtonPressed)
{
    if (!pHomeButton || !pHomeButton->IsEnabled() || !bHomeButtonPressed)
        return;

    pHomeButton->StartUpHomeMenu(_pGfx->GetWiiWideScreen());
    m_bOldDPDState = _pCtrlMan->IsDPDEnabled();
    _pCtrlMan->ToggleDPD(true);
    if (pHomeButton->GetHomeMenuState() != MENU_VISIBLE)
    {
        return;
    }

    PauseAllSounds(true);
    _VITimeToDIM oldDimTime = VISetTimeToDimming(VI_DM_DEFAULT);
    _ngcRenderer.ForceDisableFullSceneAA(true);

    while (pHomeButton->GetHomeMenuState() == MENU_VISIBLE)
    {
        _pGfx->BeginFrame();
        DrawPrevFrameBufferToScreen();
        int numOfFullScenePasses = GetCurrentRenderer()->GetNumberOfFullScenePasses();
        for (int i = 0; i < numOfFullScenePasses; i++)
        {
            GetCurrentRenderer()->BeginFullScenePass(i);
            pHomeButton->Update();
            GetCurrentRenderer()->EndFullScenePass(i);
        }

        _ngcRenderer.GetRenderStateCache()->Invalidate();
        _pGfx->EndFrame();
    }

    _ngcRenderer.ForceDisableFullSceneAA(false);
    PostRenderRestoreStates();
    VISetTimeToDimming(oldDimTime);

    switch (pHomeButton->GetShutdownButton())
    {
        case HBM_SELECT_BTN1:
            RequestReset(RESET_RETURN_TO_MENU);
            return;
        case HBM_SELECT_BTN2:
            RequestReset(RESET_RESTART_GAME);
            return;
        default:
            _pCtrlMan->ToggleDPD(m_bOldDPDState);
            PauseAllSounds(false);
            break;
    }
}

static void* HBAllocFuncAlign(const char*, int size, int align)
{ return MainHeap()->MallocAlignedWrapper(size, align, 0, 0); }

static void* HBAllocFunc(const char*, int size) { return MainHeap()->MallocWrapper(size, 0); }

static unsigned char HBFreeFunc(void* ptr)
{
    MainHeap()->Free(ptr);
    return 1;
}

struct texel888
{
    unsigned char b;
    unsigned char g;
    unsigned char r;
};

void DrawBanIconToFB(unsigned char* pData, int dx, int dy, int w, int h, float alpha)
{
    static unsigned char backgroundColor[3];
    texel888* pTexelData = (texel888*)pData;
    for (int y = 0; y < h; y++)
    {
        for (int x = 0; x < w; x++)
        {
            texel888& src = pTexelData[(h - y - 1) * w + x];
            unsigned char dst[3];
            dst[0] = backgroundColor[0] * (1.0f - alpha) + src.r * alpha;
            dst[1] = backgroundColor[1] * (1.0f - alpha) + src.g * alpha;
            dst[2] = backgroundColor[2] * (1.0f - alpha) + src.b * alpha;
            XFONTDrawRGBPixel(dst, dx, dy, x, y);
        }
    }
}

static const int kBanIconX = 64;
static const int kBanIconY = 64;
static const int kBanIconSize = 56;

bool HomeButton_DiskEjectUpdate()
{
    TRCHomeButton* pHomeButton = _wiiHomeButton.GetTRCHomeButton();
    if (pHomeButton && pHomeButton->GetBanIconData())
    {
        if (pHomeButton->WasHomeButtonPressedThisFrame())
        {
            pHomeButton->TriggerHomeMenuBanIcon();
        }
        if (pHomeButton->IsBanIconActive())
        {
            float alpha = pHomeButton->UpdateBanIconAlpha();
            DrawBanIconToFB(pHomeButton->GetBanIconData(), kBanIconX, kBanIconY, kBanIconSize, kBanIconSize, alpha);
            return true;
        }
    }
    return false;
}
