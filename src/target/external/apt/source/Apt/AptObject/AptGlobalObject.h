#ifndef TARGET_EXTERNAL_APT_SOURCE_APT_APTOBJECT_APTGLOBALOBJECT_H
#define TARGET_EXTERNAL_APT_SOURCE_APT_APTOBJECT_APTGLOBALOBJECT_H

#include "target/external/apt/source/Apt/AptObject/AptObject.h"

class AptValue;
class EAStringC;

class AptGlobal : public AptObject
{
public:
    virtual AptValue* objectMemberLookup(AptValue*, const EAStringC* pName) const;
    virtual bool objectMemberSet(AptValue*, const EAStringC* pName, AptValue* pValue);
    virtual ~AptGlobal() {}
    AptValue* Lookup(const EAStringC* pKey) const;
    void Set(const EAStringC* pKey, AptValue* pValue);
    AptGlobal() : AptObject(AptVFT_Global, 0xB) { setGCRoot(1); }
};

extern AptGlobal* gpGlobalGlobalObject;

#endif
