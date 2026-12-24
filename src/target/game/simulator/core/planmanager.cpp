#include "target/game/simulator/core/planmanager.h"
#include "common/base/core/e_debug.h"
#include "common/base/core/e_locstring.h"
#include "target/game/simulator/core/globs.h"
#include "target/game/simulator/core/objectfolder.h"
#include "target/game/simulator/core/objselector.h"
#include "target/game/simulator/core/catalogtoken.h"
#include "target/game/simulator/core/inventory_tokens.h"
#include "target/game/simulator/core/inventory.h"
#include <EASTL/internal/fixed_pool.h>
#include <EASTL/fixed_list.h>
#include <EASTL/fixed_map.h>
#include "common/engine/resource/e_rquickdata.h"
#include "target/game/simulator/core/recon.h"
#include "target/game/ui/core/uiaudio.h"
#include "target/game/simulator/core/edithdialogprim.h"
#include "target/game/simulator/core/neighborhood.h"
#include "target/game/simulator/core/igoalunlock.h"
#include "target/game/simulator/qdata/objdefinition.h"
#include "target/game/global.h"
#include "target/game/simulator/utility/srand.h"
#include "target/game/simulator/core/person.h"
#include "target/game/simulator/core/neighbor.h"
#include "target/game/simulator/qdata/resdata.h"
#include "target/game/simulator/core/lotmanager.h"
#include "target/game/simulator/core/objectmodule.h"
#include "target/game/simulator/core/object.h"
#include "target/game/simulator/core/world.h"
#include "target/game/assets/samples.h"
#include "target/game/assets/shaders.h"
#include "target/game/ui/targets/kfttarget.h"

const unsigned short* tempClothingName = (const unsigned short*)L"Temp Clothing Name";
const unsigned short* tempClothingDesc = (const unsigned short*)L"Temp Clothing Desc";
PlanManager* PlanManager::_pPlanManager = NULL;
bool PlanManager::cheatShowAllPlans = false;
bool PlanManager::cheatIgnoreRequirements = false;
bool PlanManager::cheatIgnoreResources = false;

static const int kUnlockingTimerStepMS = 42;

PlanManager* PlanManager::GetInstance()
{
    if (!_pPlanManager)
    {
        _pPlanManager = new PlanManager;
    }
    return _pPlanManager;
}

bool Plan::GetName(ELocString& name) const
{
    if (catalogRef)
    {
        name = catalogRef->m_Name;
        return true;
    }

    E_ASSERT(type != kPlanTypeToken);
    if (type == kPlanTypeObject || type == kPlanTypeTokenObject)
    {
        ObjSelector* sel = GetObjectFolder()->GetSelectorByGUID(GUID);
        if (!sel)
        {
            return false;
        }

        name = sel->GetSelectorCatalogName();
        return true;
    }

    if (type == kPlanTypeClothing)
    {
        name.SetPtr(&tempClothingName);
    }
    return false;
}

bool Plan::GetDescription(ELocString& desc) const
{
    if (catalogRef)
    {
        desc = catalogRef->m_Desc;
        return true;
    }

    E_ASSERT(type != kPlanTypeToken);
    if (type == kPlanTypeObject || type == kPlanTypeTokenObject)
    {
        ObjSelector* sel = GetObjectFolder()->GetSelectorByGUID(GUID);
        if (!sel)
        {
            return false;
        }

        desc = sel->GetSelectorCatalogDescription();
        return true;
    }

    if (type == kPlanTypeClothing)
    {
        desc.SetPtr(&tempClothingDesc);
    }
    return false;
}

unsigned int Plan::GetLargeShaderSymbol() const
{
    if (catalogRef && catalogRef->m_LargeIconID)
    {
        return catalogRef->m_LargeIconID;
    }

    if (type == kPlanTypeTokenObject)
    {
        InventoryItems* pInventory = InventoryItems::GetTribeInventory();
        if (pInventory)
        {
            const InventoryTokens* token = InventoryItems::GetTokenFromID(tokenID);
            if (token && token->GetLargeShaderSymbol(false))
            {
                return token->GetLargeShaderSymbol(false);
            }
        }

        ObjSelector* sel = GetObjectFolder()->GetSelectorByGUID(GUID);
        if (!sel)
        {
            return kShader_rel_friend;
        }

        ObjDefinition* pObjDefinition = sel->GetDefinition();
        if (pObjDefinition)
        {
            ResData* pResData = pObjDefinition->pResData;
            if (pResData && pResData->eorQueueShaderID)
            {
                return pResData->eorQueueShaderID;
            }
        }

        return kShader_rel_friend;
    }
    else if (type == kPlanTypeObject)
    {
        ObjSelector* sel = GetObjectFolder()->GetSelectorByGUID(GUID);
        if (!sel)
        {
            return kShader_rel_friend;
        }

        ObjDefinition* pObjDefinition = sel->GetDefinition();
        if (pObjDefinition)
        {
            ResData* pResData = pObjDefinition->pResData;
            if (pResData && pResData->eorQueueShaderID)
            {
                return pResData->eorQueueShaderID;
            }
        }

        return kShader_rel_friend;
    }
    else if (type == kPlanTypeToken)
    {
        InventoryItems* pInventory = InventoryItems::GetTribeInventory();
        if (pInventory)
        {
            const InventoryTokens* token = InventoryItems::GetTokenFromID(tokenID);
            if (token && token->GetLargeShaderSymbol(false))
            {
                return token->GetLargeShaderSymbol(false);
            }
        }

        return kShader_rel_friend;
    }

    return kShader_rel_friend;
}

unsigned int Plan::GetSmallShaderSymbol() const
{
    if (catalogRef && catalogRef->m_SmallIconID)
    {
        return catalogRef->m_SmallIconID;
    }

    if (type == kPlanTypeTokenObject)
    {
        InventoryItems* pInventory = InventoryItems::GetTribeInventory();
        if (pInventory)
        {
            const InventoryTokens* token = InventoryItems::GetTokenFromID(tokenID);
            if (token && token->GetSmallShaderSymbol(false))
            {
                return token->GetSmallShaderSymbol(false);
            }
        }

        ObjSelector* sel = GetObjectFolder()->GetSelectorByGUID(GUID);
        if (!sel)
        {
            return kShader_rel_friend;
        }

        ObjDefinition* pObjDefinition = sel->GetDefinition();
        if (pObjDefinition)
        {
            ResData* pResData = pObjDefinition->pResData;
            if (pResData && pResData->eorQueueShaderID)
            {
                return pResData->eorQueueShaderID;
            }
        }

        return kShader_rel_friend;
    }
    else if (type == kPlanTypeObject)
    {
        ObjSelector* sel = GetObjectFolder()->GetSelectorByGUID(GUID);
        if (!sel)
        {
            return kShader_rel_friend;
        }

        ObjDefinition* pObjDefinition = sel->GetDefinition();
        if (pObjDefinition)
        {
            ResData* pResData = pObjDefinition->pResData;
            if (pResData && pResData->eorQueueShaderID)
            {
                return pResData->eorQueueShaderID;
            }
        }

        return kShader_rel_friend;
    }
    else if (type == kPlanTypeToken)
    {
        InventoryItems* pInventory = InventoryItems::GetTribeInventory();
        if (pInventory)
        {
            const InventoryTokens* token = InventoryItems::GetTokenFromID(tokenID);
            if (token && token->GetSmallShaderSymbol(false))
            {
                return token->GetSmallShaderSymbol(false);
            }
        }

        return kShader_rel_friend;
    }

    return kShader_rel_friend;
}

