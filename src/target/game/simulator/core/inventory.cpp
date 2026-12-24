#include "target/game/simulator/core/inventory.h"
#include "common/base/core/e_debug.h"
#include "target/game/simulator/core/inventoryitem.h"
#include <EASTL/stack.h>
#include "target/game/simulator/core/findgoodlocationparams.h"
#include "target/game/simulator/core/tokenitem.h"
#include "target/game/simulator/core/objectitem.h"
#include "target/game/simulator/core/clothingitem.h"
#include "inventory_tokens.h"
#include "person.h"
#include "neighbor.h"
#include "neighborhood.h"
#include "family.h"
#include "globs.h"
#include "target/game/global.h"
#include "objectfolder.h"
#include "common/engine/resource/e_rquickdata.h"
#include "common/engine/resource/qd_image.h"
#include "target/game/simulator/qdata/objdefinition.h"
#include "target/game/assets/samples.h"

static const int kClothingLlamaKingsCrown = 144;
static const int kBitsPerGatheredWord = 32;

const int InventoryItems::ItemStatusArraySize = 4;
char* InventoryItems::ItemStatusArray[] = { "inventory_status_empty", "inventory_status_full",
                                            "inventory_status_partially_full", "inventory_status_half_chewed" };
short InventoryItems::s_nNextInstanceID = 1;

InventoryItems::InventoryItems()
{
    const ERQTable<InventoryTokens>* pInventoryTable;
    GetObjectFolder()->GetObjectsDatabase()->GetTable<InventoryTokens>("InventoryTokens", &pInventoryTable);
    int maxTokenID = 1;
    for (unsigned int i = 0; i < pInventoryTable->uNumRows; i++)
    {
        if (pInventoryTable->pData[i].ID > maxTokenID)
        {
            maxTokenID = pInventoryTable->pData[i].ID;
        }
    }

    gatheredListSize = (maxTokenID + kBitsPerGatheredWord - 1) / kBitsPerGatheredWord;
    gatheredList = new int[gatheredListSize];
    Clear();
}

InventoryItems::~InventoryItems()
{
    Clear();
    if (gatheredList)
    {
        delete[] gatheredList;
    }
}

void InventoryItems::Clear()
{
    for (InventoryItem** i = mItems.begin(); i != mItems.end(); ++i)
    {
        InventoryItem* temp = *i;
        delete temp;
        *i = NULL;
    }

    mNonTokenCount = 0;
    mItems.clear();
    if (gatheredList)
    {
        memset(gatheredList, 0, gatheredListSize * sizeof(*gatheredList));
    }
}

InventoryItems* InventoryItems::GetTribeInventory()
{
    if (_globals._pSelectedSim == NULL)
    {
        return NULL;
    }
    return _globals._pSelectedSim->GetNeighbor()->GetFamily()->GetInventory();
}

InventoryItems* InventoryItems::GetInitialFamilyInventory()
{
    Neighborhood* pNeighborhood = GetNeighborhood();
    if (!pNeighborhood)
    {
        return NULL;
    }

    Family* pFamily = pNeighborhood->GetFamily(kPlayerFamilyNumber);
    if (!pFamily)
    {
        return NULL;
    }

    return pFamily->GetInventory();
}

InventoryItems* InventoryItems::GetInventoryByNeighborID(short nNeighborID)
{
    Neighborhood* pNeighborhood = GetNeighborhood();
    if (!pNeighborhood)
    {
        return NULL;
    }

    Neighbor* pNeighbor = pNeighborhood->FindNeighborByID(nNeighborID);
    if (!pNeighbor)
    {
        return NULL;
    }

    Family* pFamily = pNeighbor->GetFamily();
    if (!pFamily)
    {
        return NULL;
    }

    return pFamily->GetInventory();
}

const InventoryTokens* InventoryItems::GetTokenFromTool(short toolClass, short toolLevel)
{
    const ERQTable<InventoryTokens>* pInventoryTable;
    GetObjectFolder()->GetObjectsDatabase()->GetTable<InventoryTokens>("InventoryTokens", &pInventoryTable);
    if (!pInventoryTable)
    {
        return NULL;
    }

    for (size_t i = 0; i < pInventoryTable->uNumRows; i++)
    {
        if (pInventoryTable->pData[i].toolClass == toolClass && pInventoryTable->pData[i].toolLevel == toolLevel)
        {
            return &pInventoryTable->pData[i];
        }
    }

    return NULL;
}

const InventoryTokens* InventoryItems::GetTokenFromID(short tokenID)
{
    if (tokenID == kTokenNone)
    {
        return NULL;
    }

    const ERQTable<InventoryTokens>* pInventoryTable;
    GetObjectFolder()->GetObjectsDatabase()->GetTable<InventoryTokens>("InventoryTokens", &pInventoryTable);
    if (!pInventoryTable)
    {
        return NULL;
    }

    for (size_t i = 0; i < pInventoryTable->uNumRows; i++)
    {
        if (pInventoryTable->pData[i].ID == tokenID)
        {
            return &pInventoryTable->pData[i];
        }
    }

    return NULL;
}

signed short InventoryItems::GetTokenIDFromGUID(int guid)
{
    if (guid == 0)
    {
        return kTokenNone;
    }

    const ERQTable<InventoryTokens>* pInventoryTable;
    GetObjectFolder()->GetObjectsDatabase()->GetTable<InventoryTokens>("InventoryTokens", &pInventoryTable);
    if (!pInventoryTable)
    {
        return kTokenNone;
    }

    for (size_t i = 0; i < pInventoryTable->uNumRows; i++)
    {
        if (pInventoryTable->pData[i].GUID == guid)
        {
            return pInventoryTable->pData[i].ID;
        }
    }

    return kTokenNone;
}

