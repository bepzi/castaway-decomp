#include "target/game/ui/targets/uisimulatorsupport.h"
#include "common/base/core/e_debug.h"
#include "common/base/core/e_vector.h"
#include "common/base/core/wcharutil.h"
#include "target/game/global.h"
#include "target/game/simulator/core/objselector.h"
#include "target/game/simulator/core/objectfolder.h"
#include "target/game/simulator/core/globs.h"
#include "target/game/simulator/core/object.h"
#include "target/game/interactor/interactormanager.h"
#include "target/game/interactor/blueprintmode.h"
#include "target/game/simulator/core/person.h"
#include "target/game/ui/targets/fencedata.h"
#include "common/base/core/e_locstring.h"
#include "target/game/simulator/core/playerfamilyimpl.h"
#include "target/game/gamedata.h"
#include "common/Eastl/1.03.00/include/EASTL/map.h"
#include "target/game/ui/core/uiaudio.h"
#include "target/game/interactor/objectmanipulator.h"
#include "target/game/simulator/core/inventory.h"
#include "target/game/simulator/core/neighbor.h"
#include "target/game/simulator/qdata/resdata.h"
#include "target/game/objectdefinition.h"
#include "target/game/simulator/qdata/objdefinition.h"
#include "target/game/memorymeterwin.h"
#include "target/game/simulator/core/igoalunlock.h"
#include "target/game/ui/core/uiscreenmanager.h"
#include "target/game/eroom.h"
#include "target/game/simulator/core/inventory_tokens.h"
#include "target/game/simulator/core/inventoryitem.h"
#include "target/game/simulator/core/catalogtoken.h"
#include "target/game/simulator/core/clothingitem.h"
#include "target/game/simulator/core/ingredientmanager.h"
#include "target/game/ui/targets/g2dtarget.h"
#include "target/game/interactor/interactorutils.h"
#include "target/game/assets/samples.h"
#include "target/game/assets/shaders.h"
#include "common/base/e_standard_macros.h"
#include "common/engine/manager/e_ctrlmanager.h"

namespace UISimulatorSupport
{
    const unsigned short* const COLOR_RedText = (const unsigned short*)L"<COLOR_FFD02C2C>";
}

namespace UISimulatorSupport
{
    const unsigned int MotiveShaderIDs[kCatalogRatingCount] = {
        kShader_cat_motive_hunger,  kShader_cat_motive_comfort, kShader_cat_motive_hygiene,
        kShader_cat_motive_bladder, kShader_cat_motive_energy,  kShader_cat_motive_fun,
        kShader_cat_motive_room,    kShader_cat_skill_cooking,  kShader_cat_skill_mech,
        kShader_cat_skill_logic,    kShader_cat_skill_body,     kShader_cat_skill_creativity,
        kShader_cat_skill_charisma, kShader_cat_skill_cleaning, kShader_cat_motive_scratch,
        kShader_cat_motive_chew,    kShader_cat_motive_room,    kShader_cat_motive_social
    };
} // namespace UISimulatorSupport

namespace UISimulatorSupport
{
    const unsigned int RedMotiveShaderIDs[kCatalogRatingCount] = { kShader__200_motive_icon_hunger_red,
                                                                   kShader__205_motive_icon_comfort_red,
                                                                   kShader__203_motive_icon_hygiene_red,
                                                                   kShader__201_motive_icon_bladder_red,
                                                                   kShader__204_motive_icon_energy_red,
                                                                   kShader_cat_motive_fun,
                                                                   kShader_cat_motive_room,
                                                                   kShader_cat_skill_cooking,
                                                                   kShader_cat_skill_mech,
                                                                   kShader_cat_skill_logic,
                                                                   kShader_cat_skill_body,
                                                                   kShader_cat_skill_creativity,
                                                                   kShader_cat_skill_charisma,
                                                                   kShader_cat_skill_cleaning,
                                                                   kShader_cat_motive_scratch,
                                                                   kShader_cat_motive_chew,
                                                                   kShader__213_motive_icon_environment_red,
                                                                   kShader__210_motive_icon_social_red };
} // namespace UISimulatorSupport

namespace UISimulatorSupport
{
    static const int kMotiveValueLength = 16;

    bool get_motive_text(ObjSelector* pSel, unsigned short* pDst)
    {
        // POTENTIAL RETAIL BUG: missing comma after "study"
        static const char* const motiveNames[kCatalogRatingCount] = { "hunger",
                                                                      "comfort",
                                                                      "hygiene",
                                                                      "bladder",
                                                                      "energy",
                                                                      "fun",
                                                                      "room",
                                                                      "cooking",
                                                                      "tech",
                                                                      "logic",
                                                                      "body",
                                                                      "creative",
                                                                      "charm",
                                                                      "study"
                                                                      "scratch",
                                                                      "chew",
                                                                      "environment",
                                                                      "social" };

        if (!pDst || !pSel)
            return false;

        int motiveValues[UICatalogItemBase::kNumMotives];
        int motiveIDs[UICatalogItemBase::kNumMotives];
        if (!get_motives(pSel, UICatalogItemBase::kNumMotives, motiveValues, motiveIDs))
            return false;

        *pDst = 0;
        for (int i = 0; i < UICatalogItemBase::kNumMotives; i++)
        {
            if (motiveValues[i] == 0)
                break;

            if (i > 0)
                ewcscat(pDst, (const unsigned short*)L" ");

            unsigned short valueString[kMotiveValueLength];
            ewcscat(pDst, _globals.GetPDAString(motiveNames[motiveIDs[i]]));
            ewcscat(pDst, (const unsigned short*)L" ");
            UIObjectBase::makeNumberString(motiveValues[i], valueString);
            ewcscat(pDst, valueString);
        }

        return true;
    }
} // namespace UISimulatorSupport

namespace UISimulatorSupport
{
    void MakeCatalogMoneyString(unsigned short* pDst, int price, bool isRed)
    {
        if (isRed)
        {
            ewcscpy(pDst, COLOR_RedText);
            pDst += ewcslen(COLOR_RedText);
        }
        UIObjectBase::makeMoneyString(price, pDst, true);
    }
} // namespace UISimulatorSupport

namespace UISimulatorSupport
{
    void MakeCatalogPriceMoneyString(unsigned short* dest, int price, bool isRed)
    {
        if (isRed)
        {
            ewcscpy(dest, COLOR_RedText);
        }
        else
        {
            ewcscpy(dest, (const unsigned short*)L"");
        }

        ewcscat(dest, (const unsigned short*)_globals.GetPDAString("label_price"));
        MakeCatalogMoneyString(dest + ewcslen(dest), price, isRed);
        ConvertSpacesToUnderscores(dest);
    }
} // namespace UISimulatorSupport

