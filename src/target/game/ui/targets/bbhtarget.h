#ifndef TARGET_GAME_UI_TARGETS_BBHTARGET_H
#define TARGET_GAME_UI_TARGETS_BBHTARGET_H

#include "common/base/core/e_locstring.h"
#include "common/base/core/e_vec2.h"
#include "target/game/ui/core/uibase.h"
#include "target/game/ui/core/uireflow.h"

struct BBHPriceInfo;
class FCMTarget;

struct BBHPriceInfo
{
    BBHPriceInfo()
    {
        value = 0;
        count = 0;
        unitValue = -1;
        toolActive = false;
    }

    BBHPriceInfo(int p0, int p1, bool p2)
    {
        value = p0;
        count = p1;
        toolActive = p2;
    }

    int value;
    int count;
    int unitValue;
    bool toolActive;
};

class BBHTarget : public UIObjectBase
{
public:
    enum eBBHMode
    {
        eBBHMode_Place = 0,
        eBBHMode_HutPlace = 1,
        eBBHMode_Grab = 2,
        eBBHMode_Wall = 3,
        eBBHMode_Floor = 4,
        eBBHMode_Wallpaper = 5,
        eBBHMode_Wall_Remove = 6,
        eBBHMode_Floor_Remove = 7,
        eBBHMode_Wallpaper_Remove = 8,
        eBBHMode_Clone = 9,

        eBBHMode_COUNT
    };

    static const int kNumSwfIcons = 5;
    static const int kFadeDurationMS = 100;
    static const int kMoneyFontSize = 12;
    static const size_t kLocalizableStringSize = 8192;

public:
    static void SetHouseNum(int houseNum);
    virtual ~BBHTarget();
    virtual void SetVariable(const char* szCommand, const char*);
    virtual char* GetVariable(const char* szVar);
    virtual unsigned short* GetLocalizable(const char* szVar);
    virtual void Update();
    BBHTarget(bool inventory);
    void SetCurrentPriceAndShaderID(BBHPriceInfo* priceInfo, unsigned int shaderID);
    void SetCurrentPrice(int price, int count, int unitPrice);
#if defined(EA_PLATFORM_REVOLUTION)
    void ReflowWiiWidgets(bool isGrabMode, bool isRemovable, bool isSwitch);
#endif
    void ReflowPriceWidgets();
    void ReflowToolNameGadget(unsigned short* text);
    void SetCurrentShader(unsigned int shaderId);
    bool IsBuildBuyHUDActive() const;
    void ShowBuildBuyHUD();
    void HideBuildBuyHUD();
    void RecalculateLotValue();
    void UpdateBuildBuyHUD();
    void SetSellingPig(bool b);
    void SetBBHMode(BBHTarget::eBBHMode mode);
    void ReflowIconsOpen();
    void ReflowIconAnimation(int swfNum, int currentToolState, char* state);
    EVec2 GetOptionTextSize(unsigned short* text, EVec2 vTL, EVec2 vBR, float fontSize);
    void MakeBBHPriceInfoString(unsigned short* wideStr);
    ELocString GetCurrentToolName();
    void UpdateCornerIcon();
    bool ShowCloneToolCallout();
    void SetInventoryMode(bool b);

private:
    bool m_BBHLoaded;
    bool m_BBHActive;
    bool m_tweenActive;
    bool m_displayState;
    bool m_recalculateLotValue;
    int m_currentPrice;
    int m_currentCount;
    int m_currentUnitPrice;
    int m_toolActive;
    bool m_sellMode;
    bool m_inventoryMode;
    BBHTarget::eBBHMode m_mode;
    BBHTarget::eBBHMode m_next_mode;
    FCMTarget* m_pFCMTarget;
    UIReflow reflow;
};

enum eBBHIconState
{
    eBBHIcon_Blueprint = 0,
    eBBHIcon_Delete = 1,
    eBBHIcon_Grab = 2,
    eBBHIcon_Rotate = 3,
    eBBHIcon_Undo = 4,
    eBBHIcon_Place = 5,
    eBBHIcon_Copy = 6,
    eBBHIcon_Paste = 7,
    eBBHIcon_StartDrawingWall = 8,
    eBBHIcon_StopDrawingWall = 9,
    eBBHIcon_StartRemovingWall = 10,
    eBBHIcon_StopRemovingWall = 11,
    eBBHIcon_StartApplyingPaper = 12,
    eBBHIcon_StopApplyingPaper = 13,
    eBBHIcon_StartRemovingPaper = 14,
    eBBHIcon_StopRemovingPaper = 15,
    eBBHIcon_StartApplyingFloor = 16,
    eBBHIcon_StopApplyingFloor = 17,
    eBBHIcon_StartRemovingFloor = 18,
    eBBHIcon_StopRemovingFloor = 19,
    eBBHIcon_Preview = 20,
    eBBHIcon_Cancel = 21,
    eBBHIcon_Redo = 22,
    eBBHIcon_Catalog = 23,
    eBBHIcon_Blank = 24,
    eBBHIcon_X = 25
};

static const int kNumBBHIconStates = eBBHIcon_X + 1;

extern char* IconStateNames[kNumBBHIconStates];
extern char* SwfNameTable[BBHTarget::kNumSwfIcons];

#endif
