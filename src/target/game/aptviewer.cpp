#include "target/game/aptviewer.h"
#include <stdarg.h>
#include <string.h>
#include "target/game/AptXmlInterfaces.h"
#include "target/external/apt/include/apt/apt.h"
#include "target/game/ui/core/uiupdate.h"
#include "target/game/ui/core/uidraw.h"
#include "common/engine/utility/qtimer.h"
#include "target/external/aptxmlimpl/source/AptXmlImpl/dirtyxml.h"
#include "target/game/aptauxpceorgl.h"
#include "common/engine/graphics/e_graphics.h"
#include "common/engine/graphics/e_graphics.h"
#include "target/game/global.h"
#include "common/engine/manager/e_ctrlmanager.h"
#include <math.h>
#include "target/game/statemachine/loadingscreenstate.h"
#include "target/game/gamedata.h"
#include "target/game/ui/core/uidb.h"
#include "target/game/ui/targets/g2dtarget.h"
#include "common/engine/utility/e_ctrl.h"
#include "common/base/e_standard_macros.h"
#if defined(EA_PLATFORM_REVOLUTION)
#include "common/engine/ngc/e_ngcrc.h"
#endif

static QTimer s_qtimerInside;
static QTimer s_qtimerOutside;
int AptViewer::repeatRate[4];
int AptViewer::repeatCount[4];
float AptViewer::repeatSeconds;

const char* AptViewer::GetLoadFunctionsName() { return "loadFunctions"; }

AptViewer* CreateAptViewer() { return _gpAptViewer = new AptViewer; }

static void _freeFontTable() {}

static void closeFunc()
{
    AptAuxPCEorGL_Shutdown();
    _freeFontTable();
    AptShutdown(0);
}

static void updateFunc()
{
    AptAuxPCEorGL_TimerStartFrame();
    int ticks = AptAuxPCEorGL_TimerGetTicks();
    if (ticks < 0)
    {
        ticks = 0;
    }
    if (ticks > 66)
    {
        ticks = 66;
    }

    AptUpdate(ticks);
    _globals.m_aptUpdateCount += ticks;
}

static void StartItAll()
{
    AptAuxPCEorGL_Initialize(_pGfx->GetScreenXSize(), _pGfx->GetScreenYSize(), NULL);
    AptInitParmsT aptInitParams;
    aptInitParams.iDeferedVectorSize = 0x8000;
    aptInitParams.iCallStackDepth = 128;
    aptInitParams.iZombieVectorSize = 10;
    aptInitParams.bPrintZombieDump = true;
    AptInitialize(&aptInitParams, _globals.Cheats.m_debugEnableAptDebugger);
    AptSetXMLImplementor(new CDirtyXmlImpl);
    AptAuxPCEorGL_TimerInit();
}

extern unsigned long gAptOptFlags;

AptViewer::AptViewer()
{
    m_bAnimLoaded = false;
    m_bWindowCorrectSize = false;
    m_startTime = 0.0f;
    m_repeatTime = 0.0f;
    m_bInitialized = false;
    m_bReadController = true;
    m_unmappedControllerPlayer = -1;
    m_bAllowFilters = true;
    m_bAnalogOnlyNavigation = false;

    m_pClock = new EClock;
    _pClockMan->Start(m_pClock);
    gAptOptFlags |= AptOptFlag_Unknown1;

    m_ViewportLeft = 0;
    m_ViewportRight = 0;
    m_ViewportTop = 0;
    m_ViewportBottom = 0;
}

AptViewer::~AptViewer()
{
    UnLoad();
    closeFunc();
    if (m_pClock)
    {
        SAFE_DELETE(m_pClock);
    }
}

void AptViewer::CallFunction(char*, char*, char*, int, ...) const {}

static const int kMaxParams = 5;

