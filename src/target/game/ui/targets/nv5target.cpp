#include "target/game/esim.h"
#include "target/game/ui/targets/bbhtarget.h"
#include "common/base/core/e_debug.h"
#include "target/game/ui/targets/nv5target.h"
#include "target/game/ui/targets/h2dtarget.h"
#include "target/game/ui/targets/pcttarget.h"
#include "target/game/global.h"
#include "target/game/animation/sanimator2.h"
#include "target/game/simulator/core/globs.h"
#include "target/game/simulator/core/neighborhood.h"
#include "target/game/simulator/core/neighbor.h"
#include "target/game/simulator/core/objselector.h"
#include "target/game/simulator/utility/bstring2.h"
#include "common/base/core/wcharutil.h"
#include "target/game/simulator/core/inventoryitem.h"
#include "target/game/simulator/core/inventory.h"
#include "target/game/simulator/core/inventory_tokens.h"
#include "target/game/simulator/core/catalogtoken.h"
#include "target/game/simulator/core/clothingitem.h"
#include "target/game/statemachine/statemachineflow.h"
#include "target/game/simulator/core/object.h"
#include "target/game/ui/core/platformtextids.h"
#include "target/game/ui/core/uiaudio.h"
#include "target/game/simulator/core/objectmodule.h"
#include "target/game/ui/core/uisupport.h"
#include "target/game/ui/core/uiqd.h"
#include "target/game/assets/samples.h"
#include "target/game/assets/shaders.h"
#include "common/base/e_standard_macros.h"

NV5_InventoryMode NV5Target::m_Mode = NV5_Mode_Pause_Menu;
int NV5Target::m_ReturnGUID = 0;
short NV5Target::m_ReturnInventoryIndex = 0;
short NV5Target::m_ReturnInventoryTokenId = 0;
int NV5Target::m_restoreVisualTab[NV5_Mode_Cardinal] = { 0 };

static const char* const CAT_ObjDisp2D = "CAT_ObjDisp2D";
static const char* const CAT_XCallout = "CAT_XCallout";
static const char* const NV5TargetName = "NV5Target";
struct NV5TabInfo
{
    const char* newUIString;
    unsigned int defaultShader;
    unsigned int highlightShader;
};
static const NV5TabInfo NV5Tabs[NV5_Num_Tabs] = {
    { "header_other_objects", kShader_cat_inv_objects, kShader_cat_inv_objects_hi },
    { "header_tools", kShader_cat_inv_tools, kShader_cat_inv_tools_hi },
    { "header_resources", kShader_cat_inv_resources, kShader_cat_inv_resources_hi },
    { "header_clothing", kShader_cat_inv_clothing, kShader_cat_inv_clothing_hi },
    { "header_food", kShader_cat_inv_fruit, kShader_cat_inv_fruit_hi },
    { "header_fruit", kShader_cat_inv_fruit, kShader_cat_inv_fruit_hi },
    { "header_veggie", kShader_cat_inv_veggie, kShader_cat_inv_veggie_hi },
    { "header_sm_fish", kShader_cat_inv_fish_small, kShader_cat_inv_fish_small_hi },
    { "header_med_fish", kShader_cat_inv_fish_med, kShader_cat_inv_fish_med_hi },
    { "header_lg_fish", kShader_cat_inv_fish_large, kShader_cat_inv_fish_large_hi },
    { "header_meat", kShader_cat_inv_meat, kShader_cat_inv_meat_hi },
    { "header_spice", kShader_cat_inv_spice, kShader_cat_inv_spice_hi },
};
static const int NV5NumTabs[NV5_Mode_Cardinal] = { 11, 1, 2, 2 };
static const int NV5VisibilityTable[NV5_Mode_Cardinal][NV5_Num_Tabs] = {
    { NV5_Resource_Tab, NV5_Other_Objects_Tab, NV5_Tool_Tab, NV5_Clothing_Tab, NV5_Fruit_Tab, NV5_VeggieNutsGrains_Tab,
      NV5_SmallFish_Tab, NV5_MediumFish_Tab, NV5_LargeFish_Tab, NV5_Meat_Tab, NV5_Spice_Tab, -1 },
    { NV5_Other_Objects_Tab, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1 },
    { NV5_Food_Tab, NV5_Resource_Tab, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1 },
    { NV5_Tool_Tab, NV5_Food_Tab, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1 },
};

UIInventoryItem::UIInventoryItem()
{
    m_index = -1;
    m_pItem = NULL;
    m_pCatalogItem = NULL;
}

UIInventoryItem::~UIInventoryItem() { SAFE_DELETE(m_pCatalogItem); }

void UIInventoryItem::Initialize(InventoryItem* pItem, int index)
{
    if (!pItem)
    {
        return;
    }

    if (pItem->IsClothing())
    {
        UISimulatorSupport::UICatalogItemClothing* c = new UISimulatorSupport::UICatalogItemClothing();
        c->Initialize(pItem);
        m_pCatalogItem = c;
    }
    else if (pItem->GetToken())
    {
        UISimulatorSupport::UICatalogItemInventoryToken* t = new UISimulatorSupport::UICatalogItemInventoryToken();
        t->Initialize(pItem->GetToken());
        m_pCatalogItem = t;
    }
    else if (pItem->GetGuid())
    {
        UISimulatorSupport::UICatalogItemObject* o = new UISimulatorSupport::UICatalogItemObject();
        o->Initialize(pItem->GetGuid());
        m_pCatalogItem = o;
    }

    m_index = index;
    m_pItem = pItem;
}

int UIInventoryItem::GetSimulatorIndex() { return m_index; }

UISimulatorSupport::UICatalogItemBase* UIInventoryItem::GetItem() { return m_pCatalogItem; }

int UIInventoryItem::GetCount()
{
    if (m_pItem && m_pItem->GetCategory() == InventoryItem::kCategoryToken)
    {
        return m_pItem->GetCount();
    }
    return -1;
}

int UIInventoryItem::GetNumInfoLines()
{
    int ret = 0;
    if (GetStatusInfo(NULL))
    {
        ret = 1;
    }
    if (GetOwnerInfo(NULL))
    {
        ret++;
    }
    return ret;
}

void UIInventoryItem::GetInfoLine(unsigned short* output, int line)
{
    if (!output)
    {
        return;
    }

    if (line == 1)
    {
        if (!GetOwnerInfo(output) && GetStatusInfo(output))
        {
            return;
        }
    }
    else if (GetStatusInfo(output))
    {
        return;
    }
}

bool UIInventoryItem::GetOwnerInfo(unsigned short* output)
{
    if (m_pItem->GetOwnerID() <= 0)
    {
        return false;
    }

    if (output)
    {
        ewcscpy(output, _globals.GetPDAString("info_owned_by"));
        Neighbor* neighbor = GetNeighborhood()->FindNeighborByID(m_pItem->GetOwnerID());
        if (neighbor)
        {
            BString2 fullname;
            neighbor->GetSelector()->GetUserFullName(fullname);
            ewcscat(output, fullname.c_str());
        }
    }

    return true;
}

bool UIInventoryItem::GetStatusInfo(unsigned short* output)
{
    if (m_pItem->GetStatusText() < 0)
    {
        return false;
    }

    if (output)
    {
        const char* data = InventoryItems::ItemStatusArray[m_pItem->GetStatusText()];
        ewcscpy(output, _globals.GetNewUIString(data, NULL));
    }
    return true;
}

bool UIInventoryItem::IsItemFoodIngredient(InventoryItem* pItem)
{
    if (pItem && pItem->IsFood())
    {
        if (NV5Target::GetMode() == NV5_Mode_Cultivatable)
        {
            if (pItem->CanBePlanted())
            {
                return true;
            }
        }
        else
        {
            return true;
        }
    }

    return false;
}

bool UIInventoryItem::IsItemFastFood(InventoryItem* pItem)
{
    if (pItem && pItem->IsFastFood())
    {
        if (NV5Target::GetMode() == NV5_Mode_Cultivatable)
        {
            if (pItem->CanBePlanted())
            {
                return true;
            }
        }
        else
        {
            return true;
        }
    }

    return false;
}

bool UIInventoryItem::IsItemAnyFood(InventoryItem* pItem)
{
    if (pItem->IsFood() || IsItemFoodIngredient(pItem))
    {
        if (NV5Target::GetMode() == NV5_Mode_Cultivatable)
        {
            if (pItem->CanBePlanted())
            {
                return true;
            }
            return false;
        }
        return true;
    }
    return false;
}

bool UIInventoryItem::IsItemTool(InventoryItem* pItem)
{
    if (pItem && pItem->IsTool())
    {
        return true;
    }
    return false;
}

bool UIInventoryItem::IsItemFastTool(InventoryItem* pItem)
{
    if (pItem && pItem->IsFastTool())
    {
        return true;
    }
    return false;
}