namespace UISimulatorSupport
{
    void MakeCatalogPricePetpointString(unsigned short* dest, int price, bool isRed)
    {
        if (isRed)
        {
            ewcscpy(dest, COLOR_RedText);
        }
        else
        {
            ewcscpy(dest, (const unsigned short*)L"");
        }

        ewcscat(dest, (const unsigned short*)_globals.GetPDAString("label_price"));
        UIObjectBase::makePetPointString(price, dest + ewcslen(dest), true);
        ConvertSpacesToUnderscores(dest);
    }
} // namespace UISimulatorSupport

namespace UISimulatorSupport
{
    void ConvertSpacesToUnderscores(unsigned short* widestring)
    {
        int length = ewcslen(widestring);
        for (int i = 0; i < length; i++)
        {
            if (widestring[i] == (unsigned int)' ')
                widestring[i] = '_';
        }
    }
} // namespace UISimulatorSupport

namespace UISimulatorSupport
{
    bool get_name(ObjSelector* pSel, unsigned short* pDst)
    {
        if (!pDst || !pSel)
            return false;

        pSel = pSel->GetMasterSelector();
        if (!pSel)
            return false;

        const unsigned short* const pName = pSel->GetSelectorCatalogName();
        if (pName)
        {
            ewcscpy(pDst, pName);
        }
        else
        {
            *pDst = 0;
        }

        return pName != NULL;
    }
} // namespace UISimulatorSupport

namespace UISimulatorSupport
{
    bool get_desc(ObjSelector* pSel, unsigned short* pDst)
    {
        if (!pDst || !pSel)
            return false;

        pSel = pSel->GetMasterSelector();
        if (!pSel)
            return false;

        const unsigned short* const pName = pSel->GetSelectorCatalogDescription();
        if (pName)
        {
            ewcscpy(pDst, pName);
        }
        else
        {
            *pDst = 0;
        }

        return true;
    }
} // namespace UISimulatorSupport

namespace UISimulatorSupport
{
    ObjSelector* get_obj_selector(int guid)
    {
        ObjectFolder* pObjectFolder = GetObjectFolder();
        if (!pObjectFolder)
            return NULL;
        return pObjectFolder->GetSelectorByGUID(guid);
    }
} // namespace UISimulatorSupport

namespace UISimulatorSupport
{
    ObjDefinition* get_definition(ObjSelector* pSel)
    {
        if (!pSel)
            return NULL;
        return pSel->GetDefinition();
    }
} // namespace UISimulatorSupport

namespace UISimulatorSupport
{
    const FenceData* GetFenceDataFromWallStyle(int wallstyle)
    {
        if (wallstyle == kNormalStyle)
        {
            static FenceData sFenceDataForWalls = { kShader_wall_tool_action_queue, 1,
                                                    _globals.GetNewUIString("inv_wall_catalog_name", NULL),
                                                    kNormalStyle, -1 };
            return &sFenceDataForWalls;
        }

        const FenceSet& fenceset = _globals.GetFenceSet();
        for (FenceData* const* it = fenceset.begin(); it != fenceset.end(); ++it)
        {
            const FenceData* pFenceData = *it;
            if (pFenceData && pFenceData->type == wallstyle)
                return pFenceData;
        }

        return NULL;
    }
} // namespace UISimulatorSupport

float UISimulatorSupport::FireMarshall::m_SavedWallValue = 0.0f;
float UISimulatorSupport::FireMarshall::m_SavedFenceValue = 0.0f;

namespace UISimulatorSupport
{
    int get_price(ObjSelector* pSel)
    {
        if (!pSel)
            return 0;
        const ObjDefinition* pObjDefinition = get_definition(pSel->GetMasterSelector());
        if (!pObjDefinition)
            return 0;
        return pObjDefinition->price;
    }
} // namespace UISimulatorSupport

namespace UISimulatorSupport
{
    bool IsSkillCatalogRating(int rating)
    {
        switch (rating)
        {
            case kCatalogRatingHunger:
            case kCatalogRatingComfort:
            case kCatalogRatingHygiene:
            case kCatalogRatingBladder:
            case kCatalogRatingEnergy:
            case kCatalogRatingFun:
            case kCatalogRatingRoom:
            case kCatalogRatingScratch:
            case kCatalogRatingChew:
            case kCatalogRatingEnvironment:
            case kCatalogRatingSocial:
                return false;
            case kCatalogRatingSkillCooking:
            case kCatalogRatingSkillMechanical:
            case kCatalogRatingSkillLogic:
            case kCatalogRatingSkillBody:
            case kCatalogRatingSkillCreativity:
            case kCatalogRatingSkillCharisma:
            case kCatalogRatingSkillCleaning:
                return true;
            default:
                return true;
        }
    }
} // namespace UISimulatorSupport

namespace UISimulatorSupport
{
    bool IsPlazaShopObject(unsigned short a, unsigned short b)
    {
        if (a != kBuildModeTypePlazaShop)
            return false;
        return IsPlazaShopCategory(b);
    }
} // namespace UISimulatorSupport

namespace UISimulatorSupport
{
    bool IsPlazaShopCategory(unsigned short c) { return (c & kPlazaShopFunctionMask) != 0; }
} // namespace UISimulatorSupport

namespace UISimulatorSupport
{
    bool SelectedSimIsPet()
    {
        if (_globals._pSelectedSim)
            return _globals._pSelectedSim->IsPet();
        return false;
    }
} // namespace UISimulatorSupport

namespace UISimulatorSupport
{
    bool IsG2DSpawned()
    {
        if (_globals.m_pG2DTarget)
            return _globals.m_pG2DTarget->IsG2DSpawned();
        return false;
    }
} // namespace UISimulatorSupport

namespace UISimulatorSupport
{
    int GetSimoleonsPerPetPoint()
    {
        float returnValue = 5.0f;
        return returnValue;
    }
} // namespace UISimulatorSupport

namespace UISimulatorSupport
{
    float GetPlazaSellBackRate()
    {
        float returnValue = 0.5f;
        return returnValue;
    }
} // namespace UISimulatorSupport

namespace UISimulatorSupport
{
    int GetPlazaSellPrice(int price) { return price * GetPlazaSellBackRate(); }
} // namespace UISimulatorSupport

namespace UISimulatorSupport
{
    int GetObjectValue(cXObject* pObject)
    {
        if (!pObject)
            return 0;

        int result = pObject->GetCurrentValue();
        ObjSelector* pObjSelector = pObject->GetSelector();
        if (!pObjSelector)
            return result;

        ObjSelector* pObjMasterSel = pObjSelector->GetMasterSelector();
        if (!pObjMasterSel)
            return result;

        ObjDefinition* pObjDefinition = pObjMasterSel->GetDefinition();
        if (pObjDefinition && IsPlazaShopObject(pObjDefinition->buildModeType, pObjDefinition->functionFlags))
        {
            result = result * GetPlazaSellBackRate();
        }

        return result;
    }
} // namespace UISimulatorSupport

