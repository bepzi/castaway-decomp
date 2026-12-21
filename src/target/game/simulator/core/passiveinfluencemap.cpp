#include "target/game/simulator/core/passiveinfluencemap.h"
#include "common/base/core/e_debug.h"
#include <EASTL/vector.h>
#include <EASTL/allocator.h>
#include <EASTL/memory.h>
#include <EASTL/internal/generic_iterator.h>
#include <EASTL/algorithm.h>
#include <EASTL/list.h>
#include <EASTL/utility.h>
#include "target/game/simulator/core/simulator.h"
#include "target/game/simulator/core/xprimitives.h"
#include <EASTL/iterator.h>
#include <math_ppc.h>
#include "lottolottransition.h"
#include "target/game/global.h"
#include "globs.h"
#include "ctilept.h"
#include "world.h"
#include "vert2.h"
#include "object.h"
#include "neighbor.h"

#include "relmatrix.h"
#include "target/game/esim.h"
#include "common/engine/core/e_engine.h"
#include "common/base/e_standard_macros.h"

PassiveInfluenceMap* PassiveInfluenceMap::s_passiveInfluenceMap;
PassiveInfluenceSystem* PassiveInfluenceSystem::s_passiveInfluenceSystem;
short PassiveInfluencePortal::lotToDisplayTextFor;

PassiveInfluenceMap::PassiveInfluenceMap(int xSize, int ySize)
{
    m_xSize = xSize;
    m_ySize = ySize;
    m_map = new eastl::vector<PassiveInfluenceItem*, eastl::allocator>[xSize * ySize];
    s_passiveInfluenceMap = this;
}

PassiveInfluenceMap::~PassiveInfluenceMap()
{
    EmptyMap();
    SAFE_DELETE_ARR(m_map);
    s_passiveInfluenceMap = NULL;
}

void PassiveInfluenceMap::AddItemToMap(PassiveInfluenceItem* pItem)
{
    if (pItem->GetTileVector().size() != 0)
    {
        RemoveItemFromMap(pItem);
    }
    CalculateAffectedArea(pItem);
    eastl::vector<TilePt, eastl::allocator>& tv = pItem->GetTileVector();
    for (unsigned int tile = 0; tile < tv.size(); tile++)
    {
        int x = tv[tile].x;
        int y = tv[tile].y;
        m_map[x * m_ySize + y].push_back(pItem);
    }
}

void PassiveInfluenceMap::RemoveItemFromMap(PassiveInfluenceItem* pItem)
{
    eastl::vector<TilePt, eastl::allocator>& tv = pItem->GetTileVector();
    for (unsigned int tile = 0; tile < tv.size(); tile++)
    {
        int x = tv[tile].x;
        int y = tv[tile].y;
        eastl::vector<PassiveInfluenceItem*, eastl::allocator>& pVec = m_map[x * m_ySize + y];
        for (PassiveInfluenceItem** it = pVec.begin(); it != pVec.end(); it++)
        {
            if (*it == pItem)
            {
                pVec.erase(it);
                break;
            }
        }
    }
    eastl::vector<TilePt, eastl::allocator> temp;
    temp.swap(tv);
}

eastl::vector<PassiveInfluenceItem*, eastl::allocator>* PassiveInfluenceMap::GetListForTile(int x, int y)
{
    if (x < 0 || y < 0 || x >= m_xSize || y >= m_ySize)
    {
        return NULL;
    }
    return &m_map[x * m_ySize + y];
}

void PassiveInfluenceMap::EmptyMap()
{
    for (int x = 0; x < m_xSize; x++)
    {
        for (int y = 0; y < m_ySize; y++)
        {
            eastl::vector<PassiveInfluenceItem*, eastl::allocator>& pVec = m_map[x * m_ySize + y];
            eastl::vector<PassiveInfluenceItem*, eastl::allocator> temp;
            temp.swap(pVec);
        }
    }
}

PassiveInfluencePerson* PassiveInfluenceMap::NotifySimulator(cXPerson* person, int x, int y)
{
    if (PassiveInfluenceSystem::s_passiveInfluenceSystem)
    {
        return PassiveInfluenceSystem::s_passiveInfluenceSystem->NotifySimulator(person, x, y);
    }
    return NULL;
}

bool PassiveInfluenceMap::CheckObjectInfluence(PassiveInfluenceTarget* pTarget)
{
    eastl::vector<TilePt, eastl::allocator>& tv = pTarget->GetTileVector();
    for (unsigned int i = 0; i < tv.size(); i++)
    {
        int x = tv[i].x;
        int y = tv[i].y;
        eastl::vector<PassiveInfluenceItem*, eastl::allocator>& itemVec = m_map[x * m_ySize + y];
        for (unsigned int j = 0; j < itemVec.size(); j++)
        {
            if (itemVec[j]->GetType() == 1)
            {
                PassiveInfluenceObject* pObject = (PassiveInfluenceObject*)itemVec[j];
                if (pObject->m_category == pTarget->m_category)
                {
                    eastl::list<eastl::pair<cXObject*, int>, eastl::allocator>::iterator lockout;
                    for (lockout = pTarget->m_lockoutList.begin(); lockout != pTarget->m_lockoutList.end(); lockout++)
                    {
                        if ((*lockout).first == pObject->GetObject())
                        {
                            break;
                        }
                    }
                    if (lockout != pTarget->m_lockoutList.end())
                    {
                        continue;
                    }
                    return ApplyInfluence(pObject, pTarget);
                }
            }
        }
    }
    return true;
}

