#ifndef TARGET_GAME_WII_TRCWIIHOMEBUTTON_H
#define TARGET_GAME_WII_TRCWIIHOMEBUTTON_H

#include <stddef.h>
#include "target/game/Wii/vec2.h"
#include <revolution/MEM/mem_allocator.h>
#include <revolution/GX/GXAttr.h>
#include <revolution/TPL/TPL.h>
#include "target/game/Wii/kpadstatus.h"
#include "target/game/Wii/hbm.h"
#include "target/game/Wii/TRCWiiCoreHandlers.h"
#include "common/engine/manager/e_ctrlmanager.h"

struct KPADStatus;
struct TRCWiiInit;

enum FadeState
{
    FADE_IN = 0,
    FADE_OUT = 1,
    FADE_RESET = 2,
    FADE_NONE = 3
};

enum HomeMenuState
{
    MENU_NOTVISIBLE = 0,
    MENU_VISIBLE = 1
};

enum IconState
{
    eAlphaInIcon = 0,
    ePauseIcon = 1,
    eAlphaOutIcon = 2
};

struct PadControl
{
    Vec2 vAccelHistory[5];
    Vec2 vPrevAccel;
    Vec2 vDPDHistory[2];
    Vec2 vPrevDPD;
    unsigned int accelCount;
    unsigned int dpdCount;
};

class TRCHomeButton
{
public:
    static const int kBmpHeaderSize = 54;

    enum HomeInputType
    {
        INPUT_KPAD = 0,
        INPUT_WPAD = 1
    };
    enum State
    {
        OFF = 0,
        ON = 1
    };

public:
    HomeMenuState GetHomeMenuState() { return m_HomeMenu_State; }
    void EnableHomeMenu()
    {
        m_bEnabled = true;
        m_BanIconSwitch_State = OFF;
    }
    bool IsEnabled() { return m_bEnabled; }
    unsigned char* GetBanIconData()
    {
        if (m_pIconBmpData)
        {
            return (unsigned char*)m_pIconBmpData + kBmpHeaderSize;
        }
        return NULL;
    }
    bool IsBanIconActive() { return m_BanIconSwitch_State == ON; }
    HBMSelectBtnNum GetShutdownButton() { return m_ShutdownButton; }
    void* operator new(size_t size) { return msInitParams.pAllocFunc("TRC_HOMEBUTTON_NEW", size); }
    void operator delete(void* p, size_t) { msInitParams.pFreeFunc(p); }
    static TRCHomeButton* Create(TRCWiiInit* init);
    static void Destroy(TRCHomeButton* pButton);
    TRCHomeButton();
    ~TRCHomeButton();
    void* LoadData(const char* path, const char* pAllocName, int alignment, unsigned long* pOutSize);
    bool Init(const char* directory, TRCHomeButton::HomeInputType inputType);
    void LoadBanIcon(const char* homeMenuRoot);
    void Restore();
    bool InitInfo();
    bool InitHBMLibrary();
    bool InitSound();
    void InitHomeMenu();
    static int SoundCallback(int, int);
    bool WasHomeButtonPressedThisFrame();
    void StartUpHomeMenu(bool bWideScreen);
    void RestoreHomeMenu();
    void ShutDownHomeMenu();
    void Update();
    void ClearInputHistory();
    void UpdateControllersKPAD();
    void ProcessController();
    void PreRender();
    void PostRender();
    void RenderHomeMenu();
    void TriggerHomeMenuBanIcon();
    float UpdateBanIconAlpha();
    void DisableHomeMenu(int x, int y);
    void RenderBanIcon();

    static TRCHomeButton* m_pInstance;
    static TRCWiiInit msInitParams;

private:
    char mHomeMenuDirectory[32];
    TRCHomeButton::HomeInputType m_HomeMenu_InputType;
    HomeMenuState m_HomeMenu_State;
    HBMDataInfo m_hbmInfo;
    TPLPalette* m_pIconTpl;
    void* m_pIconBmpData;
    HBMControllerData m_ConData;
    void* m_pHomeMenuSoundBuffer;
    FadeState m_FadeState;
    State m_HomeBtnSwitch_State;
    State m_DrawModeFlag_State;
    State m_HomeMenuInited_State;
    State m_BanIconSwitch_State;
    IconState m_BanIconMode_State;
    unsigned long m_BanIconTime;
    unsigned char m_BanIconAlpha;
    bool m_bEnabled;
    bool m_bWideScreen;
    bool m_bInitialized;
    HBMSelectBtnNum m_ShutdownButton;
    _GXVtxDescList m_VertAttr_List[GX_VA_MAX_ATTR + 1];
    _GXVtxAttrFmtList m_VertexFmt_List[GX_MAX_VTXFMT][GX_VA_MAX_ATTR + 1];
    float m_CurrentProjMtx[7];
    KPADStatus m_Kpads[EControllerManager::kMaxControllers][KPAD_MAX_READ_BUFS];
    int m_Wpad_Result[EControllerManager::kMaxControllers];
    unsigned long m_Pad_Type[EControllerManager::kMaxControllers];
    int m_Kpad_Read[EControllerManager::kMaxControllers];
    PadControl mWpad_Control[EControllerManager::kMaxControllers];
    int m_BanOffsetX;
    int m_BanOffsetY;
};

#endif
