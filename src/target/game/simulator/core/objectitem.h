#ifndef TARGET_GAME_SIMULATOR_CORE_OBJECTITEM_H
#define TARGET_GAME_SIMULATOR_CORE_OBJECTITEM_H

#include <EASTL/allocator.h>
#include <EASTL/vector.h>
#include "target/game/simulator/core/inventoryitem.h"

class Family;
struct IngredientToken;
struct InventoryTokens;
class ReconBuffer;
class cXObject;

class ObjectItem : public InventoryItem
{
public:
    virtual ~ObjectItem() {}
    virtual signed short GetID() const { return 0; }
    virtual int GetGuid() const { return mGuid; }
    virtual signed char GetCategory() const { return kCategoryObject; }
    virtual signed short GetCount() const { return 1; }
    virtual signed short GetOwnerID() const { return -1; }
    virtual signed short GetOwnershipPoints(short ownerID) const { return -1; }
    virtual int GetNumAttributes() const { return mAttrs.size(); }
    virtual signed short GetAttribute(int i) { return mAttrs[i]; }
    virtual void SetAttribute(int i, short value) { mAttrs[i] = value; }
    virtual void AddAtribute(short value) { mAttrs.push_back(value); }
    virtual signed char GetStatusText() { return mStatusText; }
    virtual void SetStatusText(signed char statusText) { mStatusText = statusText; }
    virtual void IncrementCount(short) {}
    virtual void DecrementCount(short) {}
    virtual const InventoryTokens* GetToken() { return NULL; }
    virtual const IngredientToken* GetIngredientToken() { return NULL; }
    virtual void DoStream(ReconBuffer* rb, int version);
    virtual void LoadItemInfo(cXObject* obj, Family* fam, short index);
    virtual cXObject* MakeObject(Family* fam, short index);
    virtual bool IsFood() { return false; }
    virtual bool IsFastFood() { return false; }
    virtual bool IsTool() { return false; }
    virtual bool IsFastTool() { return false; }
    virtual bool IsResource() { return false; }
    virtual bool CanBePlanted() { return false; }
    virtual bool IsHandObject() { return false; }
    virtual bool IsClothing() { return false; }
    virtual bool IsDye() { return false; }
    virtual bool IsDyable() { return false; }
    virtual void ClearAttributes() { mAttrs.clear(); }
    virtual void SetupOwnershipInfo(cXObject*) {}
    ObjectItem();
    ObjectItem(cXObject* obj);
    ObjectItem(unsigned int guid);

private:
    int mGuid;
    signed char mStatusText;
    signed short mCurrentValue;
    signed short mRepairState;
    signed short mDirtyLevel;
    eastl::vector<short, eastl::allocator> mAttrs;
};

class OwnableItem : public ObjectItem
{
public:
    static const unsigned char kPetOwnershipMatrixIndex = 0;

public:
    virtual ~OwnableItem() {}

    struct OwnerInfo;
    struct OwnerInfo
    {
        signed short mId;
        signed short mPoints;
    };

    virtual signed char GetCategory() const { return kCategoryOwnable; }
    virtual signed short GetOwnerID() const;
    virtual signed short GetOwnershipPoints(short ownerID) const;
    virtual void DoStream(ReconBuffer* rb, int version);
    virtual void LoadItemInfo(cXObject* obj, Family* fam, short index);
    virtual cXObject* MakeObject(Family* fam, short index);
    virtual void SetupOwnershipInfo(cXObject* obj);
    OwnableItem() {}
    OwnableItem(cXObject* obj);
    OwnableItem(unsigned int guid);
    void AddOwner(OwnableItem::OwnerInfo& oi);

private:
    eastl::vector<OwnableItem::OwnerInfo, eastl::allocator> mOwners;
};

#endif