unsigned short Plan::GetResourceID(int index) const
{
    if (index >= resourceCount.size())
    {
        return 0;
    }

    InventoryTokens* token = NULL;
    switch (index)
    {
        case 0:
            token = resource_0;
            break;
        case 1:
            token = resource_1;
            break;
        case 2:
            token = resource_2;
            break;
        case 3:
            token = resource_3;
            break;
        case 4:
            token = resource_4;
            break;
    }

    return token ? token->ID : 0;
}

InventoryTokens* Plan::GetResource(int index) const
{
    if (index >= resourceCount.size())
    {
        return NULL;
    }

    InventoryTokens* token = NULL;
    switch (index)
    {
        case 0:
            token = resource_0;
            break;
        case 1:
            token = resource_1;
            break;
        case 2:
            token = resource_2;
            break;
        case 3:
            token = resource_3;
            break;
        case 4:
            token = resource_4;
            break;
    }

    return token;
}

int Plan::GetResourceCount(int index) const
{
    if (index < resourceCount.size())
    {
        return resourceCount[index];
    }
    return 0;
}

bool Plan::ChargeTheSimForThePlan() const
{
    InventoryItems* inventory = InventoryItems::GetTribeInventory();
    int i;
    if (!inventory)
    {
        return false;
    }

    if (PlanManager::GetInstance()->IgnoringRequirements())
    {
        return true;
    }

    for (i = 0; i < resourceCount.size(); i++)
    {
        InventoryTokens* resource = GetResource(i);
        if (inventory->GetTokenItemCount(resource->ID) < resourceCount[i])
        {
            return false;
        }
    }

    for (i = 0; i < resourceCount.size(); i++)
    {
        InventoryTokens* resource = GetResource(i);
        int index = inventory->GetTokenItemIndex(resource->ID);
        inventory->RemoveItem(index, resourceCount[i]);
    }

    return true;
}

int Plan::GetRequirementType(int index) const
{
    if (index < requirementsType.size())
    {
        if (requirementsCategory[index] == kPlanRequirementSkill)
        {
            return requirementsType[index] - 1;
        }

        return requirementsType[index];
    }

    return 0;
}

int Plan::GetRequirementLevel(int index) const
{
    if (index < requirementsLevel.size())
    {
        return requirementsLevel[index];
    }
    return 0;
}

bool Plan::DoesSimFillRequirement(int index, int crafting_object) const
{
    if (index >= requirementsCategory.size())
    {
        return false;
    }
    if (PlanManager::GetInstance()->IgnoringRequirements())
    {
        return true;
    }

    switch (requirementsCategory[index])
    {
        case kPlanRequirementTool:
        {
            InventoryItems* pInventory = InventoryItems::GetTribeInventory();
            if (!pInventory)
            {
                return false;
            }

            short tokenID = 0;
            return pInventory->DoesSimHaveTool(requirementsType[index], requirementsLevel[index], tokenID);
        }
        case kPlanRequirementSkill:
        {
            int skillLevel = _globals._pSelectedSim->GetNeighbor()->GetNeighborPersonData(GetRequirementType(index)) /
                             Neighbor::kSkillPointsPerLevel;
            return skillLevel >= requirementsLevel[index];
        }
        case kPlanRequirementCraftingObject:
            return IsMadeAtObject(crafting_object);
    }

    return false;
}

unsigned int Plan::GetRequirementShader(int index) const
{
    if (index >= requirementsCategory.size())
    {
        return kShader_shd_____;
    }

    switch (requirementsCategory[index])
    {
        case kPlanRequirementTool:
            switch (requirementsType[index])
            {
                case kToolFamilyKnife:
                    return kShader_isproppocketknife_action_queue;
                case kToolFamilySword:
                    return kShader_isproptoolmachete_action_queue;
                case kToolFamilyAxe:
                    return kShader_ispropaxeshell_action_queue;
                case kToolFamilyHammer:
                    return kShader_isprophammermetal_action_queue;
                case kToolFamilyChisel:
                    return kShader_ocs_tool_chisel_metal;
                case kToolFamilyHoe:
                    return kShader_isprophoemetal_action_queue;
                default:
                    return kShader_shd_____;
            }

        case kPlanRequirementSkill:
            switch (GetRequirementType(index))
            {
                case Neighbor::kNeighborDataCookingSkill:
                    return kShader_cat_skill_cooking;
                case Neighbor::kNeighborDataRepairSkill:
                    return kShader_cat_skill_mech;
                case Neighbor::kNeighborDataSocialSkill:
                    return kShader_cat_skill_charisma;
                case Neighbor::kNeighborDataPhysicalSkill:
                    return kShader_cat_skill_body;
                case Neighbor::kNeighborDataLogicSkill:
                    return kShader_cat_skill_logic;
                case Neighbor::kNeighborDataCreativitySkill:
                    return kShader_cat_skill_creativity;
                default:
                    return kShader_shd_____;
            }

        case kPlanRequirementCraftingObject:
            switch (requirementsType[index])
            {
                case kPlanCraftingObjectWorkbench:
                    switch (requirementsLevel[index])
                    {
                        case kPlanWorkbenchStone:
                            return kShader_isstoneworkbench_action_queue;
                        case kPlanWorkbenchBamboo:
                            return kShader_bambooworkbench_action_queue;
                        case kPlanWorkbenchWood:
                            return kShader_iswoodenworkbench_action_queue;
                    }
                    break;
                case kPlanCraftingObjectForge:
                    return kShader_isforge_action_queue;
                case kPlanCraftingObjectFirePit:
                    return kShader_crafting_object_fire_pit;
                case kPlanCraftingObjectStove:
                    return kShader_crafting_object_stove;
                case kPlanCraftingObjectHitchingPostRaft:
                    return kShader_hitchingpostancient_action_queue;
                case kPlanCraftingObjectHitchingPostCanoe:
                    return kShader_hitchingpostaged_action_queue;
                case kPlanCraftingObjectHitchingPostCatamaran:
                    return kShader_hitchingpostfinal_action_queue;
                case kPlanCraftingObjectRopeBridge:
                    return kShader_isportalropebridge_action_queue;
                default:
                    return kShader_shd_____;
            }
            break;
    }

    return kShader_shd_____;
}

