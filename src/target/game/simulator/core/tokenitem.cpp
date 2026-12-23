#include "target/game/simulator/core/tokenitem.h"
#include "ingredientmanager.h"
#include "inventory.h"
#include "inventory_tokens.h"
#include "recon.h"
#include "globs.h"
#include "objectfolder.h"
#include "objectmodule.h"
#include "object.h"

TokenItem::TokenItem(short tokenID, short count)
{
    mID = tokenID;
    mCount = count;
    mpToken = InventoryItems::GetTokenFromID(tokenID);
    if (mCount > kMaxCount)
    {
        mCount = kMaxCount;
    }
}

const IngredientToken* TokenItem::GetIngredientToken()
{
    if (mpToken == NULL)
    {
        return NULL;
    }
    if (mpToken->flags & InventoryTokens::kFlagsFood)
    {
        return GetIngredientManager()->FindIngredientToken(mpToken->FCS_ID);
    }
    return NULL;
}

void TokenItem::DoStream(ReconBuffer* rb, int)
{
    rb->Recon16(&mID, 1);
    rb->Recon16(&mCount, 1);
    mpToken = InventoryItems::GetTokenFromID(mID);
}

cXObject* TokenItem::MakeObject(Family*, short)
{
    if (mpToken != NULL && mCount > 0 && (mpToken->flags & InventoryTokens::kFlagsObject) > 0)
    {
        int guid = mpToken->GUID;
        if (guid != 0)
        {
            ObjSelector* selector = GetObjectFolder()->GetSelectorByGUID(guid);
            short newObjectID = GetObjectModule()->MakeNewOutOfWorldObject(selector, NULL);
            cXObject* retObj = GetObjectModule()->GetObjectFromID(newObjectID);

            retObj->SetData(cXObject::kObjDataCurrentValue, 1);
            retObj->SetData(cXObject::kObjDataRepairState, 0);
            retObj->SetData(cXObject::kObjDataDirtyLevel, 0);
            retObj->SetWasPlacedByPlayer(true);

            mCount--;
            return retObj;
        }
    }

    return NULL;
}

bool TokenItem::IsFood()
{
    if (mpToken != NULL)
    {
        return (mpToken->flags & InventoryTokens::kFlagsFood) > 0;
    }
    return false;
}

bool TokenItem::IsFastFood()
{
    if (mpToken != NULL)
    {
        return (mpToken->flags & InventoryTokens::kFlagsEatFromInventory) > 0;
    }
    return false;
}

bool TokenItem::IsTool()
{
    if (mpToken != NULL)
    {
        return (mpToken->flags & InventoryTokens::kFlagsTool) > 0;
    }
    return false;
}

bool TokenItem::IsFastTool()
{
    if (mpToken != NULL)
    {
        return (mpToken->flags & InventoryTokens::kFlagsFastTool) > 0;
    }
    return false;
}

bool TokenItem::IsResource()
{
    if (mpToken != NULL)
    {
        return (mpToken->flags & InventoryTokens::kFlagsResource) > 0;
    }
    return false;
}

bool TokenItem::CanBePlanted()
{
    if (mpToken != NULL)
    {
        return (mpToken->flags & InventoryTokens::kFlagsCanBePlanted) > 0;
    }
    return false;
}

bool TokenItem::IsHandObject()
{
    if (mpToken != NULL)
    {
        return (mpToken->flags & InventoryTokens::kFlagsInHand) > 0;
    }
    return false;
}

bool TokenItem::IsDye()
{
    if (mpToken != NULL)
    {
        return (mpToken->flags & InventoryTokens::kFlagsDye) > 0;
    }
    return false;
}
