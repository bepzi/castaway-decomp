#include "target/game/Wii/TRCWiiHomeButton.h"
#include "common/base/core/e_version.h"
#include <revolution/OS.h>
#include <revolution/GX.h>
#include <revolution/wpad.h>
#include <revolution/kpad.h>
#include <string.h>
#include "common/base/ngc/e_ngcfile.h"
#include <revolution/GX/GXGeometry.h>
#include <revolution/GX/GXVert.h>
#include "target/game/Wii/TRCWiiCoreHandlers.h"
#include <revolution/VI/vi.h>
#include <revolution/SC/scapi.h>
#include "target/game/Wii/hbm.h"

static const int kHomeMenuDataAlign = 64;
static const int kHomeMenuMemSize = 512 * 1024;
static const int kHomeMenuSoundBufferSize = 640 * 1024;

TRCWiiInit TRCHomeButton::msInitParams;
TRCHomeButton* TRCHomeButton::m_pInstance;

TRCHomeButton* TRCHomeButton::Create(TRCWiiInit* init)
{
    if (!m_pInstance)
    {
        msInitParams = *init;
        return new TRCHomeButton;
    }
    return m_pInstance;
}

void TRCHomeButton::Destroy(TRCHomeButton* pButton)
{
    if (pButton)
    {
        delete pButton;
    }
}

TRCHomeButton::TRCHomeButton()
{
    m_pInstance = this;
    memset(&m_hbmInfo, 0, sizeof(m_hbmInfo));
    memset(m_Kpads, 0, sizeof(m_Kpads));
    memset(m_Wpad_Result, 0, sizeof(m_Wpad_Result));
    memset(m_Kpad_Read, 0, sizeof(m_Kpad_Read));
    memset(mWpad_Control, 0, sizeof(mWpad_Control));
    memset(&m_ConData, 0, sizeof(m_ConData));
    memset(mHomeMenuDirectory, 0, sizeof(mHomeMenuDirectory));

    m_pIconTpl = NULL;
    m_pHomeMenuSoundBuffer = NULL;
    m_FadeState = FADE_NONE;
    m_HomeBtnSwitch_State = OFF;
    m_DrawModeFlag_State = OFF;
    m_BanIconSwitch_State = OFF;
    m_HomeMenuInited_State = OFF;
    m_BanIconMode_State = eAlphaInIcon;
    m_BanIconTime = 0;
    m_BanIconAlpha = 0;
    m_HomeMenu_State = MENU_NOTVISIBLE;
    m_HomeMenu_InputType = INPUT_WPAD;
    m_bEnabled = false;
    m_bWideScreen = false;
    m_bInitialized = false;
    m_ShutdownButton = HBM_SELECT_NULL;
    m_pIconBmpData = NULL;
    m_BanOffsetX = 0;
    m_BanOffsetY = 0;
}

TRCHomeButton::~TRCHomeButton()
{
    Restore();
    m_pInstance = NULL;
}

void* TRCHomeButton::LoadData(const char* path, const char* pAllocName, int alignment, unsigned long* pOutSize)
{
    void* pDataResult = NULL;
    EFile* pFile = ENgcFile::Creator(NULL, path, "rb", EFile::DT_HOST, EFile::AM_UNSPECIFIED, 0);
    if (pFile)
    {
        unsigned long fileSize = pFile->GetLength();
        pDataResult = msInitParams.pAllocAlignFunc((char*)pAllocName, fileSize, alignment);
        pFile->Read(pDataResult, fileSize);
        if (pOutSize)
        {
            *pOutSize = fileSize;
        }
        pFile->Destroy();
    }
    return pDataResult;
}

