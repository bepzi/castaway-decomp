#ifndef TARGET_GAME_UI_TARGETS_CASTARGET_TSC6_H
#define TARGET_GAME_UI_TARGETS_CASTARGET_TSC6_H

#include "common/base/core/bitflags.h"
#include "target/game/cas/simmodel_enums.h"
#include "target/game/simulator/core/inventory.h"
#include "common/engine/manager/e_ctrlmanager.h"
#include "target/game/simulator/core/family.h"
#include "target/game/simulator/utility/stringbuffer2.h"
#include "target/game/ui/core/callback.hpp"
#include "target/game/ui/targets/castarget_tsc6_enums.h"
#include "target/game/cas/caseventmorphcharacter.h"
#include "target/game/cas/caslistener.h"
#include "common/base/core/e_vec2.h"
#include "target/game/interactor/interactor.h"
#include "target/game/ui/targets/g2dtarget.h"
#include "target/game/ui/core/uibase.h"
#include <common/Eastl/1.03.00/include/EASTL/stack.h>
#include <common/Eastl/1.03.00/include/EASTL/vector.h>
#include "target/game/cas/caseventresetcharacter_enums.h"

class CASArchetypeTarget;
class CASGridTarget;
class CASPersonalTarget;
class CasMediator;
class CasNpcEditor;
class CasScene;
class CasSimRenderer;
class CasSimState;
class ERAnim;
class ERC;
class ERCharacter;
class ERShader;
class K2YTarget;

class CASTargetTSC6 : public UIObjectBase, public CasListener
{
public:
    static const int kNUM_GRID_SHADERS = 17;

    static const int kCAS_MAX_NUM_FASHION_FIELDS = 7;

