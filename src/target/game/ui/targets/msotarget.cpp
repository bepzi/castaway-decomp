#include "target/game/ui/targets/msotarget.h"
#include "target/game/ui/targets/uisimulatorsupport.h"
#include "target/game/simulator/core/ingredientmanager.h"
#include "target/game/ui/targets/tsupport.h"

#include "common/base/core/e_locstring.h"
#include "target/game/ui/core/helpdialog.h"
#include "target/game/ui/core/uibase.h"
#include "target/game/ui/targets/tsupport.h"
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
#include "common/base/stdio/ea_printf.h"
#include <string.h>
#include <stdlib.h>
#include "target/game/assets/samples.h"
#include "target/game/assets/shaders.h"

class ShopItem
{
public:
    ShopItem();
    ~ShopItem();
    void Initialize(UISimulatorSupport::UICatalogItemBase* item);
    UISimulatorSupport::UICatalogItemBase* GetItem() const;

private:
    UISimulatorSupport::UICatalogItemBase* m_pItem;
};

int MSOTarget::m_ReturnGUID;
int MSOTarget::m_ReturnPoints;
short MSOTarget::m_ReturnTokenID;
int MSOTarget::m_ShopLevel;
static const char* const MSOTargetName = "MSOTarget";

ShopItem::ShopItem() { m_pItem = NULL; }

ShopItem::~ShopItem()
{
    if (m_pItem)
    {
        delete m_pItem;
    }
}

void ShopItem::Initialize(UISimulatorSupport::UICatalogItemBase* item) { m_pItem = item; }

UISimulatorSupport::UICatalogItemBase* ShopItem::GetItem() const { return m_pItem; }

static int sort_shopitem_by_cost(const void* pShopItemAsVoid1, const void* pShopItemAsVoid2)
{
    if (pShopItemAsVoid1 == pShopItemAsVoid2)
    {
        return 0;
    }

    int value1 = ((const ShopItem*)pShopItemAsVoid1)->GetItem()->GetPrice();
    int value2 = ((const ShopItem*)pShopItemAsVoid2)->GetItem()->GetPrice();
    if (value1 == value2)
    {
        return 0;
    }
    if (value1 < value2)
    {
        return -1;
    }
    return 1;
}

MSOItemManager::MSOItemManager()
{
    m_StoreItems = NULL;
    m_ShopItemCount = 0;
}

void MSOItemManager::Initialize(UISimulatorSupport::SelectorFilterFunctor* filter)
{
    ObjSelector** pSelectorArray = NULL;
    unsigned int selectorCount = 0;
    ObjSelector** filteredArray;
    unsigned int filteredCount;
    const IngredientToken* allings[375];

    UISimulatorSupport::CreateObjectFolderSelectorArray(&pSelectorArray, &selectorCount);
    UISimulatorSupport::CreateFilteredObjectFolderSelectorArray(&filteredArray, &filteredCount, pSelectorArray,
                                                                selectorCount, filter);

    IngredientManager* pIngredientManager = GetIngredientManager();
    int ingredientCount = pIngredientManager->GetIngredientCount();
    pIngredientManager->GetIngredientTokens(allings, ingredientCount);
    int usedTokenCount = 0;
    for (int i = 0; i < ingredientCount; i++)
    {
        if (allings[i] && TokenItemAllowable(filter, allings[i]))
        {
            usedTokenCount++;
        }
    }

    delete[] m_StoreItems;
    m_ShopItemCount = filteredCount + usedTokenCount;
    if (m_ShopItemCount == 0)
    {
        delete[] filteredArray;
        delete[] pSelectorArray;
        m_StoreItems = NULL;
        return;
    }

    m_StoreItems = new ShopItem[m_ShopItemCount];
    if (filteredArray)
    {
        for (unsigned int index = 0; index < filteredCount; index++)
        {
            UISimulatorSupport::UICatalogItemObject* pObj = new UISimulatorSupport::UICatalogItemObject();
            pObj->Initialize(filteredArray[index]->GetGUID());
            m_StoreItems[index].Initialize(pObj);
        }
    }

    unsigned int tokenIndex = 0;
    for (int i = 0; i < ingredientCount; i++)
    {
        if (!allings[i])
        {
            break;
        }

        if (TokenItemAllowable(filter, allings[i]))
        {
            UISimulatorSupport::UICatalogItemIngredient* pIng = new UISimulatorSupport::UICatalogItemIngredient();
            pIng->Initialize(allings[i]);
            m_StoreItems[tokenIndex + filteredCount].Initialize(pIng);
            tokenIndex++;
        }
    }

    qsort(m_StoreItems, m_ShopItemCount, sizeof(*m_StoreItems), sort_shopitem_by_cost);
    delete[] filteredArray;
    delete[] pSelectorArray;
}

