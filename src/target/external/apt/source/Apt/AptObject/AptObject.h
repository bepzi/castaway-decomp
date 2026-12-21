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

protected:
    AptNativeHash mNativeHash;
};

class AptPrototype : public AptValueWithHash
{
public:
    virtual AptValue* objectMemberLookup(AptValue* pContext, const EAStringC* pName) const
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
    virtual void DestroyGCPointers();
    virtual void RegisterReferences() const;
    virtual ~AptPrototype() {}
    AptPrototype() : AptValueWithHash(AptVFT_Prototype, 8)
    {
        mp__constructor__ = NULL;
        SetAllowDelayedDeletion(false);
    }
    AptValue* GetSuperConstructor() const { return mp__constructor__; }

    void SetSuperConstructor(AptValue* pNew)
    {
        AptValue* pOldSuperConstructor = mp__constructor__;
        mp__constructor__ = pNew;
        if (pNew)
        {
            pNew->AddRef(__PRETTY_FUNCTION__, __FILE__, SOURCE_LINE(218));
        }
        if (pOldSuperConstructor)
        {
            pOldSuperConstructor->Release(__PRETTY_FUNCTION__, __FILE__, SOURCE_LINE(219));
        }
    }

private:
    AptValue* mp__constructor__;
};

class AptObject : public AptValueWithHash
{
public:
    virtual int getHasClass() const { return mbHasClass; }
    virtual void setHasClass(int bHasClass) { mbHasClass = bHasClass != 0; }
    virtual AptValue* objectMemberLookup(AptValue*, const EAStringC* pName) const;
    virtual void DestroyGCPointers();
    virtual void RegisterReferences() const;
    virtual ~AptObject() {}
    AptObject(AptVirtualFunctionTable_Indices eType, int nHashSize) : AptValueWithHash(eType, nHashSize)
    {
        mnImplementedObjects = 0;
        mbHasClass = 0;
        mbIsInMainInst = 0;
    }
    void setInMainInst(int bInMainInst) { mbIsInMainInst = bInMainInst != 0; }
    int getInMainInst() const { return mbIsInMainInst; }
    void Set(const EAStringC* pKey, AptValue* pValue) { mNativeHash.Set(pKey, pValue); }
    void Set__Proto__(AptValue* pValue) { mNativeHash.Set__Proto__(pValue); }
    AptValue* Lookup(const EAStringC* pKey) const { return mNativeHash.Lookup(pKey); }
    void SetImplementedObjects(AptArray* paImplementedObjects, int nNumObjects);
    AptArray* GetImplementedObjects(int* pnNumObjects) const;
    bool DoesImplementObject(AptValue* pPrototype) const;

protected:
    unsigned int mnImplementedObjects : 8;
    unsigned int mbHasClass : 1;
    unsigned int mbIsInMainInst : 1;
};

#endif