const ClothingItems* InventoryItems::GetClothingItemLookupFromID(short nID)
{
    if (nID == 0)
    {
        return NULL;
    }

    const ERQTable<ClothingItems>* pClothingItemsTable;
    GetObjectFolder()->GetObjectsDatabase()->GetTable<ClothingItems>("ClothingItems", &pClothingItemsTable);
    if (!pClothingItemsTable)
    {
        return NULL;
    }

    for (size_t i = 0; i < pClothingItemsTable->uNumRows; i++)
    {
        if (pClothingItemsTable->pData[i].tokenID == nID)
        {
            return &pClothingItemsTable->pData[i];
        }
    }

    return NULL;
}

void InventoryItems::SetInstanceID(InventoryItem* pItem)
{
    if (pItem && pItem->GetInstanceID() == 0)
    {
        pItem->SetInstanceID(s_nNextInstanceID);
        s_nNextInstanceID++;
    }
}

InventoryItem* InventoryItems::GetItemByInstanceID(short nInstanceID)
{
    if (nInstanceID <= 0)
    {
        return NULL;
    }

    for (InventoryItem** i = mItems.begin(); i != mItems.end(); ++i)
    {
        InventoryItem* pItem = *i;
        if (pItem && pItem->GetInstanceID() == nInstanceID)
        {
            return pItem;
        }
    }

    return NULL;
}

bool InventoryItems::AddItem(InventoryItem* item)
{
    if (!item)
    {
        return false;
    }

    if (item->GetCategory() == InventoryItem::kCategoryToken)
    {
        int index = GetTokenItemIndex(item->GetID());
        if (index >= 0)
        {
            GetItem(index)->IncrementCount(item->GetCount());
            return true;
        }
    }
    else if (item->GetCategory() != InventoryItem::kCategoryClothing)
    {
        if (CanHoldMoreNonTokens())
        {
            mNonTokenCount++;
        }
        else
        {
            return false;
        }
    }

    SetInstanceID(item);
    mItems.push_back(item);
    return true;
}

void InventoryItems::AddTokenItem(short tokenid, short count)
{
    MarkTokenAsBeingCollected(tokenid);
    for (InventoryItem** i = mItems.begin(); i != mItems.end(); ++i)
    {
        InventoryItem* current = *i;
        if (current->GetCategory() == InventoryItem::kCategoryToken && current->GetID() == tokenid)
        {
            current->IncrementCount(count);
            CheckForAddGoals(0, tokenid);
            return;
        }
    }

    TokenItem* newItem = new TokenItem(tokenid, count);
    if (!newItem)
    {
        return;
    }

    SetInstanceID(newItem);
    mItems.push_back(newItem);
    CheckForAddGoals(0, tokenid);
}

bool InventoryItems::AddObjectItem(int guid)
{
    signed short tokenID = GetTokenIDFromGUID(guid);
    if (tokenID != kTokenNone)
    {
        AddTokenItem(tokenID, 1);
        return true;
    }

    if (CanHoldMoreNonTokens())
    {
        mNonTokenCount++;
        ObjectItem* newItem = new ObjectItem(guid);
        SetInstanceID(newItem);
        mItems.push_back(newItem);
        CheckForAddGoals(guid, kTokenNone);
        return true;
    }

    return false;
}

bool InventoryItems::AddObjectItem(cXObject* obj)
{
    signed short tokenID = GetTokenIDFromGUID(obj->GetSelector()->GetDefinition()->guid);
    if (tokenID != kTokenNone)
    {
        AddTokenItem(tokenID, 1);
        return true;
    }

    if (CanHoldMoreNonTokens())
    {
        mNonTokenCount++;
        ObjectItem* newItem = new ObjectItem(obj);
        SetInstanceID(newItem);
        mItems.push_back(newItem);
        RunOnAddTree(mFamily, obj, mItems.size() - 1);
        int guid = obj->GetSelector()->GetDefinition()->guid;
        CheckForAddGoals(guid, kTokenNone);
        return true;
    }

    return false;
}

void InventoryItems::CheckForAddGoals(int guid, short tokenID)
{
    if (guid == kGUID_art_archaeo_king)
    {
        GetNeighborhood()->GetGoalAndUnlockData()->GrantUnlock(IGoalUnlock::kUnlockTypeTutorial,
                                                               IGoalUnlock::kTutorialKingStatueCollected);
    }
    else if (guid == kGUID_art_archaeo_queen)
    {
        GetNeighborhood()->GetGoalAndUnlockData()->GrantUnlock(IGoalUnlock::kUnlockTypeTutorial,
                                                               IGoalUnlock::kTutorialQueenStatueCollected);
    }
    else if (guid == kGUID_art_archaeo_prince)
    {
        GetNeighborhood()->GetGoalAndUnlockData()->GrantUnlock(IGoalUnlock::kUnlockTypeTutorial,
                                                               IGoalUnlock::kTutorialPrinceStatueCollected);
    }
    else if (guid == kGUID_art_archaeo_princess)
    {
        GetNeighborhood()->GetGoalAndUnlockData()->GrantUnlock(IGoalUnlock::kUnlockTypeTutorial,
                                                               IGoalUnlock::kTutorialPrincessStatueCollected);
    }

    if (tokenID == kTokenHieroglyphPiece)
    {
        if (GetTokenItemCount(kTokenHieroglyphPiece) >= kNumHieroglyphs)
        {
            GetNeighborhood()->GetGoalAndUnlockData()->GrantUnlock(IGoalUnlock::kUnlockTypeGoal,
                                                                   IGoalUnlock::kMiscCollectHieroglyphPieces);
        }
        else
        {
            UIAUDIO::Instance()->PlaySound(kSample_sting_map_piece);
        }
    }

    if (tokenID == kTokenTreasureMapPiece)
    {
        if (GetTokenItemCount(kTokenTreasureMapPiece) >= kNumTreasureMapPieces)
        {
            GetNeighborhood()->GetGoalAndUnlockData()->GrantUnlock(IGoalUnlock::kUnlockTypeGoal,
                                                                   IGoalUnlock::kMiscCollectTreasureMapPieces);
        }
        else
        {
            UIAUDIO::Instance()->PlaySound(kSample_sting_map_piece);
        }
    }
}

