#include "target/game/simulator/core/inventory_tokens.h"

#include "target/game/simulator/core/catalogtoken.h"
#include "target/game/simulator/core/globs.h"
#include "target/game/simulator/core/objectfolder.h"
#include "target/game/simulator/core/objselector.h"
#include "target/game/simulator/core/inventory.h"
#include "target/game/simulator/qdata/resdata.h"
#include "target/game/assets/shaders.h"

bool InventoryTokens::GetName(ELocString& name) const
{
    if (catalogRef)
    {
        name = catalogRef->m_Name;
        return true;
    }

    if (GUID)
    {
        ObjSelector* sel = GetObjectFolder()->GetSelectorByGUID(GUID);
        if (!sel)
        {
            return false;
        }

        name = sel->GetSelectorCatalogName();
        return true;
    }

    return false;
}

bool InventoryTokens::GetDescription(ELocString& desc) const
{
    if (catalogRef)
    {
        desc = catalogRef->m_Desc;
        return true;
    }

    if (GUID)
    {
        ObjSelector* sel = GetObjectFolder()->GetSelectorByGUID(GUID);
        if (!sel)
        {
            return false;
        }

        desc = sel->GetSelectorCatalogDescription();
        return true;
    }

    return false;
}

unsigned int InventoryTokens::GetLargeShaderSymbol(bool fromInventory) const
{
    if ((!fromInventory || (flags & kFlagsFood) > 0) && catalogRef)
    {
        if (catalogRef->m_LargeIconID)
        {
            return catalogRef->m_LargeIconID;
        }
        if (catalogRef->m_SmallIconID)
        {
            return catalogRef->m_SmallIconID;
        }
    }

    if (GUID)
    {
        ObjSelector* sel = GetObjectFolder()->GetSelectorByGUID(GUID);
        if (sel)
        {
            ObjDefinition* pObjDefinition = sel->GetDefinition();
            if (pObjDefinition)
            {
                ResData* pResData = pObjDefinition->pResData;
                if (pResData && pResData->eorQueueShaderID)
                {
                    return pResData->eorQueueShaderID;
                }
            }
        }
    }

    if (fromInventory == true && catalogRef)
    {
        if (catalogRef->m_LargeIconID)
        {
            return catalogRef->m_LargeIconID;
        }
        if (catalogRef->m_SmallIconID)
        {
            return catalogRef->m_SmallIconID;
        }
    }

    return kShader_rel_friend;
}

unsigned int InventoryTokens::GetSmallShaderSymbol(bool fromInventory) const
{
    if ((!fromInventory || (flags & kFlagsFood) > 0) && catalogRef)
    {
        if (catalogRef->m_SmallIconID)
        {
            return catalogRef->m_SmallIconID;
        }
        if (catalogRef->m_LargeIconID)
        {
            return catalogRef->m_LargeIconID;
        }
    }

    if (GUID)
    {
        ObjSelector* sel = GetObjectFolder()->GetSelectorByGUID(GUID);
        if (sel)
        {
            ObjDefinition* pObjDefinition = sel->GetDefinition();
            if (pObjDefinition)
            {
                ResData* pResData = pObjDefinition->pResData;
                if (pResData && pResData->eorQueueShaderID)
                {
                    return pResData->eorQueueShaderID;
                }
            }
        }
    }

    if (fromInventory == true && catalogRef)
    {
        if (catalogRef->m_SmallIconID)
        {
            return catalogRef->m_SmallIconID;
        }
        if (catalogRef->m_LargeIconID)
        {
            return catalogRef->m_LargeIconID;
        }
    }

    return kShader_rel_friend;
}

int InventoryTokens::GetHarvestTool() const
{
    signed short toolToken;
    InventoryItems* pInventory = InventoryItems::GetTribeInventory();
    if (pInventory && pInventory->DoesSimHaveTool(toolClassHarvest, toolLevelHarvest, toolToken))
    {
        return toolToken;
    }
    return 0;
}
