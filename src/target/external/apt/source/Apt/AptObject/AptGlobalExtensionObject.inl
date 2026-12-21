#ifndef TARGET_EXTERNAL_APT_SOURCE_APT_APTOBJECT_APTGLOBALEXTENSIONOBJECT_INL
#define TARGET_EXTERNAL_APT_SOURCE_APT_APTOBJECT_APTGLOBALEXTENSIONOBJECT_INL

#include "target/external/apt/source/Apt/AptObject/AptGlobalExtensionObject.h"

inline AptValue* AptGlobalExtensionObject::Lookup(const EAStringC* pKey) { return mNativeHash.Lookup(pKey); }

#endif