bool TRCHomeButton::Init(const char* directory, TRCHomeButton::HomeInputType inputType)
{
    strncpy(mHomeMenuDirectory, directory, sizeof(mHomeMenuDirectory));
    m_HomeMenu_InputType = inputType;

    m_bInitialized = InitInfo();
    if (m_bInitialized)
    {
        m_bInitialized = InitHBMLibrary();
        if (m_bInitialized)
        {
            m_bInitialized = InitSound();
            if (m_bInitialized)
            {
                for (int i = 0; i < EControllerManager::kMaxControllers; i++)
                {
                    m_ConData.wiiCon[i].pos.x = 0.0f;
                    m_ConData.wiiCon[i].pos.y = 0.0f;
                    m_ConData.wiiCon[i].use_devtype = WPAD_DEV_CORE;
                }
                m_bEnabled = true;
            }
        }
    }
    return m_bInitialized;
}

void TRCHomeButton::LoadBanIcon(const char* homeMenuRoot)
{
    if (m_pIconTpl)
    {
        return;
    }

    char nameBuf[64] = { 0 };
    strcpy(nameBuf, homeMenuRoot);
    strcat(nameBuf, "/homeBtnIcon.tpl");
    m_pIconTpl = (TPLPalette*)LoadData(nameBuf, "HomeBtn_Icon", kHomeMenuDataAlign, NULL);
    if (m_pIconTpl)
    {
        TPLBind(m_pIconTpl);
    }

    strcpy(nameBuf, homeMenuRoot);
    strcat(nameBuf, "/homeBtnIcon.dat");
    m_pIconBmpData = LoadData(nameBuf, "HomeBtn_BmpIcon", kHomeMenuDataAlign, NULL);
}

void TRCHomeButton::Restore()
{
    if (m_bInitialized)
    {
        HBMDelete();
    }
    if (m_pHomeMenuSoundBuffer)
    {
        msInitParams.pFreeFunc(m_pHomeMenuSoundBuffer);
        m_pHomeMenuSoundBuffer = NULL;
    }
    if (m_hbmInfo.layoutBuf)
    {
        msInitParams.pFreeFunc(m_hbmInfo.layoutBuf);
        m_hbmInfo.layoutBuf = NULL;
    }
    if (m_hbmInfo.spkSeBuf)
    {
        msInitParams.pFreeFunc(m_hbmInfo.spkSeBuf);
        m_hbmInfo.spkSeBuf = NULL;
    }
    if (m_hbmInfo.msgBuf)
    {
        msInitParams.pFreeFunc(m_hbmInfo.msgBuf);
        m_hbmInfo.msgBuf = NULL;
    }
    if (m_hbmInfo.configBuf)
    {
        msInitParams.pFreeFunc(m_hbmInfo.configBuf);
        m_hbmInfo.configBuf = NULL;
    }
    if (m_pIconTpl)
    {
        msInitParams.pFreeFunc(m_pIconTpl);
        m_pIconTpl = NULL;
    }
    if (m_hbmInfo.mem)
    {
        msInitParams.pFreeFunc(m_hbmInfo.mem);
        m_hbmInfo.mem = NULL;
    }
}

