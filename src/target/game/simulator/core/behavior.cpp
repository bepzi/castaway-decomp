#include "target/game/simulator/core/behavior.h"
#include <EASTL/memory.h>
#include <EASTL/internal/generic_iterator.h>
#include "common/base/core/iconsoleunknown.h"
#include "target/game/simulator/core/objselector.h"
#include "target/game/simulator/core/objectfolder.h"
#include "common/engine/manager/e_edithtreesetman.h"
#include "common/engine/resource/e_redithtreeset.h"
#include "target/game/simulator/utility/mhandle.h"
#include "target/game/simulator/objectdata/behaviortree.h"
#include "common/engine/resource/resfile.h"
#include "target/game/simulator/utility/stringbuffer.h"
#include "target/game/simulator/core/chainresfile.h"
#include "target/game/simulator/core/language.h"
#include "target/game/simulator/core/motive.h"
#include <EASTL/allocator.h>
#include <EASTL/vector.h>
#include <EASTL/algorithm.h>
#include "target/game/simulator/objectdata/edithbehaviortree.h"
#include "target/game/simulator/objectdata/ismartdatafactory.h"
#include "target/game/simulator/objectdata/behaviorconstants.h"
#include "target/game/simulator/core/namespaceselector.h"
#include "target/game/simulator/core/globs.h"
#include "target/game/simulator/objectdata/resourceids.h"
#include "target/game/simulator/objectdata/smartdatafactory.h"
#include "common/base/e_standard_macros.h"

eastl::vector<ObjectDataBehaviorTree*, eastl::allocator> Behavior::s_cachedTrees;
int Behavior::s_cacheTreesRefCount = 0;

static const int kNumCachedTrees = 3;

Language::~Language() {}

Behavior::Behavior() {}

Behavior::~Behavior()
{
    if (--s_cacheTreesRefCount > 0)
    {
        return;
    }

    if (s_cachedTrees.size() != 0)
    {
        for (int i = 0; i < (int)s_cachedTrees.size(); i++)
        {
            if (s_cachedTrees[i])
            {
                s_cachedTrees[i]->Release();
                s_cachedTrees[i] = NULL;
            }
        }

        FREE_VECTOR(ObjectDataBehaviorTree*, s_cachedTrees);
    }

    s_cacheTreesRefCount = 0;
}

bool Behavior::GetTreeName(short treeID, StringBuffer& name)
{
    ConsoleAutoRefCount<ObjectDataBehaviorTree> tree(NULL);
    if (!GetTree(treeID, tree.AsPPTypeParam(), true))
    {
        return false;
    }
    return tree->GetResourceName(name);
}

unsigned int Behavior::GetNamespaceID() { return fOwner->GetNamespaceID(); }

unsigned int Behavior::GetSemiGlobalNamespaceID() { return fOwner->GetSemiNamespaceID(); }

unsigned int Behavior::GetGlobNamespaceID() { return ObjectFolder::GetGlobNamespaceID(); }

bool Behavior::GetNode(short treeID, short nodeNum, BehaviorNode* nodeSpace)
{
    BehaviorNode* pNode = NULL;
    bool bSuccess = GetNodeRef(treeID, nodeNum, &pNode);
    if (bSuccess)
    {
        *nodeSpace = *pNode;
    }
    return bSuccess;
}

bool Behavior::GetNodeRef(short treeID, short nodeNum, BehaviorNode** ppNode)
{
    if (!ppNode)
    {
        return false;
    }

    *ppNode = NULL;
    ObjectDataBehaviorTree* tree = NULL;
    int currentNamespace = GetResFileID(treeID);
    ObjectDataID currentID(currentNamespace, treeID);

    unsigned int i;
    for (i = 0; i < s_cachedTrees.size(); i++)
    {
        if (s_cachedTrees[i]->m_objDataID == currentID)
        {
            tree = s_cachedTrees[i];
            while (i != 0)
            {
                s_cachedTrees[i] = s_cachedTrees[i - 1];
                i--;
            }
            s_cachedTrees[0] = tree;
            break;
        }
    }

    if (!tree)
    {
        i = s_cachedTrees.size() - 1;
        tree = s_cachedTrees[i];
        if (!GetTree(treeID, &tree, false))
        {
            return false;
        }

        while (i != 0)
        {
            s_cachedTrees[i] = s_cachedTrees[i - 1];
            i--;
        }
        s_cachedTrees[0] = tree;
    }

    if (nodeNum < 0 || nodeNum >= tree->GetNumNodes())
    {
        return false;
    }

    BehaviorNode* pNode = tree->GetNode(nodeNum);
    if (pNode)
    {
        *ppNode = pNode;
        return true;
    }
    return false;
}