bool MSOItemManager::TokenItemAllowable(UISimulatorSupport::SelectorFilterFunctor* filter, const IngredientToken* token)
{ return token->m_StoreAvailability == filter->m_functionFlags && token->m_UnlockLevel <= filter->m_maximumAspiration; }

MSOItemManager::~MSOItemManager()
{
    if (m_StoreItems)
    {
        delete[] m_StoreItems;
    }
    m_StoreItems = NULL;
}

UISimulatorSupport::UICatalogItemBase* MSOItemManager::GetStoreItem(unsigned int index)
{
    if (!m_StoreItems)
    {
        return NULL;
    }
    if (index < m_ShopItemCount)
    {
        return m_StoreItems[index].GetItem();
    }
    return NULL;
}

int MSOItemManager::GetNumItems() { return m_ShopItemCount; }

MSOTarget::MSOTarget()
    : m_GridShaderTable("CAT_item%s", UISimulatorSupport::kNumCatalogGridCells, 2)
    , m_MotiveShaderTable("CAT_MotiveIcon%s", kMotiveBoxCount, 1)
    , m_ControllerFilterID0(0)
    , m_HelpIndex(0)
    , m_CurrentCellIndex(0)
    , m_bInitialized(false)
    , m_BoughtItem(false)
    , m_Use3DShader(false)
    , m_ClosedDialog(false)
    , m_AllowMultiplePurchases(true)
    , m_ReturnTokensToSimulator(false)
    , m_TokenPurchaseFactor(1)
    , m_LastBoughtItem(NULL)
    , m_PreviousMusicMode(0)
{
    m_ReturnGUID = 0;
    m_ReturnTokenID = 0;
    m_ReturnPoints = 0;

    m_getFtor = makeFunctor((CBFunctor1wRet<const char*, char*>*)NULL, *this, &MSOTarget::GetVariable);
    m_setFtor = makeFunctor((CBFunctor2<const char*, const char*>*)NULL, *this, &MSOTarget::SetVariable);
    m_getlocFtor = makeFunctor((CBFunctor1wRet<const char*, unsigned short*>*)NULL, *this, &MSOTarget::GetLocalizable);
    m_updateFtor = makeFunctor((CBFunctor0*)NULL, *this, &MSOTarget::Update);
    m_drawFtor = makeFunctor((CBFunctor1<ERC*>*)NULL, *this, &UIObjectBase::Draw);
    m_className = MSOTargetName;
    UIObjectBaseInit();

    InstallGetVariableCommand("CAT_exists");
    InstallGetVariableCommand("CAT_InitVisible");
    InstallGetVariableCommand("CAT_GetTabCount");
    InstallGetVariableCommand("CAT_ShowObjDisp2D");
    InstallGetVariableCommand("CAT_ShowObjDisp3D");
    InstallGetVariableCommand("CAT_SelectedTab");
    InstallGetVariableCommand("CAT_GetInitialTab");
    InstallGetVariableCommand("CAT_SelectedCell");
    InstallGetVariableCommand("CAT_MotiveBoxCount");
    InstallGetVariableCommand("CAT_UseFirstInfoLine");
    InstallGetVariableCommand("CAT_UseSecondInfoLine");
    InstallGetVariableCommand("CAT_HiliteMoney");
    InstallGetVariableCommand("CAT_HilitePoints");
    InstallGetVariableCommand("CAT_UseMotiveText0");
    InstallGetVariableCommand("CAT_UseMotiveText1");
    InstallGetVariableCommand("CAT_UseMotiveText2");
    InstallGetVariableCommand("CAT_UseMotiveText3");
    InstallGetVariableCommand("CAT_UseGridBuyAni");
    InstallGetVariableCommand("CAT_ItemCount");
    InstallGetVariableCommand("CAT_ShowGrab");
    InstallGetVariableCommand("CAT_TotInv");
    InstallGetVariableCommand("CAT_NewInv");
    InstallGetVariableCommand("CAT_UnavInv");

    InstallSetVariableCommand("CAT_TabsReady");
    InstallSetVariableCommand("CAT_CurrTab");
    InstallSetVariableCommand("CAT_Accept");
    InstallSetVariableCommand("CAT_Cancel");
    InstallSetVariableCommand("CAT_ShowCallback");
    InstallSetVariableCommand("CAT_HideCallback");
    InstallSetVariableCommand("CAT_ShowHelp");
    InstallSetVariableCommand("CAT_Pause");
    InstallSetVariableCommand("CAT_Hi");
    InstallSetVariableCommand("CAT_ScrollCB");
    InstallSetVariableCommand("CAT_ShadMax");
    InstallSetVariableCommand("CAT_ShadToItem");

    InstallGetLocalizableCommand("CAT_TabName");
    InstallGetLocalizableCommand("CAT_ScreenTitle");
    InstallGetLocalizableCommand("CAT_ObjName");
    InstallGetLocalizableCommand("CAT_ObjPrice");
    InstallGetLocalizableCommand("CAT_ObjDescription");
    InstallGetLocalizableCommand("CAT_ObjInfo1");
    InstallGetLocalizableCommand("CAT_ObjInfo2");
    InstallGetLocalizableCommand("CAT_MotiveValue0");
    InstallGetLocalizableCommand("CAT_MotiveValue1");
    InstallGetLocalizableCommand("CAT_MotiveValue2");
    InstallGetLocalizableCommand("CAT_MotiveValue3");
    InstallGetLocalizableCommand("CAT_Money");
    InstallGetLocalizableCommand("CAT_Points");

    Install2DObject("CAT_ObjDisp2D", kShader_icon_info, 0);
    InstallAudio("CAT_SND_TAB_CHNG", kSample_ui_panel_scroll);
    InstallAudio("CAT_SND_BROWSE", kSample_ui_browse);
    InstallAudio("CAT_SND_ERR", kSample_ui_out_of_bounds);
    InstallAudio("CAT_SND_SEL", kSample_ui_select);
    InstallAudio("CAT_SND_CANCEL", kSample_ui_cancel);

    m_ControllerFilterID0 = pushAptButtonFilterALL(MSOTargetName);
    InstallUpdate(UIUpdateTable::eHighPriority);
    _globals.m_pUIScreenManager->LoadUIScreen(UIScreenID_InventoryScreen);
    CURTarget::Instance()->DelVisibilityRef(m_CURRefID, "MSOTarget::MSOTarget");
}