    enum Flag
    {
        kFlagMediatorStarted = 6,
        kFlagCharacterListening = 7,
        kFlagUILoaded = 8,
        kFlagHandleInput = 10,
        kFlagUnknown11 = 11,
        kFlagShuttingDown = 12,
        kFlagTargetDone = 13,
        kFlagSaveCharacter = 14,
        kFlagTargetReady = 15,
        kFlagGenderMale = 16,
        kFlagGridOverlayOpen = 17,
        kFlagUnknown18 = 18
    };
    enum eCASDialogNavOptions
    {
        CAS_NAV_NONE = 0,
        CAS_NAV_BACK_EXIT = 1,
        CAS_NAV_EDIT_EXIT = 2,
        CAS_NAV_FASHION_BACK_EXIT = 3,
        CAS_NAV_EXIT = 4,
        CAS_NAV_DELETE_CLOTHING_ITEM = 5
    };
    enum eCASMenuButtons
    {
        CAS_BUTTON_BACK = -1,
        CAS_BUTTON_GENDER_BEGIN = 0,
        CAS_BUTTON_GENDER_CHOOSER = 0,
        CAS_BUTTON_GENDER_RANDOM = 1,
        CAS_BUTTON_GENDER_CUSTOMIZE = 2,
        CAS_BUTTON_GENDER_END = 3,
        CAS_BUTTON_MAIN_BEGIN = 0,
        CAS_BUTTON_MAIN_BODY = 0,
        CAS_BUTTON_MAIN_FASHION = 1,
        CAS_BUTTON_MAIN_PERSONALITY = 2,
        CAS_BUTTON_MAIN_NAME = 3,
        CAS_BUTTON_MAIN_DONE = 4,
        CAS_BUTTON_MAIN_END = 5,
        CAS_BUTTON_BODY_BEGIN = 0,
        CAS_BUTTON_BODY_SKINTONE = 0,
        CAS_BUTTON_BODY_BODYTYPE = 1,
        CAS_BUTTON_BODY_MORPHBODY = 2,
        CAS_BUTTON_BODY_MORPHHEAD = 3,
        CAS_BUTTON_BODY_HAIR = 4,
        CAS_BUTTON_BODY_DONE = 5,
        CAS_BUTTON_BODY_END = 6,
        CAS_BUTTON_MORPHBODY_BEGIN = 0,
        CAS_BUTTON_MORPHBODY_TORSO = 0,
        CAS_BUTTON_MORPHBODY_ARMS = 1,
        CAS_BUTTON_MORPHBODY_LEGS = 2,
        CAS_BUTTON_MORPHBODY_DONE = 3,
        CAS_BUTTON_MORPHBODY_END = 4,
        CAS_BUTTON_MORPHHEAD_BEGIN = 0,
        CAS_BUTTON_MORPHHEAD_HEAD = 0,
        CAS_BUTTON_MORPHHEAD_EYES = 1,
        CAS_BUTTON_MORPHHEAD_NOSE = 2,
        CAS_BUTTON_MORPHHEAD_MOUTH = 3,
        CAS_BUTTON_MORPHHEAD_JAW = 4,
        CAS_BUTTON_MORPHHEAD_DONE = 5,
        CAS_BUTTON_MORPHHEAD_END = 6,
        CAS_BUTTON_FASHION_BEGIN = 0,
        CAS_BUTTON_FASHION_HEAD = 0,
        CAS_BUTTON_FASHION_TOPS = 1,
        CAS_BUTTON_FASHION_BOTTOMS_SHOES = 2,
        CAS_BUTTON_FASHION_ACCESSORIES = 3,
        CAS_BUTTON_FASHION_DONE = 4,
        CAS_BUTTON_FASHION_END = 5,
        CAS_BUTTON_FASHION_HEAD_BEGIN = 0,
        CAS_BUTTON_FASHION_HEAD_HAIR = 0,
        CAS_BUTTON_FASHION_HEAD_HATS = 1,
        CAS_BUTTON_FASHION_HEAD_GLASSES = 2,
        CAS_BUTTON_FASHION_HEAD_FACIALTATTOO = 3,
        CAS_BUTTON_FASHION_HEAD_FACIALFEATURE = 4,
        CAS_BUTTON_FASHION_HEAD_DONE = 5,
        CAS_BUTTON_FASHION_HEAD_END = 6,
        CAS_BUTTON_FASHION_TOP_BEGIN = 0,
        CAS_BUTTON_FASHION_TOP_UNDERSHIRTS = 0,
        CAS_BUTTON_FASHION_TOP_DONE = 1,
        CAS_BUTTON_FASHION_TOP_END = 2,
        CAS_BUTTON_FASHION_BOTTOM_BEGIN = 0,
        CAS_BUTTON_FASHION_BOTTOM_PANTS_SKIRTS = 0,
        CAS_BUTTON_FASHION_BOTTOM_SHOES = 1,
        CAS_BUTTON_FASHION_BOTTOM_DONE = 2,
        CAS_BUTTON_FASHION_BOTTOM_END = 3,
        CAS_BUTTON_FASHION_ACCESSORIES_BEGIN = 0,
        CAS_BUTTON_FASHION_ACCESSORIES_ARM = 0,
        CAS_BUTTON_FASHION_ACCESSORIES_WAIST = 1,
        CAS_BUTTON_FASHION_ACCESSORIES_JEWELRY = 2,
        CAS_BUTTON_FASHION_ACCESSORIES_DONE = 3,
        CAS_BUTTON_FASHION_ACCESSORIES_END = 4,
        CAS_BUTTON_CFC_TYPE_BEGIN = 0,
        CAS_BUTTON_CFC_TORSO = 0,
        CAS_BUTTON_CFC_SLEEVES = 1,
        CAS_BUTTON_CFC_COLLAR = 2,
        CAS_BUTTON_CFC_STYLE = 3,
        CAS_BUTTON_CFC_COLOR = 4,
        CAS_BUTTON_CFC_MATERIAL = 5,
        CAS_BUTTON_CFC_ACCESSORY = 6,
        CAS_BUTTON_CFC_DONE = 7,
        CAS_BUTTON_CFC_TYPE_END = 8,
        NUM_CAS_GENDER_SCREEN_BUTTONS = 3,
        NUM_CAS_MAIN_SCREEN_BUTTONS = 5,
        NUM_CAS_BODY_SCREEN_BUTTONS = 6,
        NUM_CAS_BODY_MORPH_BODY_SCREEN_BUTTONS = 4,
        NUM_CAS_BODY_MORPH_HEAD_SCREEN_BUTTONS = 6,
        NUM_CAS_FASHION_SCREEN_BUTTONS = 5,
        NUM_CAS_FASHION_HEAD_SCREEN_BUTTONS = 6,
        NUM_CAS_FASHION_TOP_SCREEN_BUTTONS = 2,
        NUM_CAS_FASHION_BOTTOM_SCREEN_BUTTONS = 3,

