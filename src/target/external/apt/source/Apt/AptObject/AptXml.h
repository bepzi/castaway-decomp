#ifndef TARGET_EXTERNAL_APT_SOURCE_APT_APTOBJECT_APTXML_H
#define TARGET_EXTERNAL_APT_SOURCE_APT_APTOBJECT_APTXML_H

#include "target/external/apt/source/Apt/AptObject/AptXmlNode.h"
#include "target/external/apt/source/Apt/AptObject/AptNativeFunction.h"
#include "target/external/apt/include/apt/AptValue/AptValue.h"
#include "target/external/apt/source/Apt/AptObject/AptXmlNode.h"

class AptNativeFunction;
class AptValue;
class EAStringC;

class AptXml : public AptXmlNode
{
public:
    virtual AptValue* objectMemberLookup(AptValue* pContext, const AptNativeString* pName) const;
    virtual void PreDestroy();
    virtual ~AptXml();
    static void CleanNativeFunctions();
    AptXml(AptValue* pszSource);
    static AptValue* sMethod_getBytesTotal(AptValue* pThis, int);
    static AptValue* sMethod_getBytesLoaded(AptValue* pThis, int);
    static AptValue* sMethod_load(AptValue* pThis, int nArgs);
    static AptValue* sMethod_parseXml(AptValue* pThis, int nArgs);

    static AptNativeFunction* psMethod_getBytesTotal;
    static AptNativeFunction* psMethod_getBytesLoaded;
    static AptNativeFunction* psMethod_load;
    static AptNativeFunction* psMethod_parseXml;
};

#endif