namespace UISimulatorSupport
{
    bool set_interactor_to_null()
    {
        InteractorModule::InteractorManager* pIM = InteractorModule::InteractorManager::GetSingleton();
        InteractorModule::InteractorType t = pIM->GetPlayerInteractorType(0);
        switch (t)
        {
            case InteractorModule::GRAB_MANIPULATOR:
            case InteractorModule::WALL_MANIPULATOR:
            case InteractorModule::WALL_PAINTER:
            case InteractorModule::FLOOR_PAINTER:
            case InteractorModule::PLACE_MANIPULATOR:
            case InteractorModule::HUT_PLACE_MANIPULATOR:
            {
                InteractorModule::RayManipulator* pRM =
                    (InteractorModule::RayManipulator*)pIM->GetPlayerInteractor(0, t);
                if (pRM->GetIsBlueprintModeEnabled())
                    pRM->ExitBlueprintMode();
                break;
            }
            default:
                break;
        }

        bool result = InteractorModule::InteractorManager::GetSingleton()->ChangeActiveInteractorToNull(0);
        return result;
    }
} // namespace UISimulatorSupport

namespace UISimulatorSupport
{
    void SellObjectInHand()
    {
        InteractorModule::GrabManipulator* pGrabManipulator =
            (InteractorModule::GrabManipulator*)InteractorModule::InteractorManager::GetSingleton()
                ->GetPlayerInteractor(0, InteractorModule::GRAB_MANIPULATOR);
        if (!pGrabManipulator)
        {
            return;
        }

        cXObject* sellingObj = pGrabManipulator->GetPlacementObject().GetObjectInHand();
        if (!sellingObj)
        {
            return;
        }

        play_sound(kSample_ui_sell_item);
        if (!_globals.Cheats.m_cheatEnableFreeItems)
        {
            SetSimulatorFunds(GetSimulatorFunds() + GetObjectValue(sellingObj));
        }

        bool bIsALight = sellingObj->GetObjectLightSource() == kOLS_Lamp;
        pGrabManipulator->DestroyObjectInHand(InteractorModule::GrabManipulator::kDOC_Sell);
        if (bIsALight)
            InteractorModule::RecomputeLightingGrid(NULL);
        FireMarshall::GetCompositeFireValue(true);
    }
} // namespace UISimulatorSupport

namespace UISimulatorSupport
{
    void DeleteObjectInHand()
    {
        InteractorModule::GrabManipulator* pGrabManipulator =
            (InteractorModule::GrabManipulator*)InteractorModule::InteractorManager::GetSingleton()
                ->GetPlayerInteractor(0, InteractorModule::GRAB_MANIPULATOR);
        if (pGrabManipulator)
            pGrabManipulator->DestroyObjectInHand(InteractorModule::GrabManipulator::kDOC_Delete);
    }
} // namespace UISimulatorSupport

namespace UISimulatorSupport
{
    bool PlaceObjectInHandToCurrentFamilyInventory()
    {
        InteractorModule::GrabManipulator* pGrabManipulator =
            (InteractorModule::GrabManipulator*)InteractorModule::InteractorManager::GetSingleton()
                ->GetPlayerInteractor(0, InteractorModule::GRAB_MANIPULATOR);
        if (!pGrabManipulator)
            return false;

        InventoryItems* inventory = GetInventoryFromCurrentFamily();
        if (!inventory)
            return false;
        if (!inventory->CanHoldMoreNonTokens())
            return false;

        cXObject* sellingObj = pGrabManipulator->GetPlacementObject().GetObjectInHand();
        if (!sellingObj)
            return false;

        ObjSelector* sellingObjSel = sellingObj->GetSelector();
        if (!sellingObjSel)
            return false;

        if (sellingObjSel->GetDefinition()->isOwnable)
            inventory->AddOwnableItem(sellingObj);
        else
            inventory->AddObjectItem(sellingObj);

        pGrabManipulator->DestroyObjectInHand(InteractorModule::GrabManipulator::kDOC_Inventory);
        return true;
    }
} // namespace UISimulatorSupport

namespace UISimulatorSupport
{
    void NotifyInventoryOfObjectDeletion(cXObject* pObject)
    {
        if (!pObject)
        {
            return;
        }
        InventoryItems* pInventory = GetInventoryFromCurrentFamily();
        if (pInventory)
            pInventory->NotifyItemDestroyed(pObject);
    }
} // namespace UISimulatorSupport

namespace UISimulatorSupport
{
    static const int kFamilyStatPetPointsSpent = 21;

    void RecordPetPointsSpent(short numSpent)
    {
        PlayerFamilyImpl* family = (PlayerFamilyImpl*)GetNeighborhood()->GetFamily(_gd.GetSelectedFamily());
        short previousNumSpent = family->GetStatValue(kFamilyStatPetPointsSpent);
        family->SetStatValue(kFamilyStatPetPointsSpent, previousNumSpent + numSpent);
    }
} // namespace UISimulatorSupport

namespace UISimulatorSupport
{
    InventoryItems* GetInventoryFromCurrentFamily()
    {
        InventoryItems* pInv = NULL;
        if (_globals._pSelectedSim)
            pInv = _globals._pSelectedSim->GetNeighbor()->GetFamily()->GetInventory();
        return pInv;
    }
} // namespace UISimulatorSupport

namespace UISimulatorSupport
{
    InventoryItems* GetInventoryFromFamily(int familyID)
    {
        Family* family = GetNeighborhood()->GetFamily(familyID);
        if (family)
        {
            return family->GetInventory();
        }
        return NULL;
    }
} // namespace UISimulatorSupport

namespace UISimulatorSupport
{
    bool get_motives(ObjSelector* pSel, unsigned int num_motives, int* motiveValuesOut, int* motiveIDsOut)
    {
        if (!pSel)
            return false;

        ObjSelector* masterSelector = pSel->GetMasterSelector();
        if (!masterSelector)
            return false;

        eastl::multimap<int, int, eastl::greater<int> > intmap;
        unsigned int index;
        for (index = 0; index < kCatalogRatingCount; index++)
        {
            int ratingvalue = masterSelector->GetCatalogRating(index);
            if (index == kCatalogRatingEnvironment)
                ratingvalue = 0;
            if (IsSkillCatalogRating(index) && ratingvalue != 0)
                ratingvalue = kSkillCatalogRatingValue;
            intmap.insert(eastl::pair<const int, int>(ratingvalue, index));
        }

        eastl::multimap<int, int, eastl::greater<int> >::const_iterator it = intmap.begin();
        for (index = 0; index < num_motives; index++, ++it)
        {
            motiveIDsOut[index] = (*it).second;
            motiveValuesOut[index] = (*it).first;
        }

        return true;
    }
} // namespace UISimulatorSupport

