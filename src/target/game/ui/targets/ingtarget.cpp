#include "target/game/ui/targets/ingtarget.h"
#include "target/game/ui/targets/tsupport.h"
#include "target/game/simulator/utility/srand.h"
#include "target/game/simulator/core/ingredientmanager.h"
#include "target/game/simulator/core/inventory.h"
#include "target/game/simulator/core/inventoryitem.h"
#include "target/game/simulator/core/inventory_tokens.h"
#include "target/game/global.h"
#include "target/game/gamedata.h"
#include "target/game/ui/core/uiscreenmanager.h"
#include "target/game/ui/core/uiqd.h"
#include "common/base/core/wcharutil.h"
#include "target/game/optionsrecon.h"
#include "common/engine/utility/e_vibrate.h"
#include "target/game/aptviewer.h"
#include "target/game/ui/core/uidb.h"
#include "target/game/aptauxpceorgl.h"
#include "target/game/ui/core/uisupport.h"
#include "target/game/ui/targets/uisimulatorsupport.h"
#include "common/engine/core/e_engine.h"
#include "target/game/simulator/utility/bstring2.h"
#include "common/base/stdio/ea_printf.h"
#include "target/game/assets/samples.h"
#include "target/game/assets/shaders.h"

static const float kINGDialogTimeout = 600.0f;
int INGTarget::m_sRefrigeratorLevel = 0;
int INGTarget::m_sNumberOfItemsToTransfer = 1;
static const char* const INGTargetName = "INGTarget";
static const char* const ING_SndTabChanged = "ING_SndTabChanged";
static const char* const ING_SndBrowse = "ING_SndBrowse";
static const char* const ING_SndError = "ING_SndError";
static const char* const ING_SndSelect = "ING_SndSelect";
static const char* const ING_SndUnselect = "ING_SndUnselect";
static const char* const ING_SndMix = "ING_SndMix";
const char* const ING_SndCancel = "ING_SndCancel";
char* const INGTarget::ING_HelpBodyIDs[] = { "fc_help_summary_body", "fc_help_body" };
const size_t INGTarget::ING_helpcount = sizeof(ING_HelpBodyIDs) / sizeof(ING_HelpBodyIDs[0]);

RefrigeratorIngredient::RefrigeratorIngredient()
{
    m_pIngredient = NULL;
    m_FromInventory = false;
    m_CountInFridge = 0;
    m_CountOnPlate = 0;
}

void RefrigeratorIngredient::GetName(unsigned short* output)
{
    ELocString name;
    if (!m_pIngredient || !output)
    {
        return;
    }
    if (m_pIngredient->GetName(name))
    {
        ewcscpy(output, name.c_str());
    }
}

void RefrigeratorIngredient::GetDescription(unsigned short* output)
{
    ELocString desc;
    if (!m_pIngredient || !output)
    {
        return;
    }
    if (m_pIngredient->GetDescription(desc))
    {
        ewcscpy(output, desc.c_str());
    }
}

void RefrigeratorIngredient::GetCostString(unsigned short* output, int a, bool b)
{
    if (!m_pIngredient || !output)
    {
        return;
    }

    if (m_pIngredient->m_Cost != 0)
    {
        size_t len = 0;
        if (!AvailableForMeal(a, b))
        {
            len = ewcslen(UISimulatorSupport::COLOR_RedText);
            ewcscpy(output, UISimulatorSupport::COLOR_RedText);
        }
        UIObjectBase::makeMoneyString(m_pIngredient->m_Cost * INGTarget::GetMealMultiplier(), output + len, true);
    }
}

const unsigned short* RefrigeratorIngredient::GetPriceLabel() { return _globals.GetNewUIString("fc_price", NULL); }

void RefrigeratorIngredient::GetMotLabel(unsigned short* output, int which)
{
    if (!m_pIngredient || !output)
    {
        return;
    }

    const char* label;
    switch (which)
    {
        case kMotiveUnknown0:
        case kMotiveEnergy:
        default:
            label = "energy";
            break;
        case kMotiveHunger:
            label = "hunger";
            break;
        case kMotiveBladder:
            label = "bladder";
            break;
    }

    ewcscpy(output, _globals.GetNewUIString(label, NULL));
}

void RefrigeratorIngredient::GetMotValue(unsigned short* output, int which)
{
    if (!m_pIngredient || !output)
    {
        return;
    }

    UIObjectBase::makeNumberString(GetMotValueInt(which), output);
}

int RefrigeratorIngredient::GetMotValueInt(int which)
{
    switch (which)
    {
        case kMotiveUnknown0:
        case kMotiveEnergy:
        default:
            return m_pIngredient->m_EnergyModifier;
        case kMotiveHunger:
            return m_pIngredient->m_HungerModifier;
        case kMotiveBladder:
            return m_pIngredient->m_BladderModifier;
    }
}

CatalogRating RefrigeratorIngredient::GetMotCatalogRating(int which)
{
    switch (which)
    {
        case kMotiveUnknown0:
        case kMotiveEnergy:
        default:
            return kCatalogRatingEnergy;
        case kMotiveHunger:
            return kCatalogRatingHunger;
        case kMotiveBladder:
            return kCatalogRatingBladder;
    }
}

unsigned int RefrigeratorIngredient::GetShader()
{
    if (m_pIngredient && m_pIngredient->GetSmallShaderSymbol())
    {
        return m_pIngredient->GetSmallShaderSymbol();
    }
    return kShader_empty;
}

unsigned int RefrigeratorIngredient::GetLargeShader()
{
    if (m_pIngredient && m_pIngredient->GetLargeShaderSymbol())
    {
        return m_pIngredient->GetLargeShaderSymbol();
    }
    return kShader_empty;
}

int RefrigeratorIngredient::GetCount()
{
    if (!m_pIngredient || !m_FromInventory)
    {
        return -1;
    }
    return m_CountInFridge;
}

void RefrigeratorIngredient::ConsumeForMeal(int& plateCost)
{
    if (m_FromInventory)
    {
        InventoryItems* pInventory = UISimulatorSupport::GetInventoryFromCurrentFamily();
        if (pInventory)
        {
            pInventory->RemoveTokenItem(m_pIngredient->m_ID, m_CountOnPlate);
        }
        return;
    }

    int cost = 0;
    if (m_pIngredient)
    {
        cost = m_CountOnPlate * m_pIngredient->m_Cost;
    }
    plateCost -= cost;
}

bool RefrigeratorIngredient::MoveToPlate(int& plateCost)
{
    if (!AvailableForMeal(plateCost, false))
    {
        return false;
    }

    m_CountInFridge -= INGTarget::GetMealMultiplier();
    m_CountOnPlate += INGTarget::GetMealMultiplier();

    if (!m_FromInventory && m_pIngredient)
    {
        plateCost += m_pIngredient->m_Cost * INGTarget::GetMealMultiplier();
    }

    return true;
}

