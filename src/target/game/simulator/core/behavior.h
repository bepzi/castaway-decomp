#ifndef TARGET_GAME_SIMULATOR_CORE_BEHAVIOR_H
#define TARGET_GAME_SIMULATOR_CORE_BEHAVIOR_H

#include <EASTL/allocator.h>
#include <EASTL/vector.h>
#include "target/game/simulator/core/iconsoleunknown.h"

struct BehaviorNode;
struct BehaviorNodeParam;
class EREdithTreeSet;
class Language;
class ObjSelector;
class ObjectDataBehaviorConstants;
class ObjectDataBehaviorTree;

static const unsigned int kIID_Behavior = 0x9F2BC11C;

class Behavior : public IConsoleUnknown
{
public:
    static const char* GetErrorName();
    static const char* GetTreeScopeName(bool bPrimitive);
    static const char* GetMissingNodeName();
    virtual ~Behavior();
    virtual void Init(Language* pLanguage, ObjSelector* pOwner);
    virtual unsigned int GetResFileID(short treeID);
    virtual int CountTrees(short) = 0;
    virtual bool GetTreeByIndex(int, short, ObjectDataBehaviorTree**) = 0;
    virtual signed short GetTreeIDByName(const char* treeName) = 0;
    Behavior();
    bool HasTree(short treeID);
    unsigned int GetNamespaceID();
    unsigned int GetSemiGlobalNamespaceID();
    unsigned int GetGlobNamespaceID();
    bool GetNode(short treeID, short nodeNum, BehaviorNode* nodeSpace);
    bool GetNodeRef(short treeID, short nodeNum, BehaviorNode** ppNode);
    bool IsNodeReachable(short treeID, int nodeNum);
    static signed short GetBaseID(short treeClass);
    static signed short GetTreeClass(short treeID);
    int GetCumulativeTreeVersion(short inTreeID);
    bool GetTree(short treeID, ObjectDataBehaviorTree** ppTree, bool doLoad);
    signed short GetTreeIDByNameFast(const char* treeName);
    bool GetConstants(short id, ObjectDataBehaviorConstants** bc);
    Language* GetLanguage() { return fLanguage; }

    static bool IsDefaultParam(const BehaviorNodeParam* param)
    { return ((const int*)param)[0] == -1 && ((const int*)param)[1] == -1; }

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