MSOTarget::~MSOTarget()
{
    UIObjectBaseClean();
    _globals.m_pUIScreenManager->UnloadUIScreen(UIScreenID_InventoryScreen);
    popAptButtonFilter(m_ControllerFilterID0);
    CURTarget::Instance()->AddVisibilityRef(m_CURRefID, "MSOTarget::~MSOTarget");
}

void MSOTarget::SetVariable(const char* zVarName, const char* zValue)
{
    int numCellsNeeded;
    int shaderIndex;
    int itemIndex;
    int resID;

    if (varcmp("CAT_TabsReady", zVarName)) {}
    else if (varcmp("CAT_CurrTab", zVarName)) {}
    else if (varcmp("CAT_Accept", zVarName))
    {
        if (!PurchaseSelectedItem())
        {
            play_error_sound();
            m_BoughtItem = false;
        }
    }
    else if (varcmp("CAT_Cancel", zVarName))
    {
        end_dialog(false);
    }
    else if (varcmp("CAT_ShowCallback", zVarName)) {}
    else if (varcmp("CAT_HideCallback", zVarName)) {}
    else if (varcmp("CAT_ShowHelp", zVarName))
    {
        m_HelpDialog.SpawnHelpDialog("fc_help_title", NULL, false, NULL);
    }
    else if (varcmp("CAT_Pause", zVarName)) {}
    else if (varcmp("CAT_Hi", zVarName))
    {
        Sscanf(zValue, "%d", &m_CurrentCellIndex);
        UpdateSelectedItemInfo();
    }
    else if (varcmp("CAT_ScrollCB", zVarName)) {}
    else if (varcmp("CAT_ShadMax", zVarName))
    {
        numCellsNeeded = 0;
        Sscanf(zValue, "%d", &numCellsNeeded);
    }
    else if (varcmp("CAT_ShadToItem", zVarName))
    {
        Sscanf(zValue, "%d,%d", &shaderIndex, &itemIndex);
        if (itemIndex >= 0)
        {
            resID = m_ItemManager.GetStoreItem(itemIndex)->GetSmallShader();
            if (resID)
            {
                Install2DObject(m_GridShaderTable[shaderIndex], resID, 0);
            }
            else
            {
                resID = get_blank_shader_id();
                Install2DObject(m_GridShaderTable[shaderIndex], resID, 0);
            }
        }
        else
        {
            resID = get_blank_shader_id();
            Install2DObject(m_GridShaderTable[shaderIndex], resID, 0);
        }
    }
}

