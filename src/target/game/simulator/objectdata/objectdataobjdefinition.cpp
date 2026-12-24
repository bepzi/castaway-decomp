#include "target/game/simulator/objectdata/objectdataobjdefinition.h"
#include <EASTL/string.h>
#include "common/engine/resource/resfile.h"
#include "target/game/simulator/core/globs.h"
#include "target/game/simulator/core/objectfolder.h"
#include "target/game/simulator/core/resfile.h"
#include "target/game/simulator/core/tfindres.h"
#include "target/game/simulator/qdata/objdefinition.h"
#include "target/game/simulator/utility/mhandle.h"
#include "target/game/simulator/utility/stringbuffer.h"
#include "target/game/simulator/utility/swizzle.h"
#include "common/base/e_standard_macros.h"

ObjectDataObjDefinition::ObjectDataObjDefinition()
{
    mRefCount = 0;
    mResID = 0;
    mbOwnData = false;
    m_bOwnResData = false;
    mpData = NULL;
    m_resourceName = "";
}

ObjectDataObjDefinition::~ObjectDataObjDefinition() { Reset(); }

void ObjectDataObjDefinition::Detach() { mbOwnData = false; }

void ObjectDataObjDefinition::Reset()
{
    if (mbOwnData)
    {
        SAFE_DELETE(mpData);
        mbOwnData = false;
    }
}

ObjectDataObjDefinition& ObjectDataObjDefinition::operator=(const ObjectDataObjDefinition& from)
{
    Reset();
    mbOwnData = from.mpData != NULL;
    if (mbOwnData)
    {
        mpData = new ObjDefinition(*from.mpData);
    }

    StackString<64> name("??????????????????");
    from.GetResourceName(&name);
    SetResourceName(&name);
    SetResID(from.mResID);
    return *this;
}

ObjectDataObjDefinition& ObjectDataObjDefinition::operator=(const ObjDefinition& from)
{
    Reset();
    mpData = (ObjDefinition*)&from;
    StackString<64> name("??????????????????");
    SetResourceName(&name);
    SetResID(from.resID);
    return *this;
}

void ObjectDataObjDefinition::SetOwnDefinition(ObjDefinition* from)
{
    Reset();
    mpData = from;
    mbOwnData = from != NULL;
    StackString<64> name("????");
    SetResourceName(&name);
    // POTENTIAL RETAIL BUG: from may be NULL
    SetResID(from->resID);
}

bool ObjectDataObjDefinition::GetResourceName(StringBuffer* name) const
{
    if (m_resourceName.length() == 0)
    {
        return false;
    }
    name->copy(m_resourceName.c_str());
    return true;
}

unsigned int ObjectDataObjDefinition::GetResourceType() const { return 'OBJD'; }

bool ObjectDataObjDefinition::LoadFromQDataByID(unsigned int fileID, short id)
{
    Reset();
    iResFile* file = GetObjectFolder()->GetFileByID(fileID);
    const ResFile* pResFile = file->GetResFileData();
    const ObjDefinition* objDef = *FindResIndirect(pResFile->objDefinition.begin(), pResFile->objDefinition.end(), id);
    *this = *objDef;
    return true;
}

bool ObjectDataObjDefinition::LoadFromIFFByID(unsigned int fileID, short id)
{
    Memory::HandleNode* handle;
    Reset();
    iResFile* file = GetObjectFolder()->GetFileByID(fileID);
    handle = file->GetByID('OBJD', id, NULL);
    if (handle == NULL)
    {
        return false;
    }

    ObjDefinition* objDef = (ObjDefinition*)Memory::HLock(handle);
    *this = *objDef;

    StackString<64> tempName;
    file->GetName(handle, tempName);
    m_resourceName = tempName.c_str();

    signed short resID = 0;
    file->GetID(handle, &resID);
    SetResID(resID);

    Memory::HUnlock(handle);
    return true;
}

bool ObjectDataObjDefinition::SaveToIFFFile(unsigned int fileID, short id, StringBuffer& name)
{
    iResFile* file = GetObjectFolder()->GetFileByID(fileID);
    Memory::HandleNode* btHand = Memory::HAlloc_nodbg(sizeof(ObjDefinition));
    if (Memory::Error())
    {
        return false;
    }

    ObjDefinition* objDef = (ObjDefinition*)Memory::HLock(btHand);
    *objDef = *mpData;

    file->Add(btHand, 'OBJD', id, name, !kIsBigEndian);
    int err = file->GetError();
    if (err == 0)
    {
        file->Write(btHand);
        err = file->GetError();
        file->Update();
    }

    Memory::HUnlock(btHand);
    return true;
}

bool ObjectDataObjDefinition::LoadFromDBByID(unsigned int, short) { return false; }

bool ObjectDataObjDefinition::SaveToDB(unsigned int, short, StringBuffer&) { return false; }

bool ObjectDataObjDefinition::QueryInterface(unsigned int riid, void** ppvObject)
{
    if (ppvObject == NULL)
    {
        return false;
    }

    switch (riid)
    {
        case kIID_ObjectDataInterface:
            AddRef();
            *ppvObject = this;
            return true;
        case kIID_IConsoleUnknown:
            AddRef();
            *ppvObject = this;
            return true;
    }
    return false;
}

unsigned int ObjectDataObjDefinition::AddRef() { return ++mRefCount; }

unsigned int ObjectDataObjDefinition::Release()
{
    if (--mRefCount != 0)
        return mRefCount;
    delete this;
    return 0;
}

void ObjectDataObjDefinition::SetResourceName(StringBuffer* name) { m_resourceName = name->c_str(); }

void ObjectDataObjDefinition::SetResID(short resID) { mResID = resID; }
