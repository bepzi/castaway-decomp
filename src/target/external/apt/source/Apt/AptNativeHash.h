#ifndef TARGET_EXTERNAL_APT_SOURCE_APT_APTNATIVEHASH_H
#define TARGET_EXTERNAL_APT_SOURCE_APT_APTNATIVEHASH_H

#include <stddef.h>
#include "common/base/e_standard_macros.h"
#include "target/external/apt/include/apt/DogmaAllocator.h"

#include "target/external/apt/source/Apt/apthashitem.h"
#include "target/external/apt/include/apt/AptValue/AptValue.h"

struct AptHashItem;
class AptValue;
class EAStringC;

class AptNativeHash
{
public:
    int GetHashSize() { return mnTotalSize; }
    AptValue* GetPrototype() const { return mpPrototype; }
    AptValue* Get__Proto__() const { return mp__proto__; }
    void Set__Proto__(AptValue* const pValue)
    {
        if (pValue)
        {
            pValue->AddRef(__PRETTY_FUNCTION__, __FILE__, SOURCE_LINE(80));
        }
        if (mp__proto__)
        {
            mp__proto__->Release(__PRETTY_FUNCTION__, __FILE__, SOURCE_LINE(81));
        }
        mp__proto__ = pValue;
    }
    void Unset__Proto__()
    {
        if (mp__proto__)
        {
            mp__proto__->Release(__PRETTY_FUNCTION__, __FILE__, SOURCE_LINE(89));
            mp__proto__ = NULL;
        }
    }
    void SetPrototype(AptValue* const pValue)
    {
        if (pValue)
        {
            pValue->AddRef(__PRETTY_FUNCTION__, __FILE__, SOURCE_LINE(102));
        }
        if (mpPrototype)
        {
            mpPrototype->Release(__PRETTY_FUNCTION__, __FILE__, SOURCE_LINE(103));
        }
        mpPrototype = pValue;
    }
    void UnsetPrototype()
    {
        if (mpPrototype)
        {
            mpPrototype->Release(__PRETTY_FUNCTION__, __FILE__, SOURCE_LINE(111));
            mpPrototype = NULL;
        }
    }
    bool IsEmpty() const { return mpData == NULL; }
    void SetEventHandler(int nMask) { nEventHandlers |= nMask; }
    void RemoveEventHandler(int nMask) { nEventHandlers &= ~nMask; }
    int HasEventHandler(int nMask) { return nEventHandlers & nMask; }
    void SetAt(const int nIndex, AptValue* const pValue)
    {
        AptValue* pOldValue = mpData[nIndex].mValue;
        pValue->AddRef(__PRETTY_FUNCTION__, __FILE__, SOURCE_LINE(170));
        if (pOldValue)
        {
            pOldValue->Release(__PRETTY_FUNCTION__, __FILE__, SOURCE_LINE(171));
        }
        mpData[nIndex].mValue = pValue;
    }
    static void SetAt(AptHashItem* const pHashItem, AptValue* const pValue)
    {
        AptValue* pOld = pHashItem->mValue;
        pValue->AddRef(__PRETTY_FUNCTION__, __FILE__, SOURCE_LINE(180));
        if (pOld)
        {
            pOld->Release(__PRETTY_FUNCTION__, __FILE__, SOURCE_LINE(181));
        }
        pHashItem->mValue = pValue;
    }
    void OverwriteAt(const int nIndex, AptValue* pValue)
    {
        pValue->AddRef(__PRETTY_FUNCTION__, __FILE__, SOURCE_LINE(190));
        mpData[nIndex].mValue = pValue;
    }
    static void OverwriteAt(AptHashItem* const pHashItem, AptValue* pValue)
    {
        pValue->AddRef(__PRETTY_FUNCTION__, __FILE__, SOURCE_LINE(199));
        pHashItem->mValue = pValue;
    }
    static void UnsetAt(AptHashItem* const pHashItem)
    {
        pHashItem->mValue->Release(__PRETTY_FUNCTION__, __FILE__, SOURCE_LINE(207));
        pHashItem->mValue = NULL;
    }
    void* operator new(size_t nSize) { return gpNonGCPoolManager->Allocate(nSize); }
    AptNativeHash(int nSize);
    ~AptNativeHash();
    void DestroyGCPointers();
    void Set(const EAStringC* pKey, AptValue* pValue);
    void Unset(const EAStringC* pKey);
    AptValue* Lookup(const EAStringC* pKey) const;
    AptHashItem* GetFirstItem();
    AptHashItem* GetNextItem(AptHashItem* pItem);
    void FirstAllocation();
    void Expand();
    void HashSet(const EAStringC* pKey, AptValue* pValue);
    AptHashItem* HashFindKey(const EAStringC* pKey) const;
    void UpdateObjectMethods(AptValue* pObject, const EAStringC* pVar, int bRemove);
    void RegisterReferences(const AptValue* pFromRef) const;
    void operator delete(void* p, size_t nSize) { gpNonGCPoolManager->Deallocate(p, nSize); }

    int mnTotalSize;
    AptHashItem* mpData;
    AptValue* mp__proto__;
    AptValue* mpPrototype;
    unsigned int nEventHandlers;

    static int NUM_PROBES;
};

#endif