        NUM_CAS_FASHION_ACCESSORIES_SCREEN_BUTTONS
    };
    enum eScreenName
    {
        CAS_GENDER_SCREEN = 0,
        CAS_MAIN_SCREEN = 1,
        CAS_BODY_SCREEN = 2,
        CAS_BODY_MORPH_BODY_SCREEN = 3,
        CAS_BODY_MORPH_HEAD_SCREEN = 4,
        CAS_BODY_FACIALFEATURE_SCREEN = 5,
        CAS_FASHION_SCREEN = 6,
        CAS_FASHION_HEAD_SCREEN = 7,
        CAS_FASHION_TOP_SCREEN = 8,
        CAS_FASHION_BOTTOM_SCREEN = 9,
        CAS_FASHION_ACCESSORIES_SCREEN = 10,
        CAS_FASHION_DESIGN_SCREEN = 11,
        CAS_ASPIRATION_SCREEN = 12,
        CAS_PERSONALITY_SCREEN = 13,
        CAS_NAME_SCREEN = 14,
        CAS_ARCHETYPE_SCREEN = 15
    };

    static const unsigned int kGRID_SHADERS_IDS[kNUM_GRID_SHADERS];
    static const size_t kCAS_UI_STRING_SIZE = 0x20;
    static const char CAS_PUSH_BUTTON = '0';
    static const char CAS_ARROW_BUTTON = '1';
    static const char CAS_TEXTWITHSHADER_BUTTON = '2';
    static const char CAS_MORPH_SLIDER = '3';
    static const char CAS_COLORSWATCH_BUTTON = '4';
    static const char CAS_TEXTURESWATCH_BUTTON = '5';
    static const char CAS_GENDERSELECT_BUTTON = '6';
    static const char CAS_RANDOMIZE_BUTTON = '7';
    static const char CAS_DYE_INVENTORY = '8';
    static const char CAS_END_BUTTON_ARRAY = 0;
    static const Character::eSpecies kCAS_DEFAULT_GENDER = Character::kSimFemale;

public:
    static int GetUIPlayerNumber();

    struct CASUIScreenState;
    struct CASUIScreenState
    {
        unsigned int numButtons;
        char buttonStr[9];
        unsigned int highlightedButton;
#if defined(EA_PLATFORM_REVOLUTION)
        unsigned int extraButtons;
#endif
        CASTargetTSC6::eCASMenuButtons fashionDesignButtons[9];
        CASTargetTSC6::eScreenName screenName;
    };