bool InventoryItems::AddOwnableItem(int guid)
{
    if (CanHoldMoreNonTokens())
    {
        mNonTokenCount++;
        OwnableItem* newItem = new OwnableItem(guid);
        SetInstanceID(newItem);
        mItems.push_back(newItem);
        return true;
    }
    return false;
}

bool InventoryItems::AddOwnableItem(cXObject* obj)
{
    if (CanHoldMoreNonTokens())
    {
        mNonTokenCount++;
        OwnableItem* newItem = new OwnableItem(obj);
        SetInstanceID(newItem);
        mItems.push_back(newItem);
        RunOnAddTree(mFamily, obj, mItems.size() - 1);
        return true;
    }
    return false;
}

void InventoryItems::AddClothingItem(short id)
{
    const ClothingItems* pClothingItemLookup = GetClothingItemLookupFromID(id);
    if (!pClothingItemLookup)
    {
        return;
    }

    Character::eBodyPart bodyPart = CasUtils::GetBodyPartByName(pClothingItemLookup->bodyPart);
    unsigned char nClothingSetIndex =
        CasUtils::GetClothingSetIndexByName(true, bodyPart, pClothingItemLookup->clothingSetName);
    if (nClothingSetIndex)
    {
        ClothingItem* newItem = new ClothingItem(id, true);
        SetInstanceID(newItem);
        mItems.push_back(newItem);
    }

    nClothingSetIndex = CasUtils::GetClothingSetIndexByName(false, bodyPart, pClothingItemLookup->clothingSetName);
    if (nClothingSetIndex)
    {
        ClothingItem* newItem = new ClothingItem(id, false);
        SetInstanceID(newItem);
        mItems.push_back(newItem);
    }

    if (id == kClothingLlamaKingsCrown)
    {
        IGoalUnlock* unlocks = GetNeighborhood()->GetGoalAndUnlockData();
        unlocks->GrantUnlock(IGoalUnlock::kUnlockTypeGoal, IGoalUnlock::kGoalFindLlamaKingsCrown);
    }
}

void InventoryItems::LoadItemInfo(int index, cXObject* obj) { mItems[index]->LoadItemInfo(obj, mFamily, index); }

int InventoryItems::GetObjectItemIndex(int guid) const
{
    int retval = 0;
    for (InventoryItem* const* i = mItems.begin(); i != mItems.end(); ++i, retval++)
    {
        if ((*i)->GetGuid() == guid)
        {
            return retval;
        }
    }
    return -1;
}

int InventoryItems::GetTokenItemIndex(short id) const
{
    int retval = 0;
    for (InventoryItem* const* i = mItems.begin(); i != mItems.end(); ++i, retval++)
    {
        InventoryItem* current = *i;
        if (current->GetCategory() == InventoryItem::kCategoryToken && current->GetID() == id)
        {
            return retval;
        }
    }
    return -1;
}

int InventoryItems::GetTokenItemCount(short id) const
{
    for (InventoryItem* const* i = mItems.begin(); i != mItems.end(); ++i)
    {
        InventoryItem* current = *i;
        if (current->GetCategory() == InventoryItem::kCategoryToken && current->GetID() == id)
        {
            return current->GetCount();
        }
    }
    return 0;
}

int InventoryItems::GetTreasureMapPieceCount()
{
    IGoalUnlock* unlocks = GetNeighborhood()->GetGoalAndUnlockData();
    if (unlocks && unlocks->IsCompleted(IGoalUnlock::kUnlockTypeTutorial, IGoalUnlock::kTutorialTreasureMapCrafted))
    {
        return kNumTreasureMapPieces;
    }
    return GetTokenItemCount(kTokenTreasureMapPiece);
}

int InventoryItems::GetHieroglyphPieceCount()
{
    IGoalUnlock* unlocks = GetNeighborhood()->GetGoalAndUnlockData();
    if (unlocks &&
        unlocks->IsCompleted(IGoalUnlock::kUnlockTypeTutorial, IGoalUnlock::kTutorialHeiroglyphicSteleCrafted))
    {
        return kNumHieroglyphs;
    }
    return GetTokenItemCount(kTokenHieroglyphPiece);
}

short InventoryItems::GetDyeTokenID(Sim::eDyeColor color)
{
    switch (color)
    {
        case Sim::kDYE_COLOR_BLACK:
            return kTokenBlackDye;
        case Sim::kDYE_COLOR_UNKNOWN2:
            return kTokenNone;
        case Sim::kDYE_COLOR_BLUE:
            return kTokenBlueDye;
        case Sim::kDYE_COLOR_ORANGE:
            return kTokenOrangeDye;
        case Sim::kDYE_COLOR_PURPLE:
            return kTokenPupleDye;
        case Sim::kDYE_COLOR_RED:
            return kTokenRedDye;
        case Sim::kDYE_COLOR_BROWN:
            return kTokenBrownDye;
        case Sim::kDYE_COLOR_YELLOW:
            return kTokenYellowDye;
        default:
            return kTokenNone;
    }
}