bool Behavior::IsNodeReachable(short treeID, int nodeNum)
{
    ConsoleAutoRefCount<ObjectDataBehaviorTree> tree(NULL);
    if (!GetTree(treeID, tree.AsPPTypeParam(), true))
    {
        return false;
    }
    if (nodeNum < 0 || nodeNum >= tree->GetNumNodes())
    {
        return false;
    }

    int iNumNodes = tree->GetNumNodes();
    for (int i = 0; i < iNumNodes; i++)
    {
        if (i != nodeNum && (tree->GetNode(i)->trueTrans == nodeNum || tree->GetNode(i)->falseTrans == nodeNum))
        {
            return true;
        }
    }

    return false;
}

bool Behavior::IsPrimitive(short treeID) { return GetTreeClass(treeID) == kTreeClassPrimitive; }

unsigned int Behavior::GetResFileID(short treeID)
{
    if (treeID < kGlobalBaseID || treeID > kSemiGlobalMaxID)
    {
        return kInvalidNamespaceID;
    }
    if (treeID <= kGlobalMaxID)
    {
        return ObjectFolder::GetGlobNamespaceID();
    }
    if (treeID <= kPrivateMaxID)
    {
        return fOwner->GetNamespaceID();
    }
    if (treeID <= kSemiGlobalMaxID)
    {
        return fOwner->GetSemiNamespaceID();
    }
    return kInvalidNamespaceID;
}

signed short Behavior::GetBaseID(short treeClass)
{
    signed short baseID = 0;

    switch (treeClass)
    {
        case kTreeClassPrimitive:
            baseID = kPrimitiveBaseID;
            break;
        case kTreeClassGlobal:
            baseID = kGlobalBaseID;
            break;
        case kTreeClassPrivate:
            baseID = kPrivateBaseID;
            break;
        case kTreeClassSemiGlobal:
            baseID = kSemiGlobalBaseID;
            break;
    }

    return baseID;
}

signed short Behavior::GetMaxID(short treeClass)
{
    switch (treeClass)
    {
        case kTreeClassPrimitive:
            return kGlobalBaseID - 1;
        case kTreeClassGlobal:
            return kGlobalMaxID;
        case kTreeClassPrivate:
            return kPrivateMaxID;
        case kTreeClassSemiGlobal:
            return kSemiGlobalMaxID;
    }

    return 0;
}

signed short Behavior::GetTreeClass(short treeID)
{
    if (treeID >= kPrimitiveBaseID && treeID <= kGlobalBaseID - 1)
    {
        return kTreeClassPrimitive;
    }
    if (treeID >= kGlobalBaseID && treeID <= kGlobalMaxID)
    {
        return kTreeClassGlobal;
    }
    if (treeID >= kSemiGlobalBaseID && treeID <= kSemiGlobalMaxID)
    {
        return kTreeClassSemiGlobal;
    }
    if (treeID >= kPrivateBaseID && treeID <= kPrivateMaxID)
    {
        return kTreeClassPrivate;
    }
    return kTreeClassPrimitive;
}

int Behavior::GetCumulativeTreeVersion(short inTreeID)
{
    eastl::vector<short, eastl::allocator> open;
    eastl::vector<short, eastl::allocator> closed;
    open.clear();
    closed.clear();
    open.push_back(inTreeID);

    ConsoleAutoRefCount<ObjectDataBehaviorTree> tree(NULL);
    while (open.size() != 0)
    {
        short treeID = open[open.size() - 1];
        open.pop_back();

        if (eastl::find(closed.begin(), closed.end(), treeID) != closed.end())
        {
            continue;
        }

        closed.push_back(treeID);

        if (!GetTree(treeID, tree.AsPPTypeParam(), true))
        {
            continue;
        }

        int iNumNodes = tree->GetNumNodes();
        for (int n = 0; n < iNumNodes; n++)
        {
            const BehaviorNode* node = tree->GetNode(n);
            if (node->GetTreeID() >= kGlobalBaseID)
            {
                open.push_back(node->GetTreeID());
            }
        }
    }

    int version = 0;
    if (GetTree(inTreeID, tree.AsPPTypeParam(), true))
    {
        version = tree->GetTreeVersion() << 16;
    }

    for (short* i = closed.begin(); i != closed.end(); i++)
    {
        if (GetTree(*i, tree.AsPPTypeParam(), true))
        {
            version += tree->GetTreeVersion();
        }
    }

    return version;
}

