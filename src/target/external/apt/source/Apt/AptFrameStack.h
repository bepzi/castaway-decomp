#ifndef TARGET_EXTERNAL_APT_SOURCE_APT_APTFRAMESTACK_H
#define TARGET_EXTERNAL_APT_SOURCE_APT_APTFRAMESTACK_H

#include "common/base/e_standard_macros.h"
#include "target/external/apt/source/Apt/AptObject/AptObject.h"

class AptValue;
class EAStringC;

class AptFrameStack : public AptValueWithHash
{
public:
    AptFrameStack(AptFrameStack* pParentScope) : AptValueWithHash(AptVFT_FrameStack, 4)
    {
        mpParentScope = pParentScope;
        if (pParentScope)
        {
            pParentScope->AddRef(__PRETTY_FUNCTION__, __FILE__, SOURCE_LINE(48));
        }
    }
    AptFrameStack(AptFrameStack* pParentScope, int nHashSize) : AptValueWithHash(AptVFT_FrameStack, nHashSize)
    {
        mpParentScope = pParentScope;
        if (pParentScope)
        {
            pParentScope->AddRef(__PRETTY_FUNCTION__, __FILE__, SOURCE_LINE(56));
        }
    }
    bool ExistsInLocalScope(EAStringC* pVarName) { return mNativeHash.Lookup(pVarName) != NULL; }
    void SetInLocalScope(EAStringC* pVarName, AptValue* pValue) { mNativeHash.Set(pVarName, pValue); }
    virtual void DestroyGCPointers()
    {
        if (mpParentScope)
        {
            mpParentScope->Release(__PRETTY_FUNCTION__, __FILE__, SOURCE_LINE(133));
        }
        AptValueWithHash::DestroyGCPointers();
    }
    virtual void RegisterReferences() const
    {
        if (mpParentScope)
        {
            AptValue::sReferenceRegistrationCb((AptValue*)this, mpParentScope, "ParentScope");
        }
        AptValueWithHash::RegisterReferences();
    }
    virtual ~AptFrameStack() {}
    bool SetWhereExistsInScopeChain(EAStringC* pVarName, AptValue* pValue)
    {
        for (AptFrameStack* pF = this; pF; pF = pF->mpParentScope)
        {
            if (pF->mNativeHash.Lookup(pVarName))
            {
                pF->mNativeHash.Set(pVarName, pValue);
                return true;
            }
        }
        return false;
    }
    AptValue* GetInScopeChain(EAStringC* pVarName)
    {
        for (AptFrameStack* pF = this; pF; pF = pF->mpParentScope)
        {
            AptValue* pValue = pF->mNativeHash.Lookup(pVarName);
            if (pValue)
            {
                return pValue;
            }
        }
        return NULL;
    }

protected:
    AptFrameStack* mpParentScope;
};

#endif