void AptViewer::NewCallFunction(const char* szName, char* szReturnValue, const char* szThisObject, int nNumParams, ...)
{
    if (!m_bAnimLoaded)
    {
        return;
    }

    char* pParams[kMaxParams];
    va_list vaArgPtr;
    va_start(vaArgPtr, nNumParams);
    int i;
    for (i = 0; i < nNumParams && i < kMaxParams; i++)
    {
        pParams[i] = va_arg(vaArgPtr, char*);
    }

    NewCallFunction2(szName, szReturnValue, szThisObject, i, pParams);
}

void AptViewer::NewCallFunction2(const char* a,
                                 char* b,
                                 const char* c,
                                 int nNumParams,
                                 const char* const* pParams) const
{
    switch (nNumParams)
    {
        case 0:
            AptCallFunction(a, b, c, 0);
            break;
        case 1:
            AptCallFunction(a, b, c, nNumParams, pParams[0]);
            break;
        case 2:
            AptCallFunction(a, b, c, nNumParams, pParams[0], pParams[1]);
            break;
        case 3:
            AptCallFunction(a, b, c, nNumParams, pParams[0], pParams[1], pParams[2]);
            break;
        case 4:
            AptCallFunction(a, b, c, nNumParams, pParams[0], pParams[1], pParams[2], pParams[3]);
            break;
        case 5:
            AptCallFunction(a, b, c, nNumParams, pParams[0], pParams[1], pParams[2], pParams[3], pParams[4]);
            break;
    }
}

void AptViewer::Init(UIObjectBase* messageHandler)
{
    if (!m_bInitialized)
    {
        StartItAll();
    }
    m_bInitialized = true;
    AptAuxPCEorGL_SetUiObject(messageHandler);
    m_topOfAptFilterStack = 0;
}

void AptViewer::UpdateAll()
{
    AptAuxCheckFlashLoadingForBeingDone();
    if (!m_bAnimLoaded)
    {
        return;
    }

    repeatSeconds = s_qtimerOutside.LastTime();
    s_qtimerInside.SetLastTime();
    m_mutex.Acquire(ESyncObject::kWaitForever);
    UIUpdateTable::Instance()->ExecuteUpdatesPreFlash();
    updateFunc();
    UIUpdateTable::Instance()->ExecuteUpdatesPostFlash();
    m_mutex.Release();
    s_qtimerOutside.SetLastTime();
}

void AptViewer::Draw(ERC* rc)
{
    if (!m_bAnimLoaded)
    {
        return;
    }

#if defined(EA_PLATFORM_REVOLUTION)
    ((ENgcRC*)rc)->TextureCacheInvalidate();
#endif
    m_mutex.Acquire(ESyncObject::kWaitForever);
    UIDrawTable::Instance()->ExecuteDrawsPreFlash(rc);
    AptAuxPCEorGL_SetRC(rc);

    int nAnimWidth;
    int nAnimHeight;
    AptGetAnimationSize(&nAnimWidth, &nAnimHeight);
    if (nAnimWidth && nAnimHeight && !m_bWindowCorrectSize)
    {
        int left = 0;
        int top = 0;
        int right = nAnimWidth;
        int bottom = nAnimHeight;
        int screenWidth = _pGfx->GetActualScreenXSize();
        if (screenWidth > SCREEN_WIDTH)
        {
            int screen_height = _pGfx->GetActualScreenYSize();
            float scale_factor = (float)screen_height / SCREEN_HEIGHT;
            top = 0;
            left = 0;
            right = _pGfx->GetActualScreenXSize();
            bottom = _pGfx->GetActualScreenYSize();
        }

        m_ViewportBottom = bottom;
        m_ViewportTop = top;
        m_ViewportLeft = left;
        m_ViewportRight = right;

        bool using_hdtv = nAnimWidth < _pGfx->GetActualScreenXSize();
        if (using_hdtv)
        {
            float ScaledHeight = (float)_pGfx->GetActualScreenYSize() / (float)nAnimHeight;
            float ScaledWidth = (float)_pGfx->GetActualScreenXSize() / nAnimWidth;
            m_win.SetOrthoProjectionForUIHD(left, right, bottom, top, 1.0f, 1000.0f, ScaledWidth, ScaledHeight, 1.0f,
                                            1.0f, 1.0f);
        }
        else if (_pGfx->GetWiiWideScreen())
        {
            int delta = _pGfx->GetWiiWideScreenXOffset();
            left -= delta;
            right += delta;
            m_win.SetOrthoProjection(left, right, bottom, top, 1.0f, 1000.0f);
        }
        else
        {
            m_win.SetOrthoProjection(left, right, bottom, top, 1.0f, 1000.0f);
        }

        m_win.SetLookAt(EVec3(0.0f, 0.0f, 35.0f), EVec3(0.0f, 0.0f, 0.0f), EVec3(0.0f, 1.0f, 0.0f));
        m_bWindowCorrectSize = true;
    }

    m_win.Select(rc);
    iUseStencil = 0;
    rc->StencilClear(0.0f, 0.0f, 1.0f, 1.0f, 0);
    AptAuxPCEorGL_VertexMatrixId();
    rc->DisableGeometryModes(E_GEOMETRY_CULLBACK | E_GEOMETRY_CULLFRONT);

    AptRender();
    UIDrawTable::Instance()->ExecuteDrawsPostFlash(rc);
    m_mutex.Release();
}

