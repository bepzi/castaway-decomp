#include "common/engine/core/e_app.h"
#include "target/game/aptstring.h"
#include "target/game/ui/targets/fcmtarget.h"
#include "target/game/global.h"
#include "target/game/ui/core/uiscreenmanager.h"
#include "target/game/ui/targets/bbhtarget.h"
#include "common/engine/graphics/e_graphics.h"
#include "target/game/simulator/core/neighborhood.h"
#include "common/base/core/e_vec4.h"
#include "target/game/optionsrecon.h"
#include "common/engine/utility/e_vibrate.h"
#include "target/game/ui/core/uiaudio.h"
#include "target/game/ui/core/uiqd.h"
#include "common/base/core/wcharutil.h"
#include "target/game/simulator/core/simulator.h"
#include "target/game/ui/core/uidb.h"
#include "target/game/wstringutil.h"
#include "target/game/simulator/utility/stringbuffer2.h"
#include "target/game/simulator/core/globs.h"
#include "target/game/simulator/core/house.h"
#include "uisimulatorsupport.h"
#include "common/base/stdio/ea_printf.h"
#include "target/game/assets/samples.h"
#include "target/game/assets/shaders.h"
#include "common/base/e_standard_macros.h"

static const char* const BBH_exists = "BBH_exists";
static const char* const BBH_show_callback = "BBH_show_callback";
static const char* const BBH_hide_callback = "BBH_hide_callback";
static const char* const BBH_mode = "BBH_mode";
static const char* const BBH_price = "BBH_price";
static const char* const BBH_money = "BBH_money";
static const char* const BBH_callout_undo = "BBH_callout_undo";
static const char* const BBH_item = "BBH_item";
static const char* const BBH_puck = "BBH_puck";
static const char* const BBH_icon_backdrop = "BBH_icon_backdrop";
static const char* const BBH_item_backdrop = "BBH_item_backdrop";
static const char* const BBH_wii_button_1 = "BBH_wii_button_1";
static const char* const BBH_wii_button_2 = "BBH_wii_button_2";
static const char* const BBH_wii_button_A = "BBH_wii_button_A";
static const char* const BBH_wii_button_B = "BBH_wii_button_B";
static const char* const BBH_wii_analog_stick = "BBH_wii_analog_stick";
static const char* const BBH_wii_button_C = "BBH_wii_button_C";
static const char* const BBH_wii_button_Z = "BBH_wii_button_Z";
static const char* const BBH_wii_button_plus = "BBH_wii_button_plus";
static const char* const BBH_wii_button_minus = "BBH_wii_button_minus";
static const char* const BBH_wii_move = "BBH_wii_move";
static const char* const BBH_wii_grid = "BBH_wii_grid";
static const char* const BBH_wii_rotate = "BBH_wii_rotate";
static const char* const BBH_wii_undo = "BBH_wii_undo";
static const char* const BBH_wii_place = "BBH_wii_place";
static const char* const BBH_wii_x = "BBH_wii_x";
static const char* const BBH_wii_trash = "BBH_wii_trash";
static const char* const BBH_wii_floorplan = "BBH_wii_floorplan";
static const char* const BBH_exit_text = "BBH_exit_text";

char* IconStateNames[kNumBBHIconStates] = {
    "blueprint",
    "delete",
    "grab",
    "rotate",
    "undo",
    "place",
    "copy",
    "paste",
    "start_drawing_wall",
    "stop_drawing_wall",
    "start_removing_wall",
    "stop_removing_wall",
    "start_applying_paper",
    "stop_applying_paper",
    "start_removing_paper",
    "stop_removing_paper",
    "start_applying_floor",
    "stop_removing_floor", // POTENTIAL RETAIL BUG: should be stop_applying_floor
    "start_removing_floor",
    "stop_removing_floor",
    "preview",
    "cancel",
    "redo",
    "catalog",
    "blank",
    "x"
};
char* SwfNameTable[BBHTarget::kNumSwfIcons] = { "BBH_swficon_0", "BBH_swficon_1", "BBH_swficon_2", "BBH_swficon_3",
                                                "BBH_swficon_4" };