bool PassiveInfluenceMap::ApplyInfluence(PassiveInfluenceObject* pObject, PassiveInfluenceTarget* pTarget)
{
    short obj_id = pObject->GetObject()->GetID();
    cXObject* pTargetObject = pTarget->GetObject();
    int lockout = 0;
    if (pTargetObject->RunTree(kOEP_influence, obj_id, NULL) == true)
    {
        if (!pTargetObject->IsInWorld())
        {
            return true;
        }
        lockout = pTargetObject->GetTemp(0);
        if (lockout == 0)
        {
            lockout = 30;
        }
        pTarget->m_lockoutList.push_back(eastl::pair<cXObject*, int>(pObject->GetObject(), lockout));
        return true;
    }
    return false;
}

PassiveInfluenceSystem::PassiveInfluenceSystem()
{
    if (s_passiveInfluenceSystem == NULL)
    {
        s_passiveInfluenceSystem = this;
    }
}

PassiveInfluenceSystem::~PassiveInfluenceSystem()
{
    if (s_passiveInfluenceSystem == this)
    {
        s_passiveInfluenceSystem = NULL;
        if (PassiveInfluenceMap::s_passiveInfluenceMap)
        {
            PassiveInfluenceMap::s_passiveInfluenceMap->EmptyMap();
        }
    }
}

void PassiveInfluenceSystem::FlushSystem()
{
    if (s_passiveInfluenceSystem == this)
    {
        if (PassiveInfluenceMap::s_passiveInfluenceMap)
        {
            PassiveInfluenceMap::s_passiveInfluenceMap->EmptyMap();
        }
    }
}

void PassiveInfluenceSystem::DoStream(ReconBuffer* buf, int version)
{
    if (version >= 92)
    {
        E_ASSERT(buf->IsReading());
    }
}

bool PassiveInfluenceSystem::AddObjectToMap(cXObject* pObj,
                                            signed char animationType,
                                            signed char areaType,
                                            signed char areaSize,
                                            signed char flags,
                                            short triggerRadius,
                                            short lockoutID)
{
    if (pObj == NULL || areaSize < 1 || areaType == kPassiveInfluenceAreaRemove)
    {
        return false;
    }
    int type = flags & kPassiveInfluenceKindMask;
    if (type == kPassiveInfluenceKindPerson)
    {
        for (eastl::list<PassiveInfluencePerson*, eastl::allocator>::iterator it = m_personList.begin();
             it != m_personList.end(); it++)
        {
            if ((*it)->m_pObj == pObj)
            {
                return false;
            }
        }
        PassiveInfluencePerson* pItem = new PassiveInfluencePerson;
        pItem->m_pObj = pObj;
        pItem->m_animationOverlay = animationType;
        pItem->m_areaType = areaType;
        pItem->m_areaSize = areaSize;
        pItem->m_flags = flags;
        pItem->m_skillName = NULL;
        m_personList.push_back(pItem);
        if (PassiveInfluenceMap::s_passiveInfluenceMap)
        {
            PassiveInfluenceMap::s_passiveInfluenceMap->AddItemToMap(pItem);
        }
    }
    else if (type == kPassiveInfluenceKindObject)
    {
        for (eastl::list<PassiveInfluenceObject*, eastl::allocator>::iterator it = m_objectList.begin();
             it != m_objectList.end(); it++)
        {
            if ((*it)->m_pObj == pObj)
            {
                return false;
            }
        }
        PassiveInfluenceObject* pItem = new PassiveInfluenceObject;
        pItem->m_pObj = pObj;
        pItem->m_category = animationType;
        pItem->m_areaType = areaType;
        pItem->m_areaSize = areaSize;
        pItem->m_flags = flags;
        m_objectList.push_back(pItem);
        if (PassiveInfluenceMap::s_passiveInfluenceMap)
        {
            PassiveInfluenceMap::s_passiveInfluenceMap->AddItemToMap(pItem);
        }
    }
    else if (type == kPassiveInfluenceKindMovable)
    {
        for (eastl::list<PassiveInfluenceMovable*, eastl::allocator>::iterator it = m_movableList.begin();
             it != m_movableList.end(); it++)
        {
            if ((*it)->m_pObj == pObj)
            {
                return false;
            }
        }
        PassiveInfluenceMovable* pItem = new PassiveInfluenceMovable;
        pItem->m_pObj = pObj;
        pItem->m_radius = areaSize;
        pItem->m_useMFJHrules = (flags >> 4) & 1;
        m_movableList.push_back(pItem);
    }
    else if (type == kPassiveInfluenceKindPortal)
    {
        if (lockoutID != 0)
        {
            for (eastl::list<PassiveInfluencePortal*, eastl::allocator>::iterator it = m_portalList.begin();
                 it != m_portalList.end(); it++)
            {
                if ((*it)->m_pObj == pObj)
                {
                    cXObject* lockoutObject = GetObjectModule()->GetObjectFromID(lockoutID);
                    if (lockoutObject == NULL)
                    {
                        return false;
                    }
                    eastl::list<eastl::pair<cXObject*, int>, eastl::allocator>::iterator lockout;
                    for (lockout = (*it)->m_lockoutList.begin(); lockout != (*it)->m_lockoutList.end(); lockout++)
                    {
                        if ((*lockout).first == lockoutObject)
                        {
                            return true;
                        }
                    }
                    (*it)->m_lockoutList.push_back(eastl::pair<cXObject*, int>(lockoutObject, -1));
                    return true;
                }
            }
            return false;
        }
        else
        {
            for (eastl::list<PassiveInfluencePortal*, eastl::allocator>::iterator it = m_portalList.begin();
                 it != m_portalList.end(); it++)
            {
                if ((*it)->m_pObj == pObj)
                {
                    return false;
                }
            }
            short lotID = 0;
            if (pObj->GetDef()->numStaticAttributes > 0)
            {
                short outboundTransitionID = pObj->GetStaticAttr(0);
                lotID = LotToLotTransition::GetTransitionEnd(outboundTransitionID);
            }
            if (lotID == 0)
            {
                return false;
            }
            PassiveInfluencePortal* pItem = new PassiveInfluencePortal;
            pItem->m_pObj = pObj;
            pItem->m_textRadius = (areaSize * areaSize) << 8;
            pItem->lotID = lotID;
            if (triggerRadius > 0)
            {
                pItem->m_triggerRadius = (triggerRadius * triggerRadius) << 8;
            }
            else
            {
                pItem->m_triggerRadius = 0;
            }
            m_portalList.push_back(pItem);
        }
    }
    return true;
}