char* MSOTarget::GetVariable(const char* zVarName)
{
    char* pResultString = (char*)SimsAptMalloc(kReturnStringSize);
    memset(pResultString, 0, kReturnStringSize);

    if (varcmp("CAT_exists", zVarName))
    {
        m_bInitialized = true;
        strcpy(pResultString, "loaded");
    }
    else if (varcmp("CAT_GetTabCount", zVarName))
    {
        strcpy(pResultString, "0");
    }
    else if (varcmp("CAT_GetInitialTab", zVarName))
    {
        strcpy(pResultString, "0");
    }
    else if (varcmp("CAT_InitVisible", zVarName))
    {
        strcpy(pResultString, "1");
    }
    else if (varcmp("CAT_ShowObjDisp2D", zVarName))
    {
        strcpy(pResultString, m_Use3DShader ? "0" : "1");
    }
    else if (varcmp("CAT_ShowObjDisp3D", zVarName))
    {
        strcpy(pResultString, m_Use3DShader ? "1" : "0");
    }
    else if (varcmp("CAT_SelectedTab", zVarName))
    {
        strcpy(pResultString, "0");
    }
    else if (varcmp("CAT_SelectedCell", zVarName))
    {
        strcpy(pResultString, "0");
    }
    else if (varcmp("CAT_MotiveBoxCount", zVarName))
    {
        int count = 0;
        for (int i = 0; i < kMotiveBoxCount; i++)
        {
            if (m_MotiveValues[i])
            {
                count = i + 1;
            }
        }
        Sprintf(pResultString, "%d", count);
    }
    else if (varcmp("CAT_UseFirstInfoLine", zVarName))
    {
        strcpy(pResultString, "1");
    }
    else if (varcmp("CAT_UseSecondInfoLine", zVarName))
    {
        strcpy(pResultString, "0");
    }
    else if (varcmp("CAT_HiliteMoney", zVarName))
    {
        strcpy(pResultString, "0");
    }
    else if (varcmp("CAT_HilitePoints", zVarName))
    {
        strcpy(pResultString, "1");
    }
    else if (strncmp("CAT_UseMotiveText", zVarName, 17) == 0)
    {
        unsigned int index = 0;
        int scanresult = Sscanf(zVarName, "CAT_UseMotiveText%d", &index);
        if (scanresult != 1)
        {
            return NULL;
        }

        if (index >= kMotiveBoxCount)
        {
            strcpy(pResultString, "0");
        }
        else if (m_MotiveValues[index] == 0)
        {
            strcpy(pResultString, "0");
        }
        else
        {
            strcpy(pResultString, UISimulatorSupport::IsSkillCatalogRating(m_MotiveIDs[index]) ? "0" : "1");
        }
    }
    else if (varcmp("CAT_UseGridBuyAni", zVarName))
    {
        strcpy(pResultString, m_BoughtItem ? "1" : "0");
    }
    else if (varcmp("CAT_TotInv", zVarName))
    {
        Sprintf(pResultString, "%d", m_ItemManager.GetNumItems());
    }
    else if (varcmp("CAT_NewInv", zVarName))
    {
        char* newlyAvString = GetNewlyAvailableList();
        if (newlyAvString)
        {
            SimsAptFreeFunc(pResultString);
            pResultString = newlyAvString;
        }
    }
    else if (varcmp("CAT_UnavInv", zVarName))
    {
        char* unavString = GetUnavailableList();
        if (unavString)
        {
            SimsAptFreeFunc(pResultString);
            pResultString = unavString;
        }
    }
    else if (varcmp("CAT_ShowGrab", zVarName))
    {
        if (GetObjectModule()->IsBuyAndBuildDisabled())
        {
            strcpy(pResultString, "0");
        }
        else
        {
            strcpy(pResultString, "1");
        }
    }
    else if (varcmp("CAT_ItemCount", zVarName))
    {
        strcpy(pResultString, "-1");
    }

    strlen(pResultString);
    return pResultString;
}

