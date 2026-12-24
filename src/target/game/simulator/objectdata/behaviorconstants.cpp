#include <stddef.h>
#include "common/base/core/e_debug.h"
#include "target/game/simulator/core/iconsoleunknown.h"
#include <EASTL/vector.h>
#include "target/game/simulator/objectdata/objectdatainterface.h"
#include "target/game/simulator/objectdata/behaviorconstants.h"
#include "target/game/simulator/utility/bstring.h"
#include "target/game/simulator/qdata/bhavdata.h"
#include "common/base/core/e_vector.h"
#include "target/game/simulator/core/tfindres.h"
#include "common/base/core/fastallocpool.h"
#include "common/base/e_standard_heap.h"
#include "common/engine/resource/resfile.h"
#include "target/game/simulator/core/resfile.h"
#include "target/game/simulator/core/globs.h"
#include "target/game/simulator/core/objectfolder.h"
#include "target/game/simulator/utility/mhandle.h"
#include "target/game/simulator/utility/swizzle.h"
#include "common/base/e_standard_macros.h"

unsigned char g_qdBconPoolBuffer[kQdBconPoolCount * sizeof(QuickDataBehaviorConstants) + kPoolBufferAlign];
FastAllocPool g_poolQdBcon("QdBcon",
                           (void*)(((unsigned int)g_qdBconPoolBuffer + kPoolBufferAlign - 1) & ~(kPoolBufferAlign - 1)),
                           sizeof(QuickDataBehaviorConstants),
                           kQdBconPoolCount);

ObjectDataBehaviorConstants::ObjectDataBehaviorConstants()
    : flags(0), m_objDataID(-1, 0), valueNames(NULL), values(NULL)
{
}

ObjectDataBehaviorConstants& ObjectDataBehaviorConstants::operator=(const ObjectDataBehaviorConstants& other)
{
    m_objDataID = other.m_objDataID;
    SetValueCount(other.CountValues());
    SetIsTuning(other.IsTuning());

    for (int i = 0; i < CountValues(); i++)
    {
        values[i] = other.values[i];
        valueNames[i] = other.valueNames[i];
    }
    return *this;
}

ObjectDataBehaviorConstants::~ObjectDataBehaviorConstants()
{
    if (values)
    {
        SAFE_DELETE_ARR(values);
    }
    if (valueNames)
    {
        SAFE_DELETE_ARR(valueNames);
    }
}

signed short ObjectDataBehaviorConstants::CountValues() const { return flags & kBehaviorConstantsCountMask; }

const char* ObjectDataBehaviorConstants::GetValueName(int index) const { return valueNames[index].c_str(); }

void ObjectDataBehaviorConstants::SetValueName(int index, const char* name) { valueNames[index] = name; }

void ObjectDataBehaviorConstants::SetValue(int index, signed short value) { values[index] = value; }

void ObjectDataBehaviorConstants::SetValueCount(int count)
{
    if (values)
    {
        SAFE_DELETE_ARR(values);
    }
    if (valueNames)
    {
        SAFE_DELETE_ARR(valueNames);
    }

    flags = (signed short)(flags & ~kBehaviorConstantsCountMask) | (count & kBehaviorConstantsCountMask);
    if (count > 0)
    {
        values = new signed short[count];
        valueNames = new BString[count];
    }
}

bool ObjectDataBehaviorConstants::IsTuning() const { return (flags & kBehaviorConstantsTuning) != 0; }

void ObjectDataBehaviorConstants::SetIsTuning(bool tuning)
{
    flags &= ~kBehaviorConstantsTuning;
    if (tuning)
    {
        flags |= kBehaviorConstantsTuning;
    }
}

bool ObjectDataBehaviorConstants::GetResourceName(StringBuffer& name) const
{
    name.erase();
    return true;
}

bool ObjectDataBehaviorConstants::SetResourceName(const StringBuffer&) { return false; }

void* QuickDataBehaviorConstants::operator new(size_t size)
{
    if (size == sizeof(QuickDataBehaviorConstants))
    {
        void* p = g_poolQdBcon.Alloc();
        if (p)
        {
            return p;
        }
    }
    return MainHeap()->MallocWrapper(size, 0);
}

void QuickDataBehaviorConstants::operator delete(void* p)
{
    if (g_poolQdBcon.BlockIsInPool(p))
    {
        g_poolQdBcon.Free(p);
    }
    else
    {
        MainHeap()->Free(p);
    }
}