bool RefrigeratorIngredient::MoveToFridge(int& plateCost)
{
    if (m_CountOnPlate < INGTarget::GetMealMultiplier() || !m_pIngredient)
    {
        return false;
    }

    m_CountInFridge += INGTarget::GetMealMultiplier();
    m_CountOnPlate -= INGTarget::GetMealMultiplier();

    if (!m_FromInventory)
    {
        plateCost -= m_pIngredient->m_Cost * INGTarget::GetMealMultiplier();
    }

    return true;
}

bool RefrigeratorIngredient::AvailableForMeal(int a, bool b)
{
    if (!m_pIngredient || (m_CountOnPlate > 0 && !b))
    {
        return false;
    }

    if (m_FromInventory)
    {
        return m_CountInFridge >= INGTarget::GetMealMultiplier();
    }

    return true;
}

bool RefrigeratorIngredient::AvailableOnPlate()
{
    if (!m_pIngredient || m_CountOnPlate <= 0)
    {
        return false;
    }
    return true;
}

IngredientToken* RefrigeratorIngredient::GetIngredient() { return (IngredientToken*)m_pIngredient; }

void RefrigeratorIngredient::Initialize(const IngredientToken* pIngredient)
{
    if (!pIngredient)
    {
        return;
    }

    InventoryItems* pInventory = UISimulatorSupport::GetInventoryFromCurrentFamily();
    if (!pInventory)
    {
        return;
    }

    m_pIngredient = pIngredient;
    if (pIngredient->m_Cost != 0)
    {
        m_FromInventory = false;
        m_CountInFridge = -1;
        return;
    }

    m_FromInventory = true;
    m_CountInFridge = 0;

    int index = pInventory->GetTokenItemIndex(pIngredient->m_ID);
    if (index >= 0)
    {
        InventoryItem* pItem = pInventory->GetItem(index);
        if (pItem)
        {
            m_CountInFridge = pItem->GetCount();
        }
    }
}

int RefrigeratorTab::GetCount() { return m_UsedCellCount; }

RefrigeratorIngredient* RefrigeratorTab::GetItem(int i)
{
    if (i >= m_UsedCellCount || i < 0)
    {
        return NULL;
    }
    return &m_Ingredients[i];
}

void RefrigeratorTab::Initialize(const IngredientType* ingredientType)
{
    m_pIngredientType = ingredientType;
    m_UsedCellCount = 0;
}

void RefrigeratorTab::AddIngredient(const IngredientToken* pIngredient)
{
    if (m_UsedCellCount < kMaxCells)
    {
        int index = m_UsedCellCount++;
        m_Ingredients[index].Initialize(pIngredient);
    }
}

unsigned int RefrigeratorTab::GetShader(bool selected)
{
    if (m_pIngredientType)
    {
        if (selected)
        {
            if (m_pIngredientType->m_IconID)
            {
                return m_pIngredientType->m_IconID;
            }
        }
        else if (m_pIngredientType->m_UnselectedIconID)
        {
            return m_pIngredientType->m_UnselectedIconID;
        }
    }

    return kShader_empty;
}

void RefrigeratorTab::GetName(unsigned short* output)
{
    if (m_pIngredientType)
    {
        ewcscpy(output, m_pIngredientType->m_Name);
    }
}

RefrigeratorIngredient* RefrigeratorManager::GetItem(int tab, int item)
{
    if (tab >= kNumTabs)
    {
        return NULL;
    }
    return m_IngredientTabs[tab].GetItem(item);
}

void RefrigeratorManager::Initialize(int)
{
    IngredientManager* pIngredientManager = GetIngredientManager();
    if (!pIngredientManager)
    {
        return;
    }

    const IngredientType* types[kNumTabs];
    pIngredientManager->GetIngredientTypes(types, kNumTabs);
    for (int tabIndex = 0; tabIndex < kNumTabs; tabIndex++)
    {
        m_IngredientTabs[GetTabIndexFromIngID(types[tabIndex]->m_ID)].Initialize(types[tabIndex]);
    }

    InventoryItems* pInventory = UISimulatorSupport::GetInventoryFromCurrentFamily();
    int allCount = pInventory->CountItems();
    for (int i = 0; i < allCount; i++)
    {
        InventoryItem* pItem = pInventory->GetItem(i);
        bool skip = false;
        if (pItem->GetCategory() == InventoryItem::kCategoryToken && pItem->GetToken() == NULL)
        {
            skip = true;
        }

        if (skip || !pItem->IsFood())
        {
            continue;
        }

        const InventoryTokens* pToken = pItem->GetToken();
        if (!pToken || pToken->FCS_ID == 0)
        {
            continue;
        }

        const IngredientToken* pIngredient = pIngredientManager->FindIngredientToken(pToken->FCS_ID);
        if (!pIngredient)
        {
            continue;
        }

        int tab = GetTabFromIng(pIngredient);
        if (tab >= 0)
        {
            m_IngredientTabs[tab].AddIngredient(pIngredient);
        }
    }
}

RefrigeratorTab* RefrigeratorManager::GetTab(int i)
{
    if (i < 0 || i >= kNumTabs)
    {
        return NULL;
    }
    return &m_IngredientTabs[i];
}

int RefrigeratorManager::GetTabFromIng(const IngredientToken* pIng)
{
    if (!pIng || !pIng->m_Type)
    {
        return -1;
    }
    return GetTabIndexFromIngID(pIng->m_Type->m_ID);
}

int RefrigeratorManager::GetTabIndexFromIngID(int id)
{
    int tab = id - 1;
    if (tab < 0 || tab >= kNumTabs)
    {
        return -1;
    }
    return tab;
}

PlateManager::PlateManager()
{
    for (int i = 0; i < kMaxIngredients; i++)
    {
        m_Ingredients[i] = NULL;
    }

    m_PlateCost = 0;
}

bool PlateManager::AddIngredient(RefrigeratorIngredient* pIng, int index)
{
    if (index < 0 || index >= kMaxIngredients || !pIng || !pIng->AvailableForMeal(m_PlateCost, false))
    {
        return false;
    }

    if (m_Ingredients[index] && m_Ingredients[index]->AvailableOnPlate())
    {
        m_Ingredients[index]->MoveToFridge(m_PlateCost);
    }

    m_Ingredients[index] = pIng;
    pIng->MoveToPlate(m_PlateCost);
    return true;
}

bool PlateManager::RemoveIngredient(RefrigeratorIngredient* pIng, int index)
{
    if (!pIng || !pIng->AvailableOnPlate() || index < 0 || index >= kMaxIngredients)
    {
        return false;
    }

    m_Ingredients[index] = NULL;
    pIng->MoveToFridge(m_PlateCost);
    return true;
}

