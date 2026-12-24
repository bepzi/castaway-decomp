#ifndef TARGET_GAME_SIMULATOR_CORE_CLOTHINGITEM_H
#define TARGET_GAME_SIMULATOR_CORE_CLOTHINGITEM_H

#include "target/game/cas/simmodel_enums.h"
#include "target/game/simulator/core/inventoryitem.h"

struct CatalogToken;
struct ClothingItems;
class Family;
struct IngredientToken;
struct InventoryTokens;
class ReconBuffer;
namespace Sim
{
    struct BodyPartGeometryTSC6;
}
namespace Sim
{
    struct BodyPartTypeInfoTSC6;
}
class SimBodyPart;
class cXObject;

class ClothingItem : public InventoryItem
{
public:
    ClothingItem() {}
    virtual ~ClothingItem() {}
    virtual signed short GetID() const { return m_nID; }
    virtual signed short GetCount() const { return 1; }
    virtual int GetGuid() const { return 0; }
    virtual signed char GetCategory() const { return kCategoryClothing; }
    virtual signed short GetOwnerID() const { return m_nNeighborID; }
    virtual signed short GetOwnershipPoints(short ownerID) const { return -1; }
    virtual int GetNumAttributes() const { return -1; }
    virtual signed short GetAttribute(int) { return 0; }
    virtual void SetAttribute(int, short) {}
    virtual void AddAtribute(short) {}
    virtual signed char GetStatusText() { return -1; }
    virtual void SetStatusText(signed char) {}
    virtual void IncrementCount(short) {}
    virtual void DecrementCount(short) {}
    virtual const InventoryTokens* GetToken() { return NULL; }
    virtual IngredientToken* GetIngredientToken() { return NULL; }
    virtual void DoStream(ReconBuffer* r, int version);
    virtual void LoadItemInfo(cXObject*, Family*, short) {}
    virtual cXObject* MakeObject(Family*, short) { return NULL; }
    virtual bool IsFood() { return false; }
    virtual bool IsFastFood() { return false; }
    virtual bool IsTool() { return false; }
    virtual bool IsFastTool() { return false; }
    virtual bool IsResource() { return false; }
    virtual bool CanBePlanted() { return false; }
    virtual bool IsSeed() { return false; }
    virtual bool CanBecomeSeed() { return false; }
    virtual bool IsHandObject() { return false; }
    virtual bool IsClothing() { return true; }
    virtual bool IsDye() { return false; }
    virtual bool IsDyable();
    bool IsMale() const { return m_bMale; }
    bool IsWorn() const { return m_nNeighborID != 0; }
    signed short GetNeighborID() const { return m_nNeighborID; }
    void SetNeighborID(short n) { m_nNeighborID = n; }
    Character::eBodyPart GetBodyPart() const { return m_bodyPart; }
    unsigned char GetClothingSetIndex() const { return m_nClothingSetIndex; }
    unsigned char GetStyleIndex() const { return m_nStyleIndex; }
    unsigned char GetTextureIndex() const { return m_nTextureIndex; }
    unsigned char GetDegradationState() const { return m_nDegradationState; }
    int GetCurrentHitPoints() const { return m_nCurrentHitPoints; }
    void SetCurrentHitPoints(int n) { m_nCurrentHitPoints = n; }
    bool GetIsDamaged() const { return m_bIsDamaged; }
    void SetIsDamaged(bool b) { m_bIsDamaged = b; }
    virtual void ClearAttributes() {}
    virtual void SetupOwnershipInfo(cXObject*) {}
    ClothingItem(short nID, bool bMale);
    void CopyFromSimBodyPart(SimBodyPart* pSimBodyPart);
    const Sim::BodyPartGeometryTSC6* GetClothingSetData() const;
    const Sim::BodyPartTypeInfoTSC6* GetBodyPartTypeInfo() const;
    const ClothingItems* GetClothingItemLookup() const;
    CatalogToken* GetCatalogToken() const;
    unsigned int GetSmallIconID();
    bool DegradeToState(unsigned char nDegradationState);
    void Degrade();
    void Repair();
    void RepairToFull();
    static signed short FindClothingItemID(const char* szBodyPartName, const char* szClothingSetName);

private:
    int m_nCurrentHitPoints;
    signed short m_nNeighborID;
    signed short m_nID;
    Character::eBodyPart m_bodyPart;
    unsigned char m_nClothingSetIndex;
    unsigned char m_nStyleIndex;
    unsigned char m_nTextureIndex;
    unsigned char m_nDegradationState;
    bool m_bMale;
    bool m_bIsDamaged;
};

#endif