bool Plan::GetRequirementName(int index, ELocString& name) const
{
    if (index >= requirementsCategory.size() || index >= requirementsType.size())
    {
        return false;
    }

    switch (requirementsCategory[index])
    {
        case kPlanRequirementTool:
            switch (requirementsType[index])
            {
                case kToolFamilyKnife:
                    name = _globals.GetPDAString("req_knife");
                    return true;
                case kToolFamilySword:
                    name = _globals.GetPDAString("req_sword");
                    return true;
                case kToolFamilyAxe:
                    name = _globals.GetPDAString("req_axe");
                    return true;
                case kToolFamilyHammer:
                    name = _globals.GetPDAString("req_hammer");
                    return true;
                case kToolFamilyChisel:
                    name = _globals.GetPDAString("req_chisel");
                    return true;
                case kToolFamilyHoe:
                    name = _globals.GetPDAString("req_hoe");
                    return true;
                default:
                    name = _globals.GetPDAString("header_tools");
                    return true;
            }

        case kPlanRequirementSkill:
            switch (GetRequirementType(index))
            {
                case Neighbor::kNeighborDataCookingSkill:
                    name = _globals.GetPDAString("skill_cooking");
                    return true;
                case Neighbor::kNeighborDataRepairSkill:
                    name = _globals.GetPDAString("skill_mechanical");
                    return true;
                case Neighbor::kNeighborDataSocialSkill:
                    name = _globals.GetPDAString("skill_charisma");
                    return true;
                case Neighbor::kNeighborDataPhysicalSkill:
                    name = _globals.GetPDAString("skill_body");
                    return true;
                case Neighbor::kNeighborDataLogicSkill:
                    name = _globals.GetPDAString("skill_logic");
                    return true;
                case Neighbor::kNeighborDataCreativitySkill:
                    name = _globals.GetPDAString("skill_creativity");
                    return true;
                default:
                    name = _globals.GetPDAString("skill_skills");
                    return true;
            }

        case kPlanRequirementCraftingObject:
            switch (requirementsType[index])
            {
                case kPlanCraftingObjectWorkbench:
                    name = _globals.GetPDAString("req_bench");
                    return true;
                case kPlanCraftingObjectForge:
                    name = _globals.GetPDAString("req_forge");
                    return true;
                case kPlanCraftingObjectFirePit:
                    name = _globals.GetPDAString("req_firepit");
                    return true;
                case kPlanCraftingObjectStove:
                    name = _globals.GetPDAString("req_stove");
                    return true;
                case kPlanCraftingObjectHitchingPostRaft:
                {
                    ObjSelector* pSel = GetObjectFolder()->GetSelectorByGUID(kGUID_portal_hitchingpost_raft);
                    if (pSel)
                    {
                        name = pSel->GetSelectorCatalogShortName();
                        return true;
                    }
                }
                case kPlanCraftingObjectHitchingPostCanoe:
                {
                    ObjSelector* pSel = GetObjectFolder()->GetSelectorByGUID(kGUID_portal_hitchingpost_canoe_aged);
                    if (pSel)
                    {
                        name = pSel->GetSelectorCatalogShortName();
                        return true;
                    }
                }
                case kPlanCraftingObjectHitchingPostCatamaran:
                {
                    ObjSelector* pSel = GetObjectFolder()->GetSelectorByGUID(kGUID_portal_hitchingpost_catamaran);
                    if (pSel)
                    {
                        name = pSel->GetSelectorCatalogShortName();
                        return true;
                    }
                }
                case kPlanCraftingObjectRopeBridge:
                {
                    ObjSelector* pSel = GetObjectFolder()->GetSelectorByGUID(kGUID_portal_ropebridge);
                    if (pSel)
                    {
                        name = pSel->GetSelectorCatalogShortName();
                        return true;
                    }
                }
                default:
                    name = _globals.GetPDAString("header_other_objects");
                    return true;
            }
    }

    return false;
}

int Plan::GetCatalogMotive(int index) const
{
    if (index < catalogMotive.size())
    {
        switch (catalogMotive[index])
        {
            case kMotiveEnergy:
                return kCatalogRatingEnergy;
            case kMotiveComfort:
                return kCatalogRatingComfort;
            case kMotiveHunger:
                return kCatalogRatingHunger;
            case kMotiveHygiene:
                return kCatalogRatingHygiene;
            case kMotiveBladder:
                return kCatalogRatingBladder;
            case kMotiveRoom:
                return kCatalogRatingRoom;
            case kMotiveSocial:
                return kCatalogRatingSocial;
            case kMotiveFun:
            default:
                return kCatalogRatingFun;
        }
    }

    return 0;
}

int Plan::GetCatalogValue(int index) const
{
    if (index < catalogValue.size())
    {
        return catalogValue[index];
    }
    return 0;
}

signed short Plan::GetSkillToImprove() const
{
    switch (skillToImprove)
    {
        case kPlanSkillCooking:
            return Neighbor::kNeighborDataCookingSkill;
        case kPlanSkillCharisma:
            return Neighbor::kNeighborDataSocialSkill;
        case kPlanSkillMechanical:
            return Neighbor::kNeighborDataRepairSkill;
        case kPlanSkillCreativity:
            return Neighbor::kNeighborDataCreativitySkill;
        case kPlanSkillBody:
            return Neighbor::kNeighborDataPhysicalSkill;
        case kPlanSkillLogic:
            return Neighbor::kNeighborDataLogicSkill;
        default:
            return 0;
    }
}

bool Plan::UnlockedToStart() const
{
    for (int i = 0; i < GetNumberOfUnlocks(); i++)
    {
        if (unlockRule[i] == kPlanUnlockAtStart)
        {
            return true;
        }
    }
    return false;
}

