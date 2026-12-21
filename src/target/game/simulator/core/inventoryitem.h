#ifndef TARGET_GAME_SIMULATOR_CORE_INVENTORYITEM_H
#define TARGET_GAME_SIMULATOR_CORE_INVENTORYITEM_H

class Family;
struct IngredientToken;
struct InventoryTokens;
class ReconBuffer;
class cXObject;

class InventoryItem
{
public:
    enum Category
    {
        kCategoryObject = 0,
        kCategoryOwnable = 1,
        kCategoryToken = 2,
        kCategoryClothing = 3
    };

public:
    virtual signed short GetID() const = 0;
    virtual signed short GetCount() const = 0;
    virtual int GetGuid() const = 0;
    virtual signed char GetCategory() const = 0;
    virtual signed short GetOwnerID() const = 0;
    virtual signed short GetOwnershipPoints(short) const = 0;
    virtual int GetNumAttributes() const = 0;
    virtual signed short GetAttribute(int) = 0;
    virtual void SetAttribute(int, short) = 0;
    virtual void AddAtribute(short) = 0;
    virtual signed char GetStatusText() = 0;
    virtual void SetStatusText(signed char) = 0;
    virtual void IncrementCount(short) = 0;
    virtual void DecrementCount(short) = 0;
    virtual const InventoryTokens* GetToken() = 0;
    virtual const IngredientToken* GetIngredientToken() = 0;
    virtual void DoStream(ReconBuffer* r, int version) = 0;
    virtual void LoadItemInfo(cXObject*, Family*, short) = 0;
    virtual cXObject* MakeObject(Family*, short) = 0;
    virtual bool IsFood() = 0;
    virtual bool IsFastFood() = 0;
    virtual bool IsTool() = 0;
    virtual bool IsFastTool() = 0;
    virtual bool IsResource() = 0;
    virtual bool CanBePlanted() = 0;
    virtual bool IsHandObject() = 0;
    virtual bool IsClothing() = 0;
    virtual bool IsDye() = 0;
    virtual bool IsDyable() = 0;
    virtual ~InventoryItem() {}
    virtual void ClearAttributes() = 0;
    virtual void SetupOwnershipInfo(cXObject*) = 0;
    signed short GetInstanceID() const { return m_nInstanceID; }
    InventoryItem() { m_nInstanceID = 0; }

    void SetInstanceID(short id) { m_nInstanceID = id; }

protected:
    signed short m_nInstanceID;
};

#endif