// POTENTIAL RETAIL BUG: no row for eBBHMode_Wall
static const int ToolStates[2][BBHTarget::eBBHMode_COUNT][BBHTarget::kNumSwfIcons] = {
    {
        { eBBHIcon_Undo, eBBHIcon_Delete, eBBHIcon_Blueprint, eBBHIcon_Place, eBBHIcon_Rotate },
        { eBBHIcon_Undo, eBBHIcon_X, eBBHIcon_Blueprint, eBBHIcon_Grab, eBBHIcon_Blank },
        { eBBHIcon_Undo, eBBHIcon_X, eBBHIcon_Blueprint, eBBHIcon_Grab, eBBHIcon_Blank },
        { eBBHIcon_Undo, eBBHIcon_X, eBBHIcon_Blueprint, eBBHIcon_StartApplyingFloor, eBBHIcon_Preview },
        { eBBHIcon_Undo, eBBHIcon_X, eBBHIcon_Blank, eBBHIcon_StartApplyingPaper, eBBHIcon_Preview },
        { eBBHIcon_Undo, eBBHIcon_X, eBBHIcon_Blueprint, eBBHIcon_StartRemovingWall, eBBHIcon_Preview },
        { eBBHIcon_Undo, eBBHIcon_X, eBBHIcon_Blueprint, eBBHIcon_StartRemovingFloor, eBBHIcon_Preview },
        { eBBHIcon_Undo, eBBHIcon_X, eBBHIcon_Blank, eBBHIcon_StartRemovingPaper, eBBHIcon_Preview },
        { eBBHIcon_Undo, eBBHIcon_X, eBBHIcon_Blueprint, eBBHIcon_Copy, eBBHIcon_Rotate },
        { 0, 0, 0, 0, 0 },
    },
    {
        { eBBHIcon_Cancel, eBBHIcon_X, eBBHIcon_Blueprint, eBBHIcon_Place, eBBHIcon_Rotate },
        { eBBHIcon_Cancel, eBBHIcon_Delete, eBBHIcon_Blueprint, eBBHIcon_Grab, eBBHIcon_Rotate },
        { eBBHIcon_Cancel, eBBHIcon_Delete, eBBHIcon_Blueprint, eBBHIcon_Place, eBBHIcon_Rotate },
        { eBBHIcon_Cancel, eBBHIcon_Blank, eBBHIcon_Blueprint, eBBHIcon_StopApplyingFloor, eBBHIcon_Blank },
        { eBBHIcon_Cancel, eBBHIcon_Blank, eBBHIcon_Blank, eBBHIcon_StopApplyingPaper, eBBHIcon_Blank },
        { eBBHIcon_Cancel, eBBHIcon_Blank, eBBHIcon_Blueprint, eBBHIcon_StopRemovingWall, eBBHIcon_Blank },
        { eBBHIcon_Cancel, eBBHIcon_Blank, eBBHIcon_Blueprint, eBBHIcon_StopRemovingFloor, eBBHIcon_Blank },
        { eBBHIcon_Cancel, eBBHIcon_Blank, eBBHIcon_Blank, eBBHIcon_StopRemovingPaper, eBBHIcon_Blank },
        { eBBHIcon_Cancel, eBBHIcon_Delete, eBBHIcon_Blueprint, eBBHIcon_Paste, eBBHIcon_Rotate },
        { 0, 0, 0, 0, 0 },
    },
};