bool PassiveInfluenceSystem::RemoveObjectFromMap(cXObject* pObj)
{
    eastl::list<PassiveInfluencePerson*, eastl::allocator>::iterator personItr = m_personList.begin();
    while (personItr != m_personList.end())
    {
        if ((*personItr)->m_pObj == pObj)
        {
            break;
        }
        personItr++;
    }
    if (personItr != m_personList.end())
    {
        PassiveInfluenceMap::s_passiveInfluenceMap->RemoveItemFromMap(*personItr);
        PassiveInfluencePerson* instancePtr = *personItr;
        m_personList.erase(personItr);
        delete instancePtr;
    }
    eastl::list<PassiveInfluenceObject*, eastl::allocator>::iterator objItr = m_objectList.begin();
    while (objItr != m_objectList.end())
    {
        if ((*objItr)->m_pObj == pObj)
        {
            break;
        }
        objItr++;
    }
    if (objItr != m_objectList.end())
    {
        PassiveInfluenceMap::s_passiveInfluenceMap->RemoveItemFromMap(*objItr);
        PassiveInfluenceObject* instancePtr = *objItr;
        m_objectList.erase(objItr);
        delete instancePtr;
    }
    eastl::list<PassiveInfluenceMovable*, eastl::allocator>::iterator movableItr = m_movableList.begin();
    while (movableItr != m_movableList.end())
    {
        if ((*movableItr)->m_pObj == pObj)
        {
            break;
        }
        movableItr++;
    }
    if (movableItr != m_movableList.end())
    {
        PassiveInfluenceMovable* instancePtr = *movableItr;
        m_movableList.erase(movableItr);
        delete instancePtr;
    }
    eastl::list<PassiveInfluencePortal*, eastl::allocator>::iterator portalItr = m_portalList.begin();
    while (portalItr != m_portalList.end())
    {
        if ((*portalItr)->m_pObj == pObj)
        {
            break;
        }
        portalItr++;
    }
    if (portalItr != m_portalList.end())
    {
        PassiveInfluencePortal* instancePtr = *portalItr;
        if (PassiveInfluencePortal::lotToDisplayTextFor == (*portalItr)->lotID)
        {
            PassiveInfluencePortal::lotToDisplayTextFor = 0;
        }
        m_portalList.erase(portalItr);
        delete instancePtr;
    }
    return true;
}