void PlateManager::ReturnIngredients()
{
    for (int i = 0; i < kMaxIngredients; i++)
    {
        if (m_Ingredients[i])
        {
            m_Ingredients[i]->MoveToFridge(m_PlateCost);
            m_Ingredients[i] = NULL;
        }
    }
}

void PlateManager::ConsumeIngredients()
{
    for (int i = 0; i < kMaxIngredients; i++)
    {
        if (m_Ingredients[i])
        {
            m_Ingredients[i]->ConsumeForMeal(m_PlateCost);
            m_Ingredients[i] = NULL;
        }
    }
}

int PlateManager::GetMealCost() { return m_PlateCost; }

bool PlateManager::ReadyForMeal()
{
    for (int i = 0; i < kMaxIngredients; i++)
    {
        if (m_Ingredients[i])
        {
            return true;
        }
    }

    return false;
}

RefrigeratorIngredient* PlateManager::GetItem(int index) { return m_Ingredients[index]; }

IngredientToken* PlateManager::GetIngredient(int index)
{
    RefrigeratorIngredient* pIng = GetItem(index);
    if (!pIng)
    {
        return NULL;
    }
    return pIng->GetIngredient();
}

inline void add_attr(cXObject* pObj, int id, int value)
{
    if (value != 0)
    {
        pObj->SetAttr(id, (short)value + pObj->GetAttr(id));
    }
}

bool PlateManager::configure_object(short foodObjectID,
                                    const IngredientToken* ing1,
                                    const IngredientToken* ing2,
                                    const IngredientToken* ing3,
                                    const IngredientToken* ing4)
{
    IngredientManager* pIngredientManager = GetIngredientManager();
    if (!pIngredientManager || !GetObjectModule())
    {
        return false;
    }

    cXObject* pFoodObject = GetObjectModule()->GetObjectFromID(foodObjectID);
    if (!pFoodObject)
    {
        return false;
    }

    const IngredientToken* ingList[kMaxIngredients] = { ing1, ing2, ing3, ing4 };
    short ingTypeList[kMaxIngredients] = { 0, 0, 0, 0 };
    for (size_t i = 0; i < kMaxIngredients; i++)
    {
        if (ingList[i] && ingList[i]->m_Type)
        {
            ingTypeList[i] = ingList[i]->m_Type->m_ID;
        }
    }

    const FoodResult* pFoodResult =
        pIngredientManager->MixIngredients(ingTypeList[0], ingTypeList[1], ingTypeList[2], ingTypeList[3]);
    if (!pFoodResult)
    {
        return false;
    }

    pFoodObject->SetAttr(kFoodAttrUnpreppedName, pFoodResult->m_ID);
    pFoodObject->SetAttr(kFoodAttrHungerValue, 0);
    pFoodObject->SetAttr(kFoodAttrEnergyValue, 0);
    pFoodObject->SetAttr(kFoodAttrFunValue, 0);
    pFoodObject->SetAttr(kFoodAttrBladderValue, 0);
    pFoodObject->SetAttr(kFoodAttrNauseaValue, 0);
    pFoodObject->SetAttr(kFoodAttrAttractEffectValue, 0);
    pFoodObject->SetAttr(kFoodAttrRepulseEffectValue, 0);
    pFoodObject->SetAttr(kFoodAttrDiureticValue, 0);
    pFoodObject->SetAttr(kFoodAttrSkillBoostValue, 0);

    for (int i = 0; i < kMaxIngredients; i++)
    {
        if (ingList[i])
        {
            add_attr(pFoodObject, kFoodAttrHungerValue, ingList[i]->m_HungerModifier);
            add_attr(pFoodObject, kFoodAttrEnergyValue, ingList[i]->m_EnergyModifier);
            add_attr(pFoodObject, kFoodAttrFunValue, ingList[i]->m_FunModifier);
            add_attr(pFoodObject, kFoodAttrBladderValue, ingList[i]->m_BladderModifier);
            add_attr(pFoodObject, kFoodAttrNauseaValue, ingList[i]->m_NauseaEffect);
            add_attr(pFoodObject, kFoodAttrAttractEffectValue, ingList[i]->m_AphrodesiacEffect);
            add_attr(pFoodObject, kFoodAttrRepulseEffectValue, ingList[i]->m_FoodComaEffect);
            add_attr(pFoodObject, kFoodAttrDiureticValue, ingList[i]->m_DiureticEffect);
            add_attr(pFoodObject, kFoodAttrSkillBoostValue, ingList[i]->m_HealthyEffect);
        }
    }

    pFoodObject->SetAttr(kFoodAttrUnpreppedGraphicState, pFoodResult->m_UnpreppedGS);
    pFoodObject->SetAttr(kFoodAttrCounterPrepGraphicState, pFoodResult->m_PrepCounterGS);
    pFoodObject->SetAttr(kFoodAttrOvenPrepGraphicState, pFoodResult->m_PrepProcessorGS);
    pFoodObject->SetAttr(kFoodAttrUnpreppedCookedGraphicState, pFoodResult->m_UnprepCookedGS);
    pFoodObject->SetAttr(kFoodAttrCounterCookedGraphicState, pFoodResult->m_PrepCounterCookedGS);
    pFoodObject->SetAttr(kFoodAttrOvenCookedGraphicState, pFoodResult->m_PrepProcessorCookedGS);
    pFoodObject->SetAttr(kFoodAttrPrepLoops, pFoodResult->m_BlendedGS);

    return true;
}

int INGTarget::SetRefrigeratorLevel(int level)
{
    int result = m_sRefrigeratorLevel;
    m_sRefrigeratorLevel = level;
    return result;
}

int INGTarget::GetMealMultiplier() { return INGTarget::m_sNumberOfItemsToTransfer; }

INGTarget::INGTarget()
    : m_GridShaderTable("CAT_item%s", UISimulatorSupport::kNumCatalogGridCells, 2)
    , m_MixShaderTable("FCI_option_icon_%s", PlateManager::kMaxIngredients, 2)
    , m_TabShaderTable("CAT_TabIcon%s", RefrigeratorManager::kNumTabs, 1)
    , m_MotiveShaderTable("CAT_MotiveIcon%s", kNumMotiveIcons, 1)
    , m_DialogMode(kModeMixIngredients)
    , m_FoodObjectID(0)
    , m_filterId(0)
    , m_HelpIndex(0)
    , m_CurrentTabIndex(0)
    , m_CurrentCellIndex(0)
    , m_CurrentMixCellIndex(0)
    , m_RecipeState(0)
    , m_CURSecondaryRefId(0)
    , m_loadPending(true)
#if defined(EA_PLATFORM_REVOLUTION)
    , m_WiiMoteToGridInteractor(30, "fciSel", NULL, "catDeSelectAll")
    , m_CursorTracker(-30, SCREEN_WIDTH, -35, SCREEN_HEIGHT)
    , m_FCIRowIndex(0)