unsigned short* MSOTarget::GetLocalizable(const char* zVarName)
{
    unsigned short widestring[4096] = { 0 };
    const UISimulatorSupport::UICatalogItemBase* pItem;
    unsigned int index;
    unsigned short* pResultString;

    if (varcmp("CAT_TabName", zVarName)) {}
    else if (varcmp("CAT_ScreenTitle", zVarName))
    {
        ELocString name = GetShopName();
        ewcscpy(widestring, name);
    }
    else if (varcmp("CAT_ObjName", zVarName))
    {
        pItem = get_current_item();
        if (!pItem)
        {
            return NULL;
        }
        pItem->GetName(widestring);
    }
    else if (varcmp("CAT_ObjDescription", zVarName))
    {
        pItem = get_current_item();
        if (!pItem)
        {
            return NULL;
        }
        pItem->GetDesc(widestring);
    }
    else if (varcmp("CAT_ObjInfo1", zVarName))
    {
        pItem = get_current_item();
        if (!pItem)
        {
            return NULL;
        }
        int petPoints = GetSimPetPoints();
        UISimulatorSupport::MakeCatalogPricePetpointString(widestring, pItem->GetPrice(),
                                                           petPoints < pItem->GetPrice());
    }
    else if (varcmp("CAT_ObjInfo2", zVarName))
    {
        return NULL;
    }
    else if (strncmp("CAT_MotiveValue", zVarName, 15) == 0)
    {
        index = 0;
        int scanresult = Sscanf(zVarName, "CAT_MotiveValue%d", &index);
        if (scanresult != 1)
        {
            return NULL;
        }

        if (index >= kMotiveBoxCount)
        {
            return NULL;
        }
        if (m_MotiveValues[index] == 0)
        {
            return NULL;
        }
        if (UISimulatorSupport::IsSkillCatalogRating(m_MotiveIDs[index]))
        {
            return NULL;
        }

        makeNumberString(m_MotiveValues[index], widestring);
    }
    else if (varcmp("CAT_Money", zVarName))
    {
        makeMoneyString(GetSimulatorFunds(), widestring, true);
    }
    else if (varcmp("CAT_Points", zVarName))
    {
        makePetPointString(GetSimPetPoints(), widestring, true);
    }
    else
    {
        return NULL;
    }

    ewcslen(widestring);
    UIQDTarget::UIQDSubstitutionStrings(widestring);
    ewcslen(widestring);

    pResultString = (unsigned short*)SimsAptMalloc((ewcslen(widestring) + 1) * sizeof(*pResultString));
    ewcscpy(pResultString, widestring);
    return pResultString;
}