BBHTarget::BBHTarget(bool inventory)
    : m_BBHLoaded(false)
    , m_BBHActive(false)
    , m_tweenActive(false)
    , m_displayState(false)
    , m_recalculateLotValue(false)
    , m_currentPrice(0)
    , m_currentUnitPrice(-1)
    , m_toolActive(0)
    , m_inventoryMode(inventory)
{
    UI_OBJECT_BASE_INIT(BBHTarget, "BBH");
    InstallUpdate(UIUpdateTable::eHighPriority);

    InstallGetVariableCommand(BBH_exists);
    InstallSetVariableCommand(BBH_show_callback);
    InstallSetVariableCommand(BBH_hide_callback);
    InstallSetVariableCommand("BBH_loaded");
    InstallSetVariableCommand("BBH_icon_closed_0");
    InstallSetVariableCommand("BBH_icon_closed_1");
    InstallSetVariableCommand("BBH_icon_closed_2");
    InstallSetVariableCommand("BBH_icon_closed_3");
    InstallSetVariableCommand("BBH_icon_closed_4");
#if defined(EA_PLATFORM_REVOLUTION)
    InstallSetVariableCommand("BBT_Highlight");
#endif

    InstallGetLocalizableCommand(BBH_price);
    InstallGetLocalizableCommand(BBH_money);
    InstallGetLocalizableCommand(BBH_mode);
    InstallGetLocalizableCommand(BBH_callout_undo);

    Install2DObject(BBH_item, kShader_empty, 0);
    Install2DObject("BBH_icon_tool", kShader_icon_info, 0);
    Install2DObject(BBH_icon_backdrop, kShader_bbh_icon_backdrop, 0);
    Install2DObject(BBH_item_backdrop, kShader_bbh_item_backdrop, 0);
    Install2DObject(BBH_puck, kShader_bbh_puck, 0);

#if defined(EA_PLATFORM_REVOLUTION)
    InstallGetLocalizableCommand(BBH_exit_text);

    Install2DObject(BBH_wii_button_1, kShader_button_wii_1, 0);
    Install2DObject(BBH_wii_button_2, kShader_button_wii_2, 0);
    Install2DObject(BBH_wii_button_A, kShader_button_wii_a, 0);
    Install2DObject(BBH_wii_button_B, kShader_button_wii_b, 0);
    Install2DObject(BBH_wii_analog_stick, kShader_button_wii_analog, 0);
    Install2DObject(BBH_wii_button_C, kShader_button_wii_c, 0);
    Install2DObject(BBH_wii_button_Z, kShader_button_wii_z, 0);
    Install2DObject(BBH_wii_button_plus, kShader_button_wii_plus, 0);
    Install2DObject(BBH_wii_button_minus, kShader_button_wii_minus, 0);

    Install2DObject(BBH_wii_move, kShader_bbhud_wii_x_icon_blue, 0);
    Install2DObject(BBH_wii_grid, kShader_bbhud_wii_blueprint, 0);
    Install2DObject(BBH_wii_rotate, kShader_bbhud_wii_rotate, 0);
    Install2DObject(BBH_wii_undo, kShader_bbhud_wii_undo, 0);
    Install2DObject(BBH_wii_place, kShader_bbhud_wii_apply, 0);
    Install2DObject(BBH_wii_x, kShader_bbhud_wii_cancel, 0);
    Install2DObject(BBH_wii_trash, kShader_bbhud_wii_sell_delete, 0);
    Install2DObject(BBH_wii_floorplan, kShader_bbhud_wii_room, 0);
#endif

    _globals.m_pUIScreenManager->LoadUIScreen(UIScreenID_BuildBuyHUD);
    m_pFCMTarget = new FCMTarget();

    m_sellMode = false;
    m_mode = eBBHMode_Place;
    m_next_mode = eBBHMode_Place;
}

BBHTarget::~BBHTarget()
{
    SAFE_DELETE(m_pFCMTarget);
    _globals.m_pUIScreenManager->UnloadUIScreen(UIScreenID_BuildBuyHUD);
    UIObjectBaseClean();
}