void InventoryItems::GetDyesInInventory(short* counts)
{
    for (short color = 0; color < Sim::kDYE_COLOR_COUNT; color++)
    {
        counts[color] = 0;
    }
    for (int color = 1; color < Sim::kDYE_COLOR_COUNT; color++)
    {
        counts[color] = GetTokenItemCount(GetDyeTokenID((Sim::eDyeColor)color));
    }
}

int InventoryItems::GetOwnableItemIndex(short ownerID, int guid) const
{
    int highestPoints = 0;
    int currentIndex = 0;
    int returnIndex = -1;
    for (InventoryItem* const* i = mItems.begin(); i != mItems.end(); ++i, currentIndex++)
    {
        InventoryItem* current = *i;
        if (current->GetGuid() != guid)
        {
            continue;
        }

        int ownPoints = current->GetOwnershipPoints(ownerID);
        if (ownPoints > highestPoints)
        {
            highestPoints = ownPoints;
            returnIndex = currentIndex;
        }
    }

    return returnIndex;
}

int InventoryItems::GetClothingItemIndex(short id) const
{
    int retval = 0;
    for (InventoryItem* const* i = mItems.begin(); i != mItems.end(); ++i, retval++)
    {
        InventoryItem* current = *i;
        if (current->GetCategory() == InventoryItem::kCategoryClothing && current->GetID() == id)
        {
            return retval;
        }
    }
    return -1;
}

void InventoryItems::RemoveItem(int index, short numToRemove)
{
    if (index >= (int)mItems.size())
    {
        return;
    }

    if (mItems[index]->GetCount() - numToRemove <= 0)
    {
        InventoryItem** i = &mItems[index];
        InventoryItem* temp = *i;
        if (temp->GetCategory() != InventoryItem::kCategoryToken &&
            temp->GetCategory() != InventoryItem::kCategoryClothing)
        {
            mNonTokenCount--;
        }

        delete temp;
        *i = NULL;
        mItems.erase(i);
    }
    else
    {
        mItems[index]->DecrementCount(numToRemove);
    }
}

bool InventoryItems::RemoveObjectItem(int guid)
{
    int index = GetObjectItemIndex(guid);
    if (index != -1)
    {
        RemoveItem(index, 1);
    }
    return true;
}

bool InventoryItems::RemoveOwnableItem(short ownerID, unsigned int guid)
{
    int index = GetOwnableItemIndex(ownerID, guid);
    if (index != -1)
    {
        RemoveItem(index, 1);
    }
    return true;
}

bool InventoryItems::RemoveTokenItem(short id, short numToRemove)
{
    int index = GetTokenItemIndex(id);
    if (index != -1)
    {
        RemoveItem(index, numToRemove);
        if (id >= kTokenMoonfish && id <= kTokenSquid)
        {
            IGoalUnlock* unlocks = GetNeighborhood()->GetGoalAndUnlockData();
            unlocks->GrantUnlock(IGoalUnlock::kUnlockTypeGoal, IGoalUnlock::kGoalCookFish);
        }

        return true;
    }

    return false;
}

bool InventoryItems::RemoveClothingItem(short id)
{
    int index = GetClothingItemIndex(id);
    if (index != -1)
    {
        RemoveItem(index, 1);
        return true;
    }
    return false;
}

bool InventoryItems::RemoveItemByInstanceID(short nInstanceID, short numToRemove)
{
    if (nInstanceID <= 0)
    {
        return false;
    }

    int nIndex = 0;
    for (InventoryItem** i = mItems.begin(); i != mItems.end(); ++i)
    {
        InventoryItem* pItem = *i;
        if (pItem && pItem->GetInstanceID() == nInstanceID)
        {
            RemoveItem(nIndex, numToRemove);
            return true;
        }

        nIndex++;
    }

    return false;
}

bool InventoryItems::NotifyItemDestroyed(cXObject*) { return false; }

void InventoryItems::MergeInventories(InventoryItems* toMerge)
{
    eastl::stack<int, eastl::vector<int, eastl::allocator> > removedItems;
    int oldIndex = 0;
    for (InventoryItem** item = toMerge->mItems.begin(); item != toMerge->mItems.end(); ++item)
    {
        InventoryItem* cur = *item;
        if (cur->GetCategory() == InventoryItem::kCategoryToken && !cur->IsTool())
        {
            AddTokenItem(cur->GetID(), cur->GetCount());
        }
        else if (AddItem(*item))
        {
            removedItems.push(oldIndex);
        }
        oldIndex++;
    }

    while (!removedItems.empty())
    {
        int index = removedItems.top();
        InventoryItem** i = &toMerge->mItems[index];
        toMerge->mItems.erase(i);
        removedItems.pop();
    }

    toMerge->PlaceAllItemsOnLot();
}

