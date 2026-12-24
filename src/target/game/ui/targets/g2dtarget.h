#ifndef TARGET_GAME_UI_TARGETS_G2DTARGET_H
#define TARGET_GAME_UI_TARGETS_G2DTARGET_H

#include "target/game/ui/core/callback.hpp"
#include "target/game/simulator/utility/bstring2.h"
#include "common/base/core/e_vec2.h"
#include "target/game/ui/core/uibase.h"
#include "target/game/ui/core/uireflow.h"
#if defined(EA_PLATFORM_REVOLUTION)
#include "target/game/interactor/interactor.h"
#endif

class CBFunctor0;
class ERShader;
class UIDialog;

enum eG2DState
{
    eG2DState_None = 0,
    eG2DState_ShowTweenStart = 1,
    eG2DState_ShowTweening = 2,
    eG2DState_Visible = 3,
    eG2DState_Removing = 4,
    eG2DState_HideTweening = 5,
    eG2DState_UnloadingUI = 6
};

#define UI_DIALOG_INIT(TYPE, NAME)                                                             \
    m_cbFtor = makeFunctor((CBFunctor1<int>*)NULL, *this, &TYPE::SelectionCallback);           \
    m_cbFtorZeroInputs = makeFunctor((CBFunctor0*)NULL, *this, &TYPE::ZeroInputCallback);      \
    m_cbFtorDialogClosed = makeFunctor((CBFunctor0*)NULL, *this, &TYPE::DialogClosedCallback); \
    m_dialogName = NAME

class UIDialog
{
public:
    enum Selection
    {
        kSelection0 = 0,
        kSelection1 = 1,
        kSelection2 = 2,
        kSelection3 = 3
    };

    static const int kNoTimeout = -1;
    static const int kBoxFrameHeight = 40;

public:
    UIDialog()
        : number_of_selections(0)
        , preselected(kSelection0)
        , positioning(0)
        , continueType(0)
        , smallDialogFlag(0)
        , timeoutEnabled(1)
        , m_timeoutMS(kNoTimeout)
        , backoutEnabled(0)
        , closeCallbackEnabled(0)
        , useSelectButton(0)
        , m_addToFront(false)
        , m_pIconShader(NULL)
        , m_iconShaderId(0)
        , m_pIconBackgroundShader(NULL)
        , m_iconBackgroundShaderId(0)
        , m_pPictureShader(NULL)
        , m_pictureShaderId(0)
        , m_iconHeight(0)
        , m_iconWidth(0)
    {
        body = (const unsigned short*)L"";
        selection0 = (const unsigned short*)L"";
        selection1 = (const unsigned short*)L"";
        selection2 = (const unsigned short*)L"";
    }
    virtual ~UIDialog();
    virtual void SelectionCallback(int) {}
    virtual void ZeroInputCallback() {}
    virtual void DialogClosedCallback() {}
    void SpawnDialog();
    void HideDialog();
    void HideDialogCursor(bool hide);

    int number_of_selections;
    int preselected;
    int positioning;
    int continueType;
    int smallDialogFlag;
    int timeoutEnabled;
    int m_timeoutMS;
    int backoutEnabled;
    int closeCallbackEnabled;
    int useSelectButton;
    bool m_addToFront;
    BString2 body;
    BString2 title;
    BString2 selection0;
    BString2 selection1;
    BString2 selection2;
    ERShader* m_pIconShader;
    unsigned int m_iconShaderId;
    ERShader* m_pIconBackgroundShader;
    unsigned int m_iconBackgroundShaderId;
    ERShader* m_pPictureShader;
    unsigned int m_pictureShaderId;
    signed short m_iconHeight;
    signed short m_iconWidth;
    CBFunctor1<int> m_cbFtor;
    CBFunctor0 m_cbFtorZeroInputs;
    CBFunctor0 m_cbFtorDialogClosed;
    const char* m_dialogName;
};

struct sReflowMemory
{
    static const int kNumButtons = 3;
    static const int kUnset = 2;

    int btnX[kNumButtons];
    int btnText[kNumButtons];
    int btnHelp[kNumButtons];
};