void BBHTarget::SetVariable(const char* szCommand, const char*)
{
    if (strcmp(szCommand, "BBH_loaded") == 0)
    {
        m_BBHLoaded = true;

#if defined(EA_PLATFORM_REVOLUTION)
        reflow.OpenReflowBlock();
        reflow.Reflow_Id("BBH_Wii_Left_Column_Buttons");
        reflow.Reflow_X(7.0f - _pGfx->GetWiiWideScreenXOffset());
        reflow.Reflow_Id("BBH_CurrentToolInfoGroup");
        reflow.Reflow_X(22.0f - _pGfx->GetWiiWideScreenXOffset());
        reflow.Reflow_Id("BBH_Wii_Right_Column_Buttons");
        reflow.Reflow_X(-32.0f + _pGfx->GetWiiWideScreenXOffset());
        reflow.Reflow_Id("BBH_Wii_Grab_Mode_Buttons");
        reflow.Reflow_Visibility(false);
        reflow.SubmitReflowBlock();
#endif
    }
    else if (strcmp(BBH_show_callback, szCommand) == 0)
    {
        m_tweenActive = false;
        m_BBHActive = true;

#if defined(EA_PLATFORM_REVOLUTION)
        if (m_mode == eBBHMode_Place)
        {
            ReflowWiiWidgets(false, false, false);
        }
        else
        {
            ReflowWiiWidgets(true, false, false);
        }
#endif
    }
    else if (strcmp(BBH_hide_callback, szCommand) == 0)
    {
        m_tweenActive = false;
        reflow.ResetVisibility("BBH", false);
        m_BBHActive = false;
    }
    else if (strncmp("BBH_icon_closed_", szCommand, 16) == 0)
    {
        int index = AtoI(szCommand + 16);
        ReflowIconAnimation(index, m_mode, "open");
    }
#if defined(EA_PLATFORM_REVOLUTION)
    else if (strcmp("BBT_Highlight", szCommand) == 0)
    {
        if (_globals.m_pOptionsRecon->m_bRumble)
        {
            _globals.m_pVibrate->VibrateMotorOne(0, 1.0f, 0.05f);
        }
    }
#endif
}

char* BBHTarget::GetVariable(const char* szVar)
{
    char* retStr = (char*)SimsAptMalloc(kReturnStringSize);
    retStr[0] = 0;
    if (strcmp(BBH_exists, szVar) == 0)
    {
        strcpy(retStr, "loaded");
    }
    E_ASSERT(strlen(retStr) < kReturnStringSize);
    return retStr;
}

unsigned short* BBHTarget::GetLocalizable(const char* szVar)
{
    unsigned short wideStr[kLocalizableStringSize] = { 0 };
    if (varcmp(szVar, BBH_mode))
    {
        ewcscpy(wideStr, (const unsigned short*)GetCurrentToolName());
        ReflowToolNameGadget(wideStr);
    }
    else if (varcmp(BBH_callout_undo, szVar))
    {
        const unsigned short* const pString = (const unsigned short*)_globals.GetNewUIString("bb_hud_undo_ps2", NULL);
        ewcscpy(wideStr, pString);
    }
#if defined(EA_PLATFORM_REVOLUTION)
    else if (varcmp(BBH_exit_text, szVar))
    {
        const unsigned short* const pString = (const unsigned short*)_globals.GetNewUIString("cas_exit", NULL);
        if (!pString)
        {
            return NULL;
        }
        ewcscpy(wideStr, pString);
    }
#endif

    E_ASSERT(ewcslen(wideStr) < kLocalizableStringSize);
    UIQDTarget::UIQDSubstitutionStrings(wideStr);
    E_ASSERT(ewcslen(wideStr) < kLocalizableStringSize);

    unsigned short* outString = (unsigned short*)SimsAptMalloc((ewcslen(wideStr) + 1) * sizeof(*outString));
    ewcscpy(outString, wideStr);
    return outString;
}