#endif
{
#if defined(EA_PLATFORM_REVOLUTION)
    m_CursorPoint = EVec2(0.0f);
    m_CursorTracker.SetEdgeFuzziness(8);
#endif

    UI_OBJECT_BASE_INIT(INGTarget, INGTargetName);

    m_timeoutOccured = false;
    m_nDialogTimer = kINGDialogTimeout;

    m_DialogMode = (ING_FoodCreationMode)UIDB::UIDBGetInt("ING_Mode");
    switch (m_DialogMode)
    {
        case kModeMixIngredients:
            m_sNumberOfItemsToTransfer = 1;
            break;
        case kModeMixIngredientsGroup:
            m_sNumberOfItemsToTransfer = kGroupMealMultiplier;
            break;
        case kModeViewIngredients:
        default:
            m_DialogMode = kModeMixIngredients;
            m_sNumberOfItemsToTransfer = 1;
            break;
    }

    m_FoodObjectID = UIDB::UIDBGetInt("ING_FoodID");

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
    InstallGetVariableCommand("CAT_Count");
    InstallGetVariableCommand("CAT_TotInv");
    InstallGetVariableCommand("CAT_NewInv");
    InstallGetVariableCommand("CAT_UnavInv");
    InstallGetVariableCommand("FCI_exists");
    InstallGetVariableCommand("MMU_exists");
    InstallGetVariableCommand("FCI_hilite");
    InstallGetVariableCommand("FCI_showDone");
    InstallGetVariableCommand("FCI_count");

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
    InstallSetVariableCommand("FCI_Choice");
    InstallSetVariableCommand("FCI_Remove");
    InstallSetVariableCommand("FCI_GoRecipe");
    InstallSetVariableCommand("FCI_HideCallback");
    InstallSetVariableCommand("FCI_RefreshCallback");
    InstallSetVariableCommand("FCI_ShowCallback");
#if defined(EA_PLATFORM_REVOLUTION)
    InstallSetVariableCommand("FCI_rgKey");
    InstallSetVariableCommand("FCI_Rollover");
    InstallSetVariableCommand("FCI_RowOffset");
    InstallSetVariableCommand("CAT_rgKey");
    InstallSetVariableCommand("CAT_Rollover");
    InstallSetVariableCommand("CAT_HoverTab");
    InstallSetVariableCommand("CAT_SetMaxItems");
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
    InstallGetLocalizableCommand("CAT_Money");
    InstallGetLocalizableCommand("CAT_Points");
    InstallGetLocalizableCommand("CAT_XCallout");
    InstallGetLocalizableCommand("FCI_option_00");
    InstallGetLocalizableCommand("FCI_option_01");
    InstallGetLocalizableCommand("FCI_option_02");
    InstallGetLocalizableCommand("FCI_option_03");
    InstallGetLocalizableCommand("FCI_price_00");
    InstallGetLocalizableCommand("FCI_price_01");
    InstallGetLocalizableCommand("FCI_price_02");
    InstallGetLocalizableCommand("FCI_price_03");
    InstallGetLocalizableCommand("FCI_pricetotal");

    InstallAudio("CAT_SND_TAB_CHNG", kSample_ui_panel_scroll);
    InstallAudio("CAT_SND_BROWSE", kSample_ui_browse);
    InstallAudio("CAT_SND_SEL", kSample_ui_select);
    InstallAudio("CAT_SND_CANCEL", kSample_ui_cancel);
    InstallAudio("FCI_SndOpen", kSample_ui_open_sub);
    InstallAudio("FCI_SndClose", kSample_ui_close_sub);
    InstallAudio("FCI_SndNavigate", kSample_ui_browse);
    InstallAudio("FCI_SndCancel", kSample_ui_close_sub);

    m_filterId = UIObjectBase::pushAptButtonFilterALL(INGTargetName);
    m_FridgeManager.Initialize(m_sRefrigeratorLevel);

#if defined(EA_PLATFORM_REVOLUTION)
    if (!_globals.Cheats.m_StopReadingDPD)
    {
        CURTarget::Instance()->AddVisibilityRef(m_CURRefID, "INGTarget::ShowCursor");
    }
    else
#endif
    {
        CURTarget::Instance()->DelVisibilityRef(m_CURRefID, "INGTarget::INGTarget");
    }

    for (size_t index = 0; index < PlateManager::kMaxIngredients; index++)
    {
        Install2DObject(m_MixShaderTable[index], kShader_empty, 0);
    }

    Install2DObject("CAT_ObjDisp2D", get_blank_shader_id(), 0);
    Install2DObject("FCI_icon", kShader_main_recipes_hi, 0);
    Install2DObject("CAT_TitleIcon", kShader_main_recipes_hi, 0);
    Install2DObject(m_MotiveShaderTable[0], UISimulatorSupport::MotiveShaderIDs[kCatalogRatingEnergy], 0);
    Install2DObject(m_MotiveShaderTable[1], UISimulatorSupport::MotiveShaderIDs[kCatalogRatingHunger], 0);
    Install2DObject(m_MotiveShaderTable[2], UISimulatorSupport::MotiveShaderIDs[kCatalogRatingBladder], 0);
    Install2DObject(m_MotiveShaderTable[3], kShader_empty, 0);
    InstallCurrentTabShaders();

    InstallUpdate(UIUpdateTable::eHighPriority);

#if defined(EA_PLATFORM_REVOLUTION)
    if (_gpAptViewer)
    {
        _gpAptViewer->AnalogOnlyNavigation(true);
    }
#endif
}

INGTarget::~INGTarget()
{
    UIObjectBaseClean();

    if (!m_loadPending)
    {
        _globals.m_pUIScreenManager->UnloadUIScreen(UIScreenID_FoodCreation);
        _globals.m_pUIScreenManager->UnloadUIScreen(UIScreenID_InventoryScreen);
    }

    if (!_globals.Cheats.m_StopReadingDPD)
    {
        CURTarget::Instance()->DelVisibilityRef(m_CURRefID, "INGTarget::~INGTarget");
    }
    else
    {
        CURTarget::Instance()->AddVisibilityRef(m_CURRefID, "INGTarget::~INGTarget");
    }

    UIObjectBase::popAptButtonFilter(m_filterId);
    SetRefrigeratorLevel(0);

#if defined(EA_PLATFORM_REVOLUTION)
    if (_gpAptViewer)
    {
        _gpAptViewer->AnalogOnlyNavigation(false);
    }
#endif
}