bool Plan::PutItemInHand() const
{
    if (type == kPlanTypeTokenObject)
    {
        if (tokenID == kTokenTorch)
        {
            return true;
        }

        InventoryItems* pInventory = InventoryItems::GetTribeInventory();
        if (!pInventory)
        {
            return false;
        }

        const InventoryTokens* token = InventoryItems::GetTokenFromID(tokenID);
        if (token && (token->flags & InventoryTokens::kFlagsFastTool))
        {
            return true;
        }
    }

    return false;
}

bool Plan::PutItemOnGround() const
{
    for (int i = 0; i < requirementsCategory.size(); i++)
    {
        if (requirementsCategory[i] == kPlanRequirementCraftingObject)
        {
            return true;
        }
    }
    return false;
}

bool Plan::PutItemInInventory() const
{
    if (type == kPlanTypeToken || type == kPlanTypeTokenObject)
    {
        if (tokenID == kTokenTorch)
        {
            return false;
        }

        return true;
    }

    if (type == kPlanTypeClothing)
    {
        return true;
    }

    if (PutItemOnGround())
    {
        return false;
    }

    return true;
}

bool Plan::AddTokenToInventory() const
{
    if (type == kPlanTypeToken || type == kPlanTypeTokenObject)
    {
        if (tokenID == kTokenTorch)
        {
            return false;
        }

        return true;
    }

    return false;
}

signed short Plan::GetConstructionMotion() const
{
    signed short prop = GetToolUsed();
    switch (prop)
    {
        case kToolPropHammer:
            if (IsMadeAtObject(KFTTarget::eKFTType_forge))
            {
                return kCraftingMotionHeavyHammering;
            }

            return kCraftingMotionHammering;
        case kToolPropChisel:
            return kCraftingMotionHammering;
        case kToolPropMortar:
            return kCraftingMotionGrinding;
        case kToolPropBag:
            return kCraftingMotionPouring;
        case kToolPropSewingKit:
            return kCraftingMotionSewing;
        case kToolPropKnife:
            return kCraftingMotionCutting;
        default:
            return kCraftingMotionWeaving;
    }
}

signed short Plan::GetResourcePile() const { return resourcePile; }

signed short Plan::GetToolUsed() const
{
    signed short propTool = kToolPropHand;
    if (type == kPlanTypeRecipe)
    {
        return kToolPropMortar;
    }

    if (type == kPlanTypeToken)
    {
        if (tokenID == kTokenDeathDaisyPotion)
        {
            return kToolPropMortar;
        }
        if (tokenID >= kTokenBlackDye && tokenID <= kTokenYellowDye)
        {
            return kToolPropMortar;
        }
    }

    if (ClayOrSandRequired())
    {
        return kToolPropBag;
    }

    for (int i = 0; i < requirementsCategory.size(); i++)
    {
        if (requirementsCategory[i] != kPlanRequirementTool)
        {
            continue;
        }

        switch (requirementsType[i])
        {
            case kToolFamilyKnife:
            case kToolFamilySword:
                if (propTool < kToolPropKnife)
                {
                    propTool = kToolPropKnife;
                }
                break;
            case kToolFamilyAxe:
                break;
            case kToolFamilyHammer:
                if (propTool < kToolPropHammer)
                {
                    propTool = kToolPropHammer;
                }
                break;
            case kToolFamilyChisel:
                if (propTool < kToolPropChisel)
                {
                    propTool = kToolPropChisel;
                }
                break;
            // POTENTIAL RETAIL BUG: 16 is the chicken trap's family, taken here for the sewing kit
            case kToolFamilyChickenTrap:
                if (propTool < kToolPropSewingKit)
                {
                    propTool = kToolPropSewingKit;
                }
                break;
        }
    }

    if (propTool == kToolPropHand && type == kPlanTypeClothing)
    {
        return kToolPropSewingKit;
    }

    return propTool;
}

signed short Plan::ResolveToolEnumToExistingToken(short toolEnum) const
{
    InventoryItems* pInventory = InventoryItems::GetTribeInventory();
    if (!pInventory)
    {
        return kTokenNone;
    }

    switch (toolEnum)
    {
        case kToolPropSewingKit:
            return kTokenSewingKit;
        case kToolPropKnife:
        {
            short toolToken;
            if (pInventory->DoesSimHaveTool(kToolFamilyKnife, 0, toolToken))
            {
                return toolToken;
            }

            return kTokenNone;
        }
        case kToolPropHammer:
        {
            short toolToken;
            if (pInventory->DoesSimHaveTool(kToolFamilyHammer, 0, toolToken))
            {
                return toolToken;
            }

            return kTokenNone;
        }
        case kToolPropChisel:
        {
            short toolToken;
            if (pInventory->DoesSimHaveTool(kToolFamilyChisel, 0, toolToken))
            {
                return toolToken;
            }

            return kTokenNone;
        }
        case kToolPropBag:
        case kToolPropMortar:
            break;
    }

    return kTokenNone;
}

bool Plan::ClayOrSandRequired() const
{
    for (int i = 0; i < resourceCount.size(); i++)
    {
        InventoryTokens* resource = GetResource(i);
        if (resource->ID == kTokenFineSand)
        {
            return true;
        }
        if (resource->ID == kTokenClay)
        {
            return true;
        }
    }

    return false;
}

signed short Plan::GetTimeToMake() const { return 0; }

bool Plan::TryToUnlockPlan(short event, int value, cXPerson* person) const
{
    int i;
    int unlockCount = unlockRule.size();
    for (i = 0; i < unlockCount; i++)
    {
        if (event == unlockRule[i] && value == unlockValue[i])
        {
            break;
        }
    }

    if (i == unlockRule.size())
    {
        return false;
    }

    int index = i;
    int percentChance = unlockPercent[index];
    for (i = 0; i < unlockCount; i++)
    {
        if (i == index)
        {
            continue;
        }

        // POTENTIAL RETAIL BUG: tests index, not i
        if (unlockRule[index] == kPlanUnlockSkillRequired)
        {
            // POTENTIAL RETAIL BUG: should be unlockValue[i]
            int skillLevel = person->GetNeighbor()->GetNeighborPersonData(value) / Neighbor::kSkillPointsPerLevel;
            if (skillLevel < unlockLevel[i])
            {
                return false;
            }
        }
        else if (unlockRule[i] == kPlanUnlockToolRequired)
        {
            short tokenID = 0;
            InventoryItems* pInventory = InventoryItems::GetTribeInventory();
            if (!pInventory)
            {
                return false;
            }

            // POTENTIAL RETAIL BUG: should be unlockValue[i]
            if (!pInventory->DoesSimHaveTool(value, unlockLevel[i], tokenID))
            {
                return false;
            }
        }
        else if (unlockRule[i] == kPlanUnlockSkillBonus) {}
    }

    for (i = 0; i < unlockCount; i++)
    {
        if (i == index)
        {
            continue;
        }

        if (unlockRule[i] == kPlanUnlockSkillBonus)
        {
            // POTENTIAL RETAIL BUG: should be unlockValue[i]
            int skillLevel = person->GetNeighbor()->GetNeighborPersonData(value) / Neighbor::kSkillPointsPerLevel;
            skillLevel -= unlockLevel[i];
            if (skillLevel > 0)
            {
                percentChance += unlockPercent[i] * skillLevel;
            }
        }
        else if (unlockRule[i] == kPlanUnlockSkillRequired) {}
    }

    int diceRoll = SRand(100);
    return diceRoll <= percentChance;
}