bool UIInventoryItem::IsItemAnyTool(InventoryItem* pItem)
{
    if (IsItemTool(pItem) || IsItemFastTool(pItem))
    {
        return true;
    }
    return false;
}

bool UIInventoryItem::IsItemResource(InventoryItem* pItem)
{
    if (NV5Target::GetMode() == NV5_Mode_Cultivatable)
    {
        if (!pItem->IsFood() && pItem->CanBePlanted())
        {
            return true;
        }
    }
    else
    {
        if (pItem && pItem->IsResource() && !pItem->IsFood())
        {
            return true;
        }
        if (pItem->GetToken() && pItem->GetToken()->catalogRef &&
            pItem->GetToken()->catalogRef->m_Sort == kCatalogSortResources)
        {
            return true;
        }
    }

    return false;
}

bool UIInventoryItem::IsItemObject(InventoryItem* pItem)
{
    if (!pItem)
    {
        return false;
    }

    if (pItem->GetCategory() == InventoryItem::kCategoryObject ||
        pItem->GetCategory() == InventoryItem::kCategoryOwnable)
    {
        return true;
    }
    if (pItem->GetCategory() == InventoryItem::kCategoryToken &&
        (pItem->GetToken()->flags & InventoryTokens::kFlagsObject) && !pItem->IsFood() && !pItem->IsTool() &&
        !pItem->IsResource())
    {
        return true;
    }
    return false;
}

bool UIInventoryItem::IsItemClothing(InventoryItem* pItem)
{
    if (pItem && pItem->IsClothing())
    {
        return true;
    }
    return false;
}

bool UIInventoryItem::IsItemFruit(InventoryItem* pItem)
{
    bool rc = false;
    IngredientManager* pIngredientManager = GetIngredientManager();
    if (pIngredientManager && pItem->GetCategory() == InventoryItem::kCategoryToken)
    {
        const InventoryTokens* pToken = pItem->GetToken();
        if (pToken && pToken->FCS_ID != 0)
        {
            const IngredientToken* pIngredient = pIngredientManager->FindIngredientToken(pToken->FCS_ID);
            if (pIngredient && pIngredient && pIngredient->m_Type &&
                (pIngredient->m_Type->m_ID == kIngredientTypeBerriesAndCitrus ||
                 pIngredient->m_Type->m_ID == kIngredientTypeFruit))
            {
                rc = true;
            }
        }
    }

    return rc;
}

bool UIInventoryItem::IsItemVeggieNutsGrains(InventoryItem* pItem)
{
    bool rc = false;
    IngredientManager* pIngredientManager = GetIngredientManager();
    if (pIngredientManager && pItem->GetCategory() == InventoryItem::kCategoryToken)
    {
        const InventoryTokens* pToken = pItem->GetToken();
        if (pToken && pToken->FCS_ID != 0)
        {
            const IngredientToken* pIngredient = pIngredientManager->FindIngredientToken(pToken->FCS_ID);
            if (pIngredient && pIngredient && pIngredient->m_Type &&
                (pIngredient->m_Type->m_ID == kIngredientTypeVegetables ||
                 pIngredient->m_Type->m_ID == kIngredientTypeGrainsAndNuts))
            {
                rc = true;
            }
        }
    }

    return rc;
}

bool UIInventoryItem::IsItemSmallFish(InventoryItem* pItem)
{
    bool rc = false;
    IngredientManager* pIngredientManager = GetIngredientManager();
    if (pIngredientManager && pItem->GetCategory() == InventoryItem::kCategoryToken)
    {
        const InventoryTokens* pToken = pItem->GetToken();
        if (pToken && pToken->FCS_ID != 0)
        {
            const IngredientToken* pIngredient = pIngredientManager->FindIngredientToken(pToken->FCS_ID);
            if (pIngredient && pIngredient && pIngredient->m_Type &&
                pIngredient->m_Type->m_ID == kIngredientTypeSmallFish)
            {
                rc = true;
            }
        }
    }

    return rc;
}

bool UIInventoryItem::IsItemMediumFish(InventoryItem* pItem)
{
    bool rc = false;
    IngredientManager* pIngredientManager = GetIngredientManager();
    if (pIngredientManager && pItem->GetCategory() == InventoryItem::kCategoryToken)
    {
        const InventoryTokens* pToken = pItem->GetToken();
        if (pToken && pToken->FCS_ID != 0)
        {
            const IngredientToken* pIngredient = pIngredientManager->FindIngredientToken(pToken->FCS_ID);
            if (pIngredient && pIngredient && pIngredient->m_Type &&
                pIngredient->m_Type->m_ID == kIngredientTypeMediumFish)
            {
                rc = true;
            }
        }
    }

    return rc;
}

bool UIInventoryItem::IsItemLargeFish(InventoryItem* pItem)
{
    bool rc = false;
    IngredientManager* pIngredientManager = GetIngredientManager();
    if (pIngredientManager && pItem->GetCategory() == InventoryItem::kCategoryToken)
    {
        const InventoryTokens* pToken = pItem->GetToken();
        if (pToken && pToken->FCS_ID != 0)
        {
            const IngredientToken* pIngredient = pIngredientManager->FindIngredientToken(pToken->FCS_ID);
            if (pIngredient && pIngredient && pIngredient->m_Type &&
                pIngredient->m_Type->m_ID == kIngredientTypeLargeFish)
            {
                rc = true;
            }
        }
    }

    return rc;
}

bool UIInventoryItem::IsItemMeat(InventoryItem* pItem)
{
    bool rc = false;
    IngredientManager* pIngredientManager = GetIngredientManager();
    if (pIngredientManager && pItem->GetCategory() == InventoryItem::kCategoryToken)
    {
        const InventoryTokens* pToken = pItem->GetToken();
        if (pToken && pToken->FCS_ID != 0)
        {
            const IngredientToken* pIngredient = pIngredientManager->FindIngredientToken(pToken->FCS_ID);
            if (pIngredient && pIngredient && pIngredient->m_Type && pIngredient->m_Type->m_ID == kIngredientTypeMeat)
            {
                rc = true;
            }
        }
    }

    return rc;
}

bool UIInventoryItem::IsItemSpice(InventoryItem* pItem)
{
    bool rc = false;
    IngredientManager* pIngredientManager = GetIngredientManager();
    if (pIngredientManager && pItem->GetCategory() == InventoryItem::kCategoryToken)
    {
        const InventoryTokens* pToken = pItem->GetToken();
        if (pToken && pToken->FCS_ID != 0)
        {
            const IngredientToken* pIngredient = pIngredientManager->FindIngredientToken(pToken->FCS_ID);
            if (pIngredient && pIngredient && pIngredient->m_Type && pIngredient->m_Type->m_ID == kIngredientTypeSpice)
            {
                rc = true;
            }
        }
    }

    return rc;
}

UIInventoryTab::UIInventoryTab()
{
    m_pTabFamilyInventory = NULL;
    m_pItems = NULL;
    m_itemCount = 0;
}

UIInventoryTab::~UIInventoryTab() { ClearArray(); }

void UIInventoryTab::Initialize(InventoryItems* pFamilyInventory, bool (*filterFcn)(InventoryItem*))
{
    E_ASSERT(_gd.IsAuthorMode());
    if (!pFamilyInventory)
    {
        return;
    }

    m_pTabFamilyInventory = pFamilyInventory;
    m_filterFunction = filterFcn;
    Rebuild();
}

int UIInventoryTab::GetCount() { return m_itemCount; }

UIInventoryItem* UIInventoryTab::GetItem(unsigned int index)
{
    if (index < m_itemCount && m_pItems)
    {
        return &m_pItems[index];
    }
    return NULL;
}

void UIInventoryTab::Rebuild()
{
    ClearArray();
    E_ASSERT(_gd.IsAuthorMode());
    if (!m_pTabFamilyInventory)
    {
        return;
    }

    int numItems = m_pTabFamilyInventory->CountItems();
    int i;
    m_itemCount = 0;
    for (i = 0; i < numItems; i++)
    {
        if (m_filterFunction(m_pTabFamilyInventory->GetItem(i)))
        {
            m_itemCount++;
        }
    }
    if (m_itemCount == 0)
    {
        return;
    }

    m_pItems = new UIInventoryItem[m_itemCount];
    int idx = 0;
    for (i = 0; i < numItems; i++)
    {
        if (m_filterFunction(m_pTabFamilyInventory->GetItem(i)))
        {
            m_pItems[idx].Initialize(m_pTabFamilyInventory->GetItem(i), i);
            idx++;
        }
    }
}

void UIInventoryTab::ClearArray()
{
    if (m_pItems)
    {
        delete[] m_pItems;
    }
    m_pItems = NULL;
}

