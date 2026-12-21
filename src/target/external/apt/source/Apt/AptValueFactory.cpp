#include "target/external/apt/source/Apt/AptValueFactory.h"

#include "target/external/apt/include/apt/AptValue/AptString.h"

AptValue* AptValueFactory::CreateString(const char* szValue) { return AptString::Create(szValue); }
