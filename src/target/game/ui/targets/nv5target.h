#ifndef TARGET_GAME_UI_TARGETS_NV5TARGET_H
#define TARGET_GAME_UI_TARGETS_NV5TARGET_H

#include "target/game/ui/core/helpdialog.h"
#include "target/game/ui/targets/g2dtarget.h"
#include "common/base/core/e_vec2.h"
#include "target/game/interactor/interactor.h"
#include "target/game/ui/core/uibase.h"
#include "target/game/ui/targets/uisimulatorsupport.h"
#include "target/game/ui/targets/tsupport.h"

struct BBHPriceInfo;
class BBHTarget;
class InventoryItem;
class InventoryItems;
class NV5Target;
class UIInventoryItem;
namespace UISimulatorSupport
{
    class UICatalogItemBase;
}
class cXObject;

enum NV5ToolMode
{
    NV5Tool_Place = 0,
    NV5Tool_Grab = 1
};

enum NV5_InventoryMode
{
    NV5_Mode_Pause_Menu = 0,
    NV5_Mode_Give_Social = 1,
    NV5_Mode_Cultivatable = 2,
    NV5_Mode_FastTools_Menu = 3,

    NV5_Mode_Cardinal
};

enum NV5_InventoryTabEnum
{
    NV5_Other_Objects_Tab = 0,
    NV5_Tool_Tab = 1,
    NV5_Resource_Tab = 2,
    NV5_Clothing_Tab = 3,
    NV5_Food_Tab = 4,
    NV5_Fruit_Tab = 5,
    NV5_VeggieNutsGrains_Tab = 6,
    NV5_SmallFish_Tab = 7,
    NV5_MediumFish_Tab = 8,
    NV5_LargeFish_Tab = 9,
    NV5_Meat_Tab = 10,
    NV5_Spice_Tab = 11,

    NV5_Num_Tabs
};

class NV5InteractorManager
{
public:
    NV5InteractorManager();
    ~NV5InteractorManager();
    void Initialize();
    void EnterToolMode(NV5Target* target, NV5ToolMode mode, UIInventoryItem* item);
    void ExitInteractionMode();
    void Update();
    void EnterPlaceMode();
    static void static_PlaceManipulatorCallback(const InteractorModule::Interactor::CallbackData* pData);
    bool PlaceModeCallback(const InteractorModule::Interactor::CallbackData* pData);
    void EnterGrabMode();
    void UpdateBBHState(BBHPriceInfo* info, unsigned int shaderId, int mode, bool sellingPig);
    static void static_GrabManipulatorCallback(const InteractorModule::Interactor::CallbackData* pData);
    bool GrabModeCallback(const InteractorModule::Interactor::CallbackData* pData);
    void CreateSellDialog(cXObject* pObj);
    void CreateInvErrorDialog();
    void Sell_DialogSelectionCallback(int selection);

private:
    UIDialog m_UIDialog;
    HelpDialog m_HelpDialog;
    bool m_bUIDialogExecuting;
    UIInventoryItem* m_Item;
    NV5Target* m_pNV5Target;
    BBHTarget* m_pBBHTarget;
};

class UIInventoryTab
{
public:
    UIInventoryTab();
    ~UIInventoryTab();
    void Initialize(InventoryItems* pFamilyInventory, bool (*filterFcn)(InventoryItem*));
    int GetCount();
    UIInventoryItem* GetItem(unsigned int index);
    void Rebuild();
    void ClearArray();

private:
    InventoryItems* m_pTabFamilyInventory;
    UIInventoryItem* m_pItems;
    unsigned int m_itemCount;
    bool (*m_filterFunction)(InventoryItem*);
};

class UIInventoryManager
{
public:
    UIInventoryManager(int mode);
    int GetCount(NV5_InventoryTabEnum tabNum);
    UIInventoryItem* GetItem(NV5_InventoryTabEnum tabNum, int index);
    void RemoveItem(NV5_InventoryTabEnum tabNum, int index);
    void RemoveItems(NV5_InventoryTabEnum tabNum, int index, int count);
    bool AddObject(cXObject* obj);
    void RebuildAll();

private:
    InventoryItems* m_pFamilyInventory;
    UIInventoryTab m_inventoryTabs[NV5_Num_Tabs];
};