UIInventoryManager::UIInventoryManager(int mode)
{
    NV5Target::SetMode(mode);
    m_pFamilyInventory = UISimulatorSupport::GetInventoryFromCurrentFamily();
    E_ASSERT(_gd.IsAuthorMode());

    m_inventoryTabs[NV5_Other_Objects_Tab].Initialize(m_pFamilyInventory, UIInventoryItem::IsItemObject);
    if (NV5Target::GetMode() == NV5_Mode_FastTools_Menu)
    {
        m_inventoryTabs[NV5_Tool_Tab].Initialize(m_pFamilyInventory, UIInventoryItem::IsItemFastTool);
    }
    else
    {
        m_inventoryTabs[NV5_Tool_Tab].Initialize(m_pFamilyInventory, UIInventoryItem::IsItemAnyTool);
    }
    m_inventoryTabs[NV5_Resource_Tab].Initialize(m_pFamilyInventory, UIInventoryItem::IsItemResource);
    m_inventoryTabs[NV5_Clothing_Tab].Initialize(m_pFamilyInventory, UIInventoryItem::IsItemClothing);
    if (NV5Target::GetMode() == NV5_Mode_FastTools_Menu)
    {
        m_inventoryTabs[NV5_Food_Tab].Initialize(m_pFamilyInventory, UIInventoryItem::IsItemFastFood);
    }
    else
    {
        m_inventoryTabs[NV5_Food_Tab].Initialize(m_pFamilyInventory, UIInventoryItem::IsItemAnyFood);
    }
    m_inventoryTabs[NV5_Fruit_Tab].Initialize(m_pFamilyInventory, UIInventoryItem::IsItemFruit);
    m_inventoryTabs[NV5_VeggieNutsGrains_Tab].Initialize(m_pFamilyInventory, UIInventoryItem::IsItemVeggieNutsGrains);
    m_inventoryTabs[NV5_SmallFish_Tab].Initialize(m_pFamilyInventory, UIInventoryItem::IsItemSmallFish);
    m_inventoryTabs[NV5_MediumFish_Tab].Initialize(m_pFamilyInventory, UIInventoryItem::IsItemMediumFish);
    m_inventoryTabs[NV5_LargeFish_Tab].Initialize(m_pFamilyInventory, UIInventoryItem::IsItemLargeFish);
    m_inventoryTabs[NV5_Meat_Tab].Initialize(m_pFamilyInventory, UIInventoryItem::IsItemMeat);
    m_inventoryTabs[NV5_Spice_Tab].Initialize(m_pFamilyInventory, UIInventoryItem::IsItemSpice);
}

int UIInventoryManager::GetCount(NV5_InventoryTabEnum tabNum) { return m_inventoryTabs[tabNum].GetCount(); }

UIInventoryItem* UIInventoryManager::GetItem(NV5_InventoryTabEnum tabNum, int index)
{ return m_inventoryTabs[tabNum].GetItem(index); }

void UIInventoryManager::RemoveItem(NV5_InventoryTabEnum tabNum, int index)
{
    UIInventoryItem* item = GetItem(tabNum, index);
    m_pFamilyInventory->RemoveItem(item->GetSimulatorIndex(), 1);
    RebuildAll();
}

void UIInventoryManager::RemoveItems(NV5_InventoryTabEnum tabNum, int index, int count)
{
    UIInventoryItem* item = GetItem(tabNum, index);
    m_pFamilyInventory->RemoveItem(item->GetSimulatorIndex(), count);
    RebuildAll();
}

bool UIInventoryManager::AddObject(cXObject* obj)
{
    if (obj)
    {
        if (obj->GetSelector()->GetDefinition()->isOwnable)
        {
            return m_pFamilyInventory->AddOwnableItem(obj);
        }
        return m_pFamilyInventory->AddObjectItem(obj);
    }
    return false;
}

void UIInventoryManager::RebuildAll()
{
    for (int i = 0; i < NV5_Num_Tabs; i++)
    {
        m_inventoryTabs[i].Rebuild();
    }
}

NV5InteractorManager::NV5InteractorManager()
{
    m_Item = NULL;
    m_pBBHTarget = NULL;
}

NV5InteractorManager::~NV5InteractorManager() { SAFE_DELETE(m_pBBHTarget); }

void NV5InteractorManager::Initialize()
{
    if (m_pBBHTarget == NULL)
    {
        m_pBBHTarget = new BBHTarget(true);
    }
}

void NV5InteractorManager::EnterToolMode(NV5Target* target, NV5ToolMode mode, UIInventoryItem* item)
{
    m_pNV5Target = target;
    m_pBBHTarget->ShowBuildBuyHUD();
    m_pNV5Target->EnterToolMode();

    switch (mode)
    {
        case NV5Tool_Place:
        default:
            m_Item = item;
            EnterPlaceMode();
            break;

        case NV5Tool_Grab:
            if (!GetObjectModule()->IsBuyAndBuildDisabled())
            {
                m_Item = NULL;
                EnterGrabMode();
            }
            else
            {
                ExitInteractionMode();
            }
            break;
    }
}

void NV5InteractorManager::ExitInteractionMode()
{
    UISimulatorSupport::ClearActionMenu();
    UISimulatorSupport::set_interactor_to_null();
    m_pNV5Target->ExitBBHMode();
    m_pBBHTarget->HideBuildBuyHUD();
    _gd.SetBuildBuyMode(false);
    m_pNV5Target->ExitToolMode();
}

void NV5InteractorManager::Update()
{
    if (m_pBBHTarget && m_pBBHTarget->IsBuildBuyHUDActive())
    {
        m_pBBHTarget->UpdateBuildBuyHUD();
    }
}

void NV5InteractorManager::EnterPlaceMode()
{
    BBHPriceInfo priceInfo;
    priceInfo.count = 1;
    priceInfo.value = m_Item->GetPrice();

    E_ASSERT(m_Item->GetItem());
    ObjSelector* pObjSelector = m_Item->GetItem()->GetSelector();
    ObjDefinition* pObjDefinition = pObjSelector->GetDefinition();
    if (pObjDefinition &&
        UISimulatorSupport::IsPlazaShopObject(pObjDefinition->buildModeType, pObjDefinition->functionFlags))
    {
        priceInfo.value = priceInfo.value * UISimulatorSupport::GetPlazaSellBackRate();
    }

    priceInfo.toolActive = true;
    UpdateBBHState(&priceInfo, m_Item->GetItem()->GetSmallShader(), BBHTarget::eBBHMode_Place, false);

    InteractorModule::PlaceManipulator::PlaceManipulatorParams params;
    params.iPlayerID = 0;
    params.fnNotificationCallBack =
        (void (*)(InteractorModule::Interactor::CallbackData*))static_PlaceManipulatorCallback;
    params.uiCallbackUserData = (int)this;
    params.m_ObjectGUID = pObjSelector->GetGUID();
    params.m_IsInventoryMode = true;
    params.m_ColorIndex = 0;
    InteractorModule::InteractorManager::GetSingleton()->ChangeActiveInteractor(&params);
}

void NV5InteractorManager::static_PlaceManipulatorCallback(const InteractorModule::Interactor::CallbackData* pData)
{
    NV5InteractorManager* pThis = (NV5InteractorManager*)pData->uiUserData;
    if (pThis)
    {
        pThis->PlaceModeCallback(pData);
    }
}

bool NV5InteractorManager::PlaceModeCallback(const InteractorModule::Interactor::CallbackData* pData)
{
    switch (pData->state)
    {
        case InteractorModule::Interactor::CNS_SESSION_CANCEL:
            ExitInteractionMode();
            return true;

        case InteractorModule::Interactor::CNS_OPERATION_STATE_SUCCESS:
        {
            const InteractorModule::PlaceManipulator::CallbackData* pPlaceData =
                (const InteractorModule::PlaceManipulator::CallbackData*)pData;
            pPlaceData->m_RestartPlacement = false;
            UISimulatorSupport::GetInventoryFromCurrentFamily()->LoadItemInfo(m_Item->GetSimulatorIndex(),
                                                                              pPlaceData->m_PlacedObject);
            m_pNV5Target->RemoveItem(m_Item);

            if (GetObjectModule()->IsBuyAndBuildDisabled())
            {
                ExitInteractionMode();
            }
            else
            {
                EnterGrabMode();
            }
            return true;
        }

        case InteractorModule::Interactor::CNS_SHOW_CATALOG:
            if (_gd.m_pH2DTarget)
            {
                _gd.m_pH2DTarget->ToggleHutObjectTransparency();
            }
            return true;
        case InteractorModule::Interactor::CNS_EXIT_TOOL:
            ExitInteractionMode();
            return true;
    }

    return false;
}