void PassiveInfluenceSystem::MoveObjectInWorld(cXObject* pObj)
{
    eastl::list<PassiveInfluencePerson*, eastl::allocator>::iterator personInf = m_personList.begin();
    while (personInf != m_personList.end())
    {
        if ((*personInf)->m_pObj == pObj)
        {
            break;
        }
        personInf++;
    }
    if (personInf != m_personList.end())
    {
        PassiveInfluenceMap::s_passiveInfluenceMap->RemoveItemFromMap(*personInf);
        PassiveInfluenceMap::s_passiveInfluenceMap->AddItemToMap(*personInf);
    }
    eastl::list<PassiveInfluenceObject*, eastl::allocator>::iterator objInf = m_objectList.begin();
    while (objInf != m_objectList.end())
    {
        if ((*objInf)->m_pObj == pObj)
        {
            break;
        }
        objInf++;
    }
    if (objInf != m_objectList.end())
    {
        PassiveInfluenceMap::s_passiveInfluenceMap->RemoveItemFromMap(*objInf);
        PassiveInfluenceMap::s_passiveInfluenceMap->AddItemToMap(*objInf);
    }
    eastl::list<PassiveInfluenceTarget*, eastl::allocator>::iterator target = m_targetList.begin();
    while (target != m_targetList.end())
    {
        if ((*target)->m_pObj == pObj)
        {
            break;
        }
        target++;
    }
    if (target != m_targetList.end())
    {
        if (pObj->IsInWorld())
        {
            {
                eastl::vector<TilePt, eastl::allocator> temp;
                temp.swap((*target)->m_TileVector);
            }
            PassiveInfluenceMap::s_passiveInfluenceMap->CalculateTargetArea(*target);
        }
        else
        {
            eastl::list<PassiveInfluenceTarget*, eastl::allocator>::iterator remove_target = target;
            target++;
            PassiveInfluenceTarget* objectPtr = *remove_target;
            m_targetList.erase(remove_target);
            delete objectPtr;
        }
    }
    else if (pObj->IsInWorld() == true)
    {
        short category = pObj->GetDef()->objectGroup;
        if (category == kObjGroupFire || category == kObjGroupTrash || category == kObjGroupSniffGame)
        {
            PassiveInfluenceTarget* pTarget = new PassiveInfluenceTarget();
            pTarget->m_pObj = pObj;
            pTarget->m_category = category;
            PassiveInfluenceMap::s_passiveInfluenceMap->CalculateTargetArea(pTarget);
            m_targetList.push_back(pTarget);
        }
    }
}

