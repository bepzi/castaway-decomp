
#ifndef TARGET_GAME_UI_TARGETS_MSOTARGET_H
#define TARGET_GAME_UI_TARGETS_MSOTARGET_H

#include "target/game/ui/targets/uisimulatorsupport.h"
#include "target/game/simulator/core/ingredientmanager.h"
#include "target/game/ui/targets/tsupport.h"
#include "common/base/core/e_locstring.h"
#include "target/game/ui/core/helpdialog.h"
#include "target/game/ui/core/uibase.h"
#include "target/game/simulator/core/objselector.h"
#include "target/game/simulator/core/inventory.h"
#include "target/game/simulator/core/object.h"
#include "target/game/statemachine/statemachineflow.h"
#include "target/game/ui/core/uiaudio.h"
#include "target/game/global.h"
#include "target/game/ui/core/uiscreenmanager.h"
#include "target/game/simulator/core/objectmodule.h"
#include "target/game/simulator/core/globs.h"
#include "target/game/aptauxpceorgl.h"
#include "common/base/core/wcharutil.h"
#include "target/game/ui/core/uiqd.h"
#include "target/game/ui/core/uisupport.h"
#include "target/game/objectdefinition.h"
#include <string.h>
#include <stdlib.h>

struct IngredientToken;
class ShopItem;

class MSOItemManager
{
public:
    MSOItemManager();
    void Initialize(UISimulatorSupport::SelectorFilterFunctor* filter);
    bool TokenItemAllowable(UISimulatorSupport::SelectorFilterFunctor* filter, const IngredientToken* token);
    ~MSOItemManager();
    UISimulatorSupport::UICatalogItemBase* GetStoreItem(unsigned int index);
    int GetNumItems();

private:
    ShopItem* m_StoreItems;
    unsigned int m_ShopItemCount;
};

class MSOTarget : public UIObjectBase, public HelpDialogCallback
{
public:
    static const int kMotiveBoxCount = 4;
    static const size_t kReturnStringSize = 128;

public:
    virtual ~MSOTarget();
    virtual void SetVariable(const char* zVarName, const char* zValue);
    virtual char* GetVariable(const char* zVarName);
    virtual unsigned short* GetLocalizable(const char* zVarName);
    virtual void Update();
    virtual void onHelpDialogSelection(int);
    virtual ELocString GetShopName();
    virtual void InitializeItemManager();
    static int GetShopLevel() { return m_ShopLevel; }
    static int GetReturnGUID() { return m_ReturnGUID; }
    static signed short GetReturnTokenID() { return m_ReturnTokenID; }
    static int GetReturnPoints() { return m_ReturnPoints; }
    static void SetShopLevel(int shopLevel);
    MSOTarget();
    bool PurchaseSelectedItem();
    bool end_dialog(bool bAccepted);
    void UpdateSelectedItemInfo();
    UISimulatorSupport::UICatalogItemBase* get_current_item();
    char* GetUnavailableList();
    char* GetNewlyAvailableList();

protected:
    UIStringGenerator m_GridShaderTable;
    UIStringGenerator m_MotiveShaderTable;
    unsigned int m_ControllerFilterID0;
    HelpDialog m_HelpDialog;
    size_t m_HelpIndex;
    size_t m_CurrentCellIndex;
    bool m_bInitialized;
    bool m_BoughtItem;
    bool m_Use3DShader;
    bool m_ClosedDialog;
    bool m_AllowMultiplePurchases;
    bool m_ReturnTokensToSimulator;
    int m_TokenPurchaseFactor;
    MSOItemManager m_ItemManager;
    int m_MotiveIDs[kMotiveBoxCount];
    int m_MotiveValues[kMotiveBoxCount];
    UISimulatorSupport::UICatalogItemBase* m_LastBoughtItem;
    int m_PreviousMusicMode;

    static int m_ShopLevel;
    static int m_ReturnGUID;
    static signed short m_ReturnTokenID;
    static int m_ReturnPoints;
};

class PlazaStoreBakery : public MSOTarget
{
public:
    virtual ~PlazaStoreBakery();
    virtual ELocString GetShopName();
    virtual void InitializeItemManager();
    PlazaStoreBakery();
};

class PlazaStoreToystore : public MSOTarget
{
public:
    virtual ~PlazaStoreToystore();
    virtual ELocString GetShopName();
    virtual void InitializeItemManager();
    PlazaStoreToystore();
};

class PlazaStoreEmporium : public MSOTarget
{
public:
    virtual ~PlazaStoreEmporium();
    virtual ELocString GetShopName();
    virtual void InitializeItemManager();
    PlazaStoreEmporium();
};

class PlazaStoreSmoothie : public MSOTarget
{
public:
    virtual ~PlazaStoreSmoothie();
    virtual ELocString GetShopName();
    virtual void InitializeItemManager();
    PlazaStoreSmoothie();
};

class PlazaStoreIceCream : public MSOTarget
{
public:
    virtual ~PlazaStoreIceCream();
    virtual ELocString GetShopName();
    virtual void InitializeItemManager();
    PlazaStoreIceCream();
};

class PlazaStoreCoffee : public MSOTarget
{
public:
    virtual ~PlazaStoreCoffee();
    virtual ELocString GetShopName();
    virtual void InitializeItemManager();
    PlazaStoreCoffee();
};

#endif