void NV5InteractorManager::EnterGrabMode()
{
    UpdateBBHState(NULL, 0, BBHTarget::eBBHMode_Grab, false);
    InteractorModule::GrabManipulator::GrabManipulatorParams params;
    params.iPlayerID = 0;
    params.fnNotificationCallBack =
        (void (*)(InteractorModule::Interactor::CallbackData*))static_GrabManipulatorCallback;
    params.uiCallbackUserData = (int)this;
    params.m_IsInventoryMode = true;

    InteractorModule::Interactor* pInteractor =
        InteractorModule::InteractorManager::GetSingleton()->GetPlayerInteractor(0,
                                                                                 InteractorModule::PLACE_MANIPULATOR);
    if (pInteractor)
    {
        params.m_UseStartPos = true;
        params.m_StartPos = pInteractor->GetPos();
    }

    InteractorModule::InteractorManager::GetSingleton()->ChangeActiveInteractor(&params);
}

void NV5InteractorManager::UpdateBBHState(BBHPriceInfo* info, unsigned int shaderId, int mode, bool sellingPig)
{
    m_pBBHTarget->SetSellingPig(sellingPig);
    m_pBBHTarget->SetBBHMode((BBHTarget::eBBHMode)mode);
    m_pBBHTarget->SetCurrentPriceAndShaderID(info, shaderId);
}

void NV5InteractorManager::static_GrabManipulatorCallback(const InteractorModule::Interactor::CallbackData* pData)
{
    NV5InteractorManager* pThis = (NV5InteractorManager*)pData->uiUserData;
    if (pThis)
    {
        pThis->GrabModeCallback(pData);
    }
}

bool NV5InteractorManager::GrabModeCallback(const InteractorModule::Interactor::CallbackData* pData)
{
    switch (pData->state)
    {
        case InteractorModule::Interactor::CNS_SESSION_CANCEL:
            ExitInteractionMode();
            return true;
        case InteractorModule::Interactor::CNS_OPERATION_STATE_CANCEL:
            UpdateBBHState(NULL, 0, -1, false);
            return true;
        case InteractorModule::Interactor::CNS_OPERATION_STATE_SUCCESS:
            UpdateBBHState(NULL, 0, -1, false);
            return true;

        case InteractorModule::Interactor::CNS_OPERATION_STATE_GRAB_PICKUP:
        {
            const InteractorModule::GrabManipulator::CallbackData* pGrabData =
                (const InteractorModule::GrabManipulator::CallbackData*)pData;
            unsigned int shaderID = UISimulatorSupport::GetObjectIconFromObject(pGrabData->m_pCurrentObject);
            BBHPriceInfo priceInfo;
            priceInfo.count = 1;
            priceInfo.value = UISimulatorSupport::GetObjectValue(pGrabData->m_pCurrentObject);
            priceInfo.toolActive = true;
            UpdateBBHState(&priceInfo, shaderID, BBHTarget::eBBHMode_Grab, false);
            return true;
        }

        case InteractorModule::Interactor::CNS_OPERATION_STATE_GRAB_REMOVE_FROM_WORLD:
        {
            const InteractorModule::GrabManipulator::CallbackData* pGrabData =
                (const InteractorModule::GrabManipulator::CallbackData*)pData;
            CreateSellDialog(pGrabData->m_pCurrentObject);
            return true;
        }

        case InteractorModule::Interactor::CNS_SHOW_CATALOG:
            if (_gd.m_pH2DTarget)
            {
                _gd.m_pH2DTarget->ToggleHutObjectTransparency();
            }
            return true;
        case InteractorModule::Interactor::CNS_EXIT_TOOL:
            ExitInteractionMode();
            return true;
    }

    return false;
}

void NV5InteractorManager::CreateSellDialog(cXObject* pObj)
{
    if (!pObj)
    {
        return;
    }

    E_ASSERT(pObj->GetWasPlacedByPlayer());
    m_UIDialog.continueType = 1;
    m_UIDialog.timeoutEnabled = 0;
    m_UIDialog.m_cbFtorZeroInputs = makeFunctor((CBFunctor0*)NULL, m_UIDialog, &UIDialog::ZeroInputCallback);
    m_UIDialog.m_cbFtorDialogClosed = makeFunctor((CBFunctor0*)NULL, m_UIDialog, &UIDialog::DialogClosedCallback);
    m_UIDialog.timeoutEnabled = 0;
    m_UIDialog.selection0 = _globals.GetNewUIString("yes", NULL);
    m_UIDialog.number_of_selections = 3;
    m_UIDialog.preselected = UIDialog::kSelection2;
    m_UIDialog.title = _globals.GetPDAString("cat_sell_dialog_title");
    m_UIDialog.body = _globals.GetPDAString("cat_sell_dialog_body");
    m_UIDialog.selection1 = _globals.GetNewUIString("no", NULL);

    if (pObj->IsHutObject() || pObj->IsRoof() || pObj->IsStructure() || pObj->IsGate() || pObj->IsWindow() ||
        pObj->IsDoor())
    {
        m_UIDialog.number_of_selections = 2;
        m_UIDialog.preselected = UIDialog::kSelection1;
    }
    else
    {
        m_UIDialog.selection2 = _globals.GetNewUIString("dlg_add_to_inventory", NULL);
    }

    m_UIDialog.m_cbFtor =
        makeFunctor((CBFunctor1<int>*)NULL, *this, &NV5InteractorManager::Sell_DialogSelectionCallback);
    UISimulatorSupport::play_sound(kSample_ui_open);
    m_bUIDialogExecuting = true;
    m_UIDialog.SpawnDialog();
}

void NV5InteractorManager::CreateInvErrorDialog()
{ m_HelpDialog.SpawnHelpDialog("inv_full_dlg_title_shp", "inv_full_dlg_text_shp", NULL, true, "ok"); }

void NV5InteractorManager::Sell_DialogSelectionCallback(int selection)
{
    m_bUIDialogExecuting = false;
    switch (selection)
    {
        case UIDialog::kSelection1:
        default:
            return;
        case UIDialog::kSelection0:
            UISimulatorSupport::SellObjectInHand();
            break;

        case UIDialog::kSelection2:
        {
            InteractorModule::GrabManipulator* pGrabManipulator =
                (InteractorModule::GrabManipulator*)InteractorModule::InteractorManager::GetSingleton()
                    ->GetPlayerInteractor(0, InteractorModule::GRAB_MANIPULATOR);
            if (!pGrabManipulator)
            {
                break;
            }

            cXObject* sellingObj = pGrabManipulator->GetPlacementObject().GetObjectInHand();
            if (m_pNV5Target && m_pNV5Target->AddObject(sellingObj))
            {
                pGrabManipulator->DestroyObjectInHand(InteractorModule::GrabManipulator::kDOC_Inventory);
            }
            else
            {
                CreateInvErrorDialog();
            }
        }
    }

    UpdateBBHState(NULL, 0, -1, false);
}

NV5Target::NV5Target(NV5_InventoryMode mode)
    : m_GridShaderTable("CAT_item%s", UISimulatorSupport::kNumCatalogGridCells, 2)
    , m_MotiveShaderTable("CAT_MotiveIcon%s", PCTTarget::kNumMotiveRatings, 1)
    , m_TabShaderTable("CAT_TabIcon%s", kNumTabIcons, 1)
    , m_bInitialized(false)
    , m_ControllerFilterID0(0)
    , m_HelpIndex(0)
    , m_CurrentCellIndex(0)
    , m_Use3DShader(false)
    , m_bFlashFlowForward(true)
    , m_InventoryManager(mode)
#if defined(EA_PLATFORM_REVOLUTION)
    , m_WiiMoteToGridInteractor(27, "catSel", NULL, "catDeSelectAll")
    , m_CursorTracker(-30, SCREEN_WIDTH, -35, SCREEN_HEIGHT)
