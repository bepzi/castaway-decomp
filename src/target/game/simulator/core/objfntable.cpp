#include <EASTL/vector.h>
#include "target/game/simulator/core/objfntable.h"
#include "target/game/simulator/objectdata/objfntableimpl.h"
#include "target/game/simulator/objectdata/itreetablead.h"
#include "target/game/simulator/core/itreetableentry.h"
#include "target/game/simulator/core/globs.h"
#include "target/game/simulator/core/tfindres.h"
#include "common/base/core/e_vector.h"
#include "target/game/simulator/core/resfile.h"
#include "target/game/simulator/objectdata/objectdataid.h"
#include "target/game/simulator/objectdata/objfndata.h"
#include "target/game/simulator/core/objectfolder.h"
#include "target/game/simulator/core/object.h"
#include "common/engine/resource/resfile.h"

ObjFnTableQuickData* ObjFnTableQuickData::CreateInstance() { return new ObjFnTableQuickData; }

void ObjFnTableQuickData::DestroyInstance(ObjFnTableQuickData* p) { delete p; }

ObjFnTable* ObjFnTable::CreateInstance() { return new ObjFnTableQuickData; }

void ObjFnTable::DestroyInstance(ObjFnTable* p) { delete p; }

ObjFnTableQuickData::ObjFnTableQuickData() : mDataID(-1, 0)
{
    mRefCount = 0;
    m_pFunction = NULL;
    m_pRTFunction = NULL;
}

ObjFnTableQuickData::~ObjFnTableQuickData() { delete m_pRTFunction; }

tObjectDataType ObjFnTableQuickData::GetDataSourceType() const { return kObjectDataTypeQuickData; }

signed short ObjFnTableQuickData::GetTreeID(ObjEntryPoint ep) const
{
    signed short result = 0;
    int i = ep;

    if (i >= 0 && i < kOEP_numEntryPoints)
    {
        if (m_pFunction)
        {
            result = m_pFunction->fTreeID[i];
        }
        else if (m_pRTFunction)
        {
            result = m_pRTFunction->fTreeID[i];
        }
    }

    return result;
}

signed short ObjFnTableQuickData::GetCheckTreeID(ObjEntryPoint ep)
{
    signed short result = 0;
    int i = ep;

    if (i >= 0 && i < kOEP_numEntryPoints)
    {
        if (m_pFunction)
        {
            result = m_pFunction->fCheckTreeID[i];
        }
        else if (m_pRTFunction)
        {
            result = m_pRTFunction->fCheckTreeID[i];
        }
    }

    return result;
}

void ObjFnTableQuickData::SetTreeID(ObjEntryPoint, short) {}

void ObjFnTableQuickData::SetCheckTreeID(ObjEntryPoint, short) {}

int ObjFnTableQuickData::Load(unsigned int fileID, short id)
{
    iResFile* pFile = GetObjectFolder()->GetFileByID(fileID);
    int err = Load(pFile, id);
    if (err == 0)
    {
        mDataID.SetNamespaceID(fileID);
        mDataID.SetResourceID(id);
    }
    return err;
}

int ObjFnTableQuickData::Load(iResFile* pFile, short id)
{
    if (pFile)
    {
        const ResFile* pResFile = pFile->GetResFileData();
        if (pResFile)
        {
            m_pFunction = FindRes(pResFile->OBJf.begin(), pResFile->OBJf.end(), id);
            if (m_pFunction)
            {
                return 0;
            }
        }
    }

    return kResErrResourceNotFound;
}

void ObjFnTableQuickData::BuildFromOldEntries(const ObjDefinition*)
{
    if (!m_pRTFunction)
    {
        m_pRTFunction = (ObjFnData*)operator new(sizeof(ObjFnData));
    }
    memset(m_pRTFunction, 0, sizeof(ObjFnData));
    m_pRTFunction->fTreeID[kOEP_init] = cXObject::GetGlobalInitTreeID();
    m_pRTFunction->fTreeID[kOEP_main] = cXObject::GetGlobalMainTreeID();
}

ObjectDataID ObjFnTableQuickData::GetDataID() const { return mDataID; }

bool ObjFnTableQuickData::LoadFromDataID(const ObjectDataID& id)
{ return Load(id.GetNamespaceID(), id.GetResourceID()) == 0; }

bool ObjFnTableQuickData::SaveDataByID(const ObjectDataID&) { return false; }

bool ObjFnTableQuickData::GetResourceName(StringBuffer&) const { return false; }

bool ObjFnTableQuickData::SetResourceName(const StringBuffer&) { return false; }

bool ObjFnTableQuickData::QueryInterface(unsigned int iid, void** ppvObject)
{
    if (!ppvObject)
    {
        return false;
    }

    switch (iid)
    {
        case kIID_ObjFnTable:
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

unsigned int ObjFnTableQuickData::AddRef() { return ++mRefCount; }

unsigned int ObjFnTableQuickData::Release()
{
    if (--mRefCount != 0)
    {
        return mRefCount;
    }
    delete this;
    return 0;
}
