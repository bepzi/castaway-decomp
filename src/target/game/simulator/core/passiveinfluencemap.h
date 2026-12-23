#ifndef TARGET_GAME_SIMULATOR_CORE_PASSIVEINFLUENCEMAP_H
#define TARGET_GAME_SIMULATOR_CORE_PASSIVEINFLUENCEMAP_H

#include <EASTL/allocator.h>
#include <EASTL/vector.h>
#include "common/base/e_standard_macros.h"
#include "target/game/simulator/core/person.h"
#include "target/game/simulator/core/tiles.h"
#include "target/game/simulator/core/xprimitives.h"
#include <EASTL/list.h>
#include <EASTL/utility.h>

struct AnimRef;
class PassiveInfluenceItem;
class PassiveInfluenceMovable;
class PassiveInfluenceObject;
class PassiveInfluencePerson;
class PassiveInfluencePortal;
class PassiveInfluenceTarget;
class ReconBuffer;
struct TilePt;
class cXObject;
class cXPerson;
struct vert2;

class PassiveInfluenceItem
{
public:
    enum ItemType
    {
        kItemTypePerson = 0,
        kItemTypeObject = 1,
        kItemTypeTarget = 2,
        kItemTypeMovable = 3,
        kItemTypePortal = 4
    };

    typedef eastl::pair<cXObject*, int> LockoutEntry;
    typedef eastl::list<LockoutEntry, eastl::allocator> LockoutList;

    virtual cXObject* GetObject() = 0;
    virtual int GetType() = 0;
    virtual eastl::vector<TilePt, eastl::allocator>& GetTileVector() = 0;
    virtual ~PassiveInfluenceItem() {}
};

class PassiveInfluenceMovable : public PassiveInfluenceItem
{
public:
    virtual ~PassiveInfluenceMovable()
    {
        FREE_VECTOR(TilePt, m_TileVector);
        FREE_VECTOR(TypedMotiveInc, m_motiveEffects);
    }

    virtual cXObject* GetObject() { return m_pObj; }
    virtual int GetType() { return kItemTypeMovable; }
    virtual eastl::vector<TilePt, eastl::allocator>& GetTileVector() { return m_TileVector; }
    int GetRadius() const { return m_radius; }

    cXObject* m_pObj;
    eastl::vector<TypedMotiveInc, eastl::allocator> m_motiveEffects;
    int m_radius;
    bool m_useMFJHrules;

    static eastl::vector<TilePt, eastl::allocator> m_TileVector;
};

class PassiveInfluenceMap
{
public:
    PassiveInfluenceMap(int xSize, int ySize);
    ~PassiveInfluenceMap();
    void AddItemToMap(PassiveInfluenceItem* pItem);
    void RemoveItemFromMap(PassiveInfluenceItem* pItem);
    eastl::vector<PassiveInfluenceItem*, eastl::allocator>* GetListForTile(int x, int y);
    void EmptyMap();
    PassiveInfluencePerson* NotifySimulator(cXPerson* person, int x, int y);
    bool CheckObjectInfluence(PassiveInfluenceTarget* pTarget);
    bool ApplyInfluence(PassiveInfluenceObject* pObject, PassiveInfluenceTarget* pTarget);
    void CalculateTargetArea(PassiveInfluenceItem* pItem);
    void FilledArc_Line(int xLeft, int xRight, int yLine, PassiveInfluenceItem* pItem);
    void FilledArc_Polygon(int shape, int radius, int angle, int xPos, int yPos, int* nVerts, vert2* vertList);
    void FilledArc(int shape, int radius, int angle, int xPos, int yPos, PassiveInfluenceItem* pItem);
    void CalculateAffectedArea(PassiveInfluenceItem* pItem);

    static PassiveInfluenceMap* s_passiveInfluenceMap;

private:
    int m_xSize;
    int m_ySize;
    eastl::vector<PassiveInfluenceItem*, eastl::allocator>* m_map;
};

class PassiveInfluencePerson : public PassiveInfluenceItem
{
public:
    virtual ~PassiveInfluencePerson()
    {
        FREE_VECTOR(TilePt, m_TileVector);
        FREE_VECTOR(TypedMotiveInc, m_motiveEffects);
    }

    virtual cXObject* GetObject() { return m_pObj; }
    virtual int GetType() { return kItemTypePerson; }
    virtual eastl::vector<TilePt, eastl::allocator>& GetTileVector() { return m_TileVector; }
    signed char GetAnimation() { return m_animationOverlay; }
    const AnimRef* GetSkillName() { return m_skillName; }
    bool NoEffectToHolder() { return (m_flags & PassiveInfluenceParam::kFlagNoEffectToHolder) != 0; }
    bool NoEffectWhenHeld() { return (m_flags & PassiveInfluenceParam::kFlagNoEffectWhenHeld) != 0; }

