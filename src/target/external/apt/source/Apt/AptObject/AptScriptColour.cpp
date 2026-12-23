#include "target/external/apt/source/Apt/_Apt.h"
#include "target/external/apt/source/Apt/AptObject/AptScriptColour.h"
#include "target/external/apt/source/Apt/_Apt.inl"

AptNativeFunction* AptScriptColour::psMethod_setRGB = NULL;
AptNativeFunction* AptScriptColour::psMethod_getRGB = NULL;
AptNativeFunction* AptScriptColour::psMethod_getTransform = NULL;
AptNativeFunction* AptScriptColour::psMethod_setTransform = NULL;

AptScriptColour::AptScriptColour(AptValue* const pMovie) : AptObject(AptVFT_ScriptColour, AptNativeHash::DEFAULT_SIZE)
{
    // POTENTIAL RETAIL BUG: leaves pSprite unset for other characters
    if (pMovie->isCIH(false))
    {
        AptCIH* pCih = pMovie->c_cih(false);
        if (pCih->isSpriteInstBase(false) || pCih->isTextInst())
        {
            pSprite = pCih;
            pCih->AddRef(APT_SOURCE_LOCATION(57));
        }
    }
    else
    {
        pSprite = NULL;
    }
}

AptScriptColour::~AptScriptColour() {}

void AptScriptColour::CleanNativeFunctions()
{
    APT_RELEASE_NATIVE(psMethod_setRGB, 112);
    APT_RELEASE_NATIVE(psMethod_getRGB, 113);
    APT_RELEASE_NATIVE(psMethod_getTransform, 114);
    APT_RELEASE_NATIVE(psMethod_setTransform, 115);
}

AptValue* AptScriptColour::objectMemberLookup(AptValue* const, const AptNativeString* const pName) const
{
    if (pName->CompareNoCase(*StringPool::GetString(SC_setRGB)) == 0)
    {
        APT_NATIVE_METHOD(psMethod_setRGB, sMethod_setRGB, 141);
    }
    if (pName->CompareNoCase(*StringPool::GetString(SC_getRGB)) == 0)
    {
        APT_NATIVE_METHOD(psMethod_getRGB, sMethod_getRGB, 145);
    }
    if (pName->CompareNoCase(*StringPool::GetString(SC_getTransform)) == 0)
    {
        APT_NATIVE_METHOD(psMethod_getTransform, sMethod_getTransform, 149);
    }
    if (pName->CompareNoCase(*StringPool::GetString(SC_setTransform)) == 0)
    {
        APT_NATIVE_METHOD(psMethod_setTransform, sMethod_setTransform, 153);
    }

    return NULL;
}

AptValue* AptScriptColour::sMethod_setRGB(AptValue* pThis, int)
{
    AptValue* pParam = gAptActionInterpreter.stackAt(0);
    AptCIH* pSpr = pThis->c_scriptcolour()->pSprite;
    if (pSpr)
    {
        int nInt = pParam->toInteger();
        float r = (int)(nInt & kAptColourRedMask) >> kAptColourRedShift;
        float g = (int)(nInt & kAptColourGreenMask) >> kAptColourGreenShift;
        float b = (int)(nInt & kAptColourBlueMask);

        pSpr->setProceduralProperty(AptProceduralProperty_Red, r, false);
        pSpr->setProceduralProperty(AptProceduralProperty_Green, g, false);
        pSpr->setProceduralProperty(AptProceduralProperty_Blue, b, false);

        pSpr->cxform.scale[AptColourChannel_Red] = 0.0f;
        pSpr->cxform.scale[AptColourChannel_Green] = 0.0f;
        pSpr->cxform.scale[AptColourChannel_Blue] = 0.0f;
        pSpr->setASChanged(true);
    }

    return gpUndefinedValue;
}

AptValue* AptScriptColour::sMethod_getRGB(AptValue* pThis, int)
{
    AptCIH* pSpr = pThis->c_scriptcolour()->pSprite;
    if (pSpr)
    {
        int iTemp = 0;
        iTemp |= (int)pSpr->GetProceduralProperty(AptProceduralProperty_Red) << kAptColourRedShift;
        iTemp |= (int)pSpr->GetProceduralProperty(AptProceduralProperty_Green) << kAptColourGreenShift;
        iTemp |= (int)pSpr->GetProceduralProperty(AptProceduralProperty_Blue);
        return AptInteger::Create(iTemp);
    }
    return gpUndefinedValue;
}