bool QuickDataBehaviorConstants::LoadFromIndex(unsigned int fileID, int index)
{
    iResFile* file = GetObjectFolder()->GetFileByID(fileID);
    const ResFile* pResFile = file->GetResFileData();
    if (index < 1 || index > pResFile->BCON.size())
    {
        m_qdConsts = NULL;
        flags = 0;
        return false;
    }

    m_qdConsts = &pResFile->BCON[index - 1];
    flags = m_qdConsts->CountValues();
    m_objDataID.SetNamespaceID(fileID);
    m_objDataID.SetResourceID(m_qdConsts->resID);
    return true;
}

bool QuickDataBehaviorConstants::LoadFromDataID(const ObjectDataID& id)
{
    m_objDataID = id;
    iResFile* file = GetObjectFolder()->GetFileByID(id.GetNamespaceID());
    const ResFile* pResFile = file->GetResFileData();
    m_qdConsts = FindRes(pResFile->BCON.begin(), pResFile->BCON.end(), id.GetResourceID());
    if (m_qdConsts)
    {
        flags = m_qdConsts->CountValues();
        return true;
    }
    flags = 0;
    return false;
}

void QuickDataBehaviorConstants::SetValueCount(int) {}

IMPLEMENT_CONSOLE_UNKNOWN(QuickDataBehaviorConstants, kIID_ObjectDataBehaviorConstants)

void IFFBehaviorConstants::LoadData(iResFile* file, Memory::HandleNode* handle)
{
    EdithBehaviorConstants* obc = (EdithBehaviorConstants*)Memory::HLock(handle);
    signed short cnt = obc->CountValues();
    SetValueCount(cnt);
    SetIsTuning(obc->IsTuning());
    for (signed short i = 0; i < cnt; i++)
    {
        values[i] = obc->values[i];
    }

    signed short resID = 0;
    file->GetID(handle, &resID);
    Memory::HUnlock(handle);
    m_objDataID.SetResourceID(resID);
}

bool IFFBehaviorConstants::LoadFromIndex(unsigned int fileID, int index)
{
    iResFile* file = GetObjectFolder()->GetFileByID(fileID);
    Memory::HandleNode* handle = file->GetByIndex('BCON', index, NULL);
    if (!handle)
    {
        return false;
    }
    LoadData(file, handle);
    m_objDataID.SetNamespaceID(fileID);
    return true;
}

bool IFFBehaviorConstants::LoadOnlyNameAndIDFromIndex(unsigned int fileID, int index)
{ return LoadFromIndex(fileID, index); }

bool IFFBehaviorConstants::LoadFromDataID(const ObjectDataID& id)
{
    m_objDataID = id;
    iResFile* file = GetObjectFolder()->GetFileByID(id.GetNamespaceID());
    Memory::HandleNode* handle = file->GetByID('BCON', id.GetResourceID(), NULL);
    if (!handle)
    {
        return false;
    }
    LoadData(file, handle);
    return true;
}

bool IFFBehaviorConstants::SaveDataByID(const ObjectDataID& id)
{
    iResFile* file = GetObjectFolder()->GetFileByID(id.GetNamespaceID());
    Memory::HandleNode* bcHand = Memory::HAlloc_nodbg((CountValues() + 1) * sizeof(short));
    if (Memory::Error())
    {
        return false;
    }

    int err = 0;
    EdithBehaviorConstants* bc = (EdithBehaviorConstants*)Memory::HLock(bcHand);
    bc->SetValueCount(CountValues());
    bc->SetIsTuning(IsTuning());

    for (int i = 0; i < CountValues(); i++)
    {
        bc->values[i] = values[i];
    }

    file->Add(bcHand, 'BCON', id.GetResourceID(), mResName, !kIsBigEndian);
    err = file->GetError();
    if (err == 0)
    {
        file->Write(bcHand);
        E_ASSERT(file->GetError());
        file->Update();
    }

    Memory::HUnlock(bcHand);
    return true;
}

bool IFFBehaviorConstants::GetResourceName(StringBuffer& name) const
{
    if (mResName.length() == 0)
    {
        return false;
    }
    name.copy(mResName);
    return true;
}

bool IFFBehaviorConstants::SetResourceName(const StringBuffer& name)
{
    mResName = name;
    return true;
}

IMPLEMENT_CONSOLE_UNKNOWN(IFFBehaviorConstants, kIID_ObjectDataBehaviorConstants)