void InventoryItems::PlaceAllItemsOnLot()
{
    cXObject* mailbox = GetObjectModule()->FindMailbox();
    signed short j = 0;
    for (InventoryItem** i = mItems.begin(); i != mItems.end(); ++i, j++)
    {
        InventoryItem* cur = *i;
        if (cur->GetCategory() == InventoryItem::kCategoryToken ||
            cur->GetCategory() == InventoryItem::kCategoryClothing)
        {
            continue;
        }

        cXObject* obj = cur->MakeObject(mFamily, j);
        FTilePt start(1, 1);
        int level = 1;
        if (mailbox)
        {
            start = mailbox->GetLocation();
            level = mailbox->GetLevel();
        }

        FindGoodLocationParams fglp;
        fglp.SetStartLocation(start, level);
        fglp.SetPreferEmptyTiles(true);
        fglp.SetEditableTilesOnly(true);
        fglp.SetStayInRoom(true);

        signed short origPlacemenFlags = obj->GetData(cXObject::kObjDataPlacementFlags);
        obj->SetData(cXObject::kObjDataPlacementFlags,
                     origPlacemenFlags | kPlacementFlagAllowOnFloor | kPlacementFlagAllowOnGrass);

        bool success = obj->FindGoodLocation(fglp, &start);
        if (!success)
        {
            fglp.SetStayInRoom(false);
            success = obj->FindGoodLocation(fglp, &start);
        }

        if (success)
        {
            if (obj->CanPlace(start, level, NULL, 0))
            {
                obj->Place(start, level, NULL, 0);
                obj->ForceLocation();
            }
            else
            {
                success = false;
            }
            obj->SetData(cXObject::kObjDataPlacementFlags, origPlacemenFlags);
        }

        if (!success)
        {
            signed short objPrice = obj->GetDef()->price;
            GetSimulator()->SetFunds(GetSimulator()->GetFunds() + objPrice);
            GetObjectModule()->AddToKillQueue(obj->GetID(), true);
        }
    }

    Clear();
}

void InventoryItems::DoStream(ReconBuffer* rb, int version)
{
    signed short length = mItems.size();
    rb->Recon16(&length, 1);

    if (version >= 105)
    {
        signed char temp = mNonTokenCount;
        rb->Recon8(&temp, 1);
        mNonTokenCount = temp;
    }

    for (int i = 0; i < length; i++)
    {
        if (rb->IsReading())
        {
            InventoryItem* temp = NULL;
            signed char category;
            rb->Recon8(&category, 1);
            switch (category)
            {
                case InventoryItem::kCategoryObject:
                    temp = new ObjectItem();
                    break;
                case InventoryItem::kCategoryOwnable:
                    temp = new OwnableItem();
                    break;
                case InventoryItem::kCategoryToken:
                    temp = new TokenItem();
                    break;
                case InventoryItem::kCategoryClothing:
                    temp = new ClothingItem();
                    break;
            }

            if (temp)
            {
                temp->DoStream(rb, version);
                SetInstanceID(temp);
                mItems.push_back(temp);
            }
        }
        else
        {
            signed char category = mItems[i]->GetCategory();
            rb->Recon8(&category, 1);
            mItems[i]->DoStream(rb, version);
        }
    }

    if (rb->IsReading())
    {
        E_ASSERT(mNonTokenCount <= MaxNonTokenItems);
    }
    if (version < 122)
    {
        return;
    }

    if (rb->IsReading())
    {
        int newGatheredListSize;
        rb->Recon32(&newGatheredListSize, 1);
        if (gatheredListSize != newGatheredListSize)
        {
            memset(gatheredList, 0, gatheredListSize * sizeof(*gatheredList));
            if (gatheredListSize < newGatheredListSize)
            {
                rb->Recon32(gatheredList, gatheredListSize);
                for (int i = gatheredListSize; i < newGatheredListSize; i++)
                {
                    int temp;
                    rb->Recon32(&temp, 1);
                }
            }
            else if (newGatheredListSize > 0)
            {
                rb->Recon32(gatheredList, newGatheredListSize);
            }
        }
        else if (gatheredListSize != 0)
        {
            rb->Recon32(gatheredList, gatheredListSize);
        }
    }
    else
    {
        rb->Recon32(&gatheredListSize, 1);
        if (gatheredListSize != 0)
        {
            rb->Recon32(gatheredList, gatheredListSize);
        }
    }
}

void InventoryItems::RunOnRemoveTree(Family* family, cXObject* obj, short index)
{
    int memberGuid = family->GetIndexedMember(0)->GetGUID();
    short familyMember = GetNeighborhood()->FindNeighborByGUID(memberGuid)->GetID();
    short valueArray[cXObject::kNumTemps];
    valueArray[0] = index;
    obj->RunTree(kOEP_inventoryRemove, familyMember, valueArray);
}

void InventoryItems::RunOnAddTree(Family* family, cXObject* obj, short index)
{
    int memberGuid = family->GetIndexedMember(0)->GetGUID();
    short familyMember = GetNeighborhood()->FindNeighborByGUID(memberGuid)->GetID();
    short valueArray[cXObject::kNumTemps];
    valueArray[0] = index;
    obj->RunTree(kOEP_inventoryAdd, familyMember, valueArray);
}

int InventoryItems::GetIndexFromTable(int index)
{
    int table[] = { 0, 15, 1, 3, 8, 7, 11, 10, 13, 9, 16, 6 };
    return table[index];
}

bool InventoryItems::DoesSimHaveTool(short toolClass, short toolLevel, short& toolToken) const
{
    if (toolClass == kToolFamilyHand)
    {
        toolToken = kTokenNone;
        return true;
    }

    short tokenID = kTokenNone;
    short tokenMaxID = kTokenNone;
    ResolveToolToToken(toolClass, toolLevel, tokenID, tokenMaxID);
    if (tokenID == kTokenNone)
    {
        return false;
    }

    bool retval = false;
    do
    {
        if (IsTokenItemInInventory(tokenID))
        {
            retval = true;
            toolToken = tokenID;
        }
    } while (++tokenID <= tokenMaxID);

    return retval;
}