void INGTarget::SetVariable(const char* szCommand, const char* szParams)
{
    char unknownText[64];
    unknownText[0] = '\0';
    m_nDialogTimer = kINGDialogTimeout;

    if (UIObjectBase::varcmp("CAT_TabsReady", szCommand)) {}
    else if (UIObjectBase::varcmp("CAT_CurrTab", szCommand))
    {
        Sscanf(szParams, "%d", &m_CurrentTabIndex);
        if (m_CurrentTabIndex >= RefrigeratorManager::kNumTabs)
        {
            m_CurrentTabIndex = 0;
        }

        InstallCurrentTabShaders();
    }
    else if (UIObjectBase::varcmp("CAT_Accept", szCommand))
    {
        RefrigeratorIngredient* pIng = GetCurrentIngredient();
        if (pIng && pIng->AvailableForMeal(m_PlateManager.GetMealCost(), false))
        {
            UISimulatorSupport::play_sound(kSample_ui_select3);
            m_PlateManager.AddIngredient(pIng, m_CurrentMixCellIndex);
            UpdatePlateShaders();
            SetFlashVisibilityState(false);
        }
    }
    else if (UIObjectBase::varcmp("CAT_Cancel", szCommand))
    {
        SetFlashVisibilityState(false);
    }
    else if (UIObjectBase::varcmp("CAT_ShowCallback", szCommand)) {}
    else if (UIObjectBase::varcmp("CAT_HideCallback", szCommand)) {}
    else if (UIObjectBase::varcmp("CAT_ShowHelp", szCommand))
    {
        ShowHelpDialog();
    }
    else if (UIObjectBase::varcmp("CAT_Pause", szCommand)) {}
    else if (UIObjectBase::varcmp("CAT_Hi", szCommand))
    {
        Sscanf(szParams, "%d", &m_CurrentCellIndex);
        UpdateCurrentItemInfo();
    }
    else if (UIObjectBase::varcmp("CAT_ScrollCB", szCommand)) {}
    else if (UIObjectBase::varcmp("CAT_ShadMax", szCommand))
    {
        int numCellsNeeded = 0;
        Sscanf(szParams, "%d", &numCellsNeeded);
    }
    else if (UIObjectBase::varcmp("CAT_ShadToItem", szCommand))
    {
        int shaderIndex;
        int itemIndex;
        Sscanf(szParams, "%d,%d", &shaderIndex, &itemIndex);
        if (shaderIndex >= 0 && shaderIndex < UISimulatorSupport::kNumCatalogGridCells)
        {
            unsigned int resID = UIObjectBase::get_blank_shader_id();
            if (itemIndex >= 0)
            {
                RefrigeratorIngredient* pIng = m_FridgeManager.GetItem(m_CurrentTabIndex, itemIndex);
                if (pIng)
                {
                    resID = pIng->GetShader();
                }
            }

            Install2DObject(m_GridShaderTable[shaderIndex], resID, 0);
        }
    }
    else if (UIObjectBase::varcmp("FCI_Choice", szCommand))
    {
        if (UIObjectBase::varcmp("done", szParams))
        {
            EndDialog(true);
        }
        else if (UIObjectBase::varcmp("cancel", szParams))
        {
            EndDialog(false);
        }
        else
        {
            Sscanf(szParams, "%d", &m_CurrentMixCellIndex);
            SetFlashVisibilityState(true);
        }
    }
    else if (UIObjectBase::varcmp("FCI_Remove", szCommand))
    {
        Sscanf(szParams, "%d", &m_CurrentMixCellIndex);
        m_PlateManager.RemoveIngredient(GetCurrentMixIngredient(), m_CurrentMixCellIndex);
        UpdatePlateShaders();
    }
    else if (UIObjectBase::varcmp("FCI_GoRecipe", szCommand))
    {
        if (m_RecipeState == 0)
        {
            m_RecipeState = 1;
        }
    }
    else if (UIObjectBase::varcmp("FCI_HideCallback", szCommand)) {}
    else if (UIObjectBase::varcmp("FCI_RefreshCallback", szCommand)) {}
    else if (UIObjectBase::varcmp("FCI_ShowCallback", szCommand)) {}
#if defined(EA_PLATFORM_REVOLUTION)
    else if (strcmp("FCI_rgKey", szCommand) == 0 || strcmp("CAT_rgKey", szCommand) == 0)
    {
        m_WiiMoteToGridInteractor.AddKey(szParams);
    }
    else if (strcmp("FCI_RowOffset", szCommand) == 0)
    {
        Sscanf(szParams, "%d", &m_FCIRowIndex);
    }
    else if (strcmp("FCI_Rollover", szCommand) == 0 || strcmp("CAT_Rollover", szCommand) == 0)
    {
        if (_globals.m_pOptionsRecon->m_bRumble)
        {
            _globals.m_pVibrate->VibrateMotorOne(0, 1.0f, 0.05f);
        }
    }
    else if (UIObjectBase::varcmp("CAT_HoverTab", szCommand))
    {
        int tabIndex = AtoI(szParams);
        InstallTabShaders(tabIndex, true);
    }
    else if (strcmp("CAT_SetMaxItems", szCommand) == 0)
    {
        int iVal = AtoI(szParams);
        if (iVal < 0 || iVal > 100)
        {
            iVal = 0;
        }

        m_WiiMoteToGridInteractor.SetMaxItems(iVal);
    }
#endif
}

