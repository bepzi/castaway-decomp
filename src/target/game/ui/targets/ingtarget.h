#ifndef TARGET_GAME_UI_TARGETS_INGTARGET_H
#define TARGET_GAME_UI_TARGETS_INGTARGET_H

#include "common/base/core/e_vec2.h"
#include "target/game/ui/core/helpdialog.h"
#include "target/game/ui/core/uibase.h"
#include "target/game/ui/targets/tsupport.h"
#if defined(EA_PLATFORM_REVOLUTION)
#include "target/game/interactor/interactor.h"
#endif

struct IngredientToken;
struct IngredientType;
class RefrigeratorIngredient;
class RefrigeratorTab;
class UIObjectBase;
class cXObject;

enum ING_FoodCreationMode
{
    kModeViewIngredients = 0,
    kModeMixIngredients = 1,
    kModeMixIngredientsGroup = 2
};

class RefrigeratorIngredient
{
public:
    enum Motive
    {
        kMotiveUnknown0 = 0,
        kMotiveEnergy = 1,
        kMotiveHunger = 2,
        kMotiveBladder = 3
    };

public:
    RefrigeratorIngredient();
    void GetName(unsigned short* output);
    void GetDescription(unsigned short* output);
    void GetCostString(unsigned short* output, int a, bool b);
    const unsigned short* GetPriceLabel();
    void GetMotLabel(unsigned short* output, int which);
    void GetMotValue(unsigned short* output, int which);
    int GetMotValueInt(int which);
    CatalogRating GetMotCatalogRating(int which);
    unsigned int GetShader();
    unsigned int GetLargeShader();
    int GetCount();
    void ConsumeForMeal(int& plateCost);
    bool MoveToPlate(int& plateCost);
    bool MoveToFridge(int& plateCost);
    bool AvailableForMeal(int a, bool b);
    bool AvailableOnPlate();
    IngredientToken* GetIngredient();
    void Initialize(const IngredientToken* pIngredient);

private:
    const IngredientToken* m_pIngredient;
    bool m_FromInventory;
    int m_CountInFridge;
    int m_CountOnPlate;
};

class RefrigeratorTab
{
public:
    static const int kMaxCells = 48;

public:
    RefrigeratorTab() : m_UsedCellCount(0), m_pIngredientType(NULL) {}
    int GetCount();
    RefrigeratorIngredient* GetItem(int i);
    void Initialize(const IngredientType* ingredientType);
    void AddIngredient(const IngredientToken* pIngredient);
    unsigned int GetShader(bool selected);
    void GetName(unsigned short* output);

private:
    RefrigeratorIngredient m_Ingredients[kMaxCells];
    int m_UsedCellCount;
    const IngredientType* m_pIngredientType;
};

class RefrigeratorManager
{
public:
    static const int kNumTabs = 9;

public:
    RefrigeratorIngredient* GetItem(int tab, int item);
    void Initialize(int);
    RefrigeratorTab* GetTab(int i);
    int GetTabFromIng(const IngredientToken* pIng);
    int GetTabIndexFromIngID(int id);

private:
    RefrigeratorTab m_IngredientTabs[kNumTabs];
};

class AutoFood
{
public:
    virtual ~AutoFood() {}
    AutoFood() {}
    bool AutonomousFoodSelection(int mode, int foodObjectId, int level);

private:
    RefrigeratorManager m_fridgeManager;
};