void InventoryItems::ResolveToolToToken(short toolClass, short toolLevel, short& tokenID, short& tokenMaxID) const
{
    // POTENTIAL RETAIL BUG: a levelled family's last token is the first token of the next family
    switch (toolClass)
    {
        case kToolFamilyKnife:
            tokenID = toolLevel + kTokenPocketKnife;
            tokenMaxID = kTokenTorch;
            break;
        case kToolFamilySword:
            tokenID = toolLevel + kTokenMachete;
            tokenMaxID = kTokenTorch;
            break;
        case kToolFamilyAxe:
            tokenID = toolLevel + kTokenShellAxe;
            tokenMaxID = kTokenStoneChisel;
            break;
        case kToolFamilyHammer:
            tokenID = toolLevel + kTokenStoneHammer;
            tokenMaxID = kTokenPocketKnife;
            break;
        case kToolFamilyChisel:
            tokenID = toolLevel + kTokenStoneChisel;
            tokenMaxID = kTokenBambooFishingPole;
            break;
        case kToolFamilyHoe:
            tokenID = toolLevel + kTokenShellHoe;
            tokenMaxID = kTokenStoneHammer;
            break;
        case kToolFamilyFishingPole:
            tokenID = toolLevel + kTokenBambooFishingPole;
            tokenMaxID = kTokenShellHoe;
            break;
        case kToolFamilySpear:
            tokenID = toolLevel + kTokenBambooSpear;
            tokenMaxID = kTokenFishTrap;
            break;
        case kToolFamilySleepingMat:
            tokenID = kTokenSleepingMat;
            tokenMaxID = kTokenSleepingMat;
            break;
        case kToolFamilyConchShell:
            tokenID = kTokenConchShell;
            tokenMaxID = kTokenConchShell;
            break;
        case kToolFamilyTorch:
            tokenID = kTokenTorch;
            tokenMaxID = kTokenTorch;
            break;
        case kToolFamilyFishTrap:
            tokenID = kTokenFishTrap;
            tokenMaxID = kTokenUmbrella;
            break;
        case kToolFamilyToiletPaper:
            tokenID = kTokenToiletPaper;
            tokenMaxID = kTokenToiletPaper;
            break;
        case kToolFamilyFood:
            tokenID = kTokenBanana;
            tokenMaxID = kTokenBanana;
            break;
        // POTENTIAL RETAIL BUG: 16 is the chicken trap's family, taken here for the sewing kit
        case kToolFamilyChickenTrap:
            tokenID = kTokenSewingKit;
            tokenMaxID = kTokenSewingKit;
            break;
        case kToolFamilyHand:
        default:
            tokenID = kTokenNone;
            tokenMaxID = kTokenNone;
            break;
    }
}

void InventoryItems::DegradeClothingItem(short nNeighborID, Character::eBodyPart bodyPart)
{
    Neighborhood* pNeighborhood = GetNeighborhood();
    Neighbor* pNeighbor = pNeighborhood->FindNeighborByID(nNeighborID);
    if (!pNeighbor)
    {
        return;
    }

    CasSimDescription* pSimDesc = pNeighbor->GetSelector()->GetSimDescription();
    if (!pSimDesc)
    {
        return;
    }

    BitFlags<unsigned int> nDegRepResult = pSimDesc->GetBodyPart(bodyPart)->Degrade();
    if (nDegRepResult[Sim::kDegRepResultDegradationStateChanged] || nDegRepResult[Sim::kDegRepResultStyleChanged])
    {
        pNeighbor->UpdateSimModel(nDegRepResult);
    }
}

void InventoryItems::RepairClothingItem(short nNeighborID, Character::eBodyPart bodyPart)
{
    Neighborhood* pNeighborhood = GetNeighborhood();
    Neighbor* pNeighbor = pNeighborhood->FindNeighborByID(nNeighborID);
    if (!pNeighbor)
    {
        return;
    }

    CasSimDescription* pSimDesc = pNeighbor->GetSelector()->GetSimDescription();
    if (!pSimDesc)
    {
        return;
    }

    BitFlags<unsigned int> nDegRepResult = pSimDesc->Repair(bodyPart);
    pNeighbor->UpdateSimModel(nDegRepResult);
}

void InventoryItems::RepairAllClothingItemsToFull()
{
    for (InventoryItem** i = mItems.begin(); i != mItems.end(); ++i)
    {
        InventoryItem* cur = *i;
        if (cur->GetCategory() == InventoryItem::kCategoryClothing)
        {
            ((ClothingItem*)cur)->RepairToFull();
        }
    }
}

bool InventoryItems::IsClothingDamaged(short nNeighborID, Character::eBodyPart bodyPart)
{
    Neighborhood* pNeighborhood = GetNeighborhood();
    Neighbor* pNeighbor = pNeighborhood->FindNeighborByID(nNeighborID);
    if (!pNeighbor)
    {
        return false;
    }

    CasSimDescription* pSimDesc = pNeighbor->GetSelector()->GetSimDescription();
    if (!pSimDesc)
    {
        return false;
    }

    SimBodyPart* pSimBodyPart = pSimDesc->GetBodyPart(bodyPart);
    return pSimBodyPart->GetIsDamaged();
}

ClothingItem* InventoryItems::GetClothingItem(short nNeighborID, Character::eBodyPart bodyPart)
{
    for (InventoryItem** i = mItems.begin(); i != mItems.end(); ++i)
    {
        InventoryItem* cur = *i;
        if (cur->GetCategory() != InventoryItem::kCategoryClothing)
        {
            continue;
        }

        ClothingItem* pClothingItem = (ClothingItem*)cur;
        if (pClothingItem->GetBodyPart() == bodyPart && pClothingItem->GetNeighborID() == nNeighborID)
        {
            return pClothingItem;
        }
    }

    return NULL;
}