char* INGTarget::GetVariable(const char* szVar)
{
    char* retStr = (char*)SimsAptMalloc(kReturnStringSize);
    memset(retStr, 0, kReturnStringSize);

    if (UIObjectBase::varcmp(szVar, "CAT_exists"))
    {
        strcpy(retStr, "loaded");
    }
    else if (UIObjectBase::varcmp(szVar, "CAT_exists"))
    {
        strcpy(retStr, "loaded");
    }
    else if (UIObjectBase::varcmp(szVar, "CAT_InitVisible"))
    {
        strcpy(retStr, "0");
    }
    else if (UIObjectBase::varcmp(szVar, "CAT_GetTabCount"))
    {
        Sprintf(retStr, "%d", RefrigeratorManager::kNumTabs);
    }
    else if (UIObjectBase::varcmp(szVar, "CAT_ShowObjDisp2D"))
    {
        strcpy(retStr, "1");
    }
    else if (UIObjectBase::varcmp(szVar, "CAT_ShowObjDisp3D"))
    {
        strcpy(retStr, "0");
    }
    else if (UIObjectBase::varcmp(szVar, "CAT_SelectedTab"))
    {
        Sprintf(retStr, "%d", m_CurrentTabIndex);
    }
    else if (UIObjectBase::varcmp(szVar, "CAT_GetInitialTab"))
    {
        strcpy(retStr, "0");
    }
    else if (UIObjectBase::varcmp(szVar, "CAT_SelectedCell"))
    {
        strcpy(retStr, "0");
    }
    else if (UIObjectBase::varcmp(szVar, "CAT_MotiveBoxCount"))
    {
        if (GetCurrentIngredient())
        {
            strcpy(retStr, "3");
        }
        else
        {
            strcpy(retStr, "0");
        }
    }
    else if (UIObjectBase::varcmp(szVar, "CAT_UseFirstInfoLine"))
    {
        strcpy(retStr, "1");
    }
    else if (UIObjectBase::varcmp(szVar, "CAT_UseSecondInfoLine"))
    {
        strcpy(retStr, "0");
    }
    else if (UIObjectBase::varcmp(szVar, "CAT_HiliteMoney"))
    {
        strcpy(retStr, "1");
    }
    else if (UIObjectBase::varcmp(szVar, "CAT_HilitePoints"))
    {
        strcpy(retStr, "0");
    }
    else if (strncmp("CAT_UseMotiveText", szVar, 17) == 0)
    {
        strcpy(retStr, "1");
    }
    else if (UIObjectBase::varcmp(szVar, "CAT_UseGridBuyAni"))
    {
        strcpy(retStr, "0");
    }
    else if (UIObjectBase::varcmp(szVar, "CAT_ShowGrab"))
    {
        strcpy(retStr, "0");
    }
    else if (UIObjectBase::varcmp(szVar, "CAT_ItemCount"))
    {
        strcpy(retStr, "-1");
    }
    else if (UIObjectBase::varcmp(szVar, "CAT_TotInv"))
    {
        int numItems = m_FridgeManager.GetTab(m_CurrentTabIndex)->GetCount();
        Sprintf(retStr, "%d", numItems);
    }
    else if (UIObjectBase::varcmp(szVar, "CAT_NewInv"))
    {
        strcpy(retStr, "");
    }
    else if (UIObjectBase::varcmp(szVar, "CAT_Count"))
    {
        char* countString = GetCountList();
        if (countString)
        {
            SimsAptFreeFunc(retStr);
            retStr = countString;
            strlen(countString);
        }
    }
    else if (UIObjectBase::varcmp(szVar, "CAT_UnavInv"))
    {
        char* unavString = GetUnavailableList();
        if (unavString && strlen(unavString) != 0)
        {
            SimsAptFreeFunc(retStr);
            retStr = unavString;
            strlen(unavString);
        }
    }
    else if (UIObjectBase::varcmp(szVar, "FCI_exists"))
    {
        strcpy(retStr, "loaded");
    }
    else if (UIObjectBase::varcmp(szVar, "MMU_exists"))
    {
        strcpy(retStr, "loaded");
    }
    else if (UIObjectBase::varcmp(szVar, "FCI_hilite"))
    {
        Sprintf(retStr, "0%d", m_CurrentMixCellIndex);
    }
    else if (UIObjectBase::varcmp(szVar, "FCI_showDone"))
    {
        Sprintf(retStr, "%d", m_PlateManager.ReadyForMeal());
    }
    else if (UIObjectBase::varcmp(szVar, "FCI_count"))
    {
        if (m_sRefrigeratorLevel > PlateManager::kMaxIngredients)
        {
            m_sRefrigeratorLevel = PlateManager::kMaxIngredients;
        }
        if (m_sRefrigeratorLevel < 1)
        {
            m_sRefrigeratorLevel = 1;
        }

        Sprintf(retStr, "%d", m_sRefrigeratorLevel);
    }

    E_ASSERT(strlen(retStr) < kReturnStringSize);
    return retStr;
}