PassiveInfluencePerson* PassiveInfluenceSystem::NotifySimulator(cXPerson* person, int x, int y)
{
    if (m_portalList.size() != 0)
    {
        unsigned char bTextHandled = 0;
        eastl::list<PassiveInfluencePortal*, eastl::allocator>::iterator itr = m_portalList.begin();
        for (; itr != m_portalList.end(); ++itr)
        {
            PassiveInfluencePortal* item = *itr;
            cXObject* portalObj = item->GetObject();
            if (portalObj && person->GetData(cXObject::kObjDataHidden) == 0 &&
                (portalObj->GetData(cXObject::kObjDataHidden) == 0 || portalObj->GetRoom() == person->GetRoom()))
            {
                FTilePt loc(person->GetLocation());
                int dist = loc.SquareDist(portalObj->GetLocation());
                int triggerRadius = item->GetTriggerRadius();
                int textRadius = item->GetTextRadius();
                eastl::list<eastl::pair<cXObject*, int>, eastl::allocator>::iterator lockout;
                lockout = item->m_lockoutList.begin();
                for (; lockout != item->m_lockoutList.end(); lockout++)
                {
                    if ((*lockout).first == person)
                    {
                        break;
                    }
                }
                if (lockout != item->m_lockoutList.end())
                {
                    if (dist > textRadius && dist > triggerRadius)
                    {
                        item->m_lockoutList.erase(lockout);
                    }
                    else
                    {
                        continue;
                    }
                }
                if (triggerRadius > 0 && dist <= triggerRadius)
                {
                    int lockout = 0;
                    if (portalObj->RunTree(kOEP_influence, person->GetID(), NULL) == true)
                    {
                        if (!person->IsInWorld())
                        {
                            return NULL;
                        }
                        lockout = portalObj->GetTemp(0);
                        if (lockout != 0)
                        {
                            item->m_lockoutList.push_back(eastl::pair<cXObject*, int>(person, lockout));
                            if (_globals._pSelectedSim && _globals._pSelectedSim == person)
                            {
                                PassiveInfluencePortal::lotToDisplayTextFor = 0;
                            }
                            continue;
                        }
                    }
                }
                if (person == _globals._pSelectedSim)
                {
                    if (bTextHandled == 0)
                    {
                        if (dist <= textRadius)
                        {
                            if (item->lotID != PassiveInfluencePortal::lotToDisplayTextFor)
                            {
                                PassiveInfluencePortal::lotToDisplayTextFor = item->lotID;
                                bTextHandled = 1;
                            }
                        }
                        else if (PassiveInfluencePortal::lotToDisplayTextFor == item->lotID)
                        {
                            PassiveInfluencePortal::lotToDisplayTextFor = 0;
                        }
                    }
                }
            }
        }
    }
    if (_globals.Cheats.m_disableAllPassiveInfluenceMotives == 1)
    {
        return NULL;
    }
    const eastl::vector<PassiveInfluenceItem*, eastl::allocator>* itemVec =
        PassiveInfluenceMap::s_passiveInfluenceMap->GetListForTile(x, y);
    if ((itemVec == NULL || itemVec->size() == 0) && m_movableList.size() == 0)
    {
        return NULL;
    }
    int motivesUsed[kMotiveCount];
    float motivesCumulative[kMotiveCount];
    float motivesLimitMax[kMotiveCount];
    float motivesLimitMin[kMotiveCount];
    for (int i = 0; i < kMotiveCount; i++)
    {
        motivesUsed[i] = 0;
        motivesCumulative[i] = 0.0f;
        motivesLimitMax[i] = 0.0f;
        motivesLimitMin[i] = 0.0f;
    }
    PassiveInfluencePerson* pStrongest = NULL;
    float maxInfluence = 0.0f;
    for (unsigned int i = 0; i < itemVec->size(); i++)
    {
        if (_globals.Cheats.m_disable_PI_AllButMFJH == 0 && ShouldItemAffectPerson((*itemVec)[i], person))
        {
            PassiveInfluencePerson* pItem = (PassiveInfluencePerson*)(*itemVec)[i];
            int size = pItem->m_motiveEffects.size();
            for (int j = 0; j < size; j++)
            {
                if (pItem->m_motiveEffects[j].ShouldMotiveBeApplied(person))
                {
                    int index = pItem->m_motiveEffects[j].whichMotive;
                    motivesUsed[index]++;
                    motivesCumulative[index] += pItem->m_motiveEffects[j].incPerTick;
                    if (EABS(pItem->m_motiveEffects[j].incPerTick) > maxInfluence)
                    {
                        maxInfluence = EABS(pItem->m_motiveEffects[j].incPerTick);
                        pStrongest = pItem;
                    }
                    if (pItem->m_motiveEffects[j].incPerTick > 0.0f)
                    {
                        if (motivesLimitMax[index] < pItem->m_motiveEffects[j].limit)
                        {
                            motivesLimitMax[index] = pItem->m_motiveEffects[j].limit;
                        }
                    }
                    else if (motivesLimitMin[index] > pItem->m_motiveEffects[j].limit)
                    {
                        motivesLimitMin[index] = pItem->m_motiveEffects[j].limit;
                    }
                }
            }
        }
    }
    if (person->GetPersonData(cXPerson::kPersonDataMotivesLocked) != 0)
    {
        return pStrongest;
    }
    eastl::list<PassiveInfluenceMovable*, eastl::allocator>::iterator itr = m_movableList.begin();
    for (; itr != m_movableList.end(); ++itr)
    {
        PassiveInfluenceMovable* item = *itr;
        cXObject* movableObj = item->GetObject();
        if (movableObj && person->GetData(cXObject::kObjDataHidden) == 0 &&
            movableObj->GetData(cXObject::kObjDataHidden) == 0 && movableObj->GetRoom() == person->GetRoom())
        {
            FTilePt loc(person->GetLocation());
            int dist = loc.SquareDist(movableObj->GetLocation());
            if (dist <= item->GetRadius() * (item->GetRadius() << 8))
            {
                int size = item->m_motiveEffects.size();
                for (int j = 0; j < size; j++)
                {
                    if (item->m_motiveEffects[j].ShouldMotiveBeApplied(person))
                    {
                        int index = item->m_motiveEffects[j].whichMotive;
                        if (item->m_useMFJHrules && movableObj->GetPerson() && _globals.Cheats.m_disable_PI_MFJH == 0)
                        {
                            cXPerson* pet = movableObj->GetPerson();
                            Neighbor* MFJH = pet->GetNeighbor();
                            if (MFJH->GetRelations().GetArraySize(person->GetNeighborID()) > 0)
                            {
                                float mood = pet->GetMotive(kMotiveMood) / 100.0f;
                                float relationship = MFJH->GetRelations().GetValue(person->GetNeighborID(), 0) / 100.0f;
                                if (relationship > 0.0f && mood > 0.0f)
                                {
                                    float increment = relationship * (mood * item->m_motiveEffects[j].incPerTick);
                                    motivesUsed[index]++;
                                    motivesCumulative[index] += increment;
                                    if (increment > 0.0f)
                                    {
                                        if (motivesLimitMax[index] < item->m_motiveEffects[j].limit)
                                        {
                                            motivesLimitMax[index] = item->m_motiveEffects[j].limit;
                                        }
                                    }
                                    else if (motivesLimitMin[index] > item->m_motiveEffects[j].limit)
                                    {
                                        motivesLimitMin[index] = item->m_motiveEffects[j].limit;
                                    }
                                }
                            }
                        }
                        else if (_globals.Cheats.m_disable_PI_AllButMFJH == 0)
                        {
                            motivesUsed[index]++;
                            motivesCumulative[index] += item->m_motiveEffects[j].incPerTick;
                            if (item->m_motiveEffects[j].incPerTick > 0.0f)
                            {
                                if (motivesLimitMax[index] < item->m_motiveEffects[j].limit)
                                {
                                    motivesLimitMax[index] = item->m_motiveEffects[j].limit;
                                }
                            }
                            else if (motivesLimitMin[index] > item->m_motiveEffects[j].limit)
                            {
                                motivesLimitMin[index] = item->m_motiveEffects[j].limit;
                            }
                        }
                    }
                }
            }
        }
    }
    for (int i = 0; i < kMotiveCount; i++)
    {
        if (motivesUsed[i] != 0)
        {
            float motive = person->GetMotive(i);
            motivesCumulative[i] = motivesCumulative[i] / motivesUsed[i];
            motivesCumulative[i] = motivesCumulative[i] * ((_dt * GetSimulator()->GetSpeedMultiplier()) / 0.0333f);
            if (motivesCumulative[i] > 0.0f)
            {
                if (motive + motivesCumulative[i] < motivesLimitMax[i])
                {
                    motive += motivesCumulative[i];
                    if (motive > motivesLimitMax[i])
                    {
                        motive = motivesLimitMax[i];
                    }
                }
            }
            else
            {
                if (motive + motivesCumulative[i] > motivesLimitMin[i])
                {
                    motive += motivesCumulative[i];
                    if (motive < motivesLimitMin[i])
                    {
                        motive = motivesLimitMin[i];
                    }
                }
            }
            person->SetMotive(i, motive);
        }
    }
    return pStrongest;
}