    virtual void SetVariable(const char* szVar, const char* szValue);
    virtual char* GetVariable(const char* szVar);
    virtual unsigned short* GetLocalizable(const char* szVar);
    virtual void Update();
    virtual void Draw(ERC* prc);
    virtual ~CASTargetTSC6();
    virtual void Init(bool bSkipUI);
    virtual bool IsShutdown();
    virtual CASTargetTSC6* GetCASTarget() { return this; }
    virtual void GotoInitialScreen();
    virtual int GetCurrentUIFocus() const { return GetCurrentUIFocus(m_currentScreenState); }
    virtual bool IsViewingMirror() const;
    virtual void HideFlashUIScreen();
    virtual void RefreshCurrentScreen();
    virtual void AddBonusClothingItem(int nCheatID);
    virtual void StartupMediator(bool bSkipUI);
    virtual void ShutdownMediator();
    virtual void ChangeMediator(int nSimNum, CasSimState* pCharState);
    virtual void BroadcastNewFocus();
    void SetHandleInput(bool b)
    {
        m_nFlags.setFlag(kFlagHandleInput, b);
#if defined(EA_PLATFORM_REVOLUTION)
        m_WiiMoteToGridInteractor.ResetSelectedRowCol();
#endif
    }
    bool IsShuttingdown() const { return m_nFlags[kFlagShuttingDown]; }
    void SetShuttingdown(bool b) { m_nFlags.setFlag(kFlagShuttingDown, b); }
    bool HasCharacterInSlot(int nSlot) const { return m_nFlags[nSlot % kMaxSimsPerFamily]; }
    void SetHasCharacterInSlot(int n, bool b) { m_nFlags.setFlag(n % kMaxSimsPerFamily, b); }
    CasSimState* GetCharacterSlot(int n) { return m_pCharState[n]; }
    CasSimRenderer* GetSimRenderer(int n) { return m_pCharRenderer[n]; }
    bool isTargetDone() const { return m_nFlags[kFlagTargetDone]; }
    bool ShouldSaveCharacter() const { return m_nFlags[kFlagSaveCharacter]; }
    void SetSaveCharacter(bool b) { m_nFlags.setFlag(kFlagSaveCharacter, b); }
    bool isTargetReady() const { return m_nFlags[kFlagTargetReady]; }
    virtual int ConvertUIFocusToEventFocus(int) const { return 0; }
    CASTargetTSC6(bool skipUI);
    static void PreloadGridIconShaders();
    static void UnloadGridIconShaders();
    static void PreloadIdleAnimations();
    static void UnloadIdleAnimations();
    void SetVariable_CGR_Hit(const char* szValue);
    void SetVariable_CGR_Delete(const char* szValue);
    void SetVariable_CMU_morphVal(const char* szVar, const char* szValue);
    void SetVariable_CMU_sexSet(const char* szValue);
    void SetVariable_CMU_Randomize(const char*);
    void SetVariable_CHT_Accept(const char*);
    void SetVariable_CAS_nav(const char* szValue);
    void OnButtonSelect(const char* szParams);
    void OnButtonSelect_GenderScreen(CASTargetTSC6::eCASMenuButtons button_selected);
    void OnButtonSelect_MainScreen(CASTargetTSC6::eCASMenuButtons button_selected);
    void OnButtonSelect_BodyScreen(CASTargetTSC6::eCASMenuButtons button_selected);
    void OnButtonSelect_BodyMorphBodyScreen(CASTargetTSC6::eCASMenuButtons button_selected);
    void OnButtonSelect_BodyMorphHeadScreen(CASTargetTSC6::eCASMenuButtons button_selected);
    void OnButtonSelect_FashionScreen(CASTargetTSC6::eCASMenuButtons button_selected);
    void OnButtonSelect_FashionHeadScreen(CASTargetTSC6::eCASMenuButtons button_selected);
    void OnButtonSelect_FashionTopScreen(CASTargetTSC6::eCASMenuButtons button_selected);
    void OnButtonSelect_FashionBottomScreen(CASTargetTSC6::eCASMenuButtons button_selected);
    void OnButtonSelect_FashionAccessoriesScreen(CASTargetTSC6::eCASMenuButtons button_selected);
    void OnButtonSelect_FashionDesignScreen(CASTargetTSC6::eCASMenuButtons button_selected);
    void OnButtonChange(const char* szParams);
    void HandleArrowButton(const char* szValue);
    float GetVariable_CMU_iniMorph(const char* szVar);
    void GetLocalizable_GenderScreen(const char* szVar, unsigned short* wideStr);
    void GetLocalizable_MainScreen(const char* szVar, unsigned short* wideStr);
    void GetLocalizable_BodyScreen(const char* szVar, unsigned short* wideStr);
    void GetLocalizable_BodyMorphBodyScreen(const char* szVar, unsigned short* wideStr);
    void GetLocalizable_BodyMorphHeadScreen(const char* szVar, unsigned short* wideStr);
    void GetLocalizable_FashionScreen(const char* szVar, unsigned short* wideStr);
    void GetLocalizable_FashionHeadScreen(const char* szVar, unsigned short* wideStr);
    void GetLocalizable_FashionTopScreen(const char* szVar, unsigned short* wideStr);
    void GetLocalizable_FashionBottomScreen(const char* szVar, unsigned short* wideStr);
    void GetLocalizable_FashionAccessoriesScreen(const char* szVar, unsigned short* wideStr);
    void GetLocalizable_FashionDesignScreen(const char* szVar, unsigned short* wideStr);
    void InstallCMUFlashCommands();
    void RefreshFlashUIScreen(CASTargetTSC6::CASUIScreenState newScreen);
    void RestorePreviousFlashScreen(bool bRefresh);
    void InitializeToScreen(CASTargetTSC6::CASUIScreenState& currScreen, CASTargetTSC6::eScreenName screenId);
    void OverlayNewFlashScreen(CASTargetTSC6::eScreenName screenId, unsigned int highlighted);
    void OverlayNewFlashScreenHidePrevious(CASTargetTSC6::eScreenName screenId, unsigned int highlighted);
    void OverlayGridScreenHideCurrentScreen();
    void OverlayPersonalScreen(bool mode);
    void OverlayArchetypeScreen();
    int BuildButtonString(CASTargetTSC6::eScreenName screenId,
                          char* buttonStr,
                          CASTargetTSC6::eCASMenuButtons* fashionDesignButtons);
#if defined(EA_PLATFORM_REVOLUTION)
    int GetExtraButtons(CASTargetTSC6::eScreenName screenId);
#endif
    int FashionDesignBuildButtonStr(char* buttonStr, CASTargetTSC6::eCASMenuButtons* fashionDesignButtons);
    CasEventMorphCharacter::eMorphRegion ConvertIndexToMorphRegion(CASTargetTSC6::eScreenName screenId, int index);
    bool ConvertPartUIFocusOptionToChangeEvent(int focus, int option, int& changeEvent);
    Character::eBodyPart ConvertPartUIFocusToBodyPart(int focus);
    void PrintCurrentAndMaxOptionString(char* outputStr, int curPartUIFocus, int suboptionNum);
    void LaunchKeyboard();
    void RemoveKeyboard();
    void SaveName();
    int GetCurrentUIFocus(CASTargetTSC6::CASUIScreenState screen) const;
    void EnterCASEditMode(CasSimState* pCharState);
    CasScene* CreateScene(int nCASMode) const;
    void GobackAndRestore();
    void BackoutAndShutdown(bool saveBeforeQuit);
    bool UnloadLastScreen();
    bool LoadNewScreen(UIScreenID screenId);
    bool LoadPreviousScreen(UIScreenID screenId);
    void GotoGame();
    void Shutdown();
    void SpawnYesNoDialog(CASTargetTSC6::eCASDialogNavOptions navOption,
                          const unsigned short* msg,
                          const unsigned short* title,
                          int preselected,
                          CBFunctor1<int>* pCallback);
    void DialogYesNoSelectionCallback(int selection);
    void DeleteSelectedClothingItem();
    void ChangeToSelectedArchetype();
    void DialogNoSelectionCallback();
    void SpawnOKDialog(const unsigned short* msg, const unsigned short* title);
    void DialogOKSelectionCallback(int);
    bool SaveCASDataToNeighborhood();
    void SaveSimToFamilySlot(int nSimNum);