void InventoryItems::GetUnwornClothingItems(eastl::vector<ClothingItem*, eastl::allocator>& itemList,
                                            Character::eBodyPart bodyPart,
                                            bool bMale)
{
    itemList.clear();
    for (InventoryItem** i = mItems.begin(); i != mItems.end(); ++i)
    {
        InventoryItem* cur = *i;
        if (cur->GetCategory() != InventoryItem::kCategoryClothing)
        {
            continue;
        }

        ClothingItem* pClothingItem = (ClothingItem*)cur;
        if (pClothingItem->GetBodyPart() == bodyPart && pClothingItem->IsMale() == bMale && !pClothingItem->IsWorn())
        {
            itemList.push_back(pClothingItem);
        }
    }
}

void InventoryItems::GetChooseableClothingItems(eastl::vector<ClothingItem*, eastl::allocator>& itemList,
                                                Character::eBodyPart bodyPart,
                                                bool bMale,
                                                short nNeighborID)
{
    itemList.clear();
    for (InventoryItem** i = mItems.begin(); i != mItems.end(); ++i)
    {
        InventoryItem* cur = *i;
        if (cur->GetCategory() != InventoryItem::kCategoryClothing)
        {
            continue;
        }

        ClothingItem* pClothingItem = (ClothingItem*)cur;
        if (pClothingItem->GetBodyPart() != bodyPart || pClothingItem->IsMale() != bMale)
        {
            continue;
        }

        short nTempNeighborID = pClothingItem->GetNeighborID();
        if (nTempNeighborID == 0 || nTempNeighborID == nNeighborID)
        {
            itemList.push_back(pClothingItem);
        }
    }
}

void InventoryItems::GetAllClothingItems(eastl::vector<ClothingItem*, eastl::allocator>& itemList)
{
    for (InventoryItem** i = mItems.begin(); i != mItems.end(); ++i)
    {
        InventoryItem* cur = *i;
        if (cur->GetCategory() == InventoryItem::kCategoryClothing)
        {
            ClothingItem* pClothingItem = (ClothingItem*)cur;
            itemList.push_back(pClothingItem);
        }
    }
}

ClothingItem* InventoryItems::GetChoosableClothingItemByID(short clothingID, short neighborID, bool bMale)
{
    for (InventoryItem** i = mItems.begin(); i != mItems.end(); ++i)
    {
        InventoryItem* cur = *i;
        if (cur->GetCategory() != InventoryItem::kCategoryClothing || cur->GetID() != clothingID)
        {
            continue;
        }

        ClothingItem* pClothingItem = (ClothingItem*)cur;
        if (pClothingItem->IsMale() != bMale)
        {
            continue;
        }

        short nTempNeighborID = pClothingItem->GetNeighborID();
        if (nTempNeighborID == 0 || nTempNeighborID == neighborID)
        {
            return pClothingItem;
        }
    }

    return NULL;
}

bool InventoryItems::CanPutOnClothingItem(short nNeighborID, ClothingItem* pClothingItem)
{
    if (nNeighborID <= 0 || !pClothingItem)
    {
        return false;
    }

    Neighbor* pNeighbor = GetNeighborhood()->FindNeighborByID(nNeighborID);
    if (!pNeighbor)
    {
        return false;
    }

    CasSimDescription* pSimDesc = pNeighbor->GetSelector()->GetSimDescription();
    if (!pSimDesc)
    {
        return false;
    }

    if (pClothingItem->IsMale() != pSimDesc->GetFlag(kCharacterFlagMale))
    {
        return false;
    }

    return !pClothingItem->IsWorn() || pClothingItem->GetNeighborID() == nNeighborID;
}

bool InventoryItems::PutOnClothingItem(short nNeighborID, ClothingItem* pClothingItem)
{
    if (nNeighborID <= 0 || !pClothingItem)
    {
        return false;
    }

    Neighbor* pNeighbor = GetNeighborhood()->FindNeighborByID(nNeighborID);
    if (!pNeighbor)
    {
        return false;
    }

    CasSimDescription* pSimDesc = pNeighbor->GetSelector()->GetSimDescription();
    if (!pSimDesc)
    {
        return false;
    }

    if (pClothingItem->IsMale() != pSimDesc->GetFlag(kCharacterFlagMale))
    {
        return false;
    }

    if (pClothingItem->IsWorn() && pClothingItem->GetNeighborID() != nNeighborID)
    {
        return false;
    }

    Character::eBodyPart bodyPart = pClothingItem->GetBodyPart();
    SimBodyPart* pSimBodyPart = pSimDesc->GetBodyPart(bodyPart);
    ClothingItem* pCurrentClothingItem = pSimBodyPart->GetClothingItem();
    if (pCurrentClothingItem == pClothingItem)
    {
        return true;
    }

    if (pCurrentClothingItem)
    {
        pCurrentClothingItem->SetNeighborID(0);
    }

    pSimBodyPart->CopyFromClothingItem(pClothingItem);
    pSimBodyPart->SetClothingItem(pClothingItem);
    pClothingItem->SetNeighborID(nNeighborID);
    return pNeighbor->UpdateSimModel(BitFlags<unsigned int>(1 << Sim::kDegRepResultStyleChanged));
}

void InventoryItems::TakeOffClothingItem(ClothingItem* pClothingItem)
{
    if (!pClothingItem || !pClothingItem->IsWorn())
    {
        return;
    }

    Neighbor* pNeighbor = GetNeighborhood()->FindNeighborByID(pClothingItem->GetNeighborID());
    if (!pNeighbor)
    {
        return;
    }

    CasSimDescription* pSimDesc = pNeighbor->GetSelector()->GetSimDescription();
    if (!pSimDesc)
    {
        return;
    }

    SimBodyPart* pSimBodyPart = pSimDesc->GetBodyPart(pClothingItem->GetBodyPart());
    pSimBodyPart->SetToDefault(pClothingItem->IsMale());
    pSimBodyPart->SetClothingItem(NULL);
    pClothingItem->SetNeighborID(0);
}