#endif
    , m_simMale(false)
    , m_simOnWater(false)
    , m_bInToolMode(false)
{
    if (_globals._pSelectedSim)
    {
        m_simMale = _globals._pSelectedSim->IsMale();
        m_simOnWater = _globals._pSelectedSim->GetPersonData(cXPerson::kPersonDataLocomotionState) !=
                       SAnimator2::SANIMATOR2_LOCOMOTION_LAND;
    }

    m_Mode = mode;
    m_InventoryManager.RebuildAll();

    UI_OBJECT_BASE_INIT(NV5Target, NV5TargetName);

    H2DTarget::IncPause(true);
    if (_gd.m_pH2DTarget->m_pActionMenu)
    {
        _gd.m_pH2DTarget->m_pActionMenu->CloseMenu(false);
    }
    SetCurrentTab(m_restoreVisualTab[m_Mode]);

    InstallGetVariableCommand("CAT_exists");
    InstallGetVariableCommand("CAT_InitVisible");
    InstallGetVariableCommand("CAT_GetTabCount");
    InstallGetVariableCommand("CAT_ShowObjDisp2D");
    InstallGetVariableCommand("CAT_ShowObjDisp3D");
    InstallGetVariableCommand("CAT_SelectedTab");
    InstallGetVariableCommand("CAT_GetInitialTab");
    InstallGetVariableCommand("CAT_SelectedCell");
    InstallGetVariableCommand("CAT_MotiveBoxCount");
    InstallGetVariableCommand("CAT_UseSecondInfoLine");
    InstallGetVariableCommand("CAT_UseFirstInfoLine");
    InstallGetVariableCommand("CAT_UseMotiveText0");
    InstallGetVariableCommand("CAT_UseMotiveText1");
    InstallGetVariableCommand("CAT_UseMotiveText2");
    InstallGetVariableCommand("CAT_UseMotiveText3");
    InstallGetVariableCommand("CAT_UseGridBuyAni");
    InstallGetVariableCommand("CAT_ItemCount");
    InstallGetVariableCommand("CAT_ShowGrab");
    InstallGetVariableCommand("CAT_ShowGrabCallout");
    InstallGetVariableCommand("CAT_FlowForward");
#if defined(EA_PLATFORM_REVOLUTION)
    InstallGetVariableCommand("CAT_IsAcceptButtonVisible");
#endif
    InstallGetVariableCommand("CAT_TotInv");
    InstallGetVariableCommand("CAT_NewInv");
    InstallGetVariableCommand("CAT_UnavInv");
    InstallGetVariableCommand("CAT_Count");

    InstallSetVariableCommand("CAT_TabsReady");
    InstallSetVariableCommand("CAT_CurrTab");
    InstallSetVariableCommand("CAT_Accept");
    InstallSetVariableCommand("CAT_Cancel");
    InstallSetVariableCommand("CAT_ShowCallback");
    InstallSetVariableCommand("CAT_HideCallback");
    InstallSetVariableCommand("CAT_ShowHelp");
    InstallSetVariableCommand("CAT_Pause");
    InstallSetVariableCommand("CAT_Grab");
    InstallSetVariableCommand("CAT_Hi");
    InstallSetVariableCommand("CAT_ScrollCB");
    InstallSetVariableCommand("CAT_ShadMax");
    InstallSetVariableCommand("CAT_ShadToItem");
#if defined(EA_PLATFORM_REVOLUTION)
    InstallSetVariableCommand("CAT_rgKey");
    InstallSetVariableCommand("CAT_Rollover");
    InstallSetVariableCommand("CAT_HoverTab");
#endif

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
    InstallGetLocalizableCommand(CAT_XCallout);

    InstallAudio("CAT_SND_TAB_CHNG", kSample_ui_panel_scroll);
    InstallAudio("CAT_SND_BROWSE", kSample_ui_browse);
    InstallAudio("CAT_SND_ERR", kSample_ui_out_of_bounds);
    InstallAudio("CAT_SND_SEL", kSample_ui_select);
    InstallAudio("CAT_SND_CANCEL", kSample_ui_cancel);
    InstallAudio("CAT_SND_EXIT", kSample_ui_close_sub);

    m_ControllerFilterID0 = UIObjectBase::pushAptButtonFilterALL(NV5TargetName);
    InstallUpdate(UIUpdateTable::eHighPriority);
    UpdatedSelectedItemInfo();
    Install2DObject("CAT_TitleIcon", kShader_main_inventory_hi, 0);
    InstallCurrentTabShaders();

    _globals.m_pUIScreenManager->LoadUIScreen(UIScreenID_InventoryScreen);
#if defined(EA_PLATFORM_REVOLUTION)
    if (!_globals.Cheats.m_StopReadingDPD)
    {
        CURTarget::Instance()->AddVisibilityRef(m_CURRefID, "NV5Target::NV5Target");
        CURTarget::Instance()->SetCursorState(CURTarget::kCursorState_Arrow);
    }
#else
    CURTarget::Instance()->DelVisibilityRef(m_CURRefID, "NV5Target::NV5Target");
#endif

    if (m_Mode == NV5_Mode_Give_Social || m_Mode == NV5_Mode_Cultivatable || m_Mode == NV5_Mode_FastTools_Menu)
    {
        UIObjectBase::AptViewer_CallFunction("showBlackPoly", NULL, NULL, 0, NULL);
    }

#if defined(EA_PLATFORM_REVOLUTION)
    if (_gpAptViewer)
    {
        _gpAptViewer->AnalogOnlyNavigation(true);
    }
#endif
}

NV5Target::~NV5Target()
{
    m_FireMarshall.EnforceFireCode();
    UIObjectBaseClean();
    _globals.m_pUIScreenManager->UnloadUIScreen(UIScreenID_InventoryScreen);
    UIObjectBase::popAptButtonFilter(m_ControllerFilterID0);

#if defined(EA_PLATFORM_REVOLUTION)
    if (!_globals.Cheats.m_StopReadingDPD)
    {
        CURTarget::Instance()->DelVisibilityRef(m_CURRefID, "NV5Target::~NV5Target");
    }
#else
    CURTarget::Instance()->AddVisibilityRef(m_CURRefID, "NV5Target::~NV5Target");
#endif
    InteractorModule::BlueprintInteractor::BlueprintNotifyQuittingBuildbuy();

    if (m_Mode == NV5_Mode_Give_Social || m_Mode == NV5_Mode_Cultivatable || m_Mode == NV5_Mode_FastTools_Menu)
    {
        UIObjectBase::AptViewer_CallFunction("hideBlackPoly", NULL, NULL, 0, NULL);
    }
#if defined(EA_PLATFORM_REVOLUTION)
    if (_gpAptViewer)
    {
        _gpAptViewer->AnalogOnlyNavigation(false);
    }
#endif
    H2DTarget::ReleasePause(true);
}

void NV5Target::EnterToolMode()
{
    m_bInToolMode = true;
    UnInstallAudio("CAT_SND_BROWSE");
}

void NV5Target::ExitToolMode()
{
    m_bInToolMode = false;
    InstallAudio("CAT_SND_BROWSE", kSample_ui_browse);
}

bool NV5Target::InToolMode() { return m_bInToolMode; }