class PlateManager
{
public:
    enum FoodObjectAttribute
    {
        kFoodAttrHungerValue = 0,
        kFoodAttrEnergyValue = 1,
        kFoodAttrFunValue = 2,
        kFoodAttrBladderValue = 3,
        kFoodAttrGroupMeal = 4,
        kFoodAttrCurrentState = 5,
        kFoodAttrServingsInGroupMeal = 6,
        kFoodAttrNauseaValue = 7,
        kFoodAttrAttractEffectValue = 8,
        kFoodAttrRepulseEffectValue = 9,
        kFoodAttrDiureticValue = 10,
        kFoodAttrEnergyBoostValue = 11,
        kFoodAttrSkillBoostValue = 12,
        kFoodAttrInedibleInCurrentState = 13,
        kFoodAttrUnpreppedName = 14,
        kFoodAttrUnpreppedGraphicState = 15,
        kFoodAttrDoNotTakeFood = 16,
        kFoodAttrCounterPrepGraphicState = 17,
        kFoodAttrIngredient1 = 18,
        kFoodAttrOvenPrepGraphicState = 19,
        kFoodAttrIngredient2 = 20,
        kFoodAttrUnpreppedCookedGraphicState = 21,
        kFoodAttrIngredient3 = 22,
        kFoodAttrCounterCookedGraphicState = 23,
        kFoodAttrIngredient4 = 24,
        kFoodAttrOvenCookedGraphicState = 25,
        kFoodAttrPrepType = 26,
        kFoodAttrPrepLoops = 27
    };
    static const int kMaxIngredients = 4;

public:
    PlateManager();
    bool AddIngredient(RefrigeratorIngredient* pIng, int index);
    bool RemoveIngredient(RefrigeratorIngredient* pIng, int index);
    void ReturnIngredients();
    void ConsumeIngredients();
    int GetMealCost();
    bool ReadyForMeal();
    RefrigeratorIngredient* GetItem(int index);
    IngredientToken* GetIngredient(int index);
    static bool configure_object(short foodObjectID,
                                 const IngredientToken* ing1,
                                 const IngredientToken* ing2,
                                 const IngredientToken* ing3,
                                 const IngredientToken* ing4);

private:
    int m_PlateCost;
    RefrigeratorIngredient* m_Ingredients[kMaxIngredients];
};

class INGTarget : public UIObjectBase, public HelpDialogCallback
{
public:
    static int m_sRefrigeratorLevel;
    static const int kGroupMealMultiplier = 3;
    static const int kNumMotiveIcons = 4;
    static const size_t kReturnStringSize = 128;
    static const int kMaxListEntryLength = 5;

public:
    virtual ~INGTarget();
    virtual void SetVariable(const char* szCommand, const char* szParams);
    virtual char* GetVariable(const char* szVar);
    virtual unsigned short* GetLocalizable(const char* szVar);
    virtual void Update();
    virtual void onHelpDialogSelection(int);
    static int SetRefrigeratorLevel(int level);
    static int GetMealMultiplier();
    INGTarget();
    char* GetCountList();
    char* GetUnavailableList();
    void UpdateCurrentItemInfo();
    void InstallTabShaders(size_t tabIndex, bool bUpdate);
    void InstallCurrentTabShaders();
    void UpdatePlateShaders();
    bool EndDialog(bool bAccepted);
    RefrigeratorIngredient* GetCurrentIngredient();
    RefrigeratorIngredient* GetCurrentMixIngredient();
    void SetRecipeState(int state);
    void exit_ingredients_dialog_selection_callback(int selection);
    void ShowExitDialog();
    void ShowHelpDialog();
    void SetFlashVisibilityState(bool bVisible);

    static int m_sNumberOfItemsToTransfer;
    static char* const ING_HelpBodyIDs[];
    static const size_t ING_helpcount;

protected:
    UIStringGenerator m_GridShaderTable;
    UIStringGenerator m_MixShaderTable;
    UIStringGenerator m_TabShaderTable;
    UIStringGenerator m_MotiveShaderTable;
    ING_FoodCreationMode m_DialogMode;
    int m_FoodObjectID;
    unsigned int m_filterId;
    HelpDialog m_HelpDialog;
    size_t m_HelpIndex;
    RefrigeratorManager m_FridgeManager;
    PlateManager m_PlateManager;
    size_t m_CurrentTabIndex;
    size_t m_CurrentCellIndex;
    size_t m_CurrentMixCellIndex;
    int m_RecipeState;
    UIObjectBase* m_pRCPTarget;
    float m_nDialogTimer;
    bool m_timeoutOccured;
    int m_CURSecondaryRefId;
    bool m_loadPending;
#if defined(EA_PLATFORM_REVOLUTION)
    InteractorModule::WiiMoteToGridInteractor m_WiiMoteToGridInteractor;
    InteractorModule::CursorMovementTracker m_CursorTracker;
    EVec2 m_CursorPoint;
    int m_FCIRowIndex;
#endif
};

extern const char* const ING_SndCancel;

#endif
