#include <stddef.h>
#include "common/base/core/e_debug.h"
#include "target/game/simulator/core/iconsoleunknown.h"
#include "common/engine/resource/e_redithtreeset.h"
#include "target/game/simulator/core/objselector.h"
#include "target/game/simulator/objectdata/ismartdatafactory.h"
#include "target/game/simulator/objectdata/behaviortree.h"
#include "target/game/simulator/objectdata/edithbehaviortree.h"
#include "common/base/core/fastallocpool.h"
#include "common/base/e_standard_heap.h"
#include "common/engine/manager/e_edithtreesetman.h"
#include "common/engine/resource/resfile.h"
#include "target/game/simulator/core/resfile.h"
#include "target/game/simulator/core/globs.h"
#include "target/game/simulator/core/objectfolder.h"
#include "target/game/simulator/core/namespaceselector.h"
#include "target/game/simulator/utility/mhandle.h"
#include "target/game/simulator/utility/swizzle.h"
#include "common/base/e_standard_macros.h"

unsigned char g_rbTreePoolBuffer[kBehaviorTreePoolCount * sizeof(ResourceBehaviorTree) + kPoolBufferAlign];
FastAllocPool g_poolResourceBehaviorTree("ResBehavTree",
                                         (void*)(((unsigned int)g_rbTreePoolBuffer + kPoolBufferAlign - 1) &
                                                 ~(kPoolBufferAlign - 1)),
                                         sizeof(ResourceBehaviorTree),
                                         kBehaviorTreePoolCount);

ObjectDataBehaviorTree::ObjectDataBehaviorTree()
    : mResID(0), mbOwnData(false), mResourceName(""), mpData(NULL), m_objDataID(0, 0)
{
}

ObjectDataBehaviorTree::~ObjectDataBehaviorTree() {}

bool ObjectDataBehaviorTree::GetResourceName(StringBuffer& name) const
{
    if (mResourceName.length() == 0)
    {
        return false;
    }
    name.copy(mResourceName);
    return true;
}

bool ObjectDataBehaviorTree::SetResourceName(const StringBuffer& name)
{
    mResourceName = name;
    return true;
}

signed short ObjectDataBehaviorTree::GetStructVersion() const { return mpData->structVersion; }

signed short ObjectDataBehaviorTree::GetNumNodes() const { return mpData->numNodes; }

unsigned char ObjectDataBehaviorTree::GetType() const { return mpData->type; }

void ObjectDataBehaviorTree::SetType(unsigned char type) { mpData->type = type; }

static const int kBehaviorTreeVersion1 = -32767;
static const int kBehaviorTreeVersion2 = -32766;
static const int kMaxOldTreeParams = 4;

unsigned char ObjectDataBehaviorTree::GetNumParams() const
{
    if (GetStructVersion() >= kBehaviorTreeVersion2)
    {
        return mpData->numParams;
    }
    if (GetStructVersion() == kBehaviorTreeVersion1)
    {
        if (mpData->numParams > kMaxOldTreeParams)
        {
            return kMaxOldTreeParams;
        }
        return mpData->numParams;
    }
    return kMaxOldTreeParams;
}

void ObjectDataBehaviorTree::SetNumParams(unsigned char numParams) { mpData->numParams = numParams; }

unsigned char ObjectDataBehaviorTree::GetNumLocals() const
{
    if (GetStructVersion() >= kBehaviorTreeVersion2)
    {
        return mpData->numLocals;
    }
    if (GetStructVersion() == kBehaviorTreeVersion1)
    {
        if (mpData->numLocals > kMaxOldTreeParams)
        {
            return kMaxOldTreeParams;
        }
        return mpData->numLocals;
    }
    return 0;
}

void ObjectDataBehaviorTree::SetNumLocals(unsigned char numLocals) { mpData->numLocals = numLocals; }

unsigned char ObjectDataBehaviorTree::GetTreeVersion() const { return mpData->treeVersion; }

BehaviorNode* ObjectDataBehaviorTree::GetNode(unsigned int i) const { return &mpData->nodes[i]; }

void ObjectDataBehaviorTree::SetResID(short resID) { mResID = resID; }

