#ifndef TARGET_EXTERNAL_APT_SOURCE_APT_APTOBJECT_APTOBJECT_H
#define TARGET_EXTERNAL_APT_SOURCE_APT_APTOBJECT_APTOBJECT_H

#include "common/base/e_standard_macros.h"
#include "target/external/apt/source/Apt/AptValue/AptValue_enums.h"
#include "target/external/apt/source/Apt/AptNativeHash.h"
#include "target/external/apt/include/apt/AptValue/AptValue.h"

class AptArray;
class AptNativeHash;
class AptValue;
class EAStringC;

class AptValueWithHash : public AptValueGC
{
public:
    virtual AptNativeHash* GetNativeHashVirtual();
    virtual bool ContainsNativeHashVirtual() const;
    virtual void DestroyGCPointers();
    virtual void RegisterReferences() const;
    AptValueWithHash(AptVirtualFunctionTable_Indices eType, int nHashSize) : AptValueGC(eType), mNativeHash(nHashSize)
    {
    }
    AptHashItem* GetFirstItem() { return mNativeHash.GetFirstItem(); }
    AptHashItem* GetNextItem(AptHashItem* pItem) { return mNativeHash.GetNextItem(pItem); }

protected:
    AptNativeHash mNativeHash;
};

class AptPrototype : public AptValueWithHash
{
public:
    AptPrototype() : AptValueWithHash(AptVFT_Prototype, AptNativeHash::DEFAULT_SIZE)
    {
        mp__constructor__ = NULL;
        SetAllowDelayedDeletion(false);
    }
    virtual AptValue* objectMemberLookup(AptValue* const pContext, const EAStringC* const pName) const
    {
        if (pName->Equal("__constructor__"))
        {
            return GetSuperConstructor();
        }
        return AptValue::objectMemberLookup(pContext, pName);
    }
    virtual bool objectMemberSet(AptValue* const pContext, const EAStringC* const pName, AptValue* const pValue)
    {
        if (pName->Equal("__constructor__"))
        {
            SetSuperConstructor(pValue);
            return true;
        }
        return AptValue::objectMemberSet(pContext, pName, pValue);
    }
    AptValue* GetSuperConstructor() const { return mp__constructor__; }

    void SetSuperConstructor(AptValue* pNew)
    {
        AptValue* pOldSuperConstructor = mp__constructor__;
        mp__constructor__ = pNew;
        if (pNew)
        {
            pNew->AddRef(APT_SOURCE_LOCATION(218));
        }
        if (pOldSuperConstructor)
        {
            pOldSuperConstructor->Release(APT_SOURCE_LOCATION(219));
        }
    }

    virtual void DestroyGCPointers();
    virtual void RegisterReferences() const;
    virtual ~AptPrototype() {}

private:
    AptValue* mp__constructor__;
};

class AptObject : public AptValueWithHash
{
public:
    AptObject(AptVirtualFunctionTable_Indices eType, int nHashSize) : AptValueWithHash(eType, nHashSize)
    {
        mnImplementedObjects = 0;
        mbHasClass = false;
        mbIsInMainInst = false;
    }
    virtual void setHasClass(int bHasClass) { mbHasClass = bHasClass != 0; }
    virtual int getHasClass() const { return mbHasClass; }
    void setInMainInst(int bInMainInst) { mbIsInMainInst = bInMainInst != 0; }
    int getInMainInst() const { return mbIsInMainInst; }
    void Set(const EAStringC* pKey, AptValue* pValue) { mNativeHash.Set(pKey, pValue); }
    AptValue* Lookup(const EAStringC* pKey) const { return mNativeHash.Lookup(pKey); }
    void Set__Proto__(AptValue* pValue) { mNativeHash.Set__Proto__(pValue); }
    void SetPrototype(AptValue* pValue) { mNativeHash.SetPrototype(pValue); }
    virtual AptValue* objectMemberLookup(AptValue*, const EAStringC* pName) const;
    virtual void DestroyGCPointers();
    virtual void RegisterReferences() const;
    void SetImplementedObjects(AptArray* paImplementedObjects, int nNumObjects);
    AptArray* GetImplementedObjects(int* pnNumObjects) const;
    bool DoesImplementObject(AptValue* pPrototype) const;
    virtual ~AptObject() {}

protected:
    unsigned int mnImplementedObjects : 8;
    unsigned int mbHasClass : 1;
    unsigned int mbIsInMainInst : 1;
};

#endif