bool TRCHomeButton::InitInfo()
{
    char nameBuf[64] = { 0 };
    strcpy(nameBuf, mHomeMenuDirectory);
    switch (m_hbmInfo.region = SCGetLanguage())
    {
        case SC_LANG_JP:
            strcat(nameBuf, "/homeBtn.arc");
            break;
        case SC_LANG_EN:
            strcat(nameBuf, "/homeBtn_ENG.arc");
            break;
        case SC_LANG_DE:
            strcat(nameBuf, "/homeBtn_GER.arc");
            break;
        case SC_LANG_FR:
            strcat(nameBuf, "/homeBtn_FRA.arc");
            break;
        case SC_LANG_SP:
            strcat(nameBuf, "/homeBtn_SPA.arc");
            break;
        case SC_LANG_IT:
            strcat(nameBuf, "/homeBtn_ITA.arc");
            break;
        case SC_LANG_NL:
            strcat(nameBuf, "/homeBtn_NED.arc");
            break;
        default:
            m_hbmInfo.region = SC_LANG_JP;
            strcat(nameBuf, "/homeBtn.arc");
            break;
    }
    m_hbmInfo.layoutBuf = LoadData(nameBuf, "HomeBtn_Layout", kHomeMenuDataAlign, NULL);

    strcpy(nameBuf, mHomeMenuDirectory);
    strcat(nameBuf, "/SpeakerSe.arc");
    m_hbmInfo.spkSeBuf = LoadData(nameBuf, "HomeBtn_Speaker", kHomeMenuDataAlign, NULL);

    strcpy(nameBuf, mHomeMenuDirectory);
    strcat(nameBuf, "/home.csv");
    m_hbmInfo.msgBuf = LoadData(nameBuf, "HomeBtn_MsgBuf", kHomeMenuDataAlign, NULL);

    strcpy(nameBuf, mHomeMenuDirectory);
    strcat(nameBuf, "/config.txt");
    m_hbmInfo.configBuf = LoadData(nameBuf, "HomeBtn_ConfigBuf", kHomeMenuDataAlign, &m_hbmInfo.configBufSize);

    m_hbmInfo.sound_callback = SoundCallback;
    m_hbmInfo.backFlag = 0;
    m_hbmInfo.cursor = 0;
    m_hbmInfo.adjust.x = 1.3684211f;
    m_hbmInfo.adjust.y = 1.0f;
#ifdef E_VIDEO_NTSC
    m_hbmInfo.frameDelta = 1.0f;
#else
    m_hbmInfo.frameDelta = 1.2f;
#endif

    LoadBanIcon(mHomeMenuDirectory);
    if (!m_pIconTpl || !m_hbmInfo.layoutBuf || !m_hbmInfo.spkSeBuf || !m_hbmInfo.msgBuf || !m_hbmInfo.configBuf)
    {
        return false;
    }
    return true;
}

bool TRCHomeButton::InitHBMLibrary()
{
    m_hbmInfo.mem = msInitParams.pAllocAlignFunc("HomeBtnInfo_Mem", kHomeMenuMemSize, kHomeMenuDataAlign);
    m_hbmInfo.memSize = kHomeMenuMemSize;
    m_hbmInfo.pAllocator = NULL;
    m_hbmInfo.messageFlag = 0;
    HBMCreate(&m_hbmInfo);
    return true;
}

bool TRCHomeButton::InitSound()
{
    char nameBuf[64] = { 0 };
    strcpy(nameBuf, mHomeMenuDirectory);
    strcat(nameBuf, "/HomeButtonSe.brsar");
    m_pHomeMenuSoundBuffer =
        msInitParams.pAllocAlignFunc("HomeMenu_SoundBuff", kHomeMenuSoundBufferSize, kHomeMenuDataAlign);
    HBMCreateDvdSound(nameBuf, m_pHomeMenuSoundBuffer, kHomeMenuSoundBufferSize);
    return true;
}

void TRCHomeButton::InitHomeMenu()
{
    HBMInit();
    HBMSetAdjustFlag(m_DrawModeFlag_State);
    m_FadeState = FADE_OUT;
    m_HomeMenuInited_State = ON;
    ClearInputHistory();
    WPADControlMotor(WPAD_CHAN0, WPAD_MOTOR_STOP);
    WPADControlMotor(WPAD_CHAN1, WPAD_MOTOR_STOP);
    WPADControlMotor(WPAD_CHAN2, WPAD_MOTOR_STOP);
    WPADControlMotor(WPAD_CHAN3, WPAD_MOTOR_STOP);
}

int TRCHomeButton::SoundCallback(int, int) { return 0; }

bool TRCHomeButton::WasHomeButtonPressedThisFrame()
{
    UpdateControllersKPAD();
    for (unsigned int i = 0; i < EControllerManager::kMaxControllers; i++)
    {
        if (m_Kpads[i][0].trig & KPAD_BUTTON_HOME)
        {
            return true;
        }
    }
    return false;
}