void BBHTarget::Update()
{
    if (!m_BBHLoaded)
    {
        return;
    }
    if (m_tweenActive)
    {
        return;
    }

    if ((m_displayState && !m_BBHActive) || m_mode != m_next_mode)
    {
        reflow.OpenReflowBlock();
        reflow.Reflow_Id("BBH");
        reflow.Reflow_Visibility(true);
        reflow.Reflow_Id("BBH_price");
        reflow.Reflow_FontSizeOverride(kMoneyFontSize);

        if (m_mode == eBBHMode_Grab)
        {
            reflow.Reflow_Id("BBH_callout_undo");
            reflow.Reflow_Visibility(true);
        }
        else
        {
            reflow.Reflow_Id("BBH_callout_undo");
            reflow.Reflow_Visibility(false);
        }

        reflow.SubmitReflowBlock();

        reflow.OpenTweenBlock("BBH", kFadeDurationMS, 0, "BBH_show_callback");
        reflow.Tween_Alpha(255);
        reflow.SubmitTweenBlock();

        m_sellMode = false;
        m_tweenActive = true;
        m_pFCMTarget->ShowFireCodeMeter();
        ReflowIconsOpen();
        ReflowPriceWidgets();
    }
    else if (!m_displayState && m_BBHActive)
    {
        reflow.OpenTweenBlock("BBH", kFadeDurationMS, 0, "BBH_hide_callback");
        reflow.Tween_Alpha(0);
        reflow.SubmitTweenBlock();

        m_tweenActive = true;
        m_pFCMTarget->HideFireCodeMeter();
    }
}

void BBHTarget::SetCurrentPriceAndShaderID(BBHPriceInfo* priceInfo, unsigned int shaderID)
{
    int toolActiveNext = 0;
    if (priceInfo)
    {
        if (m_currentPrice != 0 && priceInfo->value == 0)
        {
            m_recalculateLotValue = true;
        }
        if (priceInfo->toolActive)
        {
            toolActiveNext = 1;
        }

        SetCurrentPrice(priceInfo->value, priceInfo->count, priceInfo->unitValue);
    }
    else
    {
        SetCurrentPrice(0, 0, -1);
    }

    if (m_toolActive != toolActiveNext)
    {
#if defined(EA_PLATFORM_REVOLUTION)
        bool isRemovable = m_toolActive == 0;
        ReflowWiiWidgets(!isRemovable, isRemovable, true);
#else
        for (int i = 0; i < kNumSwfIcons; i++)
        {
            if (ToolStates[0][m_mode][i] != ToolStates[1][m_mode][i])
            {
                ReflowIconAnimation(i, m_mode, "close");
            }
        }
#endif

        if (m_toolActive)
        {
            UIAUDIO::Instance()->PlaySound(kSample_ui_place_object);
        }
        m_toolActive = toolActiveNext;
    }

    SetCurrentShader(shaderID);
    ReflowPriceWidgets();
}

void BBHTarget::SetCurrentPrice(int price, int count, int unitPrice)
{
    if (!m_BBHLoaded)
    {
        return;
    }

    if (m_currentPrice != price || m_currentCount != count || m_currentUnitPrice != unitPrice)
    {
        m_currentPrice = price;
        m_currentCount = count;
        m_currentUnitPrice = unitPrice;
    }
}

#if defined(EA_PLATFORM_REVOLUTION)
void BBHTarget::ReflowWiiWidgets(bool isGrabMode, bool isRemovable, bool isSwitch)
{
    reflow.OpenReflowBlock();
    reflow.Reflow_Id("BBH_Wii_Grab_Mode_Buttons");
    if (isRemovable)
    {
        reflow.Reflow_Visibility(true);
    }
    else
    {
        reflow.Reflow_Visibility(false);
    }

    reflow.Reflow_Id("BBH_wii_select_callout");
    if (isGrabMode && isSwitch)
    {
        reflow.Reflow_SwfAnimation("open_grab");
    }
    else if (isGrabMode && !isSwitch)
    {
        reflow.Reflow_SwfAnimation("opened_grab");
    }
    else if (!isGrabMode && isSwitch)
    {
        reflow.Reflow_SwfAnimation("open_place");
    }
    else
    {
        reflow.Reflow_SwfAnimation("opened_place");
    }

    reflow.SubmitReflowBlock();
}
#endif