void NV5Target::SetVariable(const char* zVarName, const char* zValue)
{
    int visualTab;
    UIInventoryItem* pUIItem;
    int tabNum;
    int numCellsNeeded;
    int shaderIndex;
    int itemIndex;

    if (UIObjectBase::varcmp("CAT_TabsReady", zVarName)) {}
    else if (UIObjectBase::varcmp("CAT_CurrTab", zVarName))
    {
        visualTab = 0;
        Sscanf(zValue, "%d", &visualTab);
        SetCurrentTab(visualTab);
        m_restoreVisualTab[m_Mode] = visualTab;
        UpdatedSelectedItemInfo();
        InstallCurrentTabShaders();
    }
    else if (UIObjectBase::varcmp("CAT_Accept", zVarName))
    {
        if (IsItemChoosable(GetCurrentItem()))
        {
            if (m_Mode == NV5_Mode_Give_Social || m_Mode == NV5_Mode_Cultivatable)
            {
                end_dialog(true, false);
            }
            else if (m_FireMarshall.AllowPlacement())
            {
                m_ToolMode = NV5Tool_Place;
                NV5VisibilityCallFunction(false, true);
            }
            else
            {
                UIAUDIO::Instance()->PlaySound(kSample_ui_error);
            }
        }
        else
        {
            pUIItem = GetCurrentItem();
            if (pUIItem && pUIItem->GetItem()->IsEatFromInventory() && m_CurrentTab == NV5_Fruit_Tab)
            {
                if (!m_simOnWater)
                {
                    DoEatFromInventory(pUIItem);
                }
                end_dialog(true, true);
                m_InventoryManager.RebuildAll();
            }
            else if (m_Mode == NV5_Mode_Cultivatable)
            {
                UIAUDIO::Instance()->PlaySound(kSample_ui_error);
            }
            else if (pUIItem && pUIItem->GetItem()->IsPutInHand())
            {
                if (!m_simOnWater)
                {
                    DoPutInHand(pUIItem);
                }
                end_dialog(true, true);
                m_InventoryManager.RebuildAll();
            }
            else if (pUIItem && pUIItem->GetItem()->IsEatFromInventory())
            {
                if (!m_simOnWater)
                {
                    DoEatFromInventory(pUIItem);
                }
                end_dialog(true, true);
                m_InventoryManager.RebuildAll();
            }
            else if (pUIItem && pUIItem->GetItem()->IsClothing())
            {
                bool playErrorSound = true;
                ClothingItem* pClothingItem = pUIItem->GetItem()->GetClothingItem();
                if (pClothingItem)
                {
                    bool gender = pClothingItem->IsMale();
                    if (gender == m_simMale && DoWearFromInventory(pUIItem))
                    {
                        end_dialog(true, false);
                        m_InventoryManager.RebuildAll();
                        playErrorSound = false;
                    }
                }

                if (playErrorSound)
                {
                    UIAUDIO::Instance()->PlaySound(kSample_ui_error);
                }
            }
            else if (pUIItem && pUIItem->GetItem()->IsCultivatable())
            {
                UIAUDIO::Instance()->PlaySound(kSample_ui_error);
            }
            else
            {
                UIAUDIO::Instance()->PlaySound(kSample_ui_error);
            }
        }
    }
    else if (UIObjectBase::varcmp("CAT_Cancel", zVarName))
    {
        end_dialog(false, false);
    }
    else if (UIObjectBase::varcmp("CAT_Grab", zVarName))
    {
        if (!GetObjectModule()->IsBuyAndBuildDisabled())
        {
            m_ToolMode = NV5Tool_Grab;
            NV5VisibilityCallFunction(false, true);
        }
    }
    else if (UIObjectBase::varcmp("CAT_ShowCallback", zVarName))
    {
#if defined(EA_PLATFORM_REVOLUTION)
        m_WiiMoteToGridInteractor.ResetSelectedRowCol();
#endif
    }
    else if (UIObjectBase::varcmp("CAT_HideCallback", zVarName))
    {
        _gd.SetBuildBuyMode(true);
        m_InteractorManager.EnterToolMode(this, m_ToolMode, GetCurrentItem());
    }
    else if (UIObjectBase::varcmp("CAT_ShowHelp", zVarName))
    {
        m_HelpDialog.SpawnHelpDialog("fc_help_title", NULL, false, NULL);
    }
    else if (UIObjectBase::varcmp("CAT_Pause", zVarName)) {}
    else if (UIObjectBase::varcmp("CAT_Hi", zVarName))
    {
        Sscanf(zValue, "%d", &m_CurrentCellIndex);
        UpdatedSelectedItemInfo();
    }
#if defined(EA_PLATFORM_REVOLUTION)
    else if (UIObjectBase::varcmp("CAT_HoverTab", zVarName))
    {
        tabNum = 0;
        Sscanf(zValue, "%d", &tabNum);
        if (m_Mode >= 0 && m_Mode < NV5_Mode_Cardinal && tabNum >= 0 && tabNum < NV5_Num_Tabs)
        {
            HighlightTab((NV5_InventoryTabEnum)NV5VisibilityTable[m_Mode][tabNum]);
        }
    }
    else if (strcmp("CAT_rgKey", zVarName) == 0)
    {
        m_WiiMoteToGridInteractor.AddKey(zValue);
    }
    else if (strcmp("CAT_Rollover", zVarName) == 0)
    {
        if (!InToolMode() && _globals.m_pOptionsRecon->m_bRumble)
        {
            _globals.m_pVibrate->VibrateMotorOne(0, 1.0f, 0.05f);
        }
    }
#endif
    else if (UIObjectBase::varcmp("CAT_ScrollCB", zVarName)) {}
    else if (UIObjectBase::varcmp("CAT_ShadMax", zVarName))
    {
        numCellsNeeded = 0;
        Sscanf(zValue, "%d", &numCellsNeeded);
    }
    else if (UIObjectBase::varcmp("CAT_ShadToItem", zVarName))
    {
        Sscanf(zValue, "%d,%d", &shaderIndex, &itemIndex);
        if (itemIndex >= 0)
        {
            int resID = 0;
            UIInventoryItem* pUIInventoryItem = m_InventoryManager.GetItem(m_CurrentTab, itemIndex);
            if (pUIInventoryItem)
            {
                resID = pUIInventoryItem->GetItem()->GetSmallShader();
            }

            if (resID)
            {
                Install2DObject(m_GridShaderTable[shaderIndex], resID, 0);
            }
            else
            {
                Install2DObject(m_GridShaderTable[shaderIndex], UIObjectBase::get_blank_shader_id(), 0);
            }
        }
        else
        {
            Install2DObject(m_GridShaderTable[shaderIndex], UIObjectBase::get_blank_shader_id(), 0);
        }
    }
}

char* NV5Target::GetVariable(const char* zVarName)
{
    char* pResultString = (char*)SimsAptMalloc(kReturnStringSize);
    memset(pResultString, 0, kReturnStringSize);

    if (UIObjectBase::varcmp("CAT_exists", zVarName))
    {
        UIAUDIO::Instance()->PlaySound(kSample_ui_sub_open);
        m_bInitialized = true;
        strcpy(pResultString, "loaded");
    }
    else if (UIObjectBase::varcmp("CAT_GetTabCount", zVarName))
    {
        int numTabs = GetNumTabs();
        Sprintf(pResultString, "%d", numTabs);
    }
    else if (UIObjectBase::varcmp("CAT_InitVisible", zVarName))
    {
        strcpy(pResultString, "1");
    }
    else if (UIObjectBase::varcmp("CAT_ShowGrab", zVarName))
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
    else if (UIObjectBase::varcmp("CAT_ShowObjDisp2D", zVarName))
    {
        strcpy(pResultString, m_Use3DShader ? "0" : "1");
    }
    else if (UIObjectBase::varcmp("CAT_ShowObjDisp3D", zVarName))
    {
        strcpy(pResultString, m_Use3DShader ? "1" : "0");
    }
    else if (UIObjectBase::varcmp("CAT_GetInitialTab", zVarName))
    {
        int visualTab = m_restoreVisualTab[m_Mode];
        Sprintf(pResultString, "%d", visualTab);
        SetCurrentTab(visualTab);
    }
    else if (UIObjectBase::varcmp("CAT_SelectedTab", zVarName))
    {
        Sprintf(pResultString, "%d", m_CurrentTab);
    }
    else if (UIObjectBase::varcmp("CAT_SelectedCell", zVarName))
    {
        strcpy(pResultString, "0");
    }
    else if (UIObjectBase::varcmp("CAT_MotiveBoxCount", zVarName))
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
    else if (UIObjectBase::varcmp("CAT_UseFirstInfoLine", zVarName))
    {
        bool bUseLine = false;
        if (GetCurrentItem() && GetCurrentItem()->GetNumInfoLines() > 0)
        {
            bUseLine = true;
        }
        strcpy(pResultString, bUseLine ? "1" : "0");
    }
    else if (UIObjectBase::varcmp("CAT_UseSecondInfoLine", zVarName))
    {
        bool bUseLine = false;
        if (GetCurrentItem() && GetCurrentItem()->GetNumInfoLines() > 1)
        {
            bUseLine = true;
        }
        strcpy(pResultString, bUseLine ? "1" : "0");
    }
    else if (!strncmp("CAT_UseMotiveText", zVarName, 17))
    {
        unsigned int index = 0;
        int scanresult = Sscanf(zVarName, "CAT_UseMotiveText%d", &index);
        if (scanresult != 1)
        {
            return NULL;
        }

        if (index >= kMotiveBoxCount || !m_MotiveValues[index])
        {
            strcpy(pResultString, "0");
        }
        else
        {
            strcpy(pResultString, UISimulatorSupport::IsSkillCatalogRating(m_MotiveIDs[index]) ? "0" : "1");
        }
    }
    else if (UIObjectBase::varcmp("CAT_UseGridBuyAni", zVarName))
    {
        strcpy(pResultString, "0");
    }
    else if (UIObjectBase::varcmp("CAT_TotInv", zVarName))
    {
        Sprintf(pResultString, "%d", m_InventoryManager.GetCount(m_CurrentTab));
    }
    else if (UIObjectBase::varcmp("CAT_NewInv", zVarName))
    {
        strcpy(pResultString, "1");
    }
    else if (UIObjectBase::varcmp("CAT_Count", zVarName))
    {
        char* unavString = GetCountList();
        if (unavString)
        {
            SimsAptFreeFunc(pResultString);
            pResultString = unavString;
            strlen(unavString);
        }
    }
    else if (UIObjectBase::varcmp("CAT_FlowForward", zVarName))
    {
        strcpy(pResultString, m_bFlashFlowForward ? "1" : "0");
    }
    else if (UIObjectBase::varcmp("CAT_UnavInv", zVarName))
    {
        char* unavString = GetUnavailableList();
        if (unavString)
        {
            SimsAptFreeFunc(pResultString);
            pResultString = unavString;
            strlen(unavString);
        }
    }
    else if (UIObjectBase::varcmp(zVarName, "CAT_ItemCount"))
    {
        UIInventoryItem* item = GetCurrentItem();
        if (item)
        {
            E_ASSERT(item->GetCount());
        }
        Sprintf(pResultString, "%d", -1);
    }
#if defined(EA_PLATFORM_REVOLUTION)
    else if (UIObjectBase::varcmp("CAT_IsAcceptButtonVisible", zVarName))
    {
        bool bFound = false;
        if (GetCurrentItem() && GetCurrentItem()->GetItem())
        {
            if (GetCurrentItem()->GetItem()->IsEatFromInventory() || GetCurrentItem()->GetItem()->IsPutInHand() ||
                (IsItemChoosable(GetCurrentItem()) && GetCurrentItem()->GetItem()->IsCultivatable()) ||
                (GetCurrentItem()->GetItem()->IsClothing() && GetCurrentItem()->GetItem()->GetClothingItem() &&
                 m_simMale == GetCurrentItem()->GetItem()->GetClothingItem()->IsMale()) ||
                GetCurrentItem()->GetItem()->GetSelector())
            {
                bFound = true;
            }
        }
        strcpy(pResultString, bFound ? "1" : "0");
    }
#endif

    E_ASSERT(strlen(pResultString) < kReturnStringSize);
    return pResultString;
}

