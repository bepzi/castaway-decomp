#include "target/external/apt/source/Apt/_Apt.h"
#include "target/external/apt/source/Apt/_Apt.inl"

AptGlobal* gpGlobalGlobalObject = NULL;

AptValue* AptGlobal::objectMemberLookup(AptValue*, const EAStringC* const pName) const
{
    AptValue* pValue = gpGlobalExtensionObject->Lookup(pName);
    if (pValue && !pValue->isUndefined())
    {
        return pValue;
    }
    return gpGlobalGlobalObject->Lookup(pName);
}

bool AptGlobal::objectMemberSet(AptValue*, const EAStringC* const pName, AptValue* const pValue)
{
    if (gpGlobalExtensionObject->Lookup(pName))
    {
        return true;
    }
    Set(pName, pValue);
    return true;
}