void BBHTarget::ReflowPriceWidgets()
{
    reflow.OpenReflowBlock();
    reflow.Reflow_Id("BBH_price");
    reflow.Reflow_FontSizeOverride(kMoneyFontSize);

    unsigned short* wideStr = (unsigned short*)SimsAptMalloc(UIObjectBase::kLocalizableStringSize * sizeof(*wideStr));
    wideStr[0] = 0;
    MakeBBHPriceInfoString(wideStr);
    EVec2 priceBox = GetOptionTextSize(wideStr, EVec2(0, 0), EVec2(SCREEN_WIDTH, 488), 14.0f);
    int priceTextHalf = (int)(priceBox.x / 2.0) + 8;
    SimsAptFreeFunc(wideStr);

    reflow.Reflow_Id("BBH_pricebg_center");
    reflow.Reflow_Rotation(0.0f);
    reflow.Reflow_X(priceTextHalf + 94);
    reflow.Reflow_H(priceTextHalf * 2);
    reflow.Reflow_Rotation(90.0f);

    reflow.Reflow_Id("BBH_pricebg_endcap");
    reflow.Reflow_X(priceTextHalf * 2 + 102);

    reflow.Reflow_Id("BBH_PlayerMoney_Text");
    reflow.Reflow_FontSizeOverride(kMoneyFontSize);
    reflow.SubmitReflowBlock();
}

void BBHTarget::ReflowToolNameGadget(unsigned short* text)
{
    EVec2 textBox = GetOptionTextSize(text, EVec2(0, 0), EVec2(SCREEN_WIDTH, 488), 16.0f);
    int toolTextLength = textBox.x;

    reflow.OpenReflowBlock();
    reflow.Reflow_Id("BBH_toolname_background2");
    reflow.Reflow_W(toolTextLength + 48);
    reflow.SubmitReflowBlock();
}

void BBHTarget::SetCurrentShader(unsigned int shaderId)
{
    if (shaderId != 0)
    {
        switch (m_mode)
        {
            default:
                Install2DObject(BBH_item, shaderId, 0);
                break;
            case eBBHMode_Wall_Remove:
            case eBBHMode_Floor_Remove:
            case eBBHMode_Wallpaper_Remove:
                Install2DObject(BBH_item, kShader_empty, 0);
                break;
        }
    }
    else
    {
        Install2DObject(BBH_item, kShader_empty, 0);
    }
}

bool BBHTarget::IsBuildBuyHUDActive() const { return m_BBHActive; }

void BBHTarget::ShowBuildBuyHUD()
{
    AptViewer_CallFunction("hideBlackPoly", NULL, NULL, 0, NULL);
    m_displayState = true;
}

void BBHTarget::HideBuildBuyHUD()
{
    AptViewer_CallFunction("showBlackPoly", NULL, NULL, 0, NULL);
    m_displayState = false;
}

void BBHTarget::RecalculateLotValue()
{
    if (m_BBHLoaded && m_recalculateLotValue)
    {
        GetHouse()->ComputeAndStoreLotData();
        m_recalculateLotValue = false;
    }
}

void BBHTarget::UpdateBuildBuyHUD()
{
    static int recordOfDollars = 999999;
    cSimulator* pSimulator = GetSimulator();
    int dollars = pSimulator->GetFunds();
    if (recordOfDollars != dollars)
    {
        StackString2<256> strMoney;
        GetMoneyString(dollars, strMoney, kMoneyStringNoSymbol);
        UIDB::UIDBSetString("simoleons", strMoney.c_str());
    }

    if (dollars != recordOfDollars)
    {
        recordOfDollars = dollars;
        reflow.ResetFontSizeOverride("BBH_money", kMoneyFontSize);
        reflow.ResetFontSizeOverride("BBH_PlayerMoney_Text", kMoneyFontSize);
    }

    if (m_BBHLoaded && m_displayState)
    {
        m_pFCMTarget->UpdateFireCodeMeter();
    }
}