namespace UISimulatorSupport
{
    ObjSelector* FindSelectorContainingResData(ObjSelector* pObjSelector)
    {
        ObjectFolder* pObjFolder = pObjSelector->GetFolder();
        ObjSelector* pCurObjSelector = pObjSelector->GetMasterSelector();
        int i = 0;
        while (pCurObjSelector)
        {
            ObjDefinition* pObjDefinition = pCurObjSelector->GetDefinition();
            if (pObjDefinition && pObjDefinition->pResData)
            {
                return pCurObjSelector;
            }

            pCurObjSelector = pObjFolder->GetNthSubSelector(pCurObjSelector, i);
            i++;
        }

        return NULL;
    }
} // namespace UISimulatorSupport

namespace UISimulatorSupport
{
    ResData* GetResDataFromSelector(ObjSelector* pSel)
    {
        pSel = FindSelectorContainingResData(pSel);
        if (!pSel)
        {
            return NULL;
        }

        return pSel->GetDefinition()->pResData;
    }
} // namespace UISimulatorSupport

namespace UISimulatorSupport
{
    unsigned int GetObjectIconFromSelector(ObjSelector* pSel)
    {
        if (!pSel)
        {
            return 0;
        }

        const ResData* pResData = GetResDataFromSelector(pSel);
        if (!pResData)
        {
            return 0;
        }

        return pResData->eorQueueShaderID;
    }
} // namespace UISimulatorSupport

namespace UISimulatorSupport
{
    unsigned int GetObjectIconFromObject(cXObject* pObject)
    {
        if (!pObject || !pObject->GetSelector())
        {
            return 0;
        }

        return GetObjectIconFromSelector(pObject->GetSelector());
    }
} // namespace UISimulatorSupport

namespace UISimulatorSupport
{
    bool GetObjSelector3dDisplayInfo(ObjSelector* pSel, ObjectDefinition* info)
    {
        if (!info || !pSel)
            return false;

        ObjSelector* pResObjSelector = FindSelectorContainingResData(pSel);
        if (!pResObjSelector)
            return false;

        ObjDefinition* pObjDefinition = pResObjSelector->GetDefinition();
        ResData* pResData = pObjDefinition->pResData;
        if (!pResData->objectStates.size())
            return false;

        ObjAnimDef& objanimdef = *pResData->objectStates.begin();
        info->modelID = objanimdef.GetModelID();
        info->characterID = pResData->eorcharacterID;
        info->animationID = objanimdef.GetAnimationID();
        info->next = NULL;
        return info->modelID != 0;
    }
} // namespace UISimulatorSupport

namespace UISimulatorSupport
{
    void CreateObjectFolderSelectorArray(ObjSelector*** output, unsigned int* count)
    {
        size_t index = 0;
        ObjSelector** selectorArray = NULL;
        unsigned int selectorCount = 0;
        ObjectFolder* pObjectFolder = GetObjectFolder();
        if (pObjectFolder)
        {
            selectorCount = pObjectFolder->CountSelectors();
            selectorArray = new ObjSelector*[selectorCount];

            ObjSelector* pObjSelector = NULL;
            index = 0;
            for (;;)
            {
                pObjSelector = pObjectFolder->GetNextSelector(pObjSelector);
                if (!pObjSelector || index >= selectorCount)
                    break;
                selectorArray[index] = pObjSelector;
                index++;
            }
        }

        *count = selectorCount;
        *output = selectorArray;
    }
} // namespace UISimulatorSupport

UISimulatorSupport::SelectorFilterFunctor::SelectorFilterFunctor()
{
    m_functionFlags = 0;
    m_maximumAspiration = -1;
    m_buildModeType = kBuildModeTypeNone;
    m_allowFlagZeroObjects = false;
    m_forceCorrectBMT = true;
}

bool UISimulatorSupport::SelectorFilterFunctor::ObjectAllowed(ObjSelector* pObjSelector)
{
    if (!pObjSelector)
    {
        return false;
    }
    if (pObjSelector->GetIsMultiTileSubObject())
    {
        return false;
    }

    const ObjDefinition* pObjDefinition = get_definition(pObjSelector);
    if (!pObjDefinition)
    {
        return false;
    }

    if (pObjDefinition->buildModeType == m_buildModeType || !m_forceCorrectBMT)
    {
        if (pObjDefinition->functionFlags == 0 && !m_allowFlagZeroObjects)
        {
            return false;
        }
        if (!(pObjDefinition->functionFlags & m_functionFlags))
        {
            return false;
        }
        if (pObjDefinition->aspirationThreshhold > m_maximumAspiration)
        {
            return false;
        }
    }
    else
    {
        return false;
    }

    return true;
}

namespace UISimulatorSupport
{
    void CreateFilteredObjectFolderSelectorArray(ObjSelector*** filteredOutput,
                                                 unsigned int* filteredOutputCount,
                                                 ObjSelector** unfilteredInput,
                                                 unsigned int unfilteredCount,
                                                 SelectorFilterFunctor* filter)
    {
        size_t selectorindex;
        ObjSelector** filteredArray = NULL;
        unsigned int filteredItemCount = 0;
        size_t filteredIndex = 0;

        for (selectorindex = 0; selectorindex < unfilteredCount; selectorindex++)
        {
            if (filter->ObjectAllowed(unfilteredInput[selectorindex]))
            {
                filteredItemCount++;
            }
        }

        if (filteredItemCount == 0)
        {
            *filteredOutputCount = 0;
            *filteredOutput = NULL;
            return;
        }

        filteredArray = new ObjSelector*[filteredItemCount];
        for (selectorindex = 0; selectorindex < unfilteredCount; selectorindex++)
        {
            if (filter->ObjectAllowed(unfilteredInput[selectorindex]))
            {
                filteredArray[filteredIndex] = unfilteredInput[selectorindex];
                filteredIndex++;
            }
        }

        *filteredOutputCount = filteredItemCount;
        *filteredOutput = filteredArray;
    }
} // namespace UISimulatorSupport

namespace UISimulatorSupport
{
    bool play_sound(unsigned int resid)
    {
        if (!UIAUDIO::Instance())
            return false;
        UIAUDIO::Instance()->PlaySound(resid);
        return true;
    }
} // namespace UISimulatorSupport

namespace UISimulatorSupport
{
    bool IsBookUnlocked(int num)
    {
        Neighborhood* pNeighborhood = GetNeighborhood();
        IGoalUnlock* pGoalUnlock = pNeighborhood->GetGoalAndUnlockData();
        return pGoalUnlock->IsUnlocked(num, -1, -1);
    }
} // namespace UISimulatorSupport

namespace UISimulatorSupport
{
    bool IsPageUnlocked(int booknum, int pagenum)
    {
        Neighborhood* pNeighborhood = GetNeighborhood();
        IGoalUnlock* pGoalUnlock = pNeighborhood->GetGoalAndUnlockData();
        return pGoalUnlock->IsUnlocked(booknum, pagenum, -1);
    }
} // namespace UISimulatorSupport