class G2DTarget : public UIObjectBase
{
public:
    static const float G2D_DIALOG_TIMEOUT_AUTOTEST;
    static bool m_bInitComplete;
    static const int kNoPlayerNumber = -1;
    static const int kNumPlayers = 2;
    static const int kMinFramesDrawn = 45;
    static const size_t kReturnStringSize = 128;

public:
    virtual ~G2DTarget();
    virtual void SetVariable(const char* szCommand, const char* szParams);
    virtual char* GetVariable(const char* szVar);
    virtual unsigned short* GetLocalizable(const char* szVar);
    virtual void Update();
    static bool IsInitComplete() { return m_bInitComplete; }
    bool HasPendingTransition() const
    { return !(m_dialogState == eG2DState_None || m_dialogState == eG2DState_Visible); }
    G2DTarget();
    void ReflowButtonSelection();
    void HideDialog();
    void HideDialogCursor(bool hide);
    void HideDialogRunCallbacks();
    bool IsG2DActive() const;
    bool IsG2DSpawned() const;
    void PushAptButtonFilters();
    void PushAptButtonFiltersForPlayer();
    void PopAptButtonFilters();
    void SpawnDialog(UIDialog* dialogSetup);
    void CalculateBackgroundSize();
    void CalculateBody1AndBody2();
    float CalculateMaxOptionWidth();
    EVec2 GetOptionTextSize(unsigned short* text, float fontSize, EVec2 vTL, EVec2 vBR);
    void SetupWidgets();
    void UnloadDialog();
    void SetShaders(UIDialog* dialogSetup);
    void ExecuteSelectionCallback(int selection);
    void ExecuteZeroInputCallback();
    void ExecuteDialogClosedCallback();
    void ChangeContinueType(int continueType);
    void SetupDialogData(UIDialog* dialogSetup);
    void UnloadUI();
    bool CheckPlayerInput(const char*) const;
    bool ServiceG2DShutdown();

    static int G2D_DIALOG_CURSOR_PADDING;
    static const int G2D_DIALOG_INTEROPTION_SPACE = 6;

private:
    bool m_G2DSpawned;
    bool m_G2DLoaded;
    bool m_G2DFlashLoaded;
    bool m_tweenActive;
    int m_drawnCount;
    bool m_bDrawnCountReached;
    UIDialog* m_newDialogData;
    int m_mode;
    int m_numberOfSelections;
    int m_preselected;
    int m_continueType;
    int m_selection;
    bool m_smallDialogBox;
    bool m_timeoutEnabled;
    bool m_timeoutOccured;
    bool m_backoutEnabled;
    bool m_closeCallbackEnabled;
    bool m_bUseSelectButton;
    ERShader* m_pPictureShader;
    ERShader* m_pIconShader;
    ERShader* m_pBackgroundShader;
    signed short m_pictureHeight;
    signed short m_pictureWidth;
    unsigned int m_boxHeight;
    unsigned int m_bodyHeight;
    float m_maxOptionWidth;
    EVec2 m_vTitleBox;
    EVec2 m_vBackdropPos;
    EVec2 m_vBody1Box;
    EVec2 m_vPictureSize;
    EVec2 m_vBody1Pos;
    EVec2 m_vIconPos;
    BString2 m_body1;
    BString2 m_title;
    BString2 m_selection0;
    BString2 m_selection1;
    BString2 m_selection2;
    CBFunctor1<int>* m_cb;
    CBFunctor0* m_cbZeroInputs;
    CBFunctor0* m_cbDialogClosed;
    unsigned int m_filterId;
    float m_originalTimerValue;
    float m_nDialogTimer;
    int m_savePlayerNumber;
    eG2DState m_dialogState;
    UIReflow reflow;
    int m_memoryOfDisableAnalogNavigation;
    sReflowMemory reflowMemory;
    float m_body1TextHeight;
    BString2 m_body2;
    EVec2 m_vBody2Box;
    EVec2 m_vBody2Pos;
#if defined(EA_PLATFORM_REVOLUTION)
    InteractorModule::WiiMoteToMenuInteractor m_WiiMoteToMenuInteractor;
    InteractorModule::CursorMovementTracker m_CursorTracker;
    EVec2 m_CursorPoint;
    int m_OptionsPosition_TopX;
    int m_OptionsPosition_TopY;
    int m_OptionsPosition_BottomX;
    int m_OptionsPosition_BottomY;
#endif
};

extern char* G2D_buttonN_Table[sReflowMemory::kNumButtons];
extern unsigned int g_g2dDialogTimeout;

#endif