void TRCHomeButton::StartUpHomeMenu(bool bWideScreen)
{
    m_bWideScreen = bWideScreen;
    m_DrawModeFlag_State = (State)(bWideScreen != 0);
    if (!m_bEnabled)
    {
        TriggerHomeMenuBanIcon();
        return;
    }

    if (m_HomeBtnSwitch_State == OFF)
    {
        m_HomeBtnSwitch_State = ON;
        m_HomeMenu_State = MENU_VISIBLE;
        InitHomeMenu();
    }
}

void TRCHomeButton::RestoreHomeMenu() {}

void TRCHomeButton::ShutDownHomeMenu()
{
    if (m_HomeBtnSwitch_State == ON)
    {
        m_HomeBtnSwitch_State = OFF;
        m_HomeMenu_State = MENU_NOTVISIBLE;
        RestoreHomeMenu();
    }
}

void TRCHomeButton::Update()
{
    if (m_HomeBtnSwitch_State == ON && m_BanIconSwitch_State == OFF)
    {
        UpdateControllersKPAD();
        ProcessController();
        RenderHomeMenu();
    }
    if (m_BanIconSwitch_State == ON)
    {
        RenderBanIcon();
    }
}

void TRCHomeButton::ClearInputHistory()
{
    for (int i = 0; i < EControllerManager::kMaxControllers; i++)
    {
        mWpad_Control[i].accelCount = 0;
        mWpad_Control[i].dpdCount = 0;
        mWpad_Control[i].vPrevAccel.x = 1.0f;
        mWpad_Control[i].vPrevAccel.y = 0.0f;
        mWpad_Control[i].vPrevDPD.x = 0.0f;
        mWpad_Control[i].vPrevDPD.y = 0.0f;
    }
}

void TRCHomeButton::UpdateControllersKPAD()
{
    for (unsigned int i = 0; i < EControllerManager::kMaxControllers; i++)
    {
        m_Wpad_Result[i] = WPADProbe(i, &m_Pad_Type[i]);
        m_Kpad_Read[i] = KPADRead(i, m_Kpads[i], KPAD_MAX_READ_BUFS);
        switch (m_Wpad_Result[i])
        {
            case WPAD_ERR_TRANSFER:
            case WPAD_ERR_BUSY:
                if (m_Wpad_Result[i] == WPAD_ERR_BUSY)
                {
                    unsigned long dev_type = m_Kpads[i][0].dev_type;
                    signed char wpad_err = m_Kpads[i][0].wpad_err;
                    memset(&m_Kpads[i][0], 0, sizeof(*m_Kpads[i]));
                    m_Kpads[i][0].dev_type = dev_type;
                    m_Kpads[i][0].wpad_err = wpad_err;
                }

            case WPAD_ERR_NONE:
                m_ConData.wiiCon[i].kpad = &m_Kpads[i][0];
                if (m_Kpads[i][0].trig == KPAD_BUTTON_1)
                {
                    VISetBlack(FALSE);
                    VIFlush();
                }
                break;
            default:
                m_ConData.wiiCon[i].kpad = NULL;
                break;
        }
    }

    for (unsigned int i = 0; i < EControllerManager::kMaxControllers; i++)
    {
        if (m_Pad_Type[i] == WPAD_DEV_CLASSIC && m_Wpad_Result[i] == WPAD_ERR_NONE && m_ConData.wiiCon[i].kpad)
        {
            memset(&m_ConData.wiiCon[i].kpad->ex_status, 0, sizeof(m_ConData.wiiCon[i].kpad->ex_status));
        }

        if (m_Wpad_Result[i] == WPAD_ERR_NONE && m_Kpad_Read[i] > 0 && m_ConData.wiiCon[i].kpad &&
            m_ConData.wiiCon[i].use_devtype == WPAD_DEV_CLASSIC && m_Kpads[i][0].dev_type != WPAD_DEV_CLASSIC)
        {
            m_ConData.wiiCon[i].use_devtype = WPAD_DEV_CORE;
        }
    }
}

