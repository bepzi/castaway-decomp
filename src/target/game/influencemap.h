#ifndef TARGET_GAME_INFLUENCEMAP_H
#define TARGET_GAME_INFLUENCEMAP_H

#include <EASTL/allocator.h>
#include <EASTL/vector.h>

class FTileRect;
class IObjectList;
class ITreeTableEntry;
class cXObject;

class IObjectList
{
public:
    IObjectList();
    void AddObject(cXObject* obj);
    void RemoveObject(const cXObject* obj);
    void RemoveAll();
    eastl::vector<cXObject*, eastl::allocator>& GetItems() { return m_objs; }

private:
    eastl::vector<cXObject*, eastl::allocator> m_objs;
};

class InfluenceMap
{
public:
    InfluenceMap(int xSize, int ySize);
    ~InfluenceMap();
    void RemoveAll();
    void CalculateAffectedArea(cXObject* obj, const ITreeTableEntry* entry, FTileRect& activationArea) const;
    void AddObjectToMap(cXObject* baseObj);
    void AddObjectEntry(cXObject* obj, const ITreeTableEntry* entry);
    void RemoveObjectFromMap(cXObject* baseObj);
    void RemoveObjectEntry(cXObject* obj, const ITreeTableEntry* entry);
    eastl::vector<cXObject*, eastl::allocator>* GetObjectList(int x, int y);

private:
    int m_xSize;
    int m_ySize;
    IObjectList* m_map;
};

#endif