bool Behavior::GetTree(short treeID, ObjectDataBehaviorTree** ppTree, bool doLoad)
{
    unsigned int fileID = GetResFileID(treeID);
    if (fileID == kInvalidNamespaceID)
    {
        return false;
    }

    ObjectDataID objID(fileID, treeID);
    if (*ppTree == NULL)
    {
        GetSmartDataFactory().CreateObject(kIID_ObjectDataBehaviorTree, objID, (void**)ppTree);
    }

    if (*ppTree)
    {
        if (doLoad)
        {
            bool retcode = (*ppTree)->LoadFromDataID(objID);
            return retcode;
        }

        bool retcode = (*ppTree)->GetFromDataID(objID);
        return retcode;
    }
    return false;
}

signed short Behavior::GetTreeIDByNameFast(const char* treeName) { return GetTreeIDByName(treeName); }

bool Behavior::GetConstants(short id, ObjectDataBehaviorConstants** bc)
{
    unsigned int fileID = GetResFileID(id);
    *bc = GetObjectFolder()->GetNamespaceSelector(fileID)->GetBehaviorConstants(id);
    if (*bc)
    {
        (*bc)->AddRef();
    }
    return *bc != NULL;
}

bool Behavior::CallsTree(short treeID, short calledTreeID)
{
    ConsoleAutoRefCount<ObjectDataBehaviorTree> tree(NULL);
    if (!GetTree(treeID, tree.AsPPTypeParam(), true))
    {
        return false;
    }

    for (int i = 0; i < tree->GetNumNodes(); i++)
    {
        if (tree->GetNode(i)->GetTreeID() == calledTreeID)
        {
            return true;
        }
    }

    return false;
}

void Behavior::GetNodeText(short treeID, short nodeNum, StringBuffer& text)
{
    BehaviorNode* node;
    if (!GetNodeRef(treeID, nodeNum, &node))
    {
        text.copy("non-existent node");
        return;
    }

    if (node->GetTreeID() < kGlobalBaseID)
    {
        fLanguage->GetNodeText(this, treeID, node, text);
    }
    else
    {
        GetTreeText(node->GetTreeID(), text);
    }
}

void Behavior::GetTreeClassName(short treeClass, StringBuffer& name)
{
    switch (treeClass)
    {
        case kTreeClassPrimitive:
            name.copy("Primitives");
            break;
        case kTreeClassGlobal:
            name.copy("Global");
            break;
        case kTreeClassPrivate:
            name.copy("Private");
            break;
        case kTreeClassSemiGlobal:
            name.copy("Semi-global");
            break;
        default:
            name.copy("unknown");
            break;
    }
}

void Behavior::GetTreeText(short treeID, StringBuffer& text)
{
    if (treeID < kGlobalBaseID)
    {
        fLanguage->GetPrimName(treeID, text);
    }
    else if (!GetTreeName(treeID, text))
    {
        text.copy("***error***");
    }
}

void Behavior::Init(Language* pLanguage, ObjSelector* pOwner)
{
    fLanguage = pLanguage;
    fOwner = pOwner;
    fSwizzler = pLanguage->GetSwizzler();

    if (s_cachedTrees.size() == 0)
    {
        for (int i = 0; i < kNumCachedTrees; i++)
        {
            ResourceBehaviorTree* pTree = new ResourceBehaviorTree();
            ObjectDataBehaviorTree* tree = pTree;
            pTree->AddRef();
            s_cachedTrees.push_back(tree);
        }
    }

    s_cacheTreesRefCount++;
}

ResourceBehavior::ResourceBehavior()
{
    mRefCount = 0;
    m_resource = NULL;
    m_semiGlobalResource = NULL;
    m_globalResource = NULL;
}

ResourceBehavior::~ResourceBehavior()
{
    SAFE_DEL_REF(m_resource);
    SAFE_DEL_REF(m_semiGlobalResource);
    SAFE_DEL_REF(m_globalResource);
}

void ResourceBehavior::Init(Language* pLanguage, ObjSelector* pOwner)
{
    Behavior::Init(pLanguage, pOwner);

    int edithTreeSetId = pOwner->GetResFileData()->treeSetId;
    if (edithTreeSetId)
    {
        m_resource = _edithtreesetman.AddRef(edithTreeSetId, NULL, 0);
    }
    else
    {
        m_resource = NULL;
    }

    const ResFile* semiGlobFile = pOwner->GetResFileData()->semiGlobFile;
    if (semiGlobFile)
    {
        m_semiGlobalResource = _edithtreesetman.AddRef(semiGlobFile->treeSetId, NULL, 0);
    }

    iResFile* globFile = GetObjectFolder()->GetFileByID(GetGlobNamespaceID());
    edithTreeSetId = globFile->GetResFileData()->treeSetId;
    m_globalResource = _edithtreesetman.AddRef(edithTreeSetId, NULL, 0);
}

