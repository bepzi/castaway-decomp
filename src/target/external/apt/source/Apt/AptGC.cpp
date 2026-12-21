#include "target/external/apt/source/Apt/AptGC.h"
#include "target/external/apt/source/Apt/AptValue/AptValue.inl"
#include "target/external/apt/include/apt/AptValue/AptValue.h"
#include "target/external/apt/source/Apt/string/StringPool.inl"
#include "target/external/apt/source/Apt/AptValue/AptFloat.inl"
#include "target/external/apt/source/Apt/AptValue/AptInteger.inl"
#include "target/external/apt/source/Apt/AptValue/AptBoolean.inl"
#include "target/external/apt/source/Apt/AptValue/AptValueVector.inl"
#include "target/external/apt/include/apt/AptValueGCAllocator.h"
#include "target/external/apt/source/Apt/string/EAString.inl"
#include "target/external/apt/source/Apt/_Apt.h"


void AptGC::Initialize() {}

void AptGC::sReferenceRegistrationCb(const AptValue*, AptValue* pToRef, const char*)
{
    if (!pToRef->getGCMark())
    {
        pToRef->setGCMark(true);
        pToRef->RegisterReferences();
    }
}

void AptGC::CleanUnreachable()
{
    gpValuesToRelease->ReleaseValues();
    AptValue* pObject = gpGCPoolManager->GetFirstAptValue();
    void (*pOldValue)(AptValue*, AptValue*, char*) = AptValue::sReferenceRegistrationCb;
    AptValue::sReferenceRegistrationCb = (void (*)(AptValue*, AptValue*, char*))sReferenceRegistrationCb;
    while (pObject)
    {
        if (pObject->getGCRoot())
        {
            if (!pObject->getGCMark())
            {
                if (!pObject->getGCMark())
                {
                    pObject->setGCMark(true);
                    pObject->RegisterReferences();
                }
            }
        }
        pObject = gpGCPoolManager->GetNextAptValue(pObject);
    }
    AptRegisterGlobalReferences();
    AptValue::sReferenceRegistrationCb = pOldValue;
    {
        AptValue* pObject = gpGCPoolManager->GetFirstAptValue();
        bool bOldVal = AptValue::sbSuspendRefcountDeletions;
        AptValue::sbSuspendRefcountDeletions = true;
        while (pObject)
        {
            if (!pObject->getGCMark())
            {
                pObject->PreDestroy();
                pObject->DestroyGCPointers();
            }
            pObject = gpGCPoolManager->GetNextAptValue(pObject);
        }
        AptValue::sbSuspendRefcountDeletions = bOldVal;
    }
    {
        AptValue* pObject = gpGCPoolManager->GetFirstAptValue();
        while (pObject)
        {
            if (!pObject->getGCMark())
            {
                pObject->DeleteThis();
                pObject = gpGCPoolManager->GetNextAptValue(pObject);
            }
            else
            {
                pObject->setGCMark(false);
                pObject = gpGCPoolManager->GetNextAptValue(pObject);
            }
        }
    }
    gpValuesToRelease->ReleaseValues();
    AptBoolean::ClearPool();
    AptInteger::ClearPool();
    AptFloat::ClearPool();
    StringPool::ClearTemporaryPool();
}

void AptGC::CleanAll()
{
    gpValuesToRelease->ReleaseValues();
    AptValue* pObject = gpGCPoolManager->GetFirstAptValue();
    bool bOldVal = AptValue::sbSuspendRefcountDeletions;
    AptValue::sbSuspendRefcountDeletions = true;
    while (pObject)
    {
        pObject->PreDestroy();
        pObject->DestroyGCPointers();
        pObject = gpGCPoolManager->GetNextAptValue(pObject);
    }
    AptValue::sbSuspendRefcountDeletions = bOldVal;
    gpValuesToRelease->ReleaseValues();
    pObject = gpGCPoolManager->GetFirstAptValue();
    while (pObject)
    {
        pObject->DeleteThis();
        pObject = gpGCPoolManager->GetNextAptValue(pObject);
    }
    gpValuesToRelease->ReleaseValues();
    AptBoolean::ClearPool();
    AptInteger::ClearPool();
    AptFloat::ClearPool();
    StringPool::ClearTemporaryPool();
}