ResourceBehaviorTree::ResourceBehaviorTree()
{
    mRefCount = 0;
    m_resource = NULL;
}

bool ResourceBehaviorTree::LoadFromIndex(unsigned int id, int index)
{
    if (id == m_objDataID.GetNamespaceID() && m_resource)
    {
        m_objDataID.SetResourceID(index);
        if ((mpData = (EdithBehaviorTree*)m_resource->GetBehaviorTree(index)) != NULL)
        {
            return true;
        }
    }

    if (mbOwnData)
    {
        SAFE_DEL_REF(m_resource);
        m_resource = NULL;
        mbOwnData = false;
    }

    iResFile* file = GetObjectFolder()->GetFileByID(id);
    int edithTreeSetId = file->GetResFileData()->treeSetId;
    if ((m_resource = _edithtreesetman.AddRef(edithTreeSetId, NULL, 0)) != NULL)
    {
        int treeNumber = m_resource->GetTreeIDByIndex(index);
        mpData = (EdithBehaviorTree*)m_resource->GetBehaviorTree(treeNumber);
        m_objDataID.SetNamespaceID(id);
        m_objDataID.SetResourceID(treeNumber);
        mbOwnData = true;
    }
    else
    {
        mpData = NULL;
    }

    if (mpData)
    {
        return true;
    }
    return false;
}

bool ResourceBehaviorTree::LoadOnlyNameAndIDFromIndex(unsigned int id, int index) { return LoadFromIndex(id, index); }

bool ResourceBehaviorTree::LoadFromDataID(const ObjectDataID& id)
{
    if (id.GetNamespaceID() == m_objDataID.GetNamespaceID() && m_resource)
    {
        int treeNumber = id.GetResourceID();
        m_objDataID = id;
        if ((mpData = (EdithBehaviorTree*)m_resource->GetBehaviorTree(treeNumber)) != NULL)
        {
            return true;
        }
    }

    if (mbOwnData)
    {
        SAFE_DEL_REF(m_resource);
        m_resource = NULL;
        mbOwnData = false;
    }

    m_objDataID = id;
    iResFile* file = GetObjectFolder()->GetFileByID(id.GetNamespaceID());
    int edithTreeSetId = file->GetResFileData()->treeSetId;
    if ((m_resource = _edithtreesetman.AddRef(edithTreeSetId, NULL, 0)) != NULL)
    {
        int treeNumber = id.GetResourceID();
        mpData = (EdithBehaviorTree*)m_resource->GetBehaviorTree(treeNumber);
        mbOwnData = true;
    }
    else
    {
        mpData = NULL;
    }

    if (mpData)
    {
        return true;
    }
    return false;
}

bool ResourceBehaviorTree::GetFromDataID(const ObjectDataID& id)
{
    if (mbOwnData)
    {
        SAFE_DEL_REF(m_resource);
        m_resource = NULL;
        mbOwnData = false;
    }

    NamespaceSelector* ns = GetObjectFolder()->GetNamespaceSelector(id.GetNamespaceID());
    m_resource = ns->GetTreeSetResource();
    m_objDataID = id;
    if (!m_resource)
    {
        iResFile* file = GetObjectFolder()->GetFileByID(id.GetNamespaceID());
        int edithTreeSetId = file->GetResFileData()->treeSetId;
        m_resource = (EREdithTreeSet*)_edithtreesetman.GetRef(edithTreeSetId);
        ns->SetTreeSetResource(m_resource);
    }

    if (m_resource)
    {
        int treeNumber = id.GetResourceID();
        mpData = (EdithBehaviorTree*)m_resource->GetBehaviorTree(treeNumber);
        mbOwnData = false;
    }
    else
    {
        mpData = NULL;
    }

    if (mpData)
    {
        return true;
    }
    return false;
}

bool ResourceBehaviorTree::SaveDataByID(const ObjectDataID&) { return false; }

ResourceBehaviorTree::~ResourceBehaviorTree()
{
    if (mbOwnData)
    {
        SAFE_DEL_REF(m_resource);
        m_resource = NULL;
        mbOwnData = false;
    }
}