bool Plan::IsMadeAtObject(int craftObject) const
{
    int object = kPlanCraftingObjectNone;
    int level = kPlanWorkbenchStone;
    switch (craftObject)
    {
        case KFTTarget::eKFTType_forge:
            object = kPlanCraftingObjectForge;
            break;
        case KFTTarget::eKFTType_benchRock:
            object = kPlanCraftingObjectWorkbench;
            break;
        case KFTTarget::eKFTType_bench1:
            object = kPlanCraftingObjectWorkbench;
            level = kPlanWorkbenchBamboo;
            break;
        case KFTTarget::eKFTType_bench2:
            object = kPlanCraftingObjectWorkbench;
            level = kPlanWorkbenchWood;
            break;
        case KFTTarget::eKFTType_hitchingPostRaft:
            object = kPlanCraftingObjectHitchingPostRaft;
            break;
        case KFTTarget::eKFTType_hitchingPostCanoe:
            object = kPlanCraftingObjectHitchingPostCanoe;
            break;
        case KFTTarget::eKFTType_hitchingPostCatamaran:
            object = kPlanCraftingObjectHitchingPostCatamaran;
            break;
        case KFTTarget::eKFTType_ropeBridge:
            object = kPlanCraftingObjectRopeBridge;
            break;
    }

    for (int i = 0; i < GetNumberOfRequirements(); i++)
    {
        if (requirementsCategory[i] == kPlanRequirementCraftingObject && object == requirementsType[i] &&
            requirementsLevel[i] <= level)
        {
            return true;
        }
    }

    return false;
}

PlanManager::PlanManager() : unlockingTimer(0), displayedUnlockShader(0), currentFilter(0), currentCraftObject(0)
{ LoadPlans(); }

void PlanManager::LoadPlans()
{
    const ERQTable<Plan>* pPlanData;
    GetObjectFolder()->GetObjectsDatabase()->GetTable<Plan>("Plans", &pPlanData);
    if (!pPlanData)
    {
        return;
    }

    for (size_t i = 0; i < pPlanData->uNumRows; i++)
    {
        const Plan* plan = &pPlanData->pData[i];
        if (plan->ID == kPlanNone || (plan->GUID == 0 && plan->tokenID == kTokenNone))
        {
            continue;
        }

        if (plan->UnlockedToStart())
        {
            statusMap[plan->ID] = true;
            unlockedPlans.push_back(plan);
        }
        else
        {
            statusMap[plan->ID] = false;
            lockedPlans.push_back(plan);
        }
    }
}

void PlanManager::UnloadPlans()
{
    unlockedPlans.clear();
    lockedPlans.clear();
    statusMap.clear();
}

int PlanManager::GetNumUnlockedPlans()
{
    int count = 0;
    PlanList::iterator it;
    it = unlockedPlans.begin();
    while (it != unlockedPlans.end())
    {
        if (*it)
        {
            count++;
        }
        it++;
    }

    return count;
}

void PlanManager::FilterPlans(int filter, int crafting_object)
{
    filteredPlans.clear();
    currentFilter = filter;
    currentCraftObject = crafting_object;

    PlanList::iterator itr;
    for (itr = unlockedPlans.begin(); itr != unlockedPlans.end(); itr++)
    {
        const Plan* plan = *itr;
        if (DoesPlanBelongInFilter(filter, plan, crafting_object))
        {
            filteredPlans.push_back(plan);
        }
    }
}

const Plan* PlanManager::GetPlan(int filter, const Plan* lastPlan, int crafting_object)
{
    if (cheatShowAllPlans)
    {
        return GetAnyPlan(filter, lastPlan, crafting_object);
    }

    PlanList::iterator planItr;
    planItr = unlockedPlans.begin();
    if (lastPlan)
    {
        // POTENTIAL RETAIL BUG: dereferences end()
        while (*planItr != lastPlan && planItr != unlockedPlans.end())
        {
            planItr++;
        }
    }

    if (*planItr == lastPlan)
    {
        planItr++;
    }

    while (planItr != unlockedPlans.end())
    {
        if (planItr == unlockedPlans.end())
        {
            return NULL;
        }
        if (DoesPlanBelongInFilter(filter, *planItr, crafting_object))
        {
            return *planItr;
        }

        planItr++;
    }

    return NULL;
}

const Plan* PlanManager::GetAnyPlan(int filter, const Plan* lastPlan, int crafting_object)
{
    PlanList::iterator planItr;
    if (!lastPlan)
    {
        currentList = kPlanListUnlocked;
    }

    if (currentList == kPlanListUnlocked)
    {
        planItr = unlockedPlans.begin();
        if (lastPlan)
        {
            // POTENTIAL RETAIL BUG: dereferences end()
            while (*planItr != lastPlan && planItr != unlockedPlans.end())
            {
                planItr++;
            }
        }

        if (*planItr == lastPlan)
        {
            planItr++;
        }

        while (planItr != unlockedPlans.end())
        {
            if (planItr == unlockedPlans.end())
            {
                planItr = PlanList::iterator(NULL);
                lastPlan = NULL;
                currentList = kPlanListLocked;
                break;
            }

            if (DoesPlanBelongInFilter(filter, *planItr, crafting_object))
            {
                return *planItr;
            }

            planItr++;
        }

        if (planItr == unlockedPlans.end())
        {
            planItr = PlanList::iterator(NULL);
            lastPlan = NULL;
            currentList = kPlanListLocked;
        }
    }

    if (currentList == kPlanListLocked)
    {
        planItr = lockedPlans.begin();
        if (lastPlan)
        {
            // POTENTIAL RETAIL BUG: dereferences end()
            while (*planItr != lastPlan && planItr != lockedPlans.end())
            {
                planItr++;
            }
        }

        if (*planItr == lastPlan)
        {
            planItr++;
        }

        while (planItr != lockedPlans.end())
        {
            if (planItr == lockedPlans.end())
            {
                currentList = kPlanListUnlocked;
                return NULL;
            }

            if (DoesPlanBelongInFilter(filter, *planItr, crafting_object))
            {
                return *planItr;
            }

            planItr++;
        }
    }

    return NULL;
}

