#ifndef TARGET_EXTERNAL_APT_SOURCE_APT_APTOBJECT_APTGLOBALOBJECT_INL
#define TARGET_EXTERNAL_APT_SOURCE_APT_APTOBJECT_APTGLOBALOBJECT_INL

#include "target/external/apt/source/Apt/AptObject/AptGlobalObject.h"

inline void AptGlobal::Set(const EAStringC* pKey, AptValue* pValue) { mNativeHash.Set(pKey, pValue); }

inline AptValue* AptGlobal::Lookup(const EAStringC* pKey) const { return mNativeHash.Lookup(pKey); }

#endif
