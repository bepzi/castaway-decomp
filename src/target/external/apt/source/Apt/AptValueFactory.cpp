#include "target/external/apt/source/Apt/_Apt.h"
#include "target/external/apt/source/Apt/AptValueFactory.h"
#include "target/external/apt/source/Apt/_Apt.inl"

AptValue* AptValueFactory::CreateString(const char* szValue)
{
    AptValue* pValue = AptString::Create(szValue);
    return pValue;
}

AptValue* AptValueFactory::CreateString() { return AptString::Create(); }

AptValue* AptValueFactory::CreateUndefined() { return gpUndefinedValue; }
