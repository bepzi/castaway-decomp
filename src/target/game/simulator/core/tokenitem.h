#ifndef TARGET_GAME_SIMULATOR_CORE_TOKENITEM_H
#define TARGET_GAME_SIMULATOR_CORE_TOKENITEM_H

#include "target/game/simulator/core/inventoryitem.h"
#include "inventory_tokens.h"

class Family;
struct IngredientToken;
struct InventoryTokens;
class ReconBuffer;
class cXObject;

class TokenItem : public InventoryItem
{
public:
    static const int kMaxCount = 999;

    virtual ~TokenItem() {}
    virtual signed short GetID() const { return mID; }
    virtual signed short GetCount() const { return mCount; }
    virtual int GetGuid() const { return mpToken->GUID; }
    virtual signed char GetCategory() const { return kCategoryToken; }
    virtual signed short GetOwnerID() const { return -1; }
    virtual signed short GetOwnershipPoints(short ownerID) const { return -1; }
    virtual int GetNumAttributes() const { return -1; }
    virtual signed short GetAttribute(int) { return 0; }
    virtual void SetAttribute(int, short) {}
    virtual void AddAtribute(short) {}
    virtual signed char GetStatusText() { return -1; }
    virtual void SetStatusText(signed char) {}
    virtual void IncrementCount(short n)
    {
        mCount += n;
        if (mCount > kMaxCount)
            mCount = kMaxCount;
    }
    virtual void DecrementCount(short n) { IncrementCount(-n); }
    virtual const InventoryTokens* GetToken() { return mpToken; }
    virtual const IngredientToken* GetIngredientToken();
    virtual void DoStream(ReconBuffer* rb, int);
    virtual void LoadItemInfo(cXObject*, Family*, short) {}
    virtual cXObject* MakeObject(Family*, short);
    virtual bool IsFood();
    virtual bool IsFastFood();
    virtual bool IsTool();
    virtual bool IsFastTool();
    virtual bool IsResource();
    virtual bool CanBePlanted();
    virtual bool IsHandObject();
    virtual bool IsClothing() { return false; }
    virtual bool IsDye();
    virtual bool IsDyable() { return false; }
    virtual void ClearAttributes() {}
    virtual void SetupOwnershipInfo(cXObject*) {}
    TokenItem() {}
    TokenItem(short tokenID, short count);

private:
    signed short mID;
    signed short mCount;
    signed short mData;
    const InventoryTokens* mpToken;
};

#endif