void PlanManager::SendNotification(signed char notification, short data, cXPerson* person)
{
    signed short unlockEvent = kPlanUnlockNone;
    int unlockValue = data;
    bool unlockedAnything = false;

    if (!person->IsSelected() && notification != kPlanNotifyPlanMade && notification != kPlanNotifyEvent)
    {
        return;
    }

    switch (notification)
    {
        case kPlanNotifyUnlockPlan:
            UnlockPlan(data, true, true);
            return;
        case kPlanNotifyMotive:
            unlockEvent = kPlanUnlockMotive;
            break;

        case kPlanNotifyPlanMade:
        {
            unlockEvent = kPlanUnlockPlanMade;
            GetFixedWorld()->UpdateRoomStyles();
            GetNeighborhood()->GetGoalAndUnlockData()->PlanMade(data);

            const Plan* plan = GetPlanByID(data);
            if (plan && plan->catalogRef && plan->catalogRef->m_Sort == kCatalogSortTools &&
                plan->ID != kPlanToolTorch && plan->ID != kPlanToolChickenTrap && plan->ID != kPlanToolFishTrap)
            {
                RelockPlan(data);
            }
            break;
        }

        case kPlanNotifyResourceHarvested:
            unlockEvent = kPlanUnlockResourceHarvested;
            GetNeighborhood()->GetGoalAndUnlockData()->ResourceHarvested(data);
            break;

        case kPlanNotifyObjectUsed:
        {
            unlockEvent = kPlanUnlockObjectUsed;
            cXObject* object = GetObjectModule()->GetObjectFromID(data);
            if (!object)
            {
                return;
            }

            unlockValue = object->GetSelector()->GetMasterSelector()->GetGUID();
            break;
        }

        case kPlanNotifyEvent:
            unlockEvent = kPlanUnlockEvent;
            LotManager::Instance()->EventHappened(data);

            if (data == kPlanEventHomeTikiLit)
            {
                IGoalUnlock* unlocks = GetNeighborhood()->GetGoalAndUnlockData();
                unlocks->GrantUnlock(IGoalUnlock::kUnlockTypeGoal, IGoalUnlock::kGoalLightHomeTorch);
            }
            else if (data == kPlanEventRadioMade)
            {
                IGoalUnlock* unlocks = GetNeighborhood()->GetGoalAndUnlockData();
                unlocks->GrantUnlock(IGoalUnlock::kUnlockTypeGoal, IGoalUnlock::kGoalAssembleRadioTransmitter);
            }
            else if (data == kPlanEventRaftMade)
            {
                IGoalUnlock* unlocks = GetNeighborhood()->GetGoalAndUnlockData();
                unlocks->GrantUnlock(IGoalUnlock::kUnlockTypeGoal, IGoalUnlock::kGoalBuildRaft);
            }
            else if (data == kPlanEventCanoeMade)
            {
                IGoalUnlock* unlocks = GetNeighborhood()->GetGoalAndUnlockData();
                unlocks->GrantUnlock(IGoalUnlock::kUnlockTypeGoal, IGoalUnlock::kGoalBuildCanoe);
            }
            else if (data == kPlanEventCatamaranMade)
            {
                IGoalUnlock* unlocks = GetNeighborhood()->GetGoalAndUnlockData();
                unlocks->GrantUnlock(IGoalUnlock::kUnlockTypeGoal, IGoalUnlock::kGoalBuildSeaWorthyBoat);
            }
            break;

        case kPlanNotifyLotEntered:
            unlockEvent = kPlanUnlockLotEntered;
            LotManager::Instance()->LotEntered(data);
            break;
        case kPlanNotifyTransitionUsed:
            LotManager::Instance()->TransitionUsed(data);
            break;

        case kPlanNotifyUnknown8:
        {
            unlockEvent = kPlanUnlockUnknown8;
            cXObject* object = GetObjectModule()->GetObjectFromID(data);
            if (!object)
            {
                return;
            }

            unlockValue = object->GetSelector()->GetGUID();
            break;
        }

        case kPlanNotifyUnlockGroupPlan:
            UnlockGroupPlan(data, true);
            return;
    }

    PlanList::iterator planItr = lockedPlans.begin();
    while (planItr != lockedPlans.end())
    {
        if ((*planItr)->TryToUnlockPlan(unlockEvent, unlockValue, person))
        {
            signed short planID = (*planItr)->ID;
            planItr++;
            if (UnlockPlan(planID, true, true))
            {
                unlockedAnything = true;
            }
        }
        else
        {
            planItr++;
        }
    }

    if (unlockedAnything)
    {
        UIAUDIO::Instance()->PlaySound(kSample_sting_plan_unlock);
    }
}

bool PlanManager::IsPlanUnlocked(short planID)
{
    if (cheatShowAllPlans)
    {
        PlanStatusMap::iterator sit = statusMap.find(planID);
        return sit != statusMap.end();
    }
    return statusMap[planID];
}

const Plan* PlanManager::GetPlanByID(short planID)
{
    PlanList::iterator itr;
    if (statusMap[planID] == true)
    {
        for (itr = unlockedPlans.begin(); itr != unlockedPlans.end(); itr++)
        {
            if ((*itr)->ID == planID)
            {
                return *itr;
            }
        }
    }
    else
    {
        for (itr = lockedPlans.begin(); itr != lockedPlans.end(); itr++)
        {
            if ((*itr)->ID == planID)
            {
                return *itr;
            }
        }
    }

    return NULL;
}

const Plan* PlanManager::GetPlanByGUID(int guid)
{
    PlanList::iterator itr;
    for (itr = unlockedPlans.begin(); itr != unlockedPlans.end(); itr++)
    {
        if ((*itr)->GUID == guid)
        {
            return *itr;
        }
    }

    for (itr = lockedPlans.begin(); itr != lockedPlans.end(); itr++)
    {
        if ((*itr)->GUID == guid)
        {
            return *itr;
        }
    }

    return NULL;
}

const Plan* PlanManager::GetPlanByTokenID(short tokenID)
{
    PlanList::iterator itr;
    for (itr = unlockedPlans.begin(); itr != unlockedPlans.end(); itr++)
    {
        if ((*itr)->type == kPlanTypeToken && (*itr)->tokenID == tokenID)
        {
            return *itr;
        }
    }

    for (itr = lockedPlans.begin(); itr != lockedPlans.end(); itr++)
    {
        if ((*itr)->type == kPlanTypeToken && (*itr)->tokenID == tokenID)
        {
            return *itr;
        }
    }

    return NULL;
}