void MSOTarget::Update() {}

bool MSOTarget::PurchaseSelectedItem()
{
    if (!get_current_item())
    {
        return false;
    }

    m_LastBoughtItem = get_current_item();
    int fundsBuffer = GetSimPetPoints();
    InventoryItems* inventory = UISimulatorSupport::GetInventoryFromCurrentFamily();
    if (!inventory)
    {
        return false;
    }

    int itemPrice = m_LastBoughtItem->GetPrice();
    if (fundsBuffer < itemPrice)
    {
        m_LastBoughtItem = NULL;
        return false;
    }

    bool roomInInventory = true;
    if (!m_LastBoughtItem->CanAddToInventory(inventory))
    {
        roomInInventory = false;
    }
    if (!roomInInventory)
    {
        m_LastBoughtItem = NULL;
        m_HelpDialog.m_useWarningIcon = true;
        m_HelpDialog.SpawnHelpDialog("inv_full_dlg_title_shp", "inv_full_dlg_text_shp", NULL, true, "ok");
        return false;
    }

    if (m_LastBoughtItem->GetIngredient())
    {
        if (m_AllowMultiplePurchases)
        {
            m_LastBoughtItem->AddToInventory(inventory, m_TokenPurchaseFactor);
        }
    }
    else
    {
        m_LastBoughtItem->AddToInventory(inventory);
    }

    m_ReturnPoints += itemPrice;
    UISimulatorSupport::RecordPetPointsSpent(itemPrice);
    m_BoughtItem = true;
    UIAUDIO::Instance()->PlaySound(kSample_ui_select);

    if (!m_AllowMultiplePurchases)
    {
        end_dialog(false);
    }
    return true;
}

bool MSOTarget::end_dialog(bool bAccepted)
{
    if (m_ClosedDialog)
    {
        return true;
    }

    m_ClosedDialog = true;
    m_ReturnGUID = 0;
    m_ReturnTokenID = 0;

    if (m_LastBoughtItem)
    {
        if (m_LastBoughtItem->IsCarriable())
        {
            InventoryItems* inventory = UISimulatorSupport::GetInventoryFromCurrentFamily();
            if (inventory)
            {
                inventory->RemoveItem(inventory->CountItems() - 1, 1);
                m_ReturnGUID = m_LastBoughtItem->GetSelector()->GetGUID();
            }
        }
        else if (m_LastBoughtItem->GetIngredient() && m_ReturnTokensToSimulator)
        {
            m_ReturnTokenID = m_LastBoughtItem->GetIngredient()->m_ID;
        }
    }

    cXObject::SetOverrideDialogReturnCode(bAccepted ? kTrueComplete : kFalseComplete);
    StateMachineFlow::SetFlowRequest(StateMachineFlow::GAMESTATE_HUD);
    return true;
}