class NV5Target : public UIObjectBase, public HelpDialogCallback
{
public:
    static const int kMotiveBoxCount = 3;
    static const int kNumTabIcons = 11;
    static const size_t kReturnStringSize = 128;

public:
    virtual ~NV5Target();
    virtual void SetVariable(const char* zVarName, const char* zValue);
    virtual char* GetVariable(const char* zVarName);
    virtual unsigned short* GetLocalizable(const char* zVarName);
    virtual void Update();
    static int GetChosenItem() { return m_ReturnGUID; }
    static signed short GetItemInventoryIndex() { return m_ReturnInventoryIndex; }
    static signed short GetInventoryTokenId() { return m_ReturnInventoryTokenId; }
    NV5Target(NV5_InventoryMode mode);
    void EnterToolMode();
    void ExitToolMode();
    bool InToolMode();
    bool end_dialog(bool bAccepted, bool skipBackToGame);
    void UpdatedSelectedItemInfo();
    void NV5VisibilityCallFunction(bool bShow, bool bFlowForward);
    void ExitBBHMode();
    char* GetUnavailableList();
    char* GetCountList();
    void RemoveItem(UIInventoryItem* item);
    UIInventoryItem* GetCurrentItem();
    void SetCurrentTab(int tab);
    bool IsItemChoosable(UIInventoryItem* item);
    int GetNumTabs();
    void InstallCurrentTabShaders();
    void HighlightTab(NV5_InventoryTabEnum pHighlightedTab);
    bool AddObject(cXObject* obj);
    static bool FlashScreenReady();
    void DoEatFromInventory(UIInventoryItem* pUIInventoryItem);
    void DoPutInHand(UIInventoryItem* pUIInventoryItem);
    bool DoWearFromInventory(UIInventoryItem* pUIInventoryItem);
    static NV5_InventoryMode GetMode() { return m_Mode; }
    static void SetMode(int mode) { m_Mode = (NV5_InventoryMode)mode; }

    static NV5_InventoryMode m_Mode;
    static int m_ReturnGUID;
    static short m_ReturnInventoryIndex;
    static short m_ReturnInventoryTokenId;
    static int m_restoreVisualTab[NV5_Mode_Cardinal];

protected:
    UIStringGenerator m_GridShaderTable;
    UIStringGenerator m_MotiveShaderTable;
    UIStringGenerator m_TabShaderTable;
    bool m_bInitialized;
    unsigned int m_ControllerFilterID0;
    HelpDialog m_HelpDialog;
    size_t m_HelpIndex;
    size_t m_CurrentCellIndex;
    NV5_InventoryTabEnum m_CurrentTab;
    NV5ToolMode m_ToolMode;
    bool m_Use3DShader;
    bool m_bFlashFlowForward;
    UIInventoryManager m_InventoryManager;
    NV5InteractorManager m_InteractorManager;
    UISimulatorSupport::FireMarshall m_FireMarshall;
    int m_MotiveIDs[kMotiveBoxCount];
    int m_MotiveValues[kMotiveBoxCount];

private:
#if defined(EA_PLATFORM_REVOLUTION)
    InteractorModule::WiiMoteToGridInteractor m_WiiMoteToGridInteractor;
    InteractorModule::CursorMovementTracker m_CursorTracker;
    EVec2 m_CursorPoint;
#endif
    bool m_simMale;
    bool m_simOnWater;
    bool m_bInToolMode;
};

class UIInventoryItem
{
public:
    UIInventoryItem();
    ~UIInventoryItem();
    void Initialize(InventoryItem* pItem, int index);
    int GetSimulatorIndex();
    UISimulatorSupport::UICatalogItemBase* GetItem();
    int GetCount();
    int GetNumInfoLines();
    void GetInfoLine(unsigned short* output, int line);
    bool GetOwnerInfo(unsigned short* output);
    bool GetStatusInfo(unsigned short* output);
    static bool IsItemFoodIngredient(InventoryItem* pItem);
    static bool IsItemFastFood(InventoryItem* pItem);
    static bool IsItemAnyFood(InventoryItem* pItem);
    static bool IsItemTool(InventoryItem* pItem);
    static bool IsItemFastTool(InventoryItem* pItem);
    static bool IsItemAnyTool(InventoryItem* pItem);
    static bool IsItemResource(InventoryItem* pItem);
    static bool IsItemObject(InventoryItem* pItem);
    static bool IsItemClothing(InventoryItem* pItem);
    static bool IsItemFruit(InventoryItem* pItem);
    static bool IsItemVeggieNutsGrains(InventoryItem* pItem);
    static bool IsItemSmallFish(InventoryItem* pItem);
    static bool IsItemMediumFish(InventoryItem* pItem);
    static bool IsItemLargeFish(InventoryItem* pItem);
    static bool IsItemMeat(InventoryItem* pItem);
    static bool IsItemSpice(InventoryItem* pItem);
    InventoryItem* GetInventoryItem() { return m_pItem; }

    int GetPrice() { return 0; }

private:
    int m_index;
    InventoryItem* m_pItem;
    UISimulatorSupport::UICatalogItemBase* m_pCatalogItem;
};

#endif