void AptViewer::Load(const char* szName, bool bBlock)
{
    if (!szName || *szName == 0)
    {
        return;
    }

    if (m_bAnimLoaded)
    {
        UnLoad();
    }

    AptAuxPCEorGL_LoadFile(szName);
    if (bBlock)
    {
        AptAuxPCEorGL_WaitOn(szName);
    }

    strcpy(m_loadedFile, szName);
    m_bAnimLoaded = true;
    AptSetValidFocusButton();
}

void AptViewer::UnLoad()
{
    if (!m_bAnimLoaded)
    {
        return;
    }

    AptLoadAnimation("", "_level0");
    AptUpdate(500);
    AptUpdate(500);
    AptUpdate(500);
    AptUpdate(500);
    AptUpdate(500);
    m_bAnimLoaded = false;
}

void AptViewer::RepeatClear(int d) const
{
    repeatCount[d] = 0;
    repeatRate[d] = 22;
}

bool AptViewer::RepeatCheck(int d) const
{
    static float timeAcc;
    bool rc = false;
    timeAcc += repeatSeconds;
    int ticks = timeAcc / (1.0f / 30.0f);
    timeAcc = fmodf(timeAcc, 0.125f);
    if (ticks > 4)
    {
        ticks = 4;
    }

    repeatCount[d] += ticks;
    if (repeatCount[d] >= repeatRate[d])
    {
        repeatCount[d] = 0;
        rc = true;
        repeatRate[d] -= 3;
        if (repeatRate[d] < 12)
        {
            repeatRate[d] = 12;
        }
    }

    return rc;
}

unsigned int AptViewer::NewReadController(int, bool, int, bool)
{
    int NumControllers = _pCtrlMan->GetControllerCount();
    for (int i = 0; i < NumControllers; i++)
    {
        if (_pCtrlMan->GetPlayerMapped() && i == _pCtrlMan->GetPlayerControllerIndex())
        {
            OnePlayerReadController(0, i);
        }
        else if (m_unmappedControllerPlayer != -1)
        {
            OnePlayerReadController(m_unmappedControllerPlayer, i);
        }
    }

    return 0;
}