void MSOTarget::UpdateSelectedItemInfo()
{
    unsigned int resid;
    ObjectDefinition info;
    UISimulatorSupport::UICatalogItemBase* pShopItem = m_ItemManager.GetStoreItem(m_CurrentCellIndex);
    m_Use3DShader = false;
    if (pShopItem)
    {
        if (pShopItem->Get3DShader(&info))
        {
            m_Use3DShader = true;
            Install3DObject("CAT_ObjDisp3D", info.characterID, info.modelID, info.animationID, 0);
        }
        else if (pShopItem->GetBigShader(&resid))
        {
            Install2DObject("CAT_ObjDisp2D", resid, 0);
        }
        else
        {
            Install2DObject("CAT_ObjDisp2D", pShopItem->GetSmallShader(), 0);
        }
    }
    else
    {
        m_Use3DShader = false;
        Install2DObject("CAT_ObjDisp2D", get_blank_shader_id(), 0);
    }

    memset(m_MotiveValues, 0, sizeof(m_MotiveValues));
    memset(m_MotiveIDs, 0, sizeof(m_MotiveIDs));
    if (!pShopItem)
    {
        return;
    }

    pShopItem->GetMotives(m_MotiveValues, m_MotiveIDs);
    for (int i = 0; i < kMotiveBoxCount; i++)
    {
        resid = get_blank_shader_id();
        if (m_MotiveValues[i])
        {
            resid = UISimulatorSupport::MotiveShaderIDs[m_MotiveIDs[i]];
        }
        Install2DObject(m_MotiveShaderTable[i], resid, 0);
    }

    pShopItem->SetRecentlyUnlockedStatus(false);
}

void MSOTarget::onHelpDialogSelection(int) {}

UISimulatorSupport::UICatalogItemBase* MSOTarget::get_current_item()
{ return m_ItemManager.GetStoreItem(m_CurrentCellIndex); }

ELocString MSOTarget::GetShopName()
{
    ELocString name; // RETAIL BUG: returned uninitialised
    return name;
}

void MSOTarget::InitializeItemManager() {}

char* MSOTarget::GetUnavailableList()
{
    int numItems = m_ItemManager.GetNumItems();
    if (numItems == 0)
    {
        return NULL;
    }

    char* retData = (char*)SimsAptMalloc(numItems * 4);
    strcpy(retData, "");
    char* retInsert = retData;

    for (int i = 0; i < numItems; i++)
    {
        // POTENTIAL RETAIL BUG: current cell, not i
        UISimulatorSupport::UICatalogItemBase* item = m_ItemManager.GetStoreItem(m_CurrentCellIndex);
        if (item->GetUnlockLevel() > m_ShopLevel)
        {
            Sprintf(retInsert, i < 10 ? "0%d," : "%d,", i);
            retInsert += strlen(retInsert);
        }
    }

    return retData;
}

char* MSOTarget::GetNewlyAvailableList()
{
    int numItems = m_ItemManager.GetNumItems();
    if (numItems == 0)
    {
        return NULL;
    }

    char* retData = (char*)SimsAptMalloc(numItems * 4);
    strcpy(retData, "");
    char* retInsert = retData;

    for (int i = 0; i < numItems; i++)
    {
        UISimulatorSupport::UICatalogItemBase* item = m_ItemManager.GetStoreItem(i);
        if (item->IsRecentlyUnlocked())
        {
            Sprintf(retInsert, i < 10 ? "0%d," : "%d,", i);
            retInsert += strlen(retInsert);
        }
    }

    return retData;
}

PlazaStoreBakery::PlazaStoreBakery()
{
    InitializeItemManager();
    UpdateSelectedItemInfo();
    Install2DObject("CAT_TitleIcon", kShader_store_bakery, 0);
}

PlazaStoreBakery::~PlazaStoreBakery() {}

ELocString PlazaStoreBakery::GetShopName() { return _globals.GetNewUIString("store_bakery", NULL); }

void PlazaStoreBakery::InitializeItemManager()
{
    UISimulatorSupport::SelectorFilterFunctor filter;
    filter.m_functionFlags = kPlazaShopFunctionFlagBakery;
    filter.m_buildModeType = kBuildModeTypePlazaShop;
    filter.m_maximumAspiration = m_ShopLevel;
    m_ItemManager.Initialize(&filter);
}

PlazaStoreToystore::PlazaStoreToystore()
{
    InitializeItemManager();
    UpdateSelectedItemInfo();
    Install2DObject("CAT_TitleIcon", kShader_store_toy, 0);
}

PlazaStoreToystore::~PlazaStoreToystore() {}

ELocString PlazaStoreToystore::GetShopName() { return _globals.GetNewUIString("store_toy", NULL); }