int ResourceBehavior::CountTrees(short treeClass)
{
    EREdithTreeSet* pResource = NULL;
    switch (treeClass)
    {
        case kTreeClassGlobal:
            pResource = m_globalResource;
            break;
        case kTreeClassPrivate:
            pResource = m_resource;
            break;
        case kTreeClassSemiGlobal:
            pResource = m_semiGlobalResource;
            break;
    }

    if (pResource == NULL)
    {
        return 0;
    }
    return pResource->GetNumTrees();
}

signed short ResourceBehavior::GetTreeIDByName(const char* treeName)
{
    int treeId = m_resource->GetTreeIDByName(treeName);
    if (treeId == 0 && m_semiGlobalResource)
    {
        treeId = m_semiGlobalResource->GetTreeIDByName(treeName);
    }
    if (treeId == 0)
    {
        treeId = m_globalResource->GetTreeIDByName(treeName);
    }
    return treeId;
}

bool ResourceBehavior::GetTreeByIndex(int index, short treeClass, ObjectDataBehaviorTree** ppTree)
{
    EREdithTreeSet* pResource = NULL;
    switch (treeClass)
    {
        case kTreeClassGlobal:
            pResource = m_globalResource;
            break;
        case kTreeClassPrivate:
            pResource = m_resource;
            break;
        case kTreeClassSemiGlobal:
            pResource = m_semiGlobalResource;
            break;
    }

    if (!pResource)
    {
        return false;
    }

    int treeId = pResource->GetTreeIDByIndex(index);
    if (treeId == 0)
    {
        return false;
    }
    return GetTree(treeId, ppTree, true);
}

IMPLEMENT_CONSOLE_UNKNOWN(ResourceBehavior, kIID_Behavior)

IFFBehavior::IFFBehavior() { mRefCount = 0; }

IFFBehavior::~IFFBehavior() {}

int IFFBehavior::CountTrees(short treeClass)
{
    unsigned int fileID = kInvalidNamespaceID;
    switch (treeClass)
    {
        case kTreeClassGlobal:
            fileID = GetGlobNamespaceID();
            break;
        case kTreeClassPrivate:
            fileID = GetNamespaceID();
            break;
        case kTreeClassSemiGlobal:
            fileID = GetSemiGlobalNamespaceID();
            break;
    }

    if (fileID == kInvalidNamespaceID)
    {
        return 0;
    }
    return GetObjectFolder()->GetFileByID(fileID)->Count('BHAV');
}

bool IFFBehavior::GetTreeByIndex(int index, short treeClass, ObjectDataBehaviorTree** ppTree)
{
    unsigned int fileID = kInvalidNamespaceID;
    switch (treeClass)
    {
        case kTreeClassGlobal:
            fileID = GetGlobNamespaceID();
            break;
        case kTreeClassPrivate:
            fileID = GetNamespaceID();
            break;
        case kTreeClassSemiGlobal:
            fileID = GetSemiGlobalNamespaceID();
            break;
    }

    if (fileID == kInvalidNamespaceID)
    {
        return false;
    }

    iResFile* file = GetObjectFolder()->GetFileByID(fileID);
    if (!file)
    {
        return false;
    }

    Memory::HandleNode* handle = file->GetByIndex('BHAV', index, NULL);
    if (!handle)
    {
        return false;
    }

    short treeID = 0;
    file->GetID(handle, &treeID);
    Memory::HUnlock(handle);
    return GetTree(treeID, ppTree, true);
}

signed short IFFBehavior::GetTreeIDByName(const char* name)
{
    static const int kNumTreeClasses = 3;
    int classes[kNumTreeClasses] = { kTreeClassPrivate, kTreeClassSemiGlobal, kTreeClassGlobal };
    StackString<kMaxPathLength> treeName(name);

    for (int i = 0; i < kNumTreeClasses; i++)
    {
        unsigned int fileID = GetResFileID(GetBaseID(classes[i]));
        if (fileID == kInvalidNamespaceID)
        {
            continue;
        }

        iResFile* file = GetObjectFolder()->GetFileByID(fileID);
        if (!file)
        {
            continue;
        }

        Memory::HandleNode* handle = file->GetByName('BHAV', treeName, NULL);
        if (handle)
        {
            short resID = 0;
            file->GetID(handle, &resID);
            return resID;
        }
    }

    return 0;
}

IMPLEMENT_CONSOLE_UNKNOWN(IFFBehavior, kIID_Behavior)