namespace UISimulatorSupport
{
    int GetGoalState(int booknum, int pagenum, int goalnum)
    {
        Neighborhood* pNeighborhood = GetNeighborhood();
        IGoalUnlock* pGoalUnlock = pNeighborhood->GetGoalAndUnlockData();
        if (!pGoalUnlock->IsUsed(booknum, pagenum, goalnum))
        {
            return kGoalStateUnused;
        }
        return pGoalUnlock->IsCompleted(booknum, pagenum, goalnum);
    }
} // namespace UISimulatorSupport

namespace UISimulatorSupport
{
    bool IsMotiveUnlocked(int motive)
    {
        Neighborhood* pNeighborhood = GetNeighborhood();
        IGoalUnlock* pGoalUnlock = pNeighborhood->GetGoalAndUnlockData();
        return pGoalUnlock->IsMotiveUnlocked(motive);
    }
} // namespace UISimulatorSupport

namespace UISimulatorSupport
{
    static const float kDeathImminentHunger = -98.0f;

    bool IsDeathImminentOrNoSim()
    {
        bool rc = false;
        if (!_globals._pSelectedSim && !_gd.IsAuthorMode())
        {
            rc = true;
        }
        else if (_globals._pSelectedSim)
        {
            float hungerMotive = _globals._pSelectedSim->GetMotives()->Motive[kMotiveHunger];
            if (hungerMotive <= kDeathImminentHunger)
                rc = true;
        }

        return rc;
    }
} // namespace UISimulatorSupport

namespace UISimulatorSupport
{
    bool CreateGrabObjectMenu(TNodeList<ISimInstance*>& objlist)
    {
        if (!objlist.Head())
            return false;

        ActionMenu* pActionMenu;
        ISimInstance* pIobject;
        cXObject* pObj;
        if (_gd.m_pH2DTarget)
        {
            pActionMenu = _gd.m_pH2DTarget->m_pActionMenu;
            if (pActionMenu)
            {
                pActionMenu->CloseMenu(false);
            }
            else
            {
                return false;
            }
        }
        else
        {
            return false;
        }

        BString2 name;
        ERShader* pShader = NULL;
        for (NLIteratorPtrType* nli = objlist.Head(); nli; nli = ENodeList::Next(nli))
        {
            pIobject = TNodeList<ISimInstance*>::GetData(nli);
            pObj = pIobject->GetXOb();
            name = GetObjectMenuName(pObj);
            int shaderid = GetShaderForObject(pObj, &pShader);
            pActionMenu->AddMenuItem(pObj, NULL, name, shaderid, pShader, false);
            if (pShader)
            {
                pShader->DelRef();
                pShader = NULL;
            }
        }

        pActionMenu->ShowMenu(false);
        return true;
    }
} // namespace UISimulatorSupport

namespace UISimulatorSupport
{
    bool ClearActionMenu()
    {
        if (_gd.m_pH2DTarget)
        {
            ActionMenu* pActionMenu = _gd.m_pH2DTarget->m_pActionMenu;
            if (pActionMenu)
            {
                pActionMenu->CloseMenu(false);
                return true;
            }
        }
        return false;
    }
} // namespace UISimulatorSupport

namespace UISimulatorSupport
{
    IGoalUnlock* GetUnlockManagerFromFamily()
    {
        Neighborhood* ngh = GetNeighborhood();
        return ngh ? ngh->GetGoalAndUnlockData() : NULL;
    }
} // namespace UISimulatorSupport

UISimulatorSupport::NumericalInputSpinner::NumericalInputSpinner() { m_framesPressed = 0; }

void UISimulatorSupport::NumericalInputSpinner::Update(unsigned int filterID)
{
    EController* pCtrl = _pCtrlMan->GetController(_pCtrlMan->GetPlayerControllerIndex());
    if (!pCtrl->GetCmdDown(ECTRL_CMD_NAVIGATE_LEFT, filterID) && !pCtrl->GetCmdDown(ECTRL_CMD_NAVIGATE_RIGHT, filterID))
    {
        m_framesPressed = 0;
    }
}

void UISimulatorSupport::NumericalInputSpinner::NotifyInputHappened() { m_framesPressed = m_framesPressed + 1; }

int UISimulatorSupport::NumericalInputSpinner::GetFramesPressed() { return m_framesPressed; }

static const float kFireCodeFirstThreshold = 0.8f;
static const float kFireCodeSecondThreshold = 0.95f;

UISimulatorSupport::FireMarshall::FireMarshall()
{
    m_seenFireCodeFirstThreshold = false;
    m_seenFireCodeSecondThreshold = false;
    m_placedObjectAfterSecondWarning = false;
    m_spawnFireCodeDialogFirstThreshold = false;
    m_spawnFireCodeDialogSecondThreshold = false;
    m_spawnFireCodeDialog = false;
    m_hasDialogOpen = false;
    m_SavedWallValue = 0.0f;
    m_SavedFenceValue = 0.0f;

    float firevalue = GetCompositeFireValue(true);
    if (firevalue > kFireCodeFirstThreshold)
    {
        m_seenFireCodeFirstThreshold = true;
        if (firevalue > kFireCodeSecondThreshold)
            m_seenFireCodeSecondThreshold = true;
    }
}

bool UISimulatorSupport::FireMarshall::HasSavedWallFenceValue() { return m_SavedWallValue + m_SavedFenceValue > 0.0f; }

void UISimulatorSupport::FireMarshall::GetSavedWallFenceValue(float& value)
{ value = m_SavedWallValue + m_SavedFenceValue; }

void UISimulatorSupport::FireMarshall::EnforceFireCode()
{
    if (m_placedObjectAfterSecondWarning && _gd.m_pH2DTarget)
    {
        float firevalue = GetCompositeFireValue(true);
        if (firevalue > kFireCodeSecondThreshold)
            _gd.m_pH2DTarget->m_StartFire = true;
    }
}

void UISimulatorSupport::FireMarshall::LaunchWarnings()
{
    if (!m_spawnFireCodeDialog && !m_spawnFireCodeDialogFirstThreshold && !m_spawnFireCodeDialogSecondThreshold)
    {
        return;
    }

    if (m_spawnFireCodeDialog)
    {
        SpawnFirecodeDialog("firecode_text_1");
        m_spawnFireCodeDialog = false;
    }
    else if (m_spawnFireCodeDialogFirstThreshold)
    {
        SpawnFirecodeDialog("firecode_text_2");
        m_spawnFireCodeDialogFirstThreshold = false;
    }
    else if (m_spawnFireCodeDialogSecondThreshold)
    {
        SpawnFirecodeDialog("firecode_text_3");
        m_spawnFireCodeDialogSecondThreshold = false;
    }
}

static const float kFireValueWithCheat = 0.97f;

float UISimulatorSupport::FireMarshall::GetObjectFireValue(bool recalculate)
{
    if (recalculate)
        _gd.GetMemoryMeterWin()->PollMemoryLevels();
    float object_meter = _gd.GetMemoryMeterWin()->m_curPercent;
    if (object_meter >= 1.0f && _globals.Cheats.m_enableBuildPastFireCode)
        return kFireValueWithCheat;
    return object_meter;
}