bool PassiveInfluenceSystem::ShouldItemAffectPerson(PassiveInfluenceItem* item, cXPerson* person)
{
    PassiveInfluencePerson* pItem = (PassiveInfluencePerson*)item;
    if (item->GetType() != 0)
    {
        return false;
    }
    cXObject* pObj = item->GetObject();
    if (pObj->GetData(cXObject::kObjDataHidden) != 0)
    {
        return false;
    }
    if (pObj->IsContained())
    {
        cXObject* container = pObj->GetContainer();
        if (container != NULL)
        {
            cXPerson* holder = container->GetPerson();
            if (holder)
            {
                if (pItem->NoEffectWhenHeld())
                {
                    return false;
                }
                if (pItem->NoEffectToHolder() && person->GetID() == container->GetID())
                {
                    return false;
                }
            }
        }
        else
        {
            return false;
        }
    }
    return true;
}

bool PassiveInfluenceSystem::CheckObjects(int ticksToCheck)
{
    if (PassiveInfluenceMap::s_passiveInfluenceMap == NULL)
    {
        return false;
    }
    eastl::list<PassiveInfluenceTarget*, eastl::allocator>::iterator target = m_targetList.begin();
    for (; target != m_targetList.end(); target++)
    {
        eastl::list<eastl::pair<cXObject*, int>, eastl::allocator>::iterator lockout = (*target)->m_lockoutList.begin();
        while (lockout != (*target)->m_lockoutList.end())
        {
            (*lockout).second -= ticksToCheck;
            if ((*lockout).second <= 0)
            {
                eastl::list<eastl::pair<cXObject*, int>, eastl::allocator>::iterator remove_lockout = lockout;
                lockout++;
                (*target)->m_lockoutList.erase(remove_lockout);
            }
            else
            {
                lockout++;
            }
        }
        cXObject* pObj = (*target)->m_pObj;
        FTilePt pt(pObj->GetLocation());
        if (!PassiveInfluenceMap::s_passiveInfluenceMap->CheckObjectInfluence(*target))
        {
            if (!pObj->IsInWorld() || pObj->GetLocation() != pt)
            {
                return true;
            }
            eastl::list<PassiveInfluenceTarget*, eastl::allocator>::iterator remove_target = target;
            target++;
            PassiveInfluenceTarget* instancePtr = *remove_target;
            m_targetList.erase(remove_target);
            delete instancePtr;
            return true;
        }
        if (!pObj->IsInWorld() || pObj->GetLocation() != pt)
        {
            return true;
        }
    }
    return true;
}

bool PassiveInfluenceSystem::SetInfluenceMotiveDelta(cXObject* pObj,
                                                     unsigned char motive,
                                                     float incPerTick,
                                                     short limit,
                                                     signed char flags)
{
    TypedMotiveInc motiveInc;
    motiveInc.whichMotive = motive;
    motiveInc.incPerTick = incPerTick;
    motiveInc.limit = limit;
    motiveInc.typeToAffectFlags = flags;
    eastl::list<PassiveInfluencePerson*, eastl::allocator>::iterator personItr = m_personList.begin();
    while (personItr != m_personList.end())
    {
        if ((*personItr)->m_pObj == pObj)
        {
            break;
        }
        personItr++;
    }
    if (personItr != m_personList.end())
    {
        (*personItr)->m_motiveEffects.push_back(motiveInc);
        return true;
    }
    eastl::list<PassiveInfluenceMovable*, eastl::allocator>::iterator movableItr = m_movableList.begin();
    while (movableItr != m_movableList.end())
    {
        if ((*movableItr)->m_pObj == pObj)
        {
            break;
        }
        movableItr++;
    }
    if (movableItr != m_movableList.end())
    {
        (*movableItr)->m_motiveEffects.push_back(motiveInc);
        return true;
    }
    return false;
}

