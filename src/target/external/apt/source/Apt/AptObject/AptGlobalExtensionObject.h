#ifndef TARGET_EXTERNAL_APT_SOURCE_APT_APTOBJECT_APTGLOBALEXTENSIONOBJECT_H
#define TARGET_EXTERNAL_APT_SOURCE_APT_APTOBJECT_APTGLOBALEXTENSIONOBJECT_H

#include "target/external/apt/source/Apt/AptObject/AptObject.h"

class AptGlobalExtensionObject;
class AptValue;
class EAStringC;

class AptGlobalExtensionObject : public AptObject
{
public:
    virtual ~AptGlobalExtensionObject() {}
    AptValue* Lookup(const EAStringC* pKey);
    AptGlobalExtensionObject() : AptObject(AptVFT_GlobalExtension, AptNativeHash::DEFAULT_SIZE) { setGCRoot(1); }
};

extern AptGlobalExtensionObject* gpGlobalExtensionObject;

#endif