void TRCHomeButton::ProcessController()
{
    if (HBMCalc(&m_ConData) >= 0)
    {
        m_FadeState = FADE_IN;
        m_ShutdownButton = (HBMSelectBtnNum)HBMGetSelectBtnNum();
        ShutDownHomeMenu();
    }
    HBMUpdateSound();
}

static const float kScreenHalfHeight = 228.0f;
static const float kScreenHalfWidth = 304.0f;
static const float kWideScreenHalfWidth = 416.0f;

void TRCHomeButton::PreRender()
{
    Mtx mv;
    PSMTXIdentity(mv);
    GXLoadPosMtxImm(mv, GX_PNMTX1);
    GXGetProjectionv(m_CurrentProjMtx);

    Mtx44 projMtx;
    if (m_bWideScreen)
    {
        C_MTXOrtho(projMtx, kScreenHalfHeight, -kScreenHalfHeight, -kWideScreenHalfWidth, kWideScreenHalfWidth, 0.0f,
                   500.0f);
    }
    else
    {
        C_MTXOrtho(projMtx, kScreenHalfHeight, -kScreenHalfHeight, -kScreenHalfWidth, kScreenHalfWidth, 0.0f, 500.0f);
    }

    GXSetProjection(projMtx, GX_ORTHOGRAPHIC);
    GXSetCullMode(GX_CULL_NONE);
    GXGetVtxDescv(m_VertAttr_List);
    for (int i = 0; i < GX_MAX_VTXFMT; i++)
    {
        GXGetVtxAttrFmtv((GXVtxFmt)i, m_VertexFmt_List[i]);
    }

    GXColor white = { 255, 255, 255, 255 };
    GXSetChanAmbColor(GX_COLOR0A0, white);
    GXSetChanMatColor(GX_COLOR0A0, white);
    GXSetTevSwapModeTable(GX_TEV_SWAP1, GX_CH_RED, GX_CH_GREEN, GX_CH_BLUE, GX_CH_ALPHA);
    GXSetTevSwapModeTable(GX_TEV_SWAP2, GX_CH_RED, GX_CH_GREEN, GX_CH_BLUE, GX_CH_ALPHA);
}

void TRCHomeButton::PostRender()
{
    GXSetVtxDescv(m_VertAttr_List);
    for (int i = 0; i < GX_MAX_VTXFMT; i++)
    {
        GXSetVtxAttrFmtv((GXVtxFmt)i, m_VertexFmt_List[i]);
    }
    GXSetProjectionv(m_CurrentProjMtx);
    GXSetNumChans(1);
    GXSetNumTexGens(1);
    GXSetChanCtrl(GX_COLOR0A0, GX_FALSE, GX_SRC_REG, GX_SRC_VTX, GX_LIGHT_NULL, GX_DF_NONE, GX_AF_NONE);
}

void TRCHomeButton::RenderHomeMenu()
{
    PreRender();
    HBMDraw();
    PostRender();
}

void TRCHomeButton::TriggerHomeMenuBanIcon()
{
    if (m_BanIconSwitch_State == OFF && m_HomeBtnSwitch_State == OFF && m_HomeMenu_State == MENU_NOTVISIBLE)
    {
        m_BanIconTime = OSGetTick();
        m_BanIconAlpha = 0;
        m_BanIconMode_State = eAlphaInIcon;
        m_BanIconSwitch_State = ON;
    }
}

static const float kBanIconFadeMsec = 250.0f;
static const float kBanIconPauseMsec = 1000.0f;