float UISimulatorSupport::FireMarshall::GetCompositeFireValue(bool recalculate)
{
    float wall_fence_meter = 0.0f;
    float object_meter = GetObjectFireValue(recalculate);
    if (recalculate)
    {
        int totalrooms;
        wall_fence_meter = ERoomWall::GetWallMeterValue(totalrooms);
        wall_fence_meter += EIFenceWall::GetFenceMeterValue();
        wall_fence_meter = 0.5f * wall_fence_meter;
    }

    if (object_meter > wall_fence_meter)
    {
        return object_meter;
    }
    return wall_fence_meter;
}

bool UISimulatorSupport::FireMarshall::AllowPlacement()
{
    if (GetCompositeFireValue(true) >= 1.0f)
    {
        m_spawnFireCodeDialogSecondThreshold = true;
        return false;
    }
    return true;
}

void UISimulatorSupport::FireMarshall::SpawnFirecodeDialog(char* bodyText)
{
    m_UIDialog.preselected = UIDialog::kSelection0;
    m_UIDialog.title = _globals.GetNewUIString("firecode_dialog_title", NULL);
    m_UIDialog.body = _globals.GetNewUIString(bodyText, NULL);
    m_UIDialog.m_iconShaderId = kShader_icon_warning;
    m_UIDialog.number_of_selections = 1;
    m_UIDialog.selection0 = _globals.GetNewUIString("ok", NULL);

    m_UIDialog.m_cbFtor = makeFunctor((CBFunctor1<int>*)NULL, *this, &FireMarshall::DialogSelectionCallback);
    m_UIDialog.m_cbFtorZeroInputs = makeFunctor((CBFunctor0*)NULL, *this, &FireMarshall::DialogClosedCallback);
    m_UIDialog.m_cbFtorDialogClosed = makeFunctor((CBFunctor0*)NULL, *this, &FireMarshall::DialogClosedCallback);
    m_UIDialog.timeoutEnabled = 0;

    play_sound(kSample_ui_error);
    m_hasDialogOpen = true;
    m_UIDialog.SpawnDialog();
}

void UISimulatorSupport::FireMarshall::UpdateFireCode()
{
    float firevalue = GetCompositeFireValue(true);
    if (firevalue > kFireCodeFirstThreshold)
    {
        if (!m_seenFireCodeFirstThreshold)
        {
            m_seenFireCodeFirstThreshold = true;
            m_spawnFireCodeDialogFirstThreshold = true;
        }
        else if (firevalue > kFireCodeSecondThreshold)
        {
            if (m_seenFireCodeSecondThreshold)
            {
                m_placedObjectAfterSecondWarning = true;
            }
            else
            {
                m_seenFireCodeSecondThreshold = true;
                m_spawnFireCodeDialogSecondThreshold = true;
            }
        }
    }
}

void UISimulatorSupport::FireMarshall::DialogSelectionCallback(int) { m_hasDialogOpen = false; }

void UISimulatorSupport::FireMarshall::DialogClosedCallback() { m_hasDialogOpen = false; }

UISimulatorSupport::TutorialGUIManager::TutorialGUIManager()
{
    m_TutorialIsActive = false;
    m_pTutorialDialogCallback = NULL;

    UI_OBJECT_BASE_INIT(TutorialGUIManager, "TUH");

    InstallGetVariableCommand("TUH_exists");
}

UISimulatorSupport::TutorialGUIManager::~TutorialGUIManager() { UIObjectBaseClean(); }

char* UISimulatorSupport::TutorialGUIManager::GetVariable(const char* szVar)
{
    char* retStr = (char*)SimsAptMalloc(kReturnStringSize);
    retStr[0] = 0;
    if (strcmp("TUH_exists", szVar) == 0)
    {
        strcpy(retStr, "loaded");
    }
    E_ASSERT(strlen(retStr) < kReturnStringSize);
    return retStr;
}

void UISimulatorSupport::TutorialGUIManager::TryCreateTutorialDialog(
    UISimulatorSupport::TutorialGUIManager::TutorialUnlockIndex index,
    char* titleid,
    char* bodyid,
    bool bUseNewUIStrings,
    bool bMarkDialogAsViewed,
    void (*pTutorialDialogCallback)(int))
{
    m_pTutorialDialogCallback = NULL;
    IGoalUnlock* goalUnlock = GetUnlockManagerFromFamily();
    bool prompted = goalUnlock->IsUnlocked(IGoalUnlock::kUnlockTypeTutorial, kTutorial_PopupsPrompted);
    bool disabled = goalUnlock->IsUnlocked(IGoalUnlock::kUnlockTypeTutorial, kTutorial_PopupsDisabled);
    if (!prompted || disabled == true)
    {
        return;
    }

    if (goalUnlock->IsUnlocked(IGoalUnlock::kUnlockTypeTutorial, index))
    {
        return;
    }

    _globals.m_pUIScreenManager->LoadUIScreen(UIScreenID_Dummy_TutorialSuspend);
    m_pTutorialDialogCallback = pTutorialDialogCallback;
    if (bMarkDialogAsViewed)
    {
        goalUnlock->GrantUnlock(IGoalUnlock::kUnlockTypeTutorial, index);
    }

    m_UIDialog.preselected = UIDialog::kSelection0;
    if (bUseNewUIStrings)
    {
        m_UIDialog.title = _globals.GetNewUIString(titleid, NULL);
        m_UIDialog.body = _globals.GetNewUIString(bodyid, NULL);
    }
    else
    {
        m_UIDialog.title = _globals.GetPDAString(titleid);
        m_UIDialog.body = _globals.GetPDAString(bodyid);
    }

    m_UIDialog.number_of_selections = 1;
    m_UIDialog.selection0 = _globals.GetNewUIString("ok", NULL);

    m_UIDialog.m_cbFtor = makeFunctor((CBFunctor1<int>*)NULL, *this, &TutorialGUIManager::DialogSelectionCallback);
    m_UIDialog.m_cbFtorZeroInputs = makeFunctor((CBFunctor0*)NULL, *this, &TutorialGUIManager::DialogClosedCallback);
    m_UIDialog.m_cbFtorDialogClosed = makeFunctor((CBFunctor0*)NULL, *this, &TutorialGUIManager::DialogClosedCallback);
    m_UIDialog.timeoutEnabled = 1;
    m_UIDialog.m_iconShaderId = kShader_wf_tutorial;

    m_TutorialIsActive = true;
    m_UIDialog.SpawnDialog();
}

void UISimulatorSupport::TutorialGUIManager::DialogSelectionCallback(int selection)
{
    if (m_pTutorialDialogCallback)
        m_pTutorialDialogCallback(selection);
    m_TutorialIsActive = false;
    _globals.m_pUIScreenManager->UnloadUIScreen(UIScreenID_Dummy_TutorialSuspend);
}

