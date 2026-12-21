#include "target/game/influencemap.h"
#include "target/game/simulator/core/object.h"
#include "target/game/simulator/core/objselector.h"
#include "target/game/simulator/core/itreetableentry.h"
#include "target/game/simulator/core/tiles.h"
#include "target/game/collisionmap.h"
#include "common/base/core/e_vec2.h"
#include "target/game/simulator/qdata/objdefinition.h"
#include "common/base/e_standard_macros.h"

IObjectList::IObjectList() {}

void IObjectList::AddObject(cXObject* obj)
{
    cXObject** iter;
    for (iter = m_objs.begin(); iter != m_objs.end(); ++iter)
    {
        if (*iter == obj)
        {
            return;
        }
    }
    m_objs.push_back(obj);
}

void IObjectList::RemoveObject(const cXObject* obj)
{
    cXObject** iter;
    for (iter = m_objs.begin(); iter != m_objs.end(); ++iter)
    {
        if (*iter == obj)
        {
            m_objs.erase(iter);
            break;
        }
    }
}

void IObjectList::RemoveAll()
{
    eastl::vector<cXObject*, eastl::allocator> temp;
    temp.swap(m_objs);
}

InfluenceMap::InfluenceMap(int xSize, int ySize)
{
    m_xSize = xSize;
    m_ySize = ySize;
    m_map = new IObjectList[xSize * ySize];
}

InfluenceMap::~InfluenceMap()
{
    RemoveAll();
    SAFE_DELETE_ARR(m_map);
}

void InfluenceMap::RemoveAll()
{
    for (int x = 0; x < m_xSize; x++)
    {
        for (int y = 0; y < m_ySize; y++)
        {
            m_map[x * m_ySize + y].RemoveAll();
        }
    }
}

void InfluenceMap::CalculateAffectedArea(cXObject* obj, const ITreeTableEntry* entry, FTileRect& activationArea) const
{
    unsigned char subTileX;
    unsigned char subTileY;
    unsigned char north;
    unsigned char east;
    unsigned char south;
    unsigned char west;
    if (entry->GetUseCustomActivation())
    {
        entry->GetActivationSubtile(subTileX, subTileY);
        entry->GetActivationExtents(north, east, south, west);
    }
    else
    {
        int numXTiles;
        int numYTiles;
        obj->GetNumTiles(numXTiles, numYTiles);
        subTileX = 0;
        subTileY = 0;
        west = 8;
        north = 8;
        east = (unsigned char)(numXTiles * 4) + 4;
        south = (unsigned char)(numYTiles * 4) + 4;
    }
    activationArea.SetWhole(-8 - west * 4, -8 - north * 4, east * 4 + 8, south * 4 + 8);
    FTilePt subTileOffset;
    subTileOffset.Set(subTileX - (obj->GetDef()->subIndex >> 8), subTileY - (obj->GetDef()->subIndex & 0xFF));
    activationArea += subTileOffset;
    if (!obj->IsPerson())
    {
        activationArea.Rotate(obj->GetData(cXObject::kObjDataDirection));
    }
    activationArea += obj->GetLocation();
    if (activationArea.left.whole < 0)
    {
        activationArea.left.whole = 0;
    }
    if (activationArea.top.whole < 0)
    {
        activationArea.top.whole = 0;
    }
    if (activationArea.right.whole > (m_xSize << 4))
    {
        activationArea.right.whole = m_xSize << 4;
    }
    if (activationArea.bottom.whole > (m_ySize << 4))
    {
        activationArea.bottom.whole = m_ySize << 4;
    }
}