void PassiveInfluenceSystem::ClearInfluenceMotiveDeltas(cXObject* pObj)
{
    eastl::list<PassiveInfluencePerson*, eastl::allocator>::iterator personItr = m_personList.begin();
    while (personItr != m_personList.end())
    {
        if ((*personItr)->m_pObj == pObj)
        {
            break;
        }
        personItr++;
    }
    if (personItr != m_personList.end())
    {
        (*personItr)->m_motiveEffects.clear();
    }
    else
    {
        eastl::list<PassiveInfluenceMovable*, eastl::allocator>::iterator movableItr = m_movableList.begin();
        while (movableItr != m_movableList.end())
        {
            if ((*movableItr)->m_pObj == pObj)
            {
                break;
            }
            movableItr++;
        }
        if (movableItr != m_movableList.end())
        {
            (*movableItr)->m_motiveEffects.clear();
        }
    }
}

bool PassiveInfluenceSystem::SetSkillNameID(cXObject* pObj, const AnimRef* skillID)
{
    eastl::list<PassiveInfluencePerson*, eastl::allocator>::iterator it = m_personList.begin();
    while (it != m_personList.end())
    {
        if ((*it)->m_pObj == pObj)
        {
            break;
        }
        it++;
    }
    if (it == m_personList.end())
    {
        return false;
    }
    (*it)->m_skillName = skillID;
    return true;
}

void PassiveInfluenceMap::CalculateTargetArea(PassiveInfluenceItem* pItem)
{
    if (pItem->GetType() == 2)
    {
        cXObject* pObj = pItem->GetObject();
        int x = pObj->GetLocation().x.whole / 16;
        int y = pObj->GetLocation().y.whole / 16;
        pItem->GetTileVector().push_back(TilePt(x, y));
    }
}

void PassiveInfluenceMap::FilledArc_Line(int xLeft, int xRight, int yLine, PassiveInfluenceItem* pItem)
{
    cFixedWorld* world = GetFixedWorld();
    cXObject* originObject = pItem->GetObject();
    CTilePt pt;
    if (yLine < 0 || yLine >= m_ySize)
    {
        return;
    }
    if (xRight < 0 || xLeft >= m_xSize)
    {
        return;
    }
    if (xLeft < 0)
    {
        xLeft = 0;
    }
    if (xRight >= m_xSize)
    {
        xRight = m_xSize - 1;
    }
    if (xLeft > xRight)
    {
        return;
    }
    for (int x = xLeft; x <= xRight; x++)
    {
        pt.Set(x, yLine);
        if (originObject->GetRoom() == world->GetRoom(pt))
        {
            pItem->GetTileVector().push_back(TilePt(x, yLine));
        }
    }
}

void PassiveInfluenceMap::FilledArc_Polygon(int shape,
                                            int radius,
                                            int angle,
                                            int xPos,
                                            int yPos,
                                            int* nVerts,
                                            vert2* vertList)
{
    int vCount = 0;
    int i = 0;
    if (angle > 359)
    {
        angle = angle % 360;
    }
    angle += shape * 30;
    if (shape < 3)
    {
        vCount = 1;
        vertList[0].x = 0.5f + xPos;
        vertList[0].y = 0.5f + yPos;
    }
    switch (shape)
    {
        case 1:
            i = 2;
            break;
        case 2:
            i = 3;
            break;
        case 3:
            i = 4;
            break;
        case 6:
            i = 6;
            break;
    }
    for (; i != 0; i--)
    {
        vertList[vCount].x = 0.5f + (xPos + radius * cosf(3.14159f * angle / 180.0f));
        vertList[vCount].y = 0.5f + (yPos + radius * sinf(3.14159f * angle / 180.0f));
        vCount++;
        angle -= 60;
    }
    *nVerts = vCount;
}