void BBHTarget::SetSellingPig(bool b)
{
    if (b == m_sellMode)
    {
        return;
    }
    m_sellMode = b;
}

void BBHTarget::SetBBHMode(BBHTarget::eBBHMode mode)
{
    if (mode >= eBBHMode_Place && mode < eBBHMode_COUNT)
    {
        m_next_mode = mode;
    }
}

void BBHTarget::ReflowIconsOpen()
{
    if (m_mode != m_next_mode)
    {
        for (int i = 0; i < kNumSwfIcons; i++)
        {
            ReflowIconAnimation(i, m_mode, "close");
        }

        m_mode = m_next_mode;

        reflow.ResetFontSizeOverride("BBH_mode", 16);
        reflow.ResetVisibility("BBH_callout_R2", ShowCloneToolCallout());
        if (m_mode == eBBHMode_Grab)
        {
            reflow.ResetVisibility("BBH_callout_undo", true);
        }
        else
        {
            reflow.ResetVisibility("BBH_callout_undo", false);
        }
    }
    else
    {
        for (int i = 0; i < kNumSwfIcons; i++)
        {
            ReflowIconAnimation(i, m_mode, "opened");
        }
    }

    UpdateCornerIcon();
}

void BBHTarget::ReflowIconAnimation(int swfNum, int currentToolState, char* state)
{
    char animBuffer[50];
    strcpy(animBuffer, state);
    strcat(animBuffer, "_");
    strcat(animBuffer, IconStateNames[ToolStates[m_toolActive][currentToolState][swfNum]]);

    reflow.OpenReflowBlock();
    reflow.Reflow_Id(SwfNameTable[swfNum]);
    reflow.Reflow_SwfAnimation(animBuffer);
    reflow.SubmitReflowBlock();
}

void BBHTarget::SetHouseNum(int houseNum) { GetNeighborhood()->SetHouseNum(houseNum); }

EVec2 BBHTarget::GetOptionTextSize(unsigned short* text, EVec2 vTL, EVec2 vBR, float fontSize)
{
    AptParagraph paragraph;
    EVec4 vColor(1.0f, 1.0f, 1.0f, 1.0f);
    paragraph.Build(vTL, vBR, fontSize, vColor, AptStringAlignment_Left, text);

    EVec2 ret;
    ret.x = paragraph.GetPrintWidth();
    ret.y = paragraph.GetParagraphHeight();
    return ret;
}

void BBHTarget::MakeBBHPriceInfoString(unsigned short* wideStr)
{
    switch (m_mode)
    {
        case eBBHMode_Place:
        case eBBHMode_HutPlace:
        case eBBHMode_Grab:
        case eBBHMode_Clone:
            if (m_toolActive)
            {
                makeMoneyString(m_currentPrice, wideStr, true);
            }
            break;

        case eBBHMode_Wall_Remove:
        case eBBHMode_Floor_Remove:
        case eBBHMode_Wallpaper_Remove:
            makeMoneyString(m_currentPrice, wideStr, true);
            break;

        case eBBHMode_Wall:
        case eBBHMode_Floor:
        case eBBHMode_Wallpaper:
        {
            unsigned short scratchSpace[2048] = { 0 };
            int average = 0;
            if (m_currentUnitPrice >= 0)
            {
                average = m_currentUnitPrice;
            }
            else if (m_currentCount > 0)
            {
                average = m_currentPrice / m_currentCount;
            }

            makeMoneyString(average, scratchSpace, true);
            ewcscpy(wideStr, scratchSpace);

            ewcscat(wideStr, (const unsigned short*)L" x ");
            makeNumberString(m_currentCount, scratchSpace);
            ewcscat(wideStr, scratchSpace);

            ewcscat(wideStr, (const unsigned short*)L" = ");
            UISimulatorSupport::MakeCatalogMoneyString(scratchSpace, m_currentPrice,
                                                       m_currentPrice > GetSimulatorFunds());
            ewcscat(wideStr, scratchSpace);
            break;
        }
    }
}