void* ResourceBehaviorTree::operator new(size_t size)
{
    if (size == sizeof(ResourceBehaviorTree))
    {
        void* p = g_poolResourceBehaviorTree.Alloc();
        if (p)
        {
            return p;
        }
    }
    return MainHeap()->MallocWrapper(size, 0);
}

void ResourceBehaviorTree::operator delete(void* p)
{
    if (g_poolResourceBehaviorTree.BlockIsInPool(p))
    {
        g_poolResourceBehaviorTree.Free(p);
    }
    else
    {
        MainHeap()->Free(p);
    }
}

IMPLEMENT_CONSOLE_UNKNOWN(ResourceBehaviorTree, kIID_ObjectDataBehaviorTree)

IFFBehaviorTree::IFFBehaviorTree() { mRefCount = 0; }

IFFBehaviorTree::~IFFBehaviorTree()
{
    if (mbOwnData)
    {
        delete[] (char*)mpData;
        mpData = NULL;
    }
}

bool IFFBehaviorTree::LoadFromIndex(unsigned int id, int index)
{
    iResFile* file = GetObjectFolder()->GetFileByID(id);
    if (!file)
    {
        return false;
    }

    Memory::HandleNode* handle = file->GetByIndex('BHAV', index, NULL);
    if (!handle)
    {
        return false;
    }

    mpData = (EdithBehaviorTree*)Memory::HLock(handle);
    mbOwnData = false;
    file->GetName(handle, mResourceName);

    short resID = 0;
    file->GetID(handle, &resID);
    SetResID(resID);
    Memory::HUnlock(handle);

    m_objDataID.SetNamespaceID(id);
    m_objDataID.SetResourceID(resID);
    return true;
}

bool IFFBehaviorTree::LoadOnlyNameAndIDFromIndex(unsigned int id, int index) { return LoadFromIndex(id, index); }

bool IFFBehaviorTree::LoadFromDataID(const ObjectDataID& id)
{
    m_objDataID = id;
    iResFile* file = GetObjectFolder()->GetFileByID(id.GetNamespaceID());
    if (!file)
    {
        return false;
    }

    Memory::HandleNode* handle = file->GetByID('BHAV', id.GetResourceID(), NULL);
    if (!handle)
    {
        return false;
    }

    mpData = (EdithBehaviorTree*)Memory::HLock(handle);
    mbOwnData = false;
    file->GetName(handle, mResourceName);

    short resID = 0;
    file->GetID(handle, &resID);
    SetResID(resID);
    Memory::HUnlock(handle);
    return true;
}

bool IFFBehaviorTree::GetFromDataID(const ObjectDataID& id) { return LoadFromDataID(id); }

bool IFFBehaviorTree::SaveDataByID(const ObjectDataID& id)
{
    iResFile* file = GetObjectFolder()->GetFileByID(id.GetNamespaceID());
    Memory::HandleNode* btHand =
        Memory::HAlloc_nodbg((GetNumNodes() - 1) * sizeof(BehaviorNode) + sizeof(EdithBehaviorTree));
    if (Memory::Error())
    {
        return false;
    }

    EdithBehaviorTree* pTree = (EdithBehaviorTree*)Memory::HLock(btHand);
    pTree->numLocals = GetNumLocals();
    pTree->numNodes = GetNumNodes();
    pTree->numParams = GetNumParams();
    pTree->structVersion = GetStructVersion();
    pTree->treeVersion = GetTreeVersion();
    pTree->type = GetType();
    pTree->unused1 = 0;

    for (int i = 0; i < GetNumNodes(); i++)
    {
        pTree->nodes[i] = *GetNode(i);
    }

    file->Add(btHand, 'BHAV', id.GetResourceID(), mResourceName, !kIsBigEndian);
    if (!file->GetError())
    {
        file->Write(btHand);
        E_ASSERT(file->GetError());
        file->Update();
    }

    Memory::HUnlock(btHand);
    return true;
}

IMPLEMENT_CONSOLE_UNKNOWN(IFFBehaviorTree, kIID_ObjectDataBehaviorTree)