unsigned int AptViewer::OnePlayerReadController(int playerNum, int controllerNum)
{
    if (!m_bAnimLoaded)
    {
        return 0;
    }
    if (!m_bReadController)
    {
        return 0;
    }
    if (LoadingScreenStateMachine::LoadInProgress())
    {
        return 0;
    }

    EController* pCtrl = _pCtrlMan->GetController(controllerNum);
    AptInputController ic = (AptInputController)(playerNum + AptInputController_Gamepad0);
    unsigned int filterId = GetCurrentAptButtonFilter();

    bool bEnableNavigationEvents = false;
    bool bEnableCircleDownEvents = false;
    int disableAnalogNavigation = UIDB::UIDBGetInt("DisableAnalogNavigation");
    if (_gd.m_pCAFTarget)
    {
        bEnableNavigationEvents = true;
        bEnableCircleDownEvents = true;
    }
    else if (_gd.m_pCharacterTarget)
    {
        bEnableNavigationEvents = true;
        bEnableCircleDownEvents = true;
    }
    else if (_gd.m_pH2DTarget)
    {
        bEnableNavigationEvents = true;
    }
    else if (_globals.m_pG2DTarget->IsG2DActive() || _gd.m_pPAZTarget || !_gd.m_bInGamePlay)
    {
        bEnableNavigationEvents = true;
    }

    if (bEnableNavigationEvents)
    {
        bool bU;
        bool bD;
        bool bL;
        bool bR;
        if (m_bAnalogOnlyNavigation)
        {
            bU = pCtrl->GetCmdPressed(ECTRL_CMD_ANALOG_ONLY_NAVIGATE_UP, filterId);
            bD = pCtrl->GetCmdPressed(ECTRL_CMD_ANALOG_ONLY_NAVIGATE_DOWN, filterId);
            bL = pCtrl->GetCmdPressed(ECTRL_CMD_ANALOG_ONLY_NAVIGATE_LEFT, filterId);
            bR = pCtrl->GetCmdPressed(ECTRL_CMD_ANALOG_ONLY_NAVIGATE_RIGHT, filterId);
        }
        else if (disableAnalogNavigation)
        {
            bU = pCtrl->GetCmdPressed(ECTRL_CMD_DPAD_ONLY_NAVIGATE_UP, filterId);
            bD = pCtrl->GetCmdPressed(ECTRL_CMD_DPAD_ONLY_NAVIGATE_DOWN, filterId);
            bL = pCtrl->GetCmdPressed(ECTRL_CMD_DPAD_ONLY_NAVIGATE_LEFT, filterId);
            bR = pCtrl->GetCmdPressed(ECTRL_CMD_DPAD_ONLY_NAVIGATE_RIGHT, filterId);
        }
        else
        {
            bU = pCtrl->GetCmdPressed(ECTRL_CMD_NAVIGATE_UP, filterId);
            bD = pCtrl->GetCmdPressed(ECTRL_CMD_NAVIGATE_DOWN, filterId);
            bL = pCtrl->GetCmdPressed(ECTRL_CMD_NAVIGATE_LEFT, filterId);
            bR = pCtrl->GetCmdPressed(ECTRL_CMD_NAVIGATE_RIGHT, filterId);
        }

        bool cU = false;
        bool cD = false;
        bool cL = false;
        bool cR = false;
        if (bU && bR)
        {
            cU = true;
            cR = true;
        }
        else if (bU && bL)
        {
            cU = true;
            cL = true;
        }
        else if (bD && bR)
        {
            cD = true;
            cR = true;
        }
        else if (bD && bL)
        {
            cD = true;
            cL = true;
        }
        else if (m_AddUpToQue.bAdd(controllerNum))
        {
            m_AddUpToQue.Reset();
            cU = true;
        }
        else if (m_AddDownToQue.bAdd(controllerNum))
        {
            m_AddDownToQue.Reset();
            cD = true;
        }
        else if (m_AddLeftToQue.bAdd(controllerNum))
        {
            m_AddLeftToQue.Reset();
            cL = true;
        }
        else if (m_AddRightToQue.bAdd(controllerNum))
        {
            m_AddRightToQue.Reset();
            cR = true;
        }
        else if (bU)
        {
            cU = true;
        }
        else if (bD)
        {
            cD = true;
        }
        else if (bR)
        {
            cR = true;
        }
        else if (bL)
        {
            cL = true;
        }

        if (cU)
        {
            AptAddToInputQueue(AptInputType_Up, AptInputState_Pressed, ic);
        }
        if (cD)
        {
            AptAddToInputQueue(AptInputType_Down, AptInputState_Pressed, ic);
        }
        if (cL)
        {
            AptAddToInputQueue(AptInputType_Left, AptInputState_Pressed, ic);
        }
        if (cR)
        {
            AptAddToInputQueue(AptInputType_Right, AptInputState_Pressed, ic);
        }

        if (m_bAnalogOnlyNavigation)
        {
            bU = pCtrl->GetCmdDown(ECTRL_CMD_ANALOG_ONLY_NAVIGATE_UP, filterId);
            bD = pCtrl->GetCmdDown(ECTRL_CMD_ANALOG_ONLY_NAVIGATE_DOWN, filterId);
            bL = pCtrl->GetCmdDown(ECTRL_CMD_ANALOG_ONLY_NAVIGATE_LEFT, filterId);
            bR = pCtrl->GetCmdDown(ECTRL_CMD_ANALOG_ONLY_NAVIGATE_RIGHT, filterId);
        }
        else if (disableAnalogNavigation)
        {
            bU = pCtrl->GetCmdDown(ECTRL_CMD_DPAD_ONLY_NAVIGATE_UP, filterId);
            bD = pCtrl->GetCmdDown(ECTRL_CMD_DPAD_ONLY_NAVIGATE_DOWN, filterId);
            bL = pCtrl->GetCmdDown(ECTRL_CMD_DPAD_ONLY_NAVIGATE_LEFT, filterId);
            bR = pCtrl->GetCmdDown(ECTRL_CMD_DPAD_ONLY_NAVIGATE_RIGHT, filterId);
        }
        else
        {
            bU = pCtrl->GetCmdDown(ECTRL_CMD_NAVIGATE_UP, filterId);
            bD = pCtrl->GetCmdDown(ECTRL_CMD_NAVIGATE_DOWN, filterId);
            bL = pCtrl->GetCmdDown(ECTRL_CMD_NAVIGATE_LEFT, filterId);
            bR = pCtrl->GetCmdDown(ECTRL_CMD_NAVIGATE_RIGHT, filterId);
        }

        cU = false;
        cD = false;
        cL = false;
        cR = false;
        if (bU && bR)
        {
            cU = true;
            cR = true;
        }
        else if (bU && bL)
        {
            cU = true;
            cL = true;
        }
        else if (bD && bR)
        {
            cD = true;
            cR = true;
        }
        else if (bD && bL)
        {
            cD = true;
            cL = true;
        }
        else if (bU)
        {
            cU = true;
        }
        else if (bD)
        {
            cD = true;
        }
        else if (bR)
        {
            cR = true;
        }
        else if (bL)
        {
            cL = true;
        }

        if (!bU)
        {
            RepeatClear(0);
        }
        if (!bD)
        {
            RepeatClear(1);
        }
        if (!bL)
        {
            RepeatClear(2);
        }
        if (!bR)
        {
            RepeatClear(3);
        }

        if (cU && RepeatCheck(0))
        {
            AptAddToInputQueue(AptInputType_Up, AptInputState_Pressed, ic);
        }
        if (cD && RepeatCheck(1))
        {
            AptAddToInputQueue(AptInputType_Down, AptInputState_Pressed, ic);
        }
        if (cL && RepeatCheck(2))
        {
            AptAddToInputQueue(AptInputType_Left, AptInputState_Pressed, ic);
        }
        if (cR && RepeatCheck(3))
        {
            AptAddToInputQueue(AptInputType_Right, AptInputState_Pressed, ic);
        }
    }
    else
    {
        RepeatClear(0);
        RepeatClear(1);
        RepeatClear(2);
        RepeatClear(3);
    }

    if (pCtrl->GetCmdPressed(ECTRL_CMD_HELP, filterId))
    {
        AptAddToInputQueue(AptInputType_PadSelect, AptInputState_Pressed, ic);
    }
    if (pCtrl->GetCmdPressed(ECTRL_CMD_VIEW_ACTION_TEXT, filterId))
    {
        AptAddToInputQueue(AptInputType_Connected, AptInputState_Pressed, ic);
    }
    if (pCtrl->GetCmdPressed(ECTRL_CMD_PAN, filterId))
    {
        AptAddToInputQueue(AptInputType_Disconnected, AptInputState_Pressed, ic);
    }
    if (pCtrl->GetCmdPressed(ECTRL_CMD_PAUSE, filterId))
    {
        AptAddToInputQueue(AptInputType_PadStart, AptInputState_Pressed, ic);
    }
    if (pCtrl->GetCmdPressed(ECTRL_CMD_SELECT, filterId))
    {
        AptAddToInputQueue((AptInputType)'x', AptInputState_Pressed, ic);
    }
    if (pCtrl->GetCmdPressed(ECTRL_CMD_CANCEL, filterId))
    {
        AptAddToInputQueue((AptInputType)'t', AptInputState_Pressed, ic);
    }
    if (pCtrl->GetCmdPressed(ECTRL_CMD_PAGE_LEFT, filterId))
    {
        AptAddToInputQueue(AptInputType_PadL1, AptInputState_Pressed, ic);
    }
    if (pCtrl->GetCmdPressed(ECTRL_CMD_PAGE_RIGHT, filterId))
    {
        AptAddToInputQueue(AptInputType_PadR1, AptInputState_Pressed, ic);
    }
    if (pCtrl->GetCmdPressed(ECTRL_CMD_SWITCH_SIM_LEFT, filterId))
    {
        AptAddToInputQueue(AptInputType_PadL2, AptInputState_Pressed, ic);
    }
    if (pCtrl->GetCmdPressed(ECTRL_CMD_SWITCH_SIM_RIGHT, filterId))
    {
        AptAddToInputQueue(AptInputType_PadR2, AptInputState_Pressed, ic);
    }
    if (pCtrl->GetCmdPressed(ECTRL_CMD_OPEN_XAM_BASE, filterId))
    {
        AptAddToInputQueue((AptInputType)'c', AptInputState_Pressed, ic);
    }
    if (pCtrl->GetCmdPressed(ECTRL_CMD_OPEN_XAM_REL, filterId))
    {
        AptAddToInputQueue((AptInputType)'o', AptInputState_Pressed, ic);
    }
    else if (pCtrl->GetCmdDown(ECTRL_CMD_OPEN_XAM_REL, filterId) && bEnableCircleDownEvents)
    {
        AptAddToInputQueue((AptInputType)'u', AptInputState_Pressed, ic);
    }
    if (pCtrl->GetCmdPressed(ECTRL_CMD_TOOLS, filterId))
    {
        AptAddToInputQueue((AptInputType)'s', AptInputState_Pressed, ic);
    }

    return 0;
}