unsigned short* NV5Target::GetLocalizable(const char* zVarName)
{
    unsigned short widestring[kLocalizableStringSize] = { 0 };

    if (UIObjectBase::varcmp("CAT_TabName", zVarName))
    {
        ewcscpy(widestring, _globals.GetPDAString(NV5Tabs[m_CurrentTab].newUIString));
    }
    else if (UIObjectBase::varcmp("CAT_ScreenTitle", zVarName))
    {
        ewcscpy(widestring, _globals.GetPDAString("header_family_inventory"));
    }
    else if (UIObjectBase::varcmp("CAT_ObjName", zVarName))
    {
        UIInventoryItem* pItem = GetCurrentItem();
        if (!pItem)
        {
            return NULL;
        }
        pItem->GetItem()->GetName(widestring);
    }
    else if (UIObjectBase::varcmp("CAT_ObjDescription", zVarName))
    {
        UIInventoryItem* pItem = GetCurrentItem();
        if (!pItem)
        {
            return NULL;
        }
        pItem->GetItem()->GetDesc(widestring);
    }
    else if (UIObjectBase::varcmp("CAT_ObjInfo1", zVarName))
    {
        if (GetCurrentItem())
        {
            GetCurrentItem()->GetInfoLine(widestring, 1);
        }
    }
    else if (UIObjectBase::varcmp("CAT_ObjInfo2", zVarName))
    {
        if (GetCurrentItem())
        {
            GetCurrentItem()->GetInfoLine(widestring, 2);
        }
    }
    else if (!strncmp("CAT_MotiveValue", zVarName, 15))
    {
        unsigned int index = 0;
        int scanresult = Sscanf(zVarName, "CAT_MotiveValue%d", &index);
        if (scanresult != 1 || index >= kMotiveBoxCount || !m_MotiveValues[index] ||
            UISimulatorSupport::IsSkillCatalogRating(m_MotiveIDs[index]))
        {
            return NULL;
        }
        UIObjectBase::makeNumberString(m_MotiveValues[index], widestring);
    }
    else if (UIObjectBase::varcmp(CAT_XCallout, zVarName))
    {
        if (GetCurrentItem() && GetCurrentItem()->GetItem())
        {
            if (GetCurrentItem()->GetItem()->IsPutInHand())
            {
                if (!m_simOnWater)
                {
                    ewcscpy(widestring, _globals.GetPDAString(CALLOUT_TEXT_ID("put_in_hand")));
                }
            }
            else if (GetCurrentItem()->GetItem()->IsEatFromInventory())
            {
                if (!m_simOnWater)
                {
                    ewcscpy(widestring, _globals.GetPDAString(CALLOUT_TEXT_ID("eat")));
                }
            }
            else if (IsItemChoosable(GetCurrentItem()) && GetCurrentItem()->GetItem()->IsCultivatable())
            {
                ewcscpy(widestring, _globals.GetPDAString(CALLOUT_TEXT_ID("plant")));
            }
            else if (GetCurrentItem()->GetItem()->IsClothing() && GetCurrentItem()->GetItem()->GetClothingItem() &&
                     GetCurrentItem()->GetItem()->GetClothingItem()->IsMale() == m_simMale)
            {
                ewcscpy(widestring, _globals.GetPDAString(CALLOUT_TEXT_ID("wear")));
            }
            else if (GetCurrentItem()->GetItem()->GetSelector())
            {
                ewcscpy(widestring, _globals.GetPDAString(CALLOUT_TEXT_ID("place")));
            }
        }

        if (m_Mode == NV5_Mode_Cultivatable && ewcslen(widestring))
        {
            ewcscpy(widestring, _globals.GetPDAString(CALLOUT_TEXT_ID("plant")));
        }
    }
    else
    {
        return NULL;
    }

    E_ASSERT(ewcslen(widestring) < kLocalizableStringSize);
    UIQDTarget::UIQDSubstitutionStrings(widestring);
    E_ASSERT(ewcslen(widestring) < kLocalizableStringSize);

    unsigned short* pResultString = (unsigned short*)SimsAptMalloc((ewcslen(widestring) + 1) * sizeof(*pResultString));
    ewcscpy(pResultString, widestring);
    return pResultString;
}

void NV5Target::Update()
{
    m_InteractorManager.Update();
#if defined(EA_PLATFORM_REVOLUTION)
    if (!_globals.Cheats.m_StopReadingDPD && ReadControllerCursorPosition(_pCtrlMan))
    {
        EVec2 dummy(0.0f);
        m_CursorTracker.Update(dummy, m_CursorPoint, dummy, false, m_CurrentControllerCursorPosXY);
        m_WiiMoteToGridInteractor.FindKeyByCursorIntersection(m_CursorPoint);
    }
#endif
    m_FireMarshall.LaunchWarnings();
}

bool NV5Target::end_dialog(bool bAccepted, bool skipBackToGame)
{
    m_ReturnGUID = 0;
    m_ReturnInventoryIndex = 0;
    m_ReturnInventoryTokenId = 0;

    if (GetCurrentItem() && bAccepted && IsItemChoosable(GetCurrentItem()))
    {
        if (m_Mode == NV5_Mode_Cultivatable)
        {
            m_ReturnInventoryTokenId = GetCurrentItem()->GetInventoryItem()->GetToken()->ID;
        }
        else
        {
            m_ReturnGUID = GetCurrentItem()->GetItem()->GetSelector()->GetGUID();
            m_ReturnInventoryIndex = GetCurrentItem()->GetSimulatorIndex();
        }
    }

#if defined(EA_PLATFORM_REVOLUTION)
    if (_gd.m_pH2DTarget && _gd.m_pH2DTarget->IsHudReturnPending())
    {
        _gd.m_pH2DTarget->SetHudReturnPending(false);
    }
#endif

    switch (m_Mode)
    {
        case NV5_Mode_Pause_Menu:
        default:
            if (skipBackToGame)
            {
                AptViewer_CallFunction("hideBlackPoly", NULL, NULL, 0, NULL);
                StateMachineFlow::SetFlowRequest(StateMachineFlow::GAMESTATE_HUD);
            }
            else
            {
                StateMachineFlow::SetFlowRequest(StateMachineFlow::GAMESTATE_PAUSE_MENU);
            }
            break;

        case NV5_Mode_FastTools_Menu:
            AptViewer_CallFunction("hideBlackPoly", NULL, NULL, 0, NULL);
            StateMachineFlow::SetFlowRequest(StateMachineFlow::GAMESTATE_HUD);
            break;
        case NV5_Mode_Give_Social:
        case NV5_Mode_Cultivatable:
            cXObject::SetOverrideDialogReturnCode(kFalseComplete);
            AptViewer_CallFunction("hideBlackPoly", NULL, NULL, 0, NULL);
            StateMachineFlow::SetFlowRequest(StateMachineFlow::GAMESTATE_HUD);
            break;
    }

    return true;
}

void NV5Target::UpdatedSelectedItemInfo()
{
    UISimulatorSupport::UICatalogItemBase* pItem = NULL;

    if (GetCurrentItem())
    {
        pItem = GetCurrentItem()->GetItem();
    }

    m_Use3DShader = false;
    unsigned int resid = 0;
    if (pItem)
    {
        ObjectDefinition info;
        if (pItem->Get3DShader(&info))
        {
            m_Use3DShader = true;
            Install3DObject("CAT_ObjDisp3D", info.characterID, info.modelID, info.animationID, 0);
        }
        else if (!pItem->GetBigShader(&resid))
        {
            resid = pItem->GetSmallShader();
        }
    }

    if (resid == 0)
    {
        resid = get_blank_shader_id();
    }
    Install2DObject(CAT_ObjDisp2D, resid, 0);

    memset(m_MotiveValues, 0, sizeof(m_MotiveValues));
    memset(m_MotiveIDs, 0, sizeof(m_MotiveIDs));
    if (pItem)
    {
        pItem->GetMotives(m_MotiveValues, m_MotiveIDs);
    }

    for (int i = 0; i < kMotiveBoxCount; i++)
    {
        resid = 0;
        if (m_MotiveValues[i])
        {
            resid = UISimulatorSupport::MotiveShaderIDs[m_MotiveIDs[i]];
        }
        else
        {
            resid = get_blank_shader_id();
        }
        if (resid == 0)
        {
            resid = get_blank_shader_id();
        }
        Install2DObject(m_MotiveShaderTable[i], resid, 0);
    }
}

