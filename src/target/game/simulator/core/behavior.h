#ifndef TARGET_GAME_SIMULATOR_CORE_BEHAVIOR_H
#define TARGET_GAME_SIMULATOR_CORE_BEHAVIOR_H

#include <EASTL/allocator.h>
#include <EASTL/vector.h>
#include "target/game/simulator/core/iconsoleunknown.h"
#include "target/game/simulator/objectdata/behaviornode.h"

class EREdithTreeSet;
class Language;
class ObjSelector;
class ObjectDataBehaviorConstants;
class ObjectDataBehaviorTree;
class StringBuffer;

static const unsigned int kIID_Behavior = 0x9F2BC11C;

class Behavior : public IConsoleUnknown
{
public:
    virtual ~Behavior();
    virtual void Init(Language* pLanguage, ObjSelector* pOwner);
    virtual unsigned int GetResFileID(short treeID);
    virtual int CountTrees(short) = 0;
    virtual bool GetTreeByIndex(int, short, ObjectDataBehaviorTree**) = 0;
    virtual signed short GetTreeIDByName(const char* treeName) = 0;
    Behavior();
    bool GetTreeName(short treeID, StringBuffer& name);
    unsigned int GetNamespaceID();
    unsigned int GetSemiGlobalNamespaceID();
    unsigned int GetGlobNamespaceID();
    bool GetNode(short treeID, short nodeNum, BehaviorNode* nodeSpace);
    bool GetNodeRef(short treeID, short nodeNum, BehaviorNode** ppNode);
    bool IsNodeReachable(short treeID, int nodeNum);
    static bool IsPrimitive(short treeID);
    static signed short GetBaseID(short treeClass);
    static signed short GetMaxID(short treeClass);
    static signed short GetTreeClass(short treeID);
    int GetCumulativeTreeVersion(short inTreeID);
    bool GetTree(short treeID, ObjectDataBehaviorTree** ppTree, bool doLoad);
    signed short GetTreeIDByNameFast(const char* treeName);
    bool GetConstants(short id, ObjectDataBehaviorConstants** bc);
    bool CallsTree(short treeID, short calledTreeID);
    void GetNodeText(short treeID, short nodeNum, StringBuffer& text);
    static void GetTreeClassName(short treeClass, StringBuffer& name);
    void GetTreeText(short treeID, StringBuffer& text);
    Language* GetLanguage() { return fLanguage; }

    bool GetNodeParam(short treeID, short nodeNum, BehaviorNodeParam* param)
    {
        BehaviorNode* pNode;
        if (!GetNodeRef(treeID, nodeNum, &pNode))
        {
            return false;
        }
        *param = pNode->param;
        return true;
    }

    static bool IsDefaultParam(const BehaviorNodeParam* param)
    { return ((const int*)param)[0] == -1 && ((const int*)param)[1] == -1; }

    void Swizzle(void* data, int size)
    {
        if (fSwizzler)
        {
            fSwizzler(data, size);
        }
    }

    static eastl::vector<ObjectDataBehaviorTree*, eastl::allocator> s_cachedTrees;
    static int s_cacheTreesRefCount;

protected:
    ObjSelector* fOwner;
    Language* fLanguage;
    void (*fSwizzler)(void*, int);
};

class ResourceBehavior : public Behavior
{
public:
    virtual bool QueryInterface(unsigned int iid, void** ppvObject);
    virtual unsigned int AddRef();
    virtual unsigned int Release();
    virtual ~ResourceBehavior();
    virtual void Init(Language* pLanguage, ObjSelector* pOwner);
    virtual int CountTrees(short treeClass);
    virtual bool GetTreeByIndex(int index, short treeClass, ObjectDataBehaviorTree** ppTree);
    virtual signed short GetTreeIDByName(const char* treeName);
    ResourceBehavior();

private:
    EREdithTreeSet* m_resource;
    EREdithTreeSet* m_semiGlobalResource;
    EREdithTreeSet* m_globalResource;
    unsigned int mRefCount;
};

class IFFBehavior : public Behavior
{
public:
    virtual bool QueryInterface(unsigned int iid, void** ppvObject);
    virtual unsigned int AddRef();
    virtual unsigned int Release();
    virtual ~IFFBehavior();
    virtual int CountTrees(short treeClass);
    virtual bool GetTreeByIndex(int index, short treeClass, ObjectDataBehaviorTree** ppTree);
    virtual signed short GetTreeIDByName(const char* name);
    IFFBehavior();

private:
    unsigned int mRefCount;
};

#endif