unsigned short* INGTarget::GetLocalizable(const char* szVar)
{
    unsigned short widestring[kLocalizableStringSize] = { 0 };

    if (*szVar == '0' || *szVar == '1')
    {
        szVar++;
    }

    if (UIObjectBase::varcmp("CAT_TabName", szVar))
    {
        RefrigeratorTab* tab = m_FridgeManager.GetTab(m_CurrentTabIndex);
        if (!tab)
        {
            return NULL;
        }

        tab->GetName(widestring);
    }
    else if (UIObjectBase::varcmp("CAT_ScreenTitle", szVar))
    {
        ewcscpy(widestring, _globals.GetPDAString("fc_title"));
    }
    else if (UIObjectBase::varcmp("CAT_ObjName", szVar))
    {
        RefrigeratorIngredient* pRefIng = GetCurrentIngredient();
        if (!pRefIng)
        {
            return NULL;
        }

        pRefIng->GetName(widestring);
        if (ewcslen(widestring) < 2)
        {
            short id = pRefIng->GetIngredient()->m_ID;
            char numStr[32];
            Sprintf(numStr, "%d", id);

            BString2 temp;
            temp.assignDebug(numStr);
            ewcscpy(widestring, (const unsigned short*)L"<COLOR_FFFF0000>-missing_name-_ingredient_ID=");
            ewcscat(widestring, temp.c_str());
        }
    }
    else if (UIObjectBase::varcmp("CAT_ObjPrice", szVar))
    {
        RefrigeratorIngredient* pRefIng = GetCurrentIngredient();
        if (!pRefIng)
        {
            return NULL;
        }

        pRefIng->GetCostString(widestring, m_PlateManager.GetMealCost(), false);
    }
    else if (UIObjectBase::varcmp("CAT_ObjInfo1", szVar)) {}
    else if (UIObjectBase::varcmp("CAT_ObjInfo2", szVar)) {}
    else if (UIObjectBase::varcmp("CAT_ObjDescription", szVar))
    {
        RefrigeratorIngredient* pRefIng = GetCurrentIngredient();
        if (!pRefIng)
        {
            return NULL;
        }

        pRefIng->GetDescription(widestring);
        if (ewcslen(widestring) < 2)
        {
            short id = pRefIng->GetIngredient()->m_ID;
            char numStr[32];
            Sprintf(numStr, "%d", id);

            BString2 temp;
            temp.assignDebug(numStr);
            ewcscpy(widestring, (const unsigned short*)L"<COLOR_FFFF0000>-missing_description-_ingredient_ID=");
            ewcscat(widestring, temp.c_str());
        }
    }
    else if (strncmp("CAT_MotiveValue", szVar, 15) == 0)
    {
        unsigned int index = 0;
        int scanresult = Sscanf(szVar, "CAT_MotiveValue%d", &index);
        if (scanresult != 1)
        {
            return NULL;
        }

        RefrigeratorIngredient* pRefIng = GetCurrentIngredient();
        if (!pRefIng)
        {
            return NULL;
        }

        pRefIng->GetMotValue(widestring, index + 1);
    }
    else if (UIObjectBase::varcmp("CAT_Money", szVar)) {}
    else if (UIObjectBase::varcmp("CAT_Points", szVar)) {}
    else if (UIObjectBase::varcmp("CAT_XCallout", szVar)) {}
    else if (strncmp("FCI_option_", szVar, 11) == 0)
    {
        unsigned int index = 0;
        int scanresult = Sscanf(szVar, "FCI_option_%d", &index);
        if (scanresult != 1)
        {
            return NULL;
        }

        RefrigeratorIngredient* pRefIng = m_PlateManager.GetItem(index);
        if (!pRefIng)
        {
            ewcscpy(widestring, _globals.GetPDAString("fc_add_ing"));
        }
        else
        {
            pRefIng->GetName(widestring);

            if (GetMealMultiplier() != 1)
            {
                int num = GetMealMultiplier();
                char numStr[1024];
                Sprintf(numStr, "(%d) ", num);

                BString2 tempStr;
                tempStr.assignDebug(numStr);
                tempStr.append(widestring);
                ewcscpy(widestring, tempStr.c_str());
            }
        }
    }
    else if (strncmp("FCI_price_", szVar, 10) == 0) {}
    else if (!UIObjectBase::varcmp("FCI_pricetotal", szVar))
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

void INGTarget::Update()
{
    if (m_loadPending && !_globals.m_pUIScreenManager->IsScreenManaged(UIScreenID_InventoryScreen))
    {
        _globals.m_pUIScreenManager->LoadUIScreen(UIScreenID_InventoryScreen);
        _globals.m_pUIScreenManager->LoadUIScreen(UIScreenID_FoodCreation);
        m_loadPending = false;
    }

    if (!m_timeoutOccured && m_nDialogTimer > 0.0f)
    {
        m_nDialogTimer -= _dt;
        if (m_nDialogTimer <= 0.0f)
        {
            m_timeoutOccured = true;
            EndDialog(false);
        }
    }

#if defined(EA_PLATFORM_REVOLUTION)
    if (!_globals.Cheats.m_StopReadingDPD && ReadControllerCursorPosition(_pCtrlMan))
    {
        EVec2 dummy(0.0f);
        m_CursorTracker.Update(dummy, m_CursorPoint, dummy, false, m_CurrentControllerCursorPosXY);
        m_WiiMoteToGridInteractor.FindKeyByCursorIntersection(m_CursorPoint);
    }
#endif
}

char* INGTarget::GetCountList()
{
    int numItems = m_FridgeManager.GetTab(m_CurrentTabIndex)->GetCount();
    if (numItems == 0)
    {
        return NULL;
    }

    char* retData = (char*)SimsAptMalloc(numItems * kMaxListEntryLength + 1);
    strcpy(retData, "");
    char* retInsert = retData;

    for (int i = 0; i < numItems; i++)
    {
        RefrigeratorIngredient* pIng = m_FridgeManager.GetItem(m_CurrentTabIndex, i);
        int count = pIng->GetCount();
        Sprintf(retInsert, "%d,", count);
        retInsert += strlen(retInsert);
    }

    return retData;
}

char* INGTarget::GetUnavailableList()
{
    int numItems = m_FridgeManager.GetTab(m_CurrentTabIndex)->GetCount();
    if (numItems == 0)
    {
        return NULL;
    }

    char* retData = (char*)SimsAptMalloc(numItems * kMaxListEntryLength + 1);
    strcpy(retData, "");
    char* retInsert = retData;

    for (int i = 0; i < numItems; i++)
    {
        RefrigeratorIngredient* pIng = m_FridgeManager.GetItem(m_CurrentTabIndex, i);
        if (!pIng->AvailableForMeal(0, true))
        {
            Sprintf(retInsert, i < 10 ? "0%d," : "%d,", i);
            retInsert += strlen(retInsert);
        }
    }

    return retData;
}

void INGTarget::UpdateCurrentItemInfo()
{
    RefrigeratorIngredient* pRefIng = m_FridgeManager.GetItem(m_CurrentTabIndex, m_CurrentCellIndex);
    Install2DObject("CAT_ObjDisp2D", pRefIng ? pRefIng->GetLargeShader() : get_blank_shader_id(), 0);
}

void INGTarget::InstallTabShaders(size_t tabIndex, bool bUpdate)
{
    if (bUpdate)
    {
        static size_t prevTabIndex = tabIndex;

        RefrigeratorTab* tab = m_FridgeManager.GetTab(prevTabIndex);
        Install2DObject(m_TabShaderTable[prevTabIndex], tab ? tab->GetShader(false) : get_blank_shader_id(), 0);

        tab = m_FridgeManager.GetTab(tabIndex);
        Install2DObject(m_TabShaderTable[tabIndex], tab ? tab->GetShader(true) : get_blank_shader_id(), 0);

        prevTabIndex = tabIndex;
    }
    else
    {
        for (size_t i = 0; i < RefrigeratorManager::kNumTabs; i++)
        {
            RefrigeratorTab* tab = m_FridgeManager.GetTab(i);
            Install2DObject(m_TabShaderTable[i], tab ? tab->GetShader(i == tabIndex) : get_blank_shader_id(), 0);
        }
    }
}

void INGTarget::InstallCurrentTabShaders()
{
    for (size_t i = 0; i < RefrigeratorManager::kNumTabs; i++)
    {
        RefrigeratorTab* tab = m_FridgeManager.GetTab(i);
        Install2DObject(m_TabShaderTable[i], tab ? tab->GetShader(i == m_CurrentTabIndex) : get_blank_shader_id(), 0);
    }
}

void INGTarget::UpdatePlateShaders()
{
    for (int i = 0; i < PlateManager::kMaxIngredients; i++)
    {
        RefrigeratorIngredient* pRefIng = m_PlateManager.GetItem(i);
        Install2DObject(m_MixShaderTable[i], pRefIng ? pRefIng->GetShader() : get_blank_shader_id(), 0);
    }
}

bool INGTarget::EndDialog(bool bAccepted)
{
    if (!m_PlateManager.ReadyForMeal())
    {
        bAccepted = false;
    }

    if (bAccepted)
    {
        bAccepted = PlateManager::configure_object(m_FoodObjectID, m_PlateManager.GetIngredient(0),
                                                   m_PlateManager.GetIngredient(1), m_PlateManager.GetIngredient(2),
                                                   m_PlateManager.GetIngredient(3));
    }

    if (bAccepted)
    {
        m_PlateManager.ConsumeIngredients();
    }

    cXObject::SetOverrideDialogReturnCode(bAccepted ? kTrueComplete : kFalseComplete);
    StateMachineFlow::SetFlowRequest(StateMachineFlow::GAMESTATE_HUD);
    UISimulatorSupport::play_sound(kSample_ui_close_sub);
    return true;
}

RefrigeratorIngredient* INGTarget::GetCurrentIngredient()
{ return m_FridgeManager.GetItem(m_CurrentTabIndex, m_CurrentCellIndex); }

RefrigeratorIngredient* INGTarget::GetCurrentMixIngredient() { return m_PlateManager.GetItem(m_CurrentMixCellIndex); }

void INGTarget::SetRecipeState(int state)
{
    if (state == m_RecipeState)
    {
        return;
    }

    if (state == 1)
    {
        _globals.m_pUIScreenManager->LoadUIScreen(UIScreenID_Recipes);
    }
    else
    {
        _globals.m_pUIScreenManager->UnloadUIScreen(UIScreenID_Recipes);
    }

    m_RecipeState = state;
}

void INGTarget::onHelpDialogSelection(int)
{
    m_HelpIndex++;
    if (m_HelpIndex < ING_helpcount)
    {
        SetVariable("CAT_ShowHelp", "");
    }
    else
    {
        m_HelpIndex = 0;
    }
}

void INGTarget::exit_ingredients_dialog_selection_callback(int selection)
{
    if (selection == UIDialog::kSelection0)
    {
        EndDialog(false);
    }
}

void INGTarget::ShowExitDialog()
{
    m_HelpDialog.body = _globals.GetNewUIString("fc_exit_prompt", NULL);
    m_HelpDialog.number_of_selections = 2;
    m_HelpDialog.selection0 = _globals.GetNewUIString("yes", NULL);
    m_HelpDialog.selection1 = _globals.GetNewUIString("no", NULL);
    m_HelpDialog.preselected = UIDialog::kSelection0;
    m_HelpDialog.m_cbFtor =
        makeFunctor((CBFunctor1<int>*)NULL, *this, &INGTarget::exit_ingredients_dialog_selection_callback);
    m_HelpDialog.m_cbFtorZeroInputs = makeFunctor((CBFunctor0*)NULL, m_HelpDialog, &UIDialog::ZeroInputCallback);
    m_HelpDialog.m_cbFtorDialogClosed = makeFunctor((CBFunctor0*)NULL, m_HelpDialog, &UIDialog::DialogClosedCallback);
    m_HelpDialog.SpawnDialog();
}

void INGTarget::ShowHelpDialog()
{
    if (m_HelpIndex >= ING_helpcount)
    {
        m_HelpIndex = 0;
    }

    const char* button_string_id = NULL;
    if (m_HelpIndex != ING_helpcount - 1)
    {
        button_string_id = "ok";
    }

    m_HelpDialog.SpawnHelpDialog("fc_help_title", ING_HelpBodyIDs[m_HelpIndex], this, false, button_string_id);
}

void INGTarget::SetFlashVisibilityState(bool bVisible)
{
    if (bVisible)
    {
        UISimulatorSupport::play_sound(kSample_ui_open_sub);
        AptViewer_CallFunction("catShow", NULL, NULL, 0, NULL);
        AptViewer_CallFunction("fciHide", NULL, NULL, 0, NULL);
        _globals.m_pUIScreenManager->SetHandlesInput(UIScreenID_FoodCreation, false);

#if defined(EA_PLATFORM_REVOLUTION)
        for (int i = 0; i < m_FCIRowIndex; i++)
        {
            m_WiiMoteToGridInteractor.ValidateRow(i, true);
        }

        m_WiiMoteToGridInteractor.ValidateRow(m_FCIRowIndex, false);
        m_WiiMoteToGridInteractor.SetSelectFunction("catSel");
#endif
    }
    else
    {
        UISimulatorSupport::play_sound(kSample_ui_close_sub);
        AptViewer_CallFunction("catHide", NULL, NULL, 0, NULL);
        AptViewer_CallFunction("fciRefresh", NULL, NULL, 0, NULL);
        _globals.m_pUIScreenManager->SetHandlesInput(UIScreenID_FoodCreation, true);

#if defined(EA_PLATFORM_REVOLUTION)
        for (int i = 0; i < m_FCIRowIndex; i++)
        {
            m_WiiMoteToGridInteractor.ValidateRow(i, false);
        }

        m_WiiMoteToGridInteractor.ValidateRow(m_FCIRowIndex, true);
        m_WiiMoteToGridInteractor.SetSelectFunction("fciSel");
#endif
    }
}

static const int kNumTabShuffles = 113;
static const int kIngredientSearchStep = 7;

bool AutoFood::AutonomousFoodSelection(int mode, int foodObjectId, int level)
{
    int useCount = 1;
    if (mode == kXamModeMixIngredientsGroup)
    {
        useCount = INGTarget::kGroupMealMultiplier;
    }

    m_fridgeManager.Initialize(level);

    int foodTabs[RefrigeratorManager::kNumTabs] = { 0 };
    int foodTabsCount = 0;
    for (int i = 0; i < RefrigeratorManager::kNumTabs; i++)
    {
        int tabCount = m_fridgeManager.GetTab(i)->GetCount();
        if (tabCount <= 0)
        {
            continue;
        }

        if (useCount == 1)
        {
            foodTabs[foodTabsCount++] = i;
            continue;
        }

        bool found = false;
        for (int j = 0; j < tabCount && !found; j++)
        {
            RefrigeratorIngredient* pIng = m_fridgeManager.GetItem(i, j);
            if (pIng->GetCount() >= useCount)
            {
                foodTabs[foodTabsCount] = i;
                found = true;
                foodTabsCount++;
            }
        }
    }

    if (foodTabsCount == 0)
    {
        return false;
    }

    for (int i = 0; i < kNumTabShuffles; i++)
    {
        int j = SRand256() % foodTabsCount;
        int k = SRand256() % foodTabsCount;

        int temp = foodTabs[j];
        foodTabs[j] = foodTabs[k];
        foodTabs[k] = temp;
    }

    int pickCount;
    if (level < 1 || level > PlateManager::kMaxIngredients)
    {
        pickCount = 1;
    }
    else
    {
        pickCount = level;
    }

    if (pickCount > foodTabsCount)
    {
        pickCount = foodTabsCount;
    }

    IngredientToken* pIngredientTokens[PlateManager::kMaxIngredients] = { NULL };

    for (int i = 0; i < pickCount; i++)
    {
        int tab = foodTabs[i];
        int tabCount = m_fridgeManager.GetTab(tab)->GetCount();
        int which = SRand256() % tabCount;
        int failsafe = 0;

        RefrigeratorIngredient* pIng;
        do
        {
            pIng = m_fridgeManager.GetItem(tab, which);
            which += kIngredientSearchStep;
            which %= tabCount;

            if (failsafe++ > tabCount + 1)
            {
                return false;
            }
        } while (pIng->GetCount() < useCount);

        pIngredientTokens[i] = pIng->GetIngredient();
    }

    bool bAccepted = PlateManager::configure_object(foodObjectId, pIngredientTokens[0], pIngredientTokens[1],
                                                    pIngredientTokens[2], pIngredientTokens[3]);
    if (bAccepted)
    {
        InventoryItems* pInventory = UISimulatorSupport::GetInventoryFromCurrentFamily();
        for (int i = 0; i < PlateManager::kMaxIngredients; i++)
        {
            if (pIngredientTokens[i])
            {
                pInventory->RemoveTokenItem(pIngredientTokens[i]->m_ID, useCount);
            }
        }
    }
    else
    {
        return false;
    }

    return true;
}
