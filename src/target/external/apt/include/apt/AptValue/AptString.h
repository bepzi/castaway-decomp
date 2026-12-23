#ifndef TARGET_EXTERNAL_APT_INCLUDE_APT_APTVALUE_APTSTRING_H
#define TARGET_EXTERNAL_APT_INCLUDE_APT_APTVALUE_APTSTRING_H

#include <stddef.h>
#include "target/external/apt/include/apt/DogmaAllocator.h"

#include "target/external/apt/include/apt/AptValue/AptValue.h"
#include "target/external/apt/source/Apt/string/EAString.h"

class AptNativeFunction;
class AptValue;
class EAStringC;

class AptString : public AptValueNoGC
{
public:
    static const int kMaxPooledSize = 33;

    virtual void ForceDelete();
    virtual AptValue* objectMemberLookup(AptValue* pContext, const AptNativeString* pName) const;
    virtual void DeleteThis();
    virtual ~AptString();

    void cpy(const EAStringC* pStr) { str = *pStr; }
    void cpy(const char* pStr) { str = EAStringC(pStr); }
    void cat(const EAStringC* pStr) { str += *pStr; }
    void cat(const char* pStr) { str += pStr; }

    void* operator new(size_t nSize) { return gpNonGCPoolManager->Allocate(nSize); }
    static AptString* Create();

    EAStringC* GetInternalString() { return &str; }
    AptString();
    AptString(const char* szValue);

    static void CleanNativeFunctions();
    static AptValue* sMethod_charAt(AptValue* pThis, int);
    static AptValue* sMethod_charCodeAt(AptValue* pThis, int);
    static AptValue* sMethod_concat(AptValue* pThis, int nParams);
    static AptValue* sMethod_fromCharCode(AptValue*, int nParams);
    static AptValue* sMethod_indexOf(AptValue* pThis, int nParams);
    static AptValue* sMethod_lastIndexOf(AptValue*, int);
    static AptValue* sMethod_slice(AptValue* pThis, int nParams);
    static AptValue* sMethod_split(AptValue* pThis, int nParams);
    static AptValue* sMethod_substr(AptValue* pThis, int nParams);
    static AptValue* sMethod_substring(AptValue* pThis, int nParams);
    static AptValue* sMethod_toLowerCase(AptValue* pThis, int);
    static AptValue* sMethod_toUpperCase(AptValue* pThis, int);

    void Format(const char* szFormat, ...);
    static AptString* Create(const char* szValue);

    void operator delete(void* p, size_t nSize) { gpNonGCPoolManager->Deallocate(p, nSize); }
    void* operator new[](size_t nSize) { return AptNonGCAllocSaveSize(nSize); }
    void operator delete[](void* p) { AptNonGCFreeSavedSize(p); }
    void Destroy();

    void SetNext(AptString* pNext) { mpNext = pNext; }
    AptString* GetNext() const { return mpNext; }

    EAStringC str;
    AptString* mpNext;

    static AptNativeFunction* psMethod_charAt;
    static AptNativeFunction* psMethod_charCodeAt;
    static AptNativeFunction* psMethod_concat;
    static AptNativeFunction* psMethod_fromCharCode;
    static AptNativeFunction* psMethod_indexOf;
    static AptNativeFunction* psMethod_lastIndexOf;
    static AptNativeFunction* psMethod_slice;
    static AptNativeFunction* psMethod_split;
    static AptNativeFunction* psMethod_substr;
    static AptNativeFunction* psMethod_substring;
    static AptNativeFunction* psMethod_toLowerCase;
    static AptNativeFunction* psMethod_toUpperCase;
};

#endif