int InventoryItems::GetWornClothingCount(short nNeighborID)
{
    int count = 0;
    for (InventoryItem** i = mItems.begin(); i != mItems.end(); ++i)
    {
        InventoryItem* cur = *i;
        if (cur->GetCategory() != InventoryItem::kCategoryClothing)
        {
            continue;
        }

        ClothingItem* pClothingItem = (ClothingItem*)cur;
        if (pClothingItem->GetNeighborID() == nNeighborID)
        {
            count++;
        }
    }
    return count;
}

signed short InventoryItems::GetClothingCount(short clothingID)
{
    signed short count = 0;
    for (InventoryItem** i = mItems.begin(); i != mItems.end(); ++i)
    {
        InventoryItem* cur = *i;
        if (cur->GetCategory() == InventoryItem::kCategoryClothing && cur->GetID() == clothingID)
        {
            count++;
        }
    }
    return count;
}

void InventoryItems::GimmeAllTools()
{
    const ERQTable<InventoryTokens>* pInventoryTable;
    GetObjectFolder()->GetObjectsDatabase()->GetTable<InventoryTokens>("InventoryTokens", &pInventoryTable);
    if (!pInventoryTable)
    {
        return;
    }

    for (int i = 0; i < (int)pInventoryTable->uNumRows; i++)
    {
        if ((pInventoryTable->pData[i].flags & InventoryTokens::kFlagsTool) &&
            GetTokenItemCount(pInventoryTable->pData[i].ID) == 0)
        {
            AddTokenItem(pInventoryTable->pData[i].ID, 1);
        }
    }
}

void InventoryItems::GimmeAllFood(short number)
{
    const ERQTable<InventoryTokens>* pInventoryTable;
    GetObjectFolder()->GetObjectsDatabase()->GetTable<InventoryTokens>("InventoryTokens", &pInventoryTable);
    if (!pInventoryTable)
    {
        return;
    }

    for (int i = 0; i < (int)pInventoryTable->uNumRows; i++)
    {
        if (pInventoryTable->pData[i].flags & InventoryTokens::kFlagsFood)
        {
            AddTokenItem(pInventoryTable->pData[i].ID, number);
        }
    }
}

void InventoryItems::GimmeAllResources(short number)
{
    const ERQTable<InventoryTokens>* pInventoryTable;
    GetObjectFolder()->GetObjectsDatabase()->GetTable<InventoryTokens>("InventoryTokens", &pInventoryTable);
    if (!pInventoryTable)
    {
        return;
    }

    for (int i = 0; i < (int)pInventoryTable->uNumRows; i++)
    {
        if (!(pInventoryTable->pData[i].flags & InventoryTokens::kFlagsResource) ||
            (pInventoryTable->pData[i].flags & InventoryTokens::kFlagsFood))
        {
            continue;
        }

        if (pInventoryTable->pData[i].ID != kTokenTreasureMapPiece &&
            pInventoryTable->pData[i].ID != kTokenHieroglyphPiece && pInventoryTable->pData[i].ID != kTokenDeathDaisy &&
            pInventoryTable->pData[i].ID != kTokenDeathDaisyPotion)
        {
            AddTokenItem(pInventoryTable->pData[i].ID, number);
        }
    }
}

void InventoryItems::Replenish(short amount)
{
    if (amount > TokenItem::kMaxCount)
    {
        amount = TokenItem::kMaxCount;
    }

    for (InventoryItem** i = mItems.begin(); i != mItems.end(); ++i)
    {
        if ((*i)->GetCategory() != InventoryItem::kCategoryToken)
        {
            continue;
        }

        TokenItem* pTokenItem = (TokenItem*)*i;
        if (!pTokenItem->IsFood() && !pTokenItem->IsResource())
        {
            continue;
        }

        short tokenAmount = pTokenItem->GetCount();
        if (tokenAmount < amount)
        {
            pTokenItem->IncrementCount(amount - tokenAmount);
        }
    }
}

void InventoryItems::MarkTokenAsBeingCollected(short tokenID)
{
    int longIndex = tokenID / kBitsPerGatheredWord;
    int shortIndex = tokenID % kBitsPerGatheredWord;
    // POTENTIAL RETAIL BUG: should be >=
    if (longIndex > gatheredListSize)
    {
        return;
    }

    if (gatheredList)
    {
        gatheredList[longIndex] |= 1 << shortIndex;
    }
}

bool InventoryItems::HasTokenEverBeenCollected(short tokenID)
{
    int longIndex = tokenID / kBitsPerGatheredWord;
    int shortIndex = tokenID % kBitsPerGatheredWord;
    // POTENTIAL RETAIL BUG: should be <
    if (longIndex <= gatheredListSize && gatheredList && (gatheredList[longIndex] & (1 << shortIndex)))
    {
        return true;
    }
    return false;
}

void InventoryItems::GiveBasicItems()
{
    if (GetSimulator()->GetGlobal(cSimulator::kSimGlobalHouseNum) <= kLotFirstBeach)
    {
        return;
    }

    InventoryItems* pInventory = GetTribeInventory();
    if (!pInventory)
    {
        return;
    }

    if (pInventory->GetTokenItemCount(kTokenPocketKnife) == 0)
    {
        pInventory->AddTokenItem(kTokenPocketKnife, 1);
    }
    if (pInventory->GetTokenItemCount(kTokenSleepingMat) == 0)
    {
        pInventory->AddTokenItem(kTokenSleepingMat, 1);
    }
    if (pInventory->GetTokenItemCount(kTokenToiletPaper) == 0)
    {
        pInventory->AddTokenItem(kTokenToiletPaper, 1);
    }
}