AptValue* AptScriptColour::sMethod_getTransform(AptValue* pThis, int nArgs)
{
    if (nArgs > 0)
    {
        return gpUndefinedValue;
    }

    AptScriptColour* pTemp = pThis->c_scriptcolour();
    AptCIH* pSpr = pTemp->pSprite;
    if (pSpr->getIsDefined())
    {
        AptObject* pObject = new AptObject(AptVFT_Object, AptNativeHash::DEFAULT_SIZE);
        AptInteger* pRA = AptInteger::Create(100.0f * pSpr->cxform.scale[AptColourChannel_Red]);
        pObject->Set(StringPool::GetString(SC_ra), pRA);
        AptInteger* pGA = AptInteger::Create(100.0f * pSpr->cxform.scale[AptColourChannel_Green]);
        pObject->Set(StringPool::GetString(SC_ga), pGA);
        AptInteger* pBA = AptInteger::Create(100.0f * pSpr->cxform.scale[AptColourChannel_Blue]);
        pObject->Set(StringPool::GetString(SC_ba), pBA);
        AptInteger* pAA = AptInteger::Create(100.0f * pSpr->cxform.scale[AptColourChannel_Alpha]);
        pObject->Set(StringPool::GetString(SC_aa), pAA);

        AptInteger* pRB = AptInteger::Create(255.0f * pSpr->cxform.translate[AptColourChannel_Red]);
        pObject->Set(StringPool::GetString(SC_rb), pRB);
        AptInteger* pGB = AptInteger::Create(255.0f * pSpr->cxform.translate[AptColourChannel_Green]);
        pObject->Set(StringPool::GetString(SC_gb), pGB);
        AptInteger* pBB = AptInteger::Create(255.0f * pSpr->cxform.translate[AptColourChannel_Blue]);
        pObject->Set(StringPool::GetString(SC_bb), pBB);
        AptInteger* pAB = AptInteger::Create(255.0f * pSpr->cxform.translate[AptColourChannel_Alpha]);
        pObject->Set(StringPool::GetString(SC_ab), pAB);

        return pObject;
    }

    return gpUndefinedValue;
}

AptValue* AptScriptColour::sMethod_setTransform(AptValue* pThis, int nArgs)
{
    if (nArgs <= 0)
    {
        return gpUndefinedValue;
    }

    AptValue* pParam = gAptActionInterpreter.stackAt(0);
    AptScriptColour* pTemp = pThis->c_scriptcolour();
    AptCIH* pSpr = pTemp->pSprite;
    if (pSpr->isUndefined())
    {
        return gpUndefinedValue;
    }

    if (pParam->getIsDefined() && pParam->isObject())
    {
        AptObject* pObject = pParam->c_object();
        AptValue* pRA = pObject->Lookup(StringPool::GetString(SC_ra));
        if (pRA)
        {
            pSpr->cxform.scale[AptColourChannel_Red] = pRA->toInteger() / 100.0f;
        }
        AptValue* pRB = pObject->Lookup(StringPool::GetString(SC_rb));
        if (pRB)
        {
            pSpr->cxform.translate[AptColourChannel_Red] = pRB->toInteger() / 255.0f;
        }

        AptValue* pGA = pObject->Lookup(StringPool::GetString(SC_ga));
        if (pGA)
        {
            pSpr->cxform.scale[AptColourChannel_Green] = pGA->toInteger() / 100.0f;
        }
        AptValue* pGB = pObject->Lookup(StringPool::GetString(SC_gb));
        if (pGB)
        {
            pSpr->cxform.translate[AptColourChannel_Green] = pGB->toInteger() / 255.0f;
        }

        AptValue* pBA = pObject->Lookup(StringPool::GetString(SC_ba));
        if (pBA)
        {
            pSpr->cxform.scale[AptColourChannel_Blue] = pBA->toInteger() / 100.0f;
        }
        AptValue* pBB = pObject->Lookup(StringPool::GetString(SC_bb));
        if (pBB)
        {
            pSpr->cxform.translate[AptColourChannel_Blue] = pBB->toInteger() / 255.0f;
        }

        AptValue* pAA = pObject->Lookup(StringPool::GetString(SC_aa));
        if (pAA)
        {
            pSpr->cxform.scale[AptColourChannel_Alpha] = pAA->toInteger() / 100.0f;
        }
        AptValue* pAB = pObject->Lookup(StringPool::GetString(SC_ab));
        if (pAB)
        {
            pSpr->cxform.translate[AptColourChannel_Alpha] = pAB->toInteger() / 255.0f;
        }
    }

    return gpUndefinedValue;
}

void AptScriptColour::RegisterReferences() const
{
    AptObject::RegisterReferences();
    if (pSprite)
    {
        AptValue::sReferenceRegistrationCb(this, pSprite, "CIH");
    }
}

void AptScriptColour::DestroyGCPointers()
{
    if (pSprite)
    {
        pSprite->Release(APT_SOURCE_LOCATION(342));
    }
    pSprite = NULL;
    AptObject::DestroyGCPointers();
}