unsigned int AptViewer::PushAptButtonFilter(const char* targetName)
{
    if (!m_bAllowFilters)
    {
        return 0;
    }

    unsigned int filterId = 0;
    int top = m_topOfAptFilterStack;
    if (top < kMaxAptFilters)
    {
        EController* pCtrl = GetPlayersController();
        if (pCtrl)
        {
            // POTENTIAL RETAIL BUG: top can reach 10
            if (m_aptFilterStack[top].filterId)
            {
                top++;
            }
            m_topOfAptFilterStack = top;
            filterId = pCtrl->AddFilter(0, targetName, EController::kDefaultFilterPriority);
            m_aptFilterStack[top].filterId = filterId;
            m_aptFilterStack[top].targetName = targetName;
        }
    }

    return filterId;
}

void AptViewer::PopAptButtonFilter(unsigned int in_filterId)
{
    if (!m_bAllowFilters || in_filterId == 0)
    {
        return;
    }

    EController* pCtrl = GetPlayersController();
    if (!pCtrl)
    {
        return;
    }

    int top = m_topOfAptFilterStack;
    if (top < 0)
    {
        return;
    }
    if (top >= kMaxAptFilters)
    {
        return;
    }
    if (!m_aptFilterStack[top].filterId)
    {
        return;
    }

    if (in_filterId != m_aptFilterStack[top].filterId)
    {
        int ftop = top;
        while (--ftop >= 0 && in_filterId != m_aptFilterStack[ftop].filterId) {}
        if (ftop >= 0)
        {
            for (; ftop != top; ftop++)
            {
                m_aptFilterStack[ftop].filterId = m_aptFilterStack[ftop + 1].filterId;
                m_aptFilterStack[ftop].targetName = m_aptFilterStack[ftop + 1].targetName;
            }
        }
        else
        {
            return;
        }
    }

    pCtrl->RemoveFilter(in_filterId);
    m_aptFilterStack[top].filterId = 0;
    m_aptFilterStack[top].targetName = NULL;
    if (top - 1 >= 0)
    {
        m_topOfAptFilterStack = top - 1;
    }
}

