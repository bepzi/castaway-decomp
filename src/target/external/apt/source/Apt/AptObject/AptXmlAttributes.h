#ifndef TARGET_EXTERNAL_APT_SOURCE_APT_APTOBJECT_APTXMLATTRIBUTES_H
#define TARGET_EXTERNAL_APT_SOURCE_APT_APTOBJECT_APTXMLATTRIBUTES_H

#include <stddef.h>
#include "target/external/apt/source/Apt/AptValue/AptValue_enums.h"
#include "target/external/apt/source/Apt/AptObject/AptObject.h"

class AptValue;
class EAStringC;
class IAptXmlNode;

class AptXmlAttributes : public AptObject
{
public:
    virtual bool objectMemberSet(AptValue* pContext, const EAStringC* pName, AptValue* pValue);
    virtual void PreDestroy();
    virtual ~AptXmlAttributes();
    AptXmlAttributes(AptVirtualFunctionTable_Indices eType, IAptXmlNode* pIXmlNodeParam);
    void operator delete(void* p, size_t nSize) { gpGCPoolManager->DeallocateAptValueGC((AptValueGC*)p, nSize); }
    void* operator new(size_t nSize) { return gpGCPoolManager->AllocateAptValueGC(nSize); }

    IAptXmlNode* pIXmlNode;
};

#endif