    cXObject* m_pObj;
    eastl::vector<TilePt, eastl::allocator> m_TileVector;
    signed char m_areaType;
    signed char m_areaSize;
    signed char m_animationOverlay;
    signed char m_flags;
    const AnimRef* m_skillName;
    eastl::vector<TypedMotiveInc, eastl::allocator> m_motiveEffects;
};

class PassiveInfluenceObject : public PassiveInfluenceItem
{
public:
    virtual ~PassiveInfluenceObject() { FREE_VECTOR(TilePt, m_TileVector); }

    virtual cXObject* GetObject() { return m_pObj; }
    virtual int GetType() { return kItemTypeObject; }
    virtual eastl::vector<TilePt, eastl::allocator>& GetTileVector() { return m_TileVector; }

    cXObject* m_pObj;
    eastl::vector<TilePt, eastl::allocator> m_TileVector;
    signed char m_areaType;
    signed char m_areaSize;
    signed char m_flags;
    signed char m_category;
};

class PassiveInfluenceTarget : public PassiveInfluenceItem
{
public:
    virtual ~PassiveInfluenceTarget()
    {
        FREE_VECTOR(TilePt, m_TileVector);
        m_lockoutList.clear();
    }

    virtual cXObject* GetObject() { return m_pObj; }
    virtual int GetType() { return kItemTypeTarget; }
    virtual eastl::vector<TilePt, eastl::allocator>& GetTileVector() { return m_TileVector; }

    cXObject* m_pObj;
    eastl::vector<TilePt, eastl::allocator> m_TileVector;
    signed char m_category;
    LockoutList m_lockoutList;
};

class PassiveInfluencePortal : public PassiveInfluenceItem
{
public:
    virtual ~PassiveInfluencePortal()
    {
        FREE_VECTOR(TilePt, m_TileVector);
        m_lockoutList.clear();
    }

    virtual cXObject* GetObject() { return m_pObj; }
    virtual int GetType() { return kItemTypePortal; }
    virtual eastl::vector<TilePt, eastl::allocator>& GetTileVector() { return m_TileVector; }
    int GetTextRadius() const { return m_textRadius; }
    int GetTriggerRadius() const { return m_triggerRadius; }

    cXObject* m_pObj;
    LockoutList m_lockoutList;
    int m_textRadius;
    int m_triggerRadius;
    signed short lotID;

    static eastl::vector<TilePt, eastl::allocator> m_TileVector;
    static short lotToDisplayTextFor;
};

class PassiveInfluenceSystem
{
public:
    typedef eastl::list<PassiveInfluencePerson*, eastl::allocator> PersonList;
    typedef eastl::list<PassiveInfluenceObject*, eastl::allocator> ObjectList;
    typedef eastl::list<PassiveInfluenceTarget*, eastl::allocator> TargetList;
    typedef eastl::list<PassiveInfluenceMovable*, eastl::allocator> MovableList;
    typedef eastl::list<PassiveInfluencePortal*, eastl::allocator> PortalList;

    PassiveInfluenceSystem();
    ~PassiveInfluenceSystem();
    void FlushSystem();
    void DoStream(ReconBuffer* buf, int version);
    bool AddObjectToMap(cXObject* pObj,
                        signed char animationType,
                        signed char areaType,
                        signed char areaSize,
                        signed char flags,
                        short triggerRadius,
                        short lockoutID);
    bool RemoveObjectFromMap(cXObject* pObj);
    void MoveObjectInWorld(cXObject* pObj);
    PassiveInfluencePerson* NotifySimulator(cXPerson* person, int x, int y);
    bool ShouldItemAffectPerson(PassiveInfluenceItem* item, cXPerson* person);
    bool CheckObjects(int ticksToCheck);
    bool SetInfluenceMotiveDelta(cXObject* pObj,
                                 unsigned char motive,
                                 float incPerTick,
                                 short limit,
                                 signed char flags);
    void ClearInfluenceMotiveDeltas(cXObject* pObj);
    bool SetSkillNameID(cXObject* pObj, const AnimRef* skillID);

    static PassiveInfluenceSystem* s_passiveInfluenceSystem;

private:
    PersonList m_personList;
    ObjectList m_objectList;
    TargetList m_targetList;
    MovableList m_movableList;
    PortalList m_portalList;
};

#endif