void NV5Target::NV5VisibilityCallFunction(bool bShow, bool bFlowForward)
{
    m_bFlashFlowForward = bFlowForward;
    if (bShow)
    {
        m_CurrentCellIndex = 0;
        UpdatedSelectedItemInfo();

#if defined(EA_PLATFORM_REVOLUTION)
        if (!_globals.Cheats.m_StopReadingDPD)
        {
            CURTarget::Instance()->AddVisibilityRef(m_CURRefID, "NV5Target::NV5VisibilityCallFunction Show");
            CURTarget::Instance()->SetCursorState(CURTarget::kCursorState_Arrow);
        }
#else
        CURTarget::Instance()->DelVisibilityRef(m_CURRefID, "NV5Target::NV5VisibilityCallFunction Show");
#endif

        AptViewer_CallFunction("catShow", NULL, NULL, 0, NULL);
    }
    else
    {
        m_InteractorManager.Initialize();
        if (m_Use3DShader)
        {
            UnInstall3DObject("CAT_ObjDisp3D");
        }

#if defined(EA_PLATFORM_REVOLUTION)
        if (!_globals.Cheats.m_StopReadingDPD)
        {
            CURTarget::Instance()->DelVisibilityRef(m_CURRefID, "NV5Target::NV5VisibilityCallFunction Show");
        }
#else
        CURTarget::Instance()->AddVisibilityRef(m_CURRefID, "NV5Target::NV5VisibilityCallFunction Show");
#endif
        AptViewer_CallFunction("catHide", NULL, NULL, 0, NULL);
    }
}

void NV5Target::ExitBBHMode()
{
    m_InventoryManager.RebuildAll();
    NV5VisibilityCallFunction(true, false);
    UISimulatorSupport::play_sound(kSample_ui_close);
}

char* NV5Target::GetUnavailableList()
{
    if (m_Mode == NV5_Mode_Pause_Menu || m_Mode == NV5_Mode_FastTools_Menu)
    {
        return NULL;
    }

    int tabSize = m_InventoryManager.GetCount(m_CurrentTab);
    if (tabSize == 0)
    {
        return NULL;
    }

    char* retData = (char*)SimsAptMalloc(tabSize * 4 + 1);
    strcpy(retData, "");
    char* retInsert = retData;

    for (int i = 0; i < tabSize; i++)
    {
        UIInventoryItem* item = m_InventoryManager.GetItem(m_CurrentTab, i);
        if (IsItemChoosable(item))
        {
            continue;
        }

        if (i < 10)
        {
            Sprintf(retInsert, "0%d,", i);
        }
        else
        {
            Sprintf(retInsert, "%d,", i);
        }
        retInsert += strlen(retInsert);
    }

    return retData;
}

char* NV5Target::GetCountList()
{
    int tabSize = m_InventoryManager.GetCount(m_CurrentTab);
    if (tabSize == 0)
    {
        return NULL;
    }

    char* retData = (char*)SimsAptMalloc(tabSize * 5 + 1);
    strcpy(retData, "");
    char* retInsert = retData;

    for (int i = 0; i < tabSize; i++)
    {
        UIInventoryItem* item = m_InventoryManager.GetItem(m_CurrentTab, i);
        int count = item->GetCount();
        if (count < 1)
        {
            count = 1;
        }
        if (m_CurrentTab == NV5_Clothing_Tab && count < 2)
        {
            count = -1;
        }

        Sprintf(retInsert, "%d,", count);
        retInsert += strlen(retInsert);
    }

    return retData;
}

void NV5Target::RemoveItem(UIInventoryItem* item)
{
    UIInventoryItem* test = GetCurrentItem();
    if (test == item)
    {
        m_InventoryManager.RemoveItem(m_CurrentTab, m_CurrentCellIndex);
        m_FireMarshall.UpdateFireCode();
    }
}

UIInventoryItem* NV5Target::GetCurrentItem() { return m_InventoryManager.GetItem(m_CurrentTab, m_CurrentCellIndex); }

void NV5Target::SetCurrentTab(int tab) { m_CurrentTab = (NV5_InventoryTabEnum)NV5VisibilityTable[m_Mode][tab]; }

bool NV5Target::IsItemChoosable(UIInventoryItem* item)
{
    if (item)
    {
        switch (m_Mode)
        {
            case NV5_Mode_Pause_Menu:
            default:
                return item->GetItem()->GetSelector() != NULL;
            case NV5_Mode_Give_Social:
                return item->GetItem()->IsCarriable();
            case NV5_Mode_Cultivatable:
                return item->GetItem()->IsCultivatable();
        }
    }

    return false;
}

int NV5Target::GetNumTabs() { return NV5NumTabs[GetMode()]; }

void NV5Target::InstallCurrentTabShaders()
{
    for (int i = 0; i < kNumTabIcons; i++)
    {
        int shaderIndex = NV5VisibilityTable[m_Mode][i];
        if (shaderIndex >= 0)
        {
            if (m_CurrentTab == shaderIndex)
            {
                Install2DObject(m_TabShaderTable[i], NV5Tabs[shaderIndex].highlightShader, 0);
            }
            else
            {
                Install2DObject(m_TabShaderTable[i], NV5Tabs[shaderIndex].defaultShader, 0);
            }
        }
        else
        {
            Install2DObject(m_TabShaderTable[i], get_blank_shader_id(), 0);
        }
    }
}

void NV5Target::HighlightTab(NV5_InventoryTabEnum pHighlightedTab)
{
    for (int i = 0; i < kNumTabIcons; i++)
    {
        int shaderIndex = NV5VisibilityTable[m_Mode][i];
        if (shaderIndex >= 0)
        {
            if (pHighlightedTab == shaderIndex)
            {
                Install2DObject(m_TabShaderTable[i], NV5Tabs[shaderIndex].highlightShader, 0);
            }
            else
            {
                Install2DObject(m_TabShaderTable[i], NV5Tabs[shaderIndex].defaultShader, 0);
            }
        }
        else
        {
            Install2DObject(m_TabShaderTable[i], get_blank_shader_id(), 0);
        }
    }
}

bool NV5Target::AddObject(cXObject* obj)
{
    if (m_InventoryManager.AddObject(obj))
    {
        m_FireMarshall.UpdateFireCode();
        return true;
    }
    return false;
}

bool NV5Target::FlashScreenReady()
{
    UIScreenManager* pUISM = _globals.m_pUIScreenManager;
    if (pUISM->IsScreenManaged(UIScreenID_InventoryScreen))
        return false;
    if (pUISM->IsScreenManaged(UIScreenID_BuildBuyHUD))
    {
        return false;
    }
    return true;
}

static const int kTreePerformInventoryAction = 0x20A0;

enum InventoryAction
{
    kInventoryActionPutInHand = 0,
    kInventoryActionEat = 1
};

void NV5Target::DoEatFromInventory(UIInventoryItem* pUIInventoryItem)
{
    if (!_globals._pSelectedSim)
    {
        return;
    }
    if (!pUIInventoryItem)
    {
        return;
    }

    Behavior* beh = _globals._pSelectedSim->GetBehavior();
    short params[kNumNodeParams] = { kInventoryActionEat, pUIInventoryItem->GetInventoryItem()->GetID(), 0, 0 };
    _globals._pSelectedSim->RunCheckTree(beh, _globals._pSelectedSim->GetID(), kTreePerformInventoryAction, params);
}

void NV5Target::DoPutInHand(UIInventoryItem* pUIInventoryItem)
{
    if (!_globals._pSelectedSim)
    {
        return;
    }
    if (!pUIInventoryItem)
    {
        return;
    }

    Behavior* beh = _globals._pSelectedSim->GetBehavior();
    short params[kNumNodeParams] = { kInventoryActionPutInHand, pUIInventoryItem->GetInventoryItem()->GetID(), 0, 0 };
    _globals._pSelectedSim->RunCheckTree(beh, _globals._pSelectedSim->GetID(), kTreePerformInventoryAction, params);
}

bool NV5Target::DoWearFromInventory(UIInventoryItem* pUIInventoryItem)
{
    bool rc = true;
    if (_globals._pSelectedSim && pUIInventoryItem && pUIInventoryItem->GetItem())
    {
        ClothingItem* pClothingItem = pUIInventoryItem->GetItem()->GetClothingItem();
        if (pClothingItem)
        {
            InventoryItems* pInventory = UISimulatorSupport::GetInventoryFromCurrentFamily();
            if (pInventory)
            {
                bool occured = pInventory->PutOnClothingItem(_globals._pSelectedSim->GetNeighborID(), pClothingItem);
                if (!occured)
                {
                    UIAUDIO::Instance()->PlaySound(kSample_ui_error);
                    rc = false;
                }
            }
        }
    }

    return rc;
}
