#include "target/game/simulator/core/floatconstants.h"
#include "target/game/simulator/objectdata/floatconstantsimpl.h"
#include "target/game/simulator/objectdata/floatconstantitem.h"
#include "target/game/simulator/core/tfindres.h"
#include "target/game/simulator/core/objectfolder.h"
#include "target/game/simulator/core/globs.h"
#include "target/game/simulator/core/resfile.h"
#include <string.h>

FloatConstantsQuickData* FloatConstantsQuickData::CreateInstance() { return new FloatConstantsQuickData; }

FloatConstants* FloatConstants::CreateInstance() { return new FloatConstantsQuickData; }

void FloatConstantsQuickData::DestroyInstance(FloatConstantsQuickData* p) { delete p; }

void FloatConstants::DestroyInstance(FloatConstants* p) { delete p; }

FloatConstantsQuickData::FloatConstantsQuickData() : mDataID(0xFFFFFFFF, 0)
{
    m_pData = NULL;
    mRefCount = 0;
}

FloatConstantsQuickData::~FloatConstantsQuickData() { m_pData = NULL; }

float FloatConstantsQuickData::Get(const char* name, float defaultValue, bool)
{
    if (m_pData)
    {
        for (const FloatConstantItem* i = m_pData->begin(); i != m_pData->end(); i++)
        {
            if (strcmp(i->fName, name) == 0)
            {
                return i->fValue;
            }
        }
    }

    return defaultValue;
}

bool FloatConstantsQuickData::Has(const char* name)
{
    bool result = false;
    if (m_pData)
    {
        const FloatConstantItem* item = findItem(m_pData->begin(), m_pData->end(), name);
        if (item)
        {
            result = true;
        }
    }

    return result;
}

int FloatConstantsQuickData::Load(unsigned int fileID, short id)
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

int FloatConstantsQuickData::Load(iResFile* pFile, short id)
{
    if (pFile)
    {
        const ResFile* pResFile = pFile->GetResFileData();
        if (pResFile)
        {
            m_pData = FindRes(pResFile->FCNS.begin(), pResFile->FCNS.end(), id);
            return 0;
        }
    }
    return kResErrResourceNotFound;
}

const FloatConstantItem* FloatConstantsQuickData::findItem(const FloatConstantItem* begin,
                                                           const FloatConstantItem* end,
                                                           const char* name)
{
    int iCmp = end - begin;
    if (iCmp <= 0)
    {
        return NULL;
    }

    if (iCmp == 1)
    {
        if (strcmp(begin->fName, name) == 0)
        {
            return begin;
        }

        return NULL;
    }

    const FloatConstantItem* middle = begin + iCmp / 2;
    iCmp = strcmp(name, middle->fName);
    if (iCmp == 0)
    {
        return middle;
    }
    if (iCmp > 0)
    {
        return findItem(middle + 1, end, name);
    }

    return findItem(begin, middle, name);
}

ObjectDataID FloatConstantsQuickData::GetDataID() const { return mDataID; }

bool FloatConstantsQuickData::LoadFromDataID(const ObjectDataID& id)
{
    short resID = id.GetResourceID();
    return Load(id.GetNamespaceID(), resID) == 0;
}

bool FloatConstantsQuickData::SaveDataByID(const ObjectDataID&) { return false; }

bool FloatConstantsQuickData::QueryInterface(unsigned int riid, void** ppvObject)
{
    if (ppvObject == NULL)
    {
        return false;
    }

    switch (riid)
    {
        case kIID_FloatConstants:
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

tObjectDataType FloatConstantsQuickData::GetDataSourceType() const { return kObjectDataTypeQuickData; }

unsigned int FloatConstantsQuickData::AddRef() { return ++mRefCount; }

unsigned int FloatConstantsQuickData::Release()
{
    if (--mRefCount != 0)
    {
        return mRefCount;
    }

    delete this;
    return 0;
}