void UISimulatorSupport::TutorialGUIManager::DialogClosedCallback()
{
    if (m_pTutorialDialogCallback)
        m_pTutorialDialogCallback(-1);
    m_TutorialIsActive = false;
    _globals.m_pUIScreenManager->UnloadUIScreen(UIScreenID_Dummy_TutorialSuspend);
}

UISimulatorSupport::UICatalogItemObject::UICatalogItemObject() { m_pObjSelector = NULL; }

void UISimulatorSupport::UICatalogItemObject::Initialize(int guid)
{
    m_pObjSelector = get_obj_selector(guid);
    const ResData* pResData = GetResDataFromSelector(m_pObjSelector);
    if (pResData->eorQueueShaderID != 0)
    {
        m_SmallShaderID = pResData->eorQueueShaderID;
    }
    else
    {
        m_SmallShaderID = kShader_shd_____;
    }
}

void UISimulatorSupport::UICatalogItemObject::GetName(unsigned short* pDst) const
{ UISimulatorSupport::get_name(m_pObjSelector, pDst); }

void UISimulatorSupport::UICatalogItemObject::GetDesc(unsigned short* dest) const
{ UISimulatorSupport::get_desc(m_pObjSelector, dest); }

int UISimulatorSupport::UICatalogItemObject::GetPrice() const
{
    int price = UISimulatorSupport::get_price(m_pObjSelector);
    return price;
}

int UISimulatorSupport::UICatalogItemObject::GetUnlockLevel() const
{
    if (m_pObjSelector)
    {
        ObjDefinition* def = m_pObjSelector->GetDefinition();
        if (def)
            return def->aspirationThreshhold;
    }
    return 0;
}

bool UISimulatorSupport::UICatalogItemObject::GetMotives(int* motiveValuesOut, int* b) const
{ return get_motives(m_pObjSelector, kNumMotives, motiveValuesOut, b); }

bool UISimulatorSupport::UICatalogItemObject::IsPutInHand() const
{
    if (m_pObjSelector)
    {
        return m_pObjSelector->GetDefinition()->isCarryable != 0;
    }
    return false;
}

bool UISimulatorSupport::UICatalogItemObject::CanAddToInventory(InventoryItems* pInventory) const
{
    if (pInventory)
    {
        return pInventory->CanHoldMoreNonTokens();
    }
    return false;
}

void UISimulatorSupport::UICatalogItemObject::AddToInventory(InventoryItems* pInventory) const
{
    if (m_pObjSelector && pInventory)
    {
        if (m_pObjSelector->GetDefinition()->isOwnable != 0)
        {
            pInventory->AddOwnableItem(m_pObjSelector->GetGUID());
        }
        else
        {
            pInventory->AddObjectItem(m_pObjSelector->GetGUID());
        }
    }
}

bool UISimulatorSupport::UICatalogItemObject::Get3DShader(ObjectDefinition* info)
{ return UISimulatorSupport::GetObjSelector3dDisplayInfo(m_pObjSelector, info); }

bool UISimulatorSupport::UICatalogItemObject::IsRecentlyUnlocked() const { return false; }

void UISimulatorSupport::UICatalogItemObject::SetRecentlyUnlockedStatus(bool) {}

UISimulatorSupport::UICatalogItemIngredient::UICatalogItemIngredient() { m_pIngredient = NULL; }

void UISimulatorSupport::UICatalogItemIngredient::Initialize(short tokenID)
{ Initialize(GetIngredientManager()->FindIngredientToken(tokenID)); }

void UISimulatorSupport::UICatalogItemIngredient::Initialize(const IngredientToken* pIngredient)
{
    m_pIngredient = pIngredient;
    m_SmallShaderID = pIngredient->GetSmallShaderSymbol();
}

void UISimulatorSupport::UICatalogItemIngredient::GetName(unsigned short* dest) const
{
    ELocString name;
    if (m_pIngredient->GetName(name))
    {
        ewcscpy(dest, name.c_str());
    }
}

void UISimulatorSupport::UICatalogItemIngredient::GetDesc(unsigned short* dest) const
{
    ELocString desc;
    if (m_pIngredient->GetDescription(desc))
    {
        ewcscpy(dest, desc.c_str());
    }
}

int UISimulatorSupport::UICatalogItemIngredient::GetPrice() const { return m_pIngredient->m_Cost; }

int UISimulatorSupport::UICatalogItemIngredient::GetUnlockLevel() const { return m_pIngredient->m_UnlockLevel; }

bool UISimulatorSupport::UICatalogItemIngredient::GetMotives(int* motiveValuesOut, int* motiveIDsOut) const
{
    motiveValuesOut[0] = m_pIngredient->m_HungerModifier;
    motiveIDsOut[0] = kCatalogRatingHunger;

    if (m_pIngredient->m_StoreAvailability == kPlazaShopFunctionFlagSmoothie ||
        m_pIngredient->m_StoreAvailability == kPlazaShopFunctionFlagIceCream)
    {
        motiveValuesOut[1] = m_pIngredient->m_FunModifier;
        motiveIDsOut[1] = kCatalogRatingFun;
    }
    else
    {
        motiveValuesOut[1] = m_pIngredient->m_BladderModifier;
        motiveIDsOut[1] = kCatalogRatingBladder;
    }

    motiveValuesOut[2] = m_pIngredient->m_EnergyModifier;
    motiveIDsOut[2] = kCatalogRatingEnergy;
    return false;
}

bool UISimulatorSupport::UICatalogItemIngredient::CanAddToInventory(InventoryItems*) const { return true; }

void UISimulatorSupport::UICatalogItemIngredient::AddToInventory(InventoryItems* pInventory) const
{ pInventory->AddTokenItem(m_pIngredient->m_ID, 1); }

void UISimulatorSupport::UICatalogItemIngredient::AddToInventory(InventoryItems* pInventory, int count) const
{ pInventory->AddTokenItem(m_pIngredient->m_ID, count); }

bool UISimulatorSupport::UICatalogItemIngredient::GetBigShader(unsigned int* output)
{
    *output = m_pIngredient->GetLargeShaderSymbol();
    return true;
}

bool UISimulatorSupport::UICatalogItemIngredient::IsRecentlyUnlocked() const { return false; }

void UISimulatorSupport::UICatalogItemIngredient::SetRecentlyUnlockedStatus(bool) {}

UISimulatorSupport::UICatalogItemInventoryToken::UICatalogItemInventoryToken() { m_pInventoryToken = NULL; }

void UISimulatorSupport::UICatalogItemInventoryToken::Initialize(const InventoryTokens* invToken)
{
    m_pInventoryToken = invToken;
    m_SmallShaderID = invToken->GetSmallShaderSymbol(true);
}