const Plan* PlanManager::GetPlanByTokenObjectID(short tokenID)
{
    PlanList::iterator itr;
    for (itr = unlockedPlans.begin(); itr != unlockedPlans.end(); itr++)
    {
        if ((*itr)->type == kPlanTypeTokenObject && (*itr)->tokenID == tokenID)
        {
            return *itr;
        }
    }

    for (itr = lockedPlans.begin(); itr != lockedPlans.end(); itr++)
    {
        if ((*itr)->type == kPlanTypeTokenObject && (*itr)->tokenID == tokenID)
        {
            return *itr;
        }
    }

    return NULL;
}

void PlanManager::DoStream(ReconBuffer* rb, int)
{
    signed short i;
    signed short unlockedPlanCount;

    if (rb->IsReading())
    {
        LockEverything();
        rb->Recon16(&unlockedPlanCount, 1);

        if (unlockedPlanCount > 0)
        {
            signed short* unlockedPlanIds = new signed short[unlockedPlanCount];
            rb->Recon16(unlockedPlanIds, unlockedPlanCount);
            for (i = 0; i < unlockedPlanCount; i++)
            {
                UnlockPlan(unlockedPlanIds[i], false, true);
            }
            delete[] unlockedPlanIds;
        }
    }
    else
    {
        unlockedPlanCount = unlockedPlans.size();
        rb->Recon16(&unlockedPlanCount, 1);

        PlanList::iterator itr = unlockedPlans.begin();
        for (i = 0; i < unlockedPlanCount; i++)
        {
            signed short ID = (*itr)->ID;
            rb->Recon16(&ID, 1);
            itr++;
        }
    }
}

void PlanManager::Reset()
{
    UnloadPlans();
    LoadPlans();
}

void PlanManager::LockEverything()
{
    while (unlockedPlans.size() != 0)
    {
        PlanList::iterator itr = unlockedPlans.begin();
        statusMap[(*itr)->ID] = false;
        lockedPlans.push_back(*itr);
        unlockedPlans.pop_front();
    }
}

bool PlanManager::UnlockPlan(short id, bool, bool silent)
{
    if (statusMap[id] == true)
    {
        return false;
    }

    for (PlanList::iterator itr = lockedPlans.begin(); itr != lockedPlans.end(); itr++)
    {
        if ((*itr)->ID != id)
        {
            continue;
        }

        unlockedPlans.push_back(*itr);
        lockedPlans.erase(itr);
        statusMap[id] = true;
        if (!silent)
        {
            UIAUDIO::Instance()->PlaySound(kSample_sting_plan_unlock);
        }
        return true;
    }

    return false;
}

bool PlanManager::UnlockGroupPlan(short groupID, bool silent)
{
    bool unlockedSomething = false;
    for (PlanList::iterator itr = lockedPlans.begin(); itr != lockedPlans.end();)
    {
        if ((*itr)->groupID == groupID)
        {
            unlockedPlans.push_back(*itr);
            statusMap[(*itr)->ID] = true;
            itr = lockedPlans.erase(itr);
            unlockedSomething = true;
        }
        else
        {
            itr++;
        }
    }

    if (unlockedSomething)
    {
        if (!silent)
        {
            UIAUDIO::Instance()->PlaySound(kSample_sting_plan_unlock);
        }
        return true;
    }

    return false;
}

void PlanManager::RelockPlan(short planID)
{
    for (PlanList::iterator itr = unlockedPlans.begin(); itr != unlockedPlans.end(); itr++)
    {
        if ((*itr)->ID != planID)
        {
            continue;
        }

        statusMap[(*itr)->ID] = false;
        lockedPlans.push_back(*itr);
        unlockedPlans.erase(itr);
        return;
    }
}

void PlanManager::Update()
{
    if (displayedUnlockShader)
    {
        if ((unlockingTimer -= kUnlockingTimerStepMS) <= 0)
        {
            displayedUnlockShader = 0;
            unlockingTimer = 0;
        }
        else
        {
            return;
        }
    }

    if (!displayedUnlockShader && unlockingShaders.size() != 0)
    {
        int shaderID = *unlockingShaders.begin();
        _globals.m_pEdithDialogPrim->DoPlanThoughtBalloon(shaderID, EdithDialogPrimitive::kPlanBalloonTimeoutMS);
        unlockingTimer = EdithDialogPrimitive::kPlanBalloonTimeoutMS;
        displayedUnlockShader = shaderID;
        unlockingShaders.pop_front();
    }
}