    static ERShader* s_pGridIconShaders[kNUM_GRID_SHADERS];
    static ERAnim** s_pIdleAnimations;
    static ERCharacter* s_pIdleAnimCharacters;

private:
    UIScreenID m_currentScreen;
    UIScreenID m_lastUnloadedScreen;
    UIScreenID m_baseScreen;
    int m_currentScreenOption;
    int m_prevUIFocus;
    int m_curPartUIFocus;
    eastl::stack<int, eastl::vector<int, eastl::allocator> > m_optionsStack;
    CasMediator* m_pMediator;
    CasSimState** m_pCharState;
    CasSimRenderer** m_pCharRenderer;
    BitFlags<unsigned int> m_nFlags;
    int m_nCurrentChar;
    CasScene* m_pScene;
    unsigned int m_filterId;
    UIDialog m_UIDialog;
    unsigned int m_retConditional;
    StackString2<256> m_strFamilyName;
    int m_shutdownStage;
    CasNpcEditor* m_pNPCEditor;
    eastl::stack<CASTargetTSC6::CASUIScreenState, eastl::vector<CASTargetTSC6::CASUIScreenState, eastl::allocator> >
        m_UIScreenStack;
    K2YTarget* m_pK2YTarget;
    CASPersonalTarget* m_pCASPersonalTarget;
    CASArchetypeTarget* m_pCASArchetypeTarget;
    CASGridTarget* m_pCASGridTarget;
    float m_prevMorphValuef;
    int m_nArrowDirection;
    int m_CurrentFashionChoice[kCAS_MAX_NUM_FASHION_FIELDS];
    signed short m_nStoredDyesInInventory[Sim::kDYE_COLOR_COUNT];
    signed short m_nLastClothingItemInstanceID;
    CASTargetTSC6::CASUIScreenState m_currentScreenState;
    CASTargetTSC6::eCASDialogNavOptions m_DialogNavOption;
    CasEventMorphCharacter::eMorphRegion m_prevMorphRegion;
#if defined(EA_PLATFORM_REVOLUTION)
    bool m_bPreviousCpuSmoothSkinsSetting;
    InteractorModule::WiiMoteToGridInteractor m_WiiMoteToGridInteractor;
    InteractorModule::CursorMovementTracker m_CursorTracker;
    EVec2 m_CursorPoint;
#endif
};

#endif