void UISimulatorSupport::UICatalogItemInventoryToken::GetName(unsigned short* dest) const
{
    ELocString temp;
    if (m_pInventoryToken->GetName(temp))
    {
        ewcscpy(dest, temp.c_str());
    }
    else
    {
        ewcscpy(dest, (const unsigned short*)L"<COLOR_FFFF0000>-missing-name-");
    }
}

void UISimulatorSupport::UICatalogItemInventoryToken::GetDesc(unsigned short* dest) const
{
    ELocString temp;
    if (m_pInventoryToken->GetDescription(temp))
    {
        ewcscpy(dest, temp.c_str());
    }
    else
    {
        ewcscpy(dest, (const unsigned short*)L"<COLOR_FFFF0000>-missing-description-");
    }
}

int UISimulatorSupport::UICatalogItemInventoryToken::GetPrice() const { return 0; }

int UISimulatorSupport::UICatalogItemInventoryToken::GetUnlockLevel() const { return 0; }

bool UISimulatorSupport::UICatalogItemInventoryToken::GetMotives(int* motiveValuesOut, int* motiveIDsOut) const
{
    if (m_pInventoryToken && m_pInventoryToken->FCS_ID)
    {
        IngredientManager* pIngredientManager = GetIngredientManager();
        const IngredientToken* pIngredientToken = pIngredientManager->FindIngredientToken(m_pInventoryToken->FCS_ID);
        if (pIngredientToken)
            if (pIngredientToken)
            {
                motiveValuesOut[0] = pIngredientToken->m_HungerModifier;
                motiveIDsOut[0] = kCatalogRatingHunger;
                motiveValuesOut[1] = pIngredientToken->m_BladderModifier;
                motiveIDsOut[1] = kCatalogRatingBladder;
                motiveValuesOut[2] = pIngredientToken->m_EnergyModifier;
                motiveIDsOut[2] = kCatalogRatingEnergy;
            }
    }
    return false;
}

bool UISimulatorSupport::UICatalogItemInventoryToken::CanAddToInventory(InventoryItems*) const { return true; }

void UISimulatorSupport::UICatalogItemInventoryToken::AddToInventory(InventoryItems* items) const
{ items->AddTokenItem((short)m_pInventoryToken->ID, 1); }

void UISimulatorSupport::UICatalogItemInventoryToken::AddToInventory(InventoryItems* items, int count) const
{ items->AddTokenItem(m_pInventoryToken->ID, count); }

bool UISimulatorSupport::UICatalogItemInventoryToken::GetBigShader(unsigned int* output)
{
    if (m_pInventoryToken->GetLargeShaderSymbol(true))
    {
        *output = m_pInventoryToken->GetLargeShaderSymbol(true);
        return true;
    }
    return false;
}

bool UISimulatorSupport::UICatalogItemInventoryToken::IsEatFromInventory() const
{ return (m_pInventoryToken->flags & InventoryTokens::kFlagsEatFromInventory) != 0; }

bool UISimulatorSupport::UICatalogItemInventoryToken::IsPutInHand() const
{ return (m_pInventoryToken->flags & InventoryTokens::kFlagsInHand) != 0; }

bool UISimulatorSupport::UICatalogItemInventoryToken::IsCultivatable() const
{ return (m_pInventoryToken->flags & InventoryTokens::kFlagsCanBePlanted) != 0; }

bool UISimulatorSupport::UICatalogItemInventoryToken::IsRecentlyUnlocked() const { return false; }

void UISimulatorSupport::UICatalogItemInventoryToken::SetRecentlyUnlockedStatus(bool) {}

UISimulatorSupport::UICatalogItemClothing::UICatalogItemClothing()
{
    m_pClothingItem = NULL;
    m_pCatalogToken = NULL;
}

void UISimulatorSupport::UICatalogItemClothing::Initialize(InventoryItem* pInventoryItem)
{
    if (pInventoryItem && pInventoryItem->IsClothing())
    {
        m_pClothingItem = (ClothingItem*)pInventoryItem;
        m_pCatalogToken = m_pClothingItem->GetCatalogToken();
        if (m_pCatalogToken)
        {
            m_SmallShaderID = m_pClothingItem->GetSmallIconID();
        }
    }
}

void UISimulatorSupport::UICatalogItemClothing::GetName(unsigned short* dest) const
{
    if (m_pCatalogToken == NULL)
    {
        E_ASSERT(m_pClothingItem->GetClothingItemLookup());
        ewcscpy(dest, (const unsigned short*)L"<COLOR_FFFF0000>-missing-name-");
    }
    else if (m_pCatalogToken->m_Name.IsValid() && ewcslen(m_pCatalogToken->m_Name.c_str()) != 0)
    {
        ewcscpy(dest, m_pCatalogToken->m_Name.c_str());
    }
    else
    {
        E_ASSERT(m_pClothingItem->GetClothingItemLookup());
        ewcscpy(dest, (const unsigned short*)L"<COLOR_FFFF0000>-missing-name-");
    }
}

void UISimulatorSupport::UICatalogItemClothing::GetDesc(unsigned short* dest) const
{
    if (m_pCatalogToken == NULL)
    {
        E_ASSERT(m_pClothingItem->GetClothingItemLookup());
        ewcscpy(dest, (const unsigned short*)L"<COLOR_FFFF0000>-missing-description-");
    }
    else if (m_pCatalogToken->m_Desc.IsValid() && ewcslen(m_pCatalogToken->m_Desc.c_str()) != 0)
    {
        ewcscpy(dest, m_pCatalogToken->m_Desc.c_str());
    }
    else
    {
        E_ASSERT(m_pClothingItem->GetClothingItemLookup());
        ewcscpy(dest, (const unsigned short*)L"<COLOR_FFFF0000>-missing-description-");
    }
}

int UISimulatorSupport::UICatalogItemClothing::GetPrice() const { return 0; }

int UISimulatorSupport::UICatalogItemClothing::GetUnlockLevel() const { return 0; }

bool UISimulatorSupport::UICatalogItemClothing::GetMotives(int*, int*) const { return false; }

bool UISimulatorSupport::UICatalogItemClothing::CanAddToInventory(InventoryItems*) const { return true; }

void UISimulatorSupport::UICatalogItemClothing::AddToInventory(InventoryItems* items) const
{ items->AddItem(m_pClothingItem); }

void UISimulatorSupport::UICatalogItemClothing::AddToInventory(InventoryItems* items, int) const
{ items->AddItem(m_pClothingItem); }

bool UISimulatorSupport::UICatalogItemClothing::GetBigShader(unsigned int* output)
{
    if (GetClothingItem())
    {
        *output = GetClothingItem()->GetSmallIconID();
        return true;
    }
    else if (m_pCatalogToken)
    {
        *output = m_pCatalogToken->m_LargeIconID;
        return true;
    }
    *output = 0;
    return false;
}

bool UISimulatorSupport::UICatalogItemClothing::IsRecentlyUnlocked() const { return false; }

void UISimulatorSupport::UICatalogItemClothing::SetRecentlyUnlockedStatus(bool) {}