void PlazaStoreToystore::InitializeItemManager()
{
    UISimulatorSupport::SelectorFilterFunctor filter;
    filter.m_functionFlags = kPlazaShopFunctionFlagToystore;
    filter.m_buildModeType = kBuildModeTypePlazaShop;
    filter.m_maximumAspiration = m_ShopLevel;
    m_ItemManager.Initialize(&filter);
}

PlazaStoreEmporium::PlazaStoreEmporium()
{
    m_TokenPurchaseFactor = 3;
    InitializeItemManager();
    UpdateSelectedItemInfo();
    Install2DObject("CAT_TitleIcon", kShader_store_emporium, 0);
}

PlazaStoreEmporium::~PlazaStoreEmporium() {}

ELocString PlazaStoreEmporium::GetShopName() { return _globals.GetNewUIString("store_emporium", NULL); }

void PlazaStoreEmporium::InitializeItemManager()
{
    UISimulatorSupport::SelectorFilterFunctor filter;
    filter.m_functionFlags = kPlazaShopFunctionFlagEmporium;
    filter.m_buildModeType = kBuildModeTypePlazaShop;
    filter.m_maximumAspiration = m_ShopLevel;
    m_ItemManager.Initialize(&filter);
}

PlazaStoreSmoothie::PlazaStoreSmoothie()
{
    m_AllowMultiplePurchases = false;
    m_ReturnTokensToSimulator = true;
    InitializeItemManager();
    UpdateSelectedItemInfo();
    Install2DObject("CAT_TitleIcon", kShader_store_smoothie, 0);
}

PlazaStoreSmoothie::~PlazaStoreSmoothie() {}

ELocString PlazaStoreSmoothie::GetShopName() { return _globals.GetNewUIString("store_smoothie", NULL); }

void PlazaStoreSmoothie::InitializeItemManager()
{
    UISimulatorSupport::SelectorFilterFunctor filter;
    filter.m_functionFlags = kPlazaShopFunctionFlagSmoothie;
    filter.m_buildModeType = kBuildModeTypePlazaShop;
    filter.m_maximumAspiration = m_ShopLevel;
    m_ItemManager.Initialize(&filter);
}

PlazaStoreIceCream::PlazaStoreIceCream()
{
    m_AllowMultiplePurchases = false;
    m_ReturnTokensToSimulator = true;
    InitializeItemManager();
    UpdateSelectedItemInfo();
    Install2DObject("CAT_TitleIcon", kShader_store_ice_cream, 0);
}

PlazaStoreIceCream::~PlazaStoreIceCream() {}

ELocString PlazaStoreIceCream::GetShopName() { return _globals.GetNewUIString("cart_ice_cream", NULL); }

void PlazaStoreIceCream::InitializeItemManager()
{
    UISimulatorSupport::SelectorFilterFunctor filter;
    filter.m_functionFlags = kPlazaShopFunctionFlagIceCream;
    filter.m_buildModeType = kBuildModeTypePlazaShop;
    filter.m_maximumAspiration = m_ShopLevel;
    m_ItemManager.Initialize(&filter);
}

PlazaStoreCoffee::PlazaStoreCoffee()
{
    m_AllowMultiplePurchases = false;
    m_ReturnTokensToSimulator = true;
    InitializeItemManager();
    UpdateSelectedItemInfo();
    Install2DObject("CAT_TitleIcon", kShader_cart_coffee, 0);
}

PlazaStoreCoffee::~PlazaStoreCoffee() {}

ELocString PlazaStoreCoffee::GetShopName() { return _globals.GetNewUIString("cart_coffee", NULL); }

void PlazaStoreCoffee::InitializeItemManager()
{
    UISimulatorSupport::SelectorFilterFunctor filter;
    filter.m_functionFlags = kPlazaShopFunctionFlagCoffee;
    filter.m_buildModeType = kBuildModeTypePlazaShop;
    filter.m_maximumAspiration = m_ShopLevel;
    m_ItemManager.Initialize(&filter);
}

void MakeIHRecord() { IHRecord record; }