float TRCHomeButton::UpdateBanIconAlpha()
{
    float elapse = OS_TICKS_TO_MSEC(OSGetTick() - m_BanIconTime);
    switch (m_BanIconMode_State)
    {
        case eAlphaInIcon:
            m_BanIconAlpha = 255.9f * (elapse / kBanIconFadeMsec);
            if (elapse >= kBanIconFadeMsec)
            {
                m_BanIconTime = OSGetTick();
                m_BanIconMode_State = ePauseIcon;
                m_BanIconAlpha = 255;
            }
            break;

        case ePauseIcon:
            if (elapse >= kBanIconPauseMsec)
            {
                m_BanIconTime = OSGetTick();
                m_BanIconMode_State = eAlphaOutIcon;
            }
            break;

        case eAlphaOutIcon:
            m_BanIconAlpha = 255.9f * ((kBanIconFadeMsec - elapse) / kBanIconFadeMsec);
            if (elapse >= kBanIconFadeMsec)
            {
                m_BanIconAlpha = 0;
                m_BanIconSwitch_State = OFF;
            }
            break;
    }
    return m_BanIconAlpha / 255.0f;
}

void TRCHomeButton::DisableHomeMenu(int x, int y)
{
    m_BanOffsetX = x;
    m_BanOffsetY = y;
    m_bEnabled = false;
    m_BanIconSwitch_State = OFF;
}

void TRCHomeButton::RenderBanIcon()
{
    GXTexObj texObj;
    PreRender();
    UpdateBanIconAlpha();

    GXClearVtxDesc();
    GXSetVtxAttrFmt(GX_VTXFMT5, GX_VA_POS, GX_POS_XY, GX_S16, 0);
    GXSetVtxAttrFmt(GX_VTXFMT5, GX_VA_TEX0, GX_TEX_ST, GX_S16, 0);
    GXSetVtxDesc(GX_VA_POS, GX_DIRECT);
    GXSetVtxDesc(GX_VA_TEX0, GX_DIRECT);

    GXSetNumChans(1);
    GXSetChanCtrl(GX_COLOR0A0, GX_FALSE, GX_SRC_VTX, GX_SRC_VTX, GX_LIGHT_NULL, GX_DF_NONE, GX_AF_NONE);
    GXSetNumTexGens(1);
    GXSetTexCoordGen(GX_TEXCOORD0, GX_TG_MTX2x4, GX_TG_TEX0, GX_IDENTITY);

    GXSetNumTevStages(1);
    GXSetTevColor(GX_TEVREG0, (GXColor){ 0xFF, 0xFF, 0xFF, m_BanIconAlpha });
    GXSetTevOrder(GX_TEVSTAGE0, GX_TEXCOORD0, GX_TEXMAP0, GX_COLOR_NULL);
    GXSetTevColorIn(GX_TEVSTAGE0, GX_CC_ZERO, GX_CC_ZERO, GX_CC_ZERO, GX_CC_TEXC);
    GXSetTevColorOp(GX_TEVSTAGE0, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, GX_TEVPREV);
    GXSetTevAlphaIn(GX_TEVSTAGE0, GX_CA_ZERO, GX_CA_A0, GX_CA_TEXA, GX_CA_ZERO);
    GXSetTevAlphaOp(GX_TEVSTAGE0, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, GX_TEVPREV);

    GXSetBlendMode(GX_BM_BLEND, GX_BL_SRCALPHA, GX_BL_INVSRCALPHA, GX_LO_CLEAR);
    GXSetZMode(GX_FALSE, GX_LEQUAL, GX_FALSE);
    GXSetCurrentMtx(GX_PNMTX1);

    TPLGetGXTexObjFromPalette(m_pIconTpl, &texObj, 0);
    GXLoadTexObj(&texObj, GX_TEXMAP0);

    GXBegin(GX_QUADS, GX_VTXFMT5, 4);
    GXPosition2s16(m_BanOffsetX - 26, 7 - m_BanOffsetY);
    GXTexCoord2s16(0, 1);
    GXPosition2s16(m_BanOffsetX - 26, 63 - m_BanOffsetY);
    GXTexCoord2s16(0, 0);
    GXPosition2s16(m_BanOffsetX + 30, 63 - m_BanOffsetY);
    GXTexCoord2s16(1, 0);
    GXPosition2s16(m_BanOffsetX + 30, 7 - m_BanOffsetY);
    GXTexCoord2s16(1, 1);
    GXEnd();
    PostRender();
}