bool PlanManager::DoesPlanBelongInFilter(int filter, const Plan* plan, int crafting_object)
{
    if (!plan)
    {
        return false;
    }
    if (crafting_object && !IsPlanMadeAtObject(plan, crafting_object))
    {
        return false;
    }
    if (filter == KFTTarget::eKFTType_none)
    {
        return true;
    }

    if (plan->catalogRef && plan->catalogRef->m_Sort > kCatalogSortNone)
    {
        int sort = plan->catalogRef->m_Sort;
        switch (filter)
        {
            case KFTTarget::eKFTType_clothingGroup:
                if (sort >= kCatalogSortShirts && sort <= kCatalogSortJewelry)
                {
                    return true;
                }
                break;
            case KFTTarget::eKFTType_hats:
                if (sort == kCatalogSortHats)
                {
                    return true;
                }
                break;
            case KFTTarget::eKFTType_glasses:
                if (sort == kCatalogSortGlasses)
                {
                    return true;
                }
                break;
            case KFTTarget::eKFTType_shirts:
                if (sort == kCatalogSortShirts)
                {
                    return true;
                }
                break;
            case KFTTarget::eKFTType_pants:
                if (sort == kCatalogSortPants)
                {
                    return true;
                }
                break;
            case KFTTarget::eKFTType_shoes:
                if (sort == kCatalogSortShoes)
                {
                    return true;
                }
                break;
            case KFTTarget::eKFTType_arm:
                if (sort == kCatalogSortArm)
                {
                    return true;
                }
                break;
            case KFTTarget::eKFTType_waist:
                if (sort == kCatalogSortWaist)
                {
                    return true;
                }
                break;
            case KFTTarget::eKFTType_jewelry:
                if (sort == kCatalogSortJewelry)
                {
                    return true;
                }
                break;
            case KFTTarget::eKFTType_otherPlans:
                if (sort == kCatalogSortResources || sort == kCatalogSortOtherPlans)
                {
                    return true;
                }
                break;
            case KFTTarget::eKFTType_tools:
                if (sort == kCatalogSortTools)
                {
                    return true;
                }
                break;
            case KFTTarget::eKFTType_seating:
                if (sort == kCatalogSortSeating)
                {
                    return true;
                }
                break;
            case KFTTarget::eKFTType_beds:
                if (sort == kCatalogSortBeds)
                {
                    return true;
                }
                break;
            case KFTTarget::eKFTType_lighting:
                if (sort == kCatalogSortLighting)
                {
                    return true;
                }
                break;
            case KFTTarget::eKFTType_surface:
                if (sort == kCatalogSortSurfaces)
                {
                    return true;
                }
                break;
            case KFTTarget::eKFTType_plumbing:
                if (sort == kCatalogSortPlumbing)
                {
                    return true;
                }
                break;
            case KFTTarget::eKFTType_leisure:
                if (sort == kCatalogSortLeisure)
                {
                    return true;
                }
                break;
            case KFTTarget::eKFTType_firepit_stove:
                if (sort == kCatalogSortFirepitStove)
                {
                    return true;
                }
                break;
            case KFTTarget::eKFTType_shelter:
                if (sort >= kCatalogSortHuts && sort <= kCatalogSortWallSegments)
                {
                    return true;
                }
                break;
            case KFTTarget::eKFTType_wall:
                if (sort == kCatalogSortWalls)
                {
                    return true;
                }
                break;
            case KFTTarget::eKFTType_wallSegment:
                if (sort == kCatalogSortWallSegments)
                {
                    return true;
                }
                break;
            case KFTTarget::eKFTType_door:
                if (sort == kCatalogSortDoors)
                {
                    return true;
                }
                break;
            case KFTTarget::eKFTType_window:
                if (sort == kCatalogSortWindows)
                {
                    return true;
                }
                break;
            case KFTTarget::eKFTType_roof:
                if (sort == kCatalogSortRoofs)
                {
                    return true;
                }
                break;
            case KFTTarget::eKFTType_hut:
                if (sort == kCatalogSortHuts)
                {
                    return true;
                }
                break;
        }

        return false;
    }

    if (filter == KFTTarget::eKFTType_shelter)
    {
        if (plan->type == kPlanTypeHut)
        {
            return true;
        }

        if (plan->type == kPlanTypeObject)
        {
            ObjSelector* sel = GetObjectFolder()->GetSelectorByGUID(plan->GUID);
            if (!sel)
            {
                return false;
            }

            int buildModeType = sel->GetDefinition()->buildModeType;
            if (buildModeType != kBuildModeTypeNone && buildModeType != kBuildModeTypeDecor)
            {
                return true;
            }

            return false;
        }
    }

    if (filter == KFTTarget::eKFTType_clothingGroup)
    {
        return plan->type == kPlanTypeClothing;
    }

    if (filter == KFTTarget::eKFTType_tools)
    {
        if (plan->type != kPlanTypeToken && plan->type != kPlanTypeTokenObject)
        {
            return false;
        }

        const InventoryTokens* token = InventoryItems::GetTokenFromID(plan->tokenID);
        if (!token)
        {
            return false;
        }

        if (token->flags & InventoryTokens::kFlagsTool)
        {
            return true;
        }
    }

    if (filter >= KFTTarget::eKFTType_first_objects && filter <= KFTTarget::eKFTType_last_objects &&
        plan->type == kPlanTypeObject)
    {
        ObjSelector* sel = GetObjectFolder()->GetSelectorByGUID(plan->GUID);
        if (!sel)
        {
            return false;
        }

        if (sel->GetDefinition()->buildModeType == kBuildModeTypeNone)
        {
            int functionFlags = sel->GetDefinition()->functionFlags;
            switch (filter)
            {
                case KFTTarget::eKFTType_seating:
                    return (functionFlags & kObjFunctionFlagSeating) > 0;
                case KFTTarget::eKFTType_beds:
                    return (functionFlags & kObjFunctionFlagBeds) > 0;
                case KFTTarget::eKFTType_surface:
                    return (functionFlags & kObjFunctionFlagSurfaces) > 0;
                case KFTTarget::eKFTType_plumbing:
                    return (functionFlags & kObjFunctionFlagPlumbing) > 0;
                case KFTTarget::eKFTType_leisure:
                    return (functionFlags & kObjFunctionFlagElectronics) > 0;
                case KFTTarget::eKFTType_otherPlans:
                    return (functionFlags & kObjFunctionFlagMisc) > 0;
            }

            return false;
        }

        if (sel->GetDefinition()->buildModeType == kBuildModeTypeDecor)
        {
            int functionFlags = sel->GetDefinition()->functionFlags;
            switch (filter)
            {
                case KFTTarget::eKFTType_lighting:
                    return (functionFlags & (kDecorFunctionFlagLighting | kDecorFunctionFlagLightingOutdoor)) > 0;
                case KFTTarget::eKFTType_leisure:
                    return (functionFlags & (kDecorFunctionFlagDecorative | kDecorFunctionFlagDecorativeOutdoor)) > 0;
            }

            return false;
        }

        return false;
    }

    return false;
}

bool PlanManager::IsPlanMadeAtObject(const Plan* plan, int crafting_object)
{
    if (plan == NULL)
    {
        return false;
    }
    return plan->IsMadeAtObject(crafting_object);
}

void PlanManager::ToggleAllPlansInUI() { cheatShowAllPlans = !cheatShowAllPlans; }

void PlanManager::ToggleIgnoreRequirements() { cheatIgnoreRequirements = !cheatIgnoreRequirements; }

bool PlanManager::IgnoringRequirements() { return PlanManager::cheatIgnoreRequirements; }

void PlanManager::ForceAllPlansToUnlock()
{
    for (PlanList::iterator planItr = lockedPlans.begin(); planItr != lockedPlans.end();)
    {
        signed short planID = (*planItr)->ID;
        planItr++;
        UnlockPlan(planID, false, false);
    }
}

void PlanManager::ObjectPlanPlaced(int guid)
{
    ObjSelector* sel = GetObjectFolder()->GetSelectorByGUID(guid);
    if (!sel)
    {
        return;
    }

    signed short type = sel->GetDefinition()->type;
    if (type == kObjTypeRoofs || type == kObjTypePortal || type == kObjTypeStructure)
    {
        return;
    }

    const Plan* plan = GetPlanByGUID(guid);
    if (plan)
    {
        GetNeighborhood()->GetGoalAndUnlockData()->PlanMade(plan->ID);
    }
}