void InfluenceMap::AddObjectToMap(cXObject* baseObj)
{
    cXObject* interactionObj;
    const ITreeTable* treeTab;
    bool haveProcessedDefaultActivation;
    bool needToAdd;
    interactionObj = baseObj->GetInteractionLeader();
    if (baseObj == interactionObj)
    {
        if (interactionObj->IsInWorld())
        {
            if (interactionObj->GetISimInstance())
            {
                treeTab = interactionObj->GetTreeTab();
                if (treeTab)
                {
                    haveProcessedDefaultActivation = false;
                    int count = treeTab->CountEntries();
                    for (int cnt = 0; cnt < count; cnt++)
                    {
                        needToAdd = false;
                        const ITreeTableEntry* entry = treeTab->GetNthEntry(cnt);
                        if (entry->GetUseCustomActivation())
                        {
                            needToAdd = true;
                        }
                        else if (!haveProcessedDefaultActivation)
                        {
                            haveProcessedDefaultActivation = true;
                            needToAdd = true;
                        }
                        if (needToAdd)
                        {
                            AddObjectEntry(interactionObj, entry);
                        }
                    }
                }
            }
        }
    }
}

void InfluenceMap::AddObjectEntry(cXObject* obj, const ITreeTableEntry* entry)
{
    FTileRect activationArea;
    CalculateAffectedArea(obj, entry, activationArea);
    const FTilePt& entryOrigin = obj->GetLocation();
    EVec2 gameWorldLocation;
    float fy = entryOrigin.y.whole;
    fy *= 0.0625f;
    gameWorldLocation.x = fy;
    float fx = entryOrigin.x.whole;
    fx *= 0.0625f;
    gameWorldLocation.y = fx;
    EVec2 affectedTile;
    EVec2 junkResult;
    for (int x = activationArea.left.whole / 16; x <= (activationArea.right.whole - 1) / 16; x++)
    {
        for (int y = activationArea.top.whole / 16; y <= (activationArea.bottom.whole - 1) / 16; y++)
        {
            affectedTile.y = 0.5f + x;
            affectedTile.x = 0.5f + y;
            if (obj->GetSelector()->GetSemiNamespaceID() == 0x19A5F7 ||
                !CollisionMap::DoesCollideEnvironment(gameWorldLocation, affectedTile, 0.1f, false, false, false,
                                                      junkResult, NULL))
            {
                m_map[x * m_ySize + y].AddObject(obj);
            }
        }
    }
}

void InfluenceMap::RemoveObjectFromMap(cXObject* baseObj)
{
    cXObject* interactionObj;
    const ITreeTable* treeTab;
    bool haveProcessedDefaultActivation;
    bool needToRemove;
    interactionObj = baseObj->GetInteractionLeader();
    if (baseObj == interactionObj)
    {
        if (interactionObj->IsInWorld())
        {
            if (interactionObj->GetISimInstance())
            {
                treeTab = interactionObj->GetTreeTab();
                if (treeTab)
                {
                    haveProcessedDefaultActivation = false;
                    int count = treeTab->CountEntries();
                    for (int cnt = 0; cnt < count; cnt++)
                    {
                        needToRemove = false;
                        const ITreeTableEntry* entry = treeTab->GetNthEntry(cnt);
                        if (entry->GetUseCustomActivation())
                        {
                            needToRemove = true;
                        }
                        else if (!haveProcessedDefaultActivation)
                        {
                            haveProcessedDefaultActivation = true;
                            needToRemove = true;
                        }
                        if (needToRemove)
                        {
                            RemoveObjectEntry(interactionObj, entry);
                        }
                    }
                }
            }
        }
    }
}

void InfluenceMap::RemoveObjectEntry(cXObject* obj, const ITreeTableEntry* entry)
{
    FTileRect activationArea;
    CalculateAffectedArea(obj, entry, activationArea);
    for (int x = activationArea.left.whole / 16; x <= (activationArea.right.whole - 1) / 16; x++)
    {
        for (int y = activationArea.top.whole / 16; y <= (activationArea.bottom.whole - 1) / 16; y++)
        {
            m_map[x * m_ySize + y].RemoveObject(obj);
        }
    }
}

eastl::vector<cXObject*, eastl::allocator>* InfluenceMap::GetObjectList(int x, int y)
{
    if (x < 0 || y < 0 || x >= m_xSize || y >= m_ySize)
    {
        return NULL;
    }
    return &m_map[x * m_ySize + y].GetItems();
}
