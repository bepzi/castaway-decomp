#include "target/external/apt/source/Apt/AptObject/AptXmlAttributes.h"
#include "target/external/apt/source/Apt/AptValue/AptValue.inl"
#include "target/game/AptXmlInterfaces.h"
#include "target/external/apt/source/Apt/_Apt.h"
#include "target/external/apt/include/apt/AptValue/AptString.h"
#include "target/external/apt/source/Apt/string/EAString.inl"

AptXmlAttributes::~AptXmlAttributes() { pIXmlNode = NULL; }

AptXmlAttributes::AptXmlAttributes(AptVirtualFunctionTable_Indices eType, IAptXmlNode* pIXmlNodeParam)
    : AptObject(eType, 8)
{ pIXmlNode = pIXmlNodeParam; }

void AptXmlAttributes::PreDestroy() { pIXmlNode = NULL; }

bool AptXmlAttributes::objectMemberSet(AptValue* const pContext, const EAStringC* const pName, AptValue* const pValue)
{
    if (pContext->isXmlAttributes())
    {
        AptXmlAttributes* pXmlAttrib = pContext->c_xmlattributes();
        if (pValue->isString())
        {
            pXmlAttrib->pIXmlNode->setAttribute(pName->c_str(), pValue->c_string()->GetInternalString()->c_str());
        }
    }
    return true;
}