void AptViewer::AddCmdToAptButtonFilter(unsigned int filterId, ECTRL_CMD eButtonCommandIndex)
{
    if (!m_bAllowFilters)
    {
        return;
    }
    if (eButtonCommandIndex >= ECTRL_CMD_LAST)
    {
        return;
    }

    EController* pCtrl = GetPlayersController();
    if (pCtrl)
    {
        pCtrl->AddCmdToFilter(filterId, eButtonCommandIndex);
    }
}

void AptViewer::RemoveCmdFromAptButtonFilter(unsigned int filterId, ECTRL_CMD eButtonCommandIndex)
{
    if (!m_bAllowFilters)
    {
        return;
    }
    if (eButtonCommandIndex >= ECTRL_CMD_LAST)
    {
        return;
    }

    EController* pCtrl = GetPlayersController();
    if (pCtrl)
    {
        pCtrl->RemoveCmdFromFilter(filterId, eButtonCommandIndex);
    }
}

unsigned int AptViewer::GetCurrentAptButtonFilter() const
{
    if (m_bAllowFilters)
    {
        return m_aptFilterStack[m_topOfAptFilterStack].filterId;
    }
    return -1;
}

int AptViewer::GetPlayersControllerNumber()
{
    int id;
    if (_pCtrlMan->GetPlayerMapped())
    {
        id = _pCtrlMan->GetPlayerControllerIndex();
    }
    else
    {
        id = _pCtrlMan->FindActiveController();
    }
    return id;
}

EController* AptViewer::GetPlayersController() const
{
    EController* pCtrl = NULL;
    if (_pCtrlMan->GetPlayerMapped())
    {
        pCtrl = _pCtrlMan->GetController(_pCtrlMan->GetPlayerControllerIndex());
    }
    else
    {
        int id = _pCtrlMan->FindActiveController();
        if (id != -1)
        {
            pCtrl = _pCtrlMan->GetController(id);
        }
    }

    return pCtrl;
}

UIObjectBase* AptViewer::NewSetMessageHandler(UIObjectBase* uiObject) const
{ return AptAuxPCEorGL_SetUiObject(uiObject); }

bool AptViewer::NewRemoveMessageHandler(UIObjectBase* uiObject) const { return AptAuxPCEorGL_RemoveUiObject(uiObject); }

bool AptViewer::AllowControllerReading(bool bAllow)
{
    bool bRet = m_bReadController;
    m_bReadController = bAllow;
    return bRet;
}