void PassiveInfluenceMap::FilledArc(int shape, int radius, int angle, int xPos, int yPos, PassiveInfluenceItem* pItem)
{
    vert2 vertList[6];
    int numVerts;
    int vLeft;
    int vLeftNext;
    int vRight;
    float xLeft = 0.0f;
    float dLeft = 0.0f;
    float xRight = 0.0f;
    float dRight = 0.0f;
    FilledArc_Polygon(shape, radius, angle, xPos, yPos, &numVerts, vertList);
    if (radius <= 0)
    {
        FilledArc_Line(xPos, xPos, yPos, pItem);
        return;
    }
    vLeft = 0;
    for (int i = 1; i < numVerts; i++)
    {
        if (vertList[i].y < vertList[vLeft].y)
        {
            vLeft = i;
        }
    }
    int vRightNext = vLeft;
    vRight = vLeft;
    vLeftNext = vLeft;
    int yLine = vertList[vLeft].y;
    for (;;)
    {
        while (yLine == (int)vertList[vLeftNext].y)
        {
            vLeft = vLeftNext;
            vLeftNext++;
            if (vLeftNext == numVerts)
            {
                vLeftNext = 0;
            }
            if (vLeftNext == vRight)
            {
                FilledArc_Line(xLeft, xRight, yLine, pItem);
                return;
            }
            if (yLine != (int)vertList[vLeftNext].y)
            {
                xLeft = vertList[vLeft].x;
                dLeft = (vertList[vLeftNext].x - xLeft) / (vertList[vLeftNext].y - vertList[vLeft].y);
            }
        }
        while (yLine == (int)vertList[vRightNext].y)
        {
            vRight = vRightNext;
            vRightNext--;
            if (vRightNext < 0)
            {
                vRightNext = numVerts - 1;
            }
            if (vRightNext == vLeft)
            {
                FilledArc_Line(xLeft, xRight, yLine, pItem);
                return;
            }
            if (yLine != (int)vertList[vRightNext].y)
            {
                xRight = vertList[vRight].x;
                dRight = (vertList[vRightNext].x - xRight) / (vertList[vRightNext].y - vertList[vRight].y);
            }
        }
        FilledArc_Line(xLeft, xRight, yLine, pItem);
        xLeft += dLeft;
        yLine++;
        xRight += dRight;
    }
}

void PassiveInfluenceMap::CalculateAffectedArea(PassiveInfluenceItem* pItem)
{
    cFixedWorld* world = GetFixedWorld();
    CTilePt pt;
    int DirToDegreeTable[8] = { 270, 315, 0, 45, 90, 135, 180, 225 };
    eastl::vector<TilePt, eastl::allocator>& tv = pItem->GetTileVector();
    tv.clear();
    cXObject* originObject = pItem->GetObject();
    int obj_x = originObject->GetLocation().x.whole / 16;
    int obj_y = originObject->GetLocation().y.whole / 16;
    if (obj_x < 0 || obj_x >= m_xSize || obj_y < 0 || obj_y >= m_ySize)
    {
        return;
    }
    unsigned char areaType = kPassiveInfluenceAreaRemove;
    int searchDist = 0;
    int searchDir;
    int searchAngle = 0;
    if (pItem->GetType() == 0)
    {
        searchDir = originObject->GetData(cXObject::kObjDataDirection);
        areaType = ((PassiveInfluencePerson*)pItem)->m_areaType;
        searchAngle = DirToDegreeTable[searchDir & TILE_DIRECTION_MASK];
        searchDist = ((PassiveInfluencePerson*)pItem)->m_areaSize;
    }
    else if (pItem->GetType() == 1)
    {
        searchDir = originObject->GetData(cXObject::kObjDataDirection);
        areaType = ((PassiveInfluenceObject*)pItem)->m_areaType;
        searchAngle = DirToDegreeTable[searchDir & TILE_DIRECTION_MASK];
        searchDist = ((PassiveInfluenceObject*)pItem)->m_areaSize;
    }
    switch (areaType)
    {
        case kPassiveInfluenceAreaUnknown0:
            FilledArc(1, searchDist, searchAngle, obj_x, obj_y, pItem);
            break;
        case kPassiveInfluenceAreaUnknown1:
            FilledArc(2, searchDist, searchAngle, obj_x, obj_y, pItem);
            break;
        case kPassiveInfluenceAreaUnknown2:
            FilledArc(3, searchDist, searchAngle, obj_x, obj_y, pItem);
            break;
        case kPassiveInfluenceAreaCircle:
            FilledArc(6, searchDist, 0, obj_x, obj_y, pItem);
            break;
        case kPassiveInfluenceAreaFront:
        {
            int dir = originObject->GetData(cXObject::kObjDataDirection);
            int dir_x = 0;
            int dir_y = 0;
            OffsetCoordsInDirection(dir, dir_x, dir_y);
            int halfSearch = (searchDist + 1) / 2;
            int center_x = obj_x + dir_x * halfSearch;
            int center_y = obj_y + dir_y * halfSearch;
            for (int x = center_x - halfSearch; x <= center_x + halfSearch; x++)
            {
                for (int y = center_y - halfSearch; y <= center_y + halfSearch; y++)
                {
                    if (x >= 0 && x < m_xSize && y >= 0 && y < m_ySize)
                    {
                        pt.Set(x, y);
                        if (originObject->GetRoom() == world->GetRoom(pt))
                        {
                            pItem->GetTileVector().push_back(TilePt(x, y));
                        }
                    }
                }
            }
            break;
        }
    }
}
