#ifndef TARGET_GAME_SIMULATOR_CORE_INVENTORY_H
#define TARGET_GAME_SIMULATOR_CORE_INVENTORY_H

#include <EASTL/allocator.h>
#include <EASTL/vector.h>
#include "target/game/cas/simmodel_enums.h"

enum ToolFamily
{
    kToolFamilyHand = 0,
    kToolFamilyKnife = 1,
    kToolFamilySword = 2,
    kToolFamilyAxe = 3,
    kToolFamilyHammer = 4,
    kToolFamilyChisel = 5,
    kToolFamilyHoe = 6,
    kToolFamilyFishingPole = 7,
    kToolFamilySpear = 8,
    kToolFamilySleepingMat = 9,
    kToolFamilyConchShell = 10,
    kToolFamilyTorch = 11,
    kToolFamilyFishTrap = 12,
    kToolFamilyToiletPaper = 13,
    kToolFamilyUmbrella = 14,
    kToolFamilyFood = 15,
    kToolFamilyChickenTrap = 16
};

namespace Sim
{
    enum eDyeColor
    {
        kDYE_COLOR_NONE = 0,
        kDYE_COLOR_BLACK = 1,
        kDYE_COLOR_UNKNOWN2 = 2,
        kDYE_COLOR_BLUE = 3,
        kDYE_COLOR_ORANGE = 4,
        kDYE_COLOR_PURPLE = 5,
        kDYE_COLOR_RED = 6,
        kDYE_COLOR_BROWN = 7,
        kDYE_COLOR_YELLOW = 8,

        kDYE_COLOR_COUNT
    };
} // namespace Sim

class ClothingItem;
struct CatalogToken;

struct ClothingItems
{
    signed short tokenID;
    const char* bodyPart;
    const char* clothingSetName;
    CatalogToken* catalogToken;
};
class Family;
class InventoryItem;
struct InventoryTokens;
class ReconBuffer;
class cXObject;

class InventoryItems
{
public:
    static const int ItemStatusArraySize;
    static const unsigned char MaxNonTokenItems = 32;
    static const int kNumTreasureMapPieces = 9;
    static const int kNumHieroglyphs = 9;

private:
    unsigned char mNonTokenCount;
    eastl::vector<InventoryItem*, eastl::allocator> mItems;
    Family* mFamily;
    int* gatheredList;
    int gatheredListSize;

public:
    static int GetIndexFromTable(int index);
    void SetFamily(Family* f) { mFamily = f; }
    bool CanHoldMoreNonTokens() { return mNonTokenCount < MaxNonTokenItems; }
    int CountItems() { return mItems.size(); }
    InventoryItem* GetItem(int i)
    {
        if (i >= (int)mItems.size())
            return NULL;
        return mItems[i];
    }
    bool IsTokenItemInInventory(short id) const { return GetTokenItemIndex(id) != -1; }
    unsigned char GetNonTokenCount() const { return mNonTokenCount; }
    InventoryItems();
    ~InventoryItems();
    void Clear();
    static InventoryItems* GetTribeInventory();
    static InventoryItems* GetInitialFamilyInventory();
    static InventoryItems* GetInventoryByNeighborID(short nNeighborID);
    static const InventoryTokens* GetTokenFromTool(short toolClass, short toolLevel);
    static const InventoryTokens* GetTokenFromID(short tokenID);
    static signed short GetTokenIDFromGUID(int guid);
    static const ClothingItems* GetClothingItemLookupFromID(short nID);
    static void SetInstanceID(InventoryItem* pItem);
    InventoryItem* GetItemByInstanceID(short nInstanceID);
    bool AddItem(InventoryItem* item);
    void AddTokenItem(short tokenid, short count);
    bool AddObjectItem(int guid);
    bool AddObjectItem(cXObject* obj);
    void CheckForAddGoals(int guid, short tokenID);
    bool AddOwnableItem(int guid);
    bool AddOwnableItem(cXObject* obj);
    void AddClothingItem(short id);
    void LoadItemInfo(int index, cXObject* obj);
    int GetObjectItemIndex(int guid) const;
    int GetTokenItemIndex(short id) const;
    int GetTokenItemCount(short id) const;
    int GetTreasureMapPieceCount();
    int GetHieroglyphPieceCount();
    short GetDyeTokenID(Sim::eDyeColor color);
    void GetDyesInInventory(short* counts);
    int GetOwnableItemIndex(short ownerID, int guid) const;
    int GetClothingItemIndex(short id) const;
    void RemoveItem(int index, short numToRemove);
    bool RemoveObjectItem(int guid);
    bool RemoveOwnableItem(short ownerID, unsigned int guid);
    bool RemoveTokenItem(short id, short numToRemove);
    bool RemoveClothingItem(short id);
    bool RemoveItemByInstanceID(short nInstanceID, short numToRemove);
    bool NotifyItemDestroyed(cXObject*);
    void MergeInventories(InventoryItems* toMerge);
    void PlaceAllItemsOnLot();
    void DoStream(ReconBuffer* rb, int version);
    static void RunOnRemoveTree(Family* family, cXObject* obj, short index);
    static void RunOnAddTree(Family* family, cXObject* obj, short index);
    bool DoesSimHaveTool(short toolClass, short toolLevel, short& toolToken) const;
    void ResolveToolToToken(short toolClass, short toolLevel, short& tokenID, short& tokenMaxID) const;
    void DegradeClothingItem(short nNeighborID, Character::eBodyPart bodyPart);
    void RepairClothingItem(short nNeighborID, Character::eBodyPart bodyPart);
    void RepairAllClothingItemsToFull();
    bool IsClothingDamaged(short nNeighborID, Character::eBodyPart bodyPart);
    ClothingItem* GetClothingItem(short nNeighborID, Character::eBodyPart bodyPart);
    void GetUnwornClothingItems(eastl::vector<ClothingItem*, eastl::allocator>& itemList,
                                Character::eBodyPart bodyPart,
                                bool bMale);
    void GetChooseableClothingItems(eastl::vector<ClothingItem*, eastl::allocator>& itemList,
                                    Character::eBodyPart bodyPart,
                                    bool bMale,
                                    short nNeighborID);
    void GetAllClothingItems(eastl::vector<ClothingItem*, eastl::allocator>& itemList);
    ClothingItem* GetChoosableClothingItemByID(short clothingID, short neighborID, bool bMale);
    bool CanPutOnClothingItem(short nNeighborID, ClothingItem* pClothingItem);
    bool PutOnClothingItem(short nNeighborID, ClothingItem* pClothingItem);
    void TakeOffClothingItem(ClothingItem* pClothingItem);
    int GetWornClothingCount(short nNeighborID);
    signed short GetClothingCount(short clothingID);
    void GimmeAllTools();
    void GimmeAllFood(short number);
    void GimmeAllResources(short number);
    void Replenish(short amount);
    void MarkTokenAsBeingCollected(short tokenID);
    bool HasTokenEverBeenCollected(short tokenID);
    static void GiveBasicItems();
    static char* ItemStatusArray[];
    static signed short kMAX_INSTANCE_ID;
    static short s_nNextInstanceID;
};

#endif