ELocString BBHTarget::GetCurrentToolName()
{
    switch (m_mode)
    {
        case eBBHMode_Place:
            return _globals.GetPDAString("cat_mode_place");
        case eBBHMode_HutPlace:
            return _globals.GetPDAString("cat_mode_place_hut");
        case eBBHMode_Grab:
            return _globals.GetPDAString("cat_mode_grab");
        case eBBHMode_Wall:
            return _globals.GetPDAString("cat_tool_wall");
        case eBBHMode_Floor:
            return _globals.GetPDAString("cat_tool_floor");
        case eBBHMode_Wallpaper:
            return _globals.GetPDAString("cat_tool_wallpaper");
        case eBBHMode_Wall_Remove:
            return _globals.GetPDAString("cat_tool_wall_remove");
        case eBBHMode_Floor_Remove:
            return _globals.GetPDAString("cat_tool_floor_remove");
        case eBBHMode_Wallpaper_Remove:
            return _globals.GetPDAString("cat_tool_wallpaper_remove");
        case eBBHMode_Clone:
            return _globals.GetPDAString("cat_tool_object_clone");
    }

    return ELocString(); // POTENTIAL RETAIL BUG: returned uninitialised for an unknown mode
}

void BBHTarget::UpdateCornerIcon()
{
    switch (m_mode)
    {
        case eBBHMode_Place:
            Install2DObject("BBH_icon_tool", kShader_ico_grab_mode, 0);
            break;
        case eBBHMode_HutPlace:
            Install2DObject("BBH_icon_tool", kShader_ico_huts, 0);
            break;
        case eBBHMode_Grab:
            Install2DObject("BBH_icon_tool", kShader_ico_grab_mode, 0);
            break;
        case eBBHMode_Wall:
            Install2DObject("BBH_icon_tool", kShader_ico_add_wall, 0);
            break;
        case eBBHMode_Floor:
            Install2DObject("BBH_icon_tool", kShader_ico_add_floor, 0);
            break;
        case eBBHMode_Wallpaper:
            Install2DObject("BBH_icon_tool", kShader_ico_add_wallpaper, 0);
            break;
        case eBBHMode_Wall_Remove:
            Install2DObject("BBH_icon_tool", kShader_ico_delete_wall, 0);
            break;
        case eBBHMode_Floor_Remove:
            Install2DObject("BBH_icon_tool", kShader_ico_delete_floor, 0);
            break;
        case eBBHMode_Wallpaper_Remove:
            Install2DObject("BBH_icon_tool", kShader_ico_delete_wallpaper, 0);
            break;
        case eBBHMode_Clone:
            Install2DObject("BBH_icon_tool", kShader_ico_clone_tool, 0);
            break;
    }

    reflow.OpenReflowBlock();
    reflow.Reflow_Id("BBH_item");
    if (m_mode == eBBHMode_Wallpaper || m_mode == eBBHMode_Wallpaper_Remove)
    {
        reflow.Reflow_Rotation(-90.0f);
    }
    else
    {
        reflow.Reflow_Rotation(0.0f);
    }

    reflow.SubmitReflowBlock();
}

bool BBHTarget::ShowCloneToolCallout()
{
    switch (m_mode)
    {
        default:
            return true;
        case eBBHMode_Wall:
        case eBBHMode_Wall_Remove:
            return false;
    }
}

void BBHTarget::SetInventoryMode(bool b)
{
    if (b == m_inventoryMode)
    {
        return;
    }
    m_inventoryMode = b;
}
