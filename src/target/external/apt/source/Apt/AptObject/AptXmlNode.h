#ifndef TARGET_EXTERNAL_APT_SOURCE_APT_APTOBJECT_APTXMLNODE_H
#define TARGET_EXTERNAL_APT_SOURCE_APT_APTOBJECT_APTXMLNODE_H

#include <stddef.h>
#include "target/external/apt/source/Apt/AptValue/AptValue_enums.h"
#include "target/external/apt/source/Apt/AptObject/AptObject.h"

class AptArray;
class AptNativeFunction;
class AptValue;
class EAStringC;
class IAptXmlNode;

class AptXmlNode : public AptObject
{
public:
    virtual AptValue* objectMemberLookup(AptValue* pContext, const AptNativeString* pName) const;
    virtual bool objectMemberSet(AptValue* pContext, const EAStringC* pName, AptValue* pValue);
    virtual void PreDestroy();
    virtual ~AptXmlNode();
    void* operator new(size_t nSize) { return gpGCPoolManager->AllocateAptValueGC(nSize); }
    void operator delete(void* p, size_t nSize) { gpGCPoolManager->DeallocateAptValueGC((AptValueGC*)p, nSize); }
    AptXmlNode(AptVirtualFunctionTable_Indices eType, IAptXmlNode* pIXmlNodeParam);
    static void CleanNativeFunctions();
    static AptValue* sMethod_appendChild(AptValue*, int);
    static AptValue* sMethod_cloneNode(AptValue*, int);
    static AptValue* sMethod_hasChildNodes(AptValue* pThis, int);
    static AptValue* sMethod_insertBefore(AptValue*, int);
    static AptValue* sMethod_removeNode(AptValue*, int);
    static AptValue* sMethod_toString(AptValue* pThis, int);

    IAptXmlNode* pIXmlNode;
    AptArray* paChildNodes;

    static AptNativeFunction* psMethod_appendChild;
    static AptNativeFunction* psMethod_cloneNode;
    static AptNativeFunction* psMethod_hasChildNodes;
    static AptNativeFunction* psMethod_insertBefore;
    static AptNativeFunction* psMethod_removeNode;
    static AptNativeFunction* psMethod_toString;
};

#endif
