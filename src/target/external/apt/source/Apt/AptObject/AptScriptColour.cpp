#include "target/external/apt/source/Apt/AptObject/AptScriptColour.h"
#include "target/external/apt/source/Apt/AptValue/AptValue.inl"
#include "target/external/apt/source/Apt/AptObject/AptNativeFunction.h"

#include "target/external/apt/source/Apt/AptObject/AptObject.h"
#include "target/external/apt/source/Apt/AptCIH.h"
#include "target/external/apt/source/Apt/AptValue/AptInteger.inl"
#include "target/external/apt/source/Apt/string/StringPool.inl"
#include "target/external/apt/source/Apt/AptActionInterpreter.inl"
#include "target/external/apt/source/Apt/_Apt.h"
#include "target/external/apt/source/Apt/string/EAString.inl"

AptNativeFunction* AptScriptColour::psMethod_setRGB;
AptNativeFunction* AptScriptColour::psMethod_getRGB;
AptNativeFunction* AptScriptColour::psMethod_getTransform;
AptNativeFunction* AptScriptColour::psMethod_setTransform;

AptScriptColour::AptScriptColour(AptValue* const pMovie) : AptObject(AptVFT_ScriptColour, 8)
{
    if (pMovie->isCIH(false))
    {
        AptCIH* pCih = pMovie->c_cih(false);
        if (pCih->isSpriteInstBase(false) || pCih->isTextInst())
        {
            pSprite = pCih;
            pCih->AddRef(__PRETTY_FUNCTION__, __FILE__, SOURCE_LINE(57));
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
    APT_RELEASE_NATIVE(psMethod_setRGB, SOURCE_LINE(112));
    APT_RELEASE_NATIVE(psMethod_getRGB, SOURCE_LINE(113));
    APT_RELEASE_NATIVE(psMethod_getTransform, SOURCE_LINE(114));
    APT_RELEASE_NATIVE(psMethod_setTransform, SOURCE_LINE(115));
}

AptValue* AptScriptColour::objectMemberLookup(AptValue* const, const AptNativeString* const pName) const
{
    if (pName->CompareNoCase(*StringPool::GetString(SC_setRGB)) == 0)
    {
        APT_NATIVE_METHOD(psMethod_setRGB, sMethod_setRGB, SOURCE_LINE(141));
    }
    if (pName->CompareNoCase(*StringPool::GetString(SC_getRGB)) == 0)
    {
        APT_NATIVE_METHOD(psMethod_getRGB, sMethod_getRGB, SOURCE_LINE(145));
    }
    if (pName->CompareNoCase(*StringPool::GetString(SC_getTransform)) == 0)
    {
        APT_NATIVE_METHOD(psMethod_getTransform, sMethod_getTransform, SOURCE_LINE(149));
    }
    if (pName->CompareNoCase(*StringPool::GetString(SC_setTransform)) == 0)
    {
        APT_NATIVE_METHOD(psMethod_setTransform, sMethod_setTransform, SOURCE_LINE(153));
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
        float r = (nInt & 0xff0000) >> 16;
        float g = (nInt & 0xff00) >> 8;
        float b = nInt & 0xff;

        pSpr->setProceduralProperty(AptProceduralProperty_Red, r, false);
        pSpr->setProceduralProperty(AptProceduralProperty_Green, g, false);
        pSpr->setProceduralProperty(AptProceduralProperty_Blue, b, false);

        pSpr->cxform.scale[1] = 0.0f;
        pSpr->cxform.scale[2] = 0.0f;
        pSpr->cxform.scale[3] = 0.0f;
        pSpr->setASChanged(1);
    }

    return gpUndefinedValue;
}

AptValue* AptScriptColour::sMethod_getRGB(AptValue* pThis, int)
{
    AptCIH* pSpr = pThis->c_scriptcolour()->pSprite;
    if (pSpr)
    {
        int iTemp = 0;
        iTemp |= (int)pSpr->GetProceduralProperty(AptProceduralProperty_Red) << 16;
        iTemp |= (int)pSpr->GetProceduralProperty(AptProceduralProperty_Green) << 8;
        iTemp |= (int)pSpr->GetProceduralProperty(AptProceduralProperty_Blue);
        return AptInteger::Create(iTemp);
    }
    return gpUndefinedValue;
}

AptValue* AptScriptColour::sMethod_getTransform(AptValue* pThis, int nArgs)
{
    if (nArgs > 0)
        return gpUndefinedValue;

    AptScriptColour* pTemp = pThis->c_scriptcolour();
    AptCIH* pSpr = pTemp->pSprite;
    if (pSpr->getIsDefined())
    {
        AptObject* pObject = new AptObject(AptVFT_Object, 8);
        AptInteger* pRA = AptInteger::Create(100.0f * pSpr->cxform.scale[1]);
        pObject->Set(StringPool::GetString(SC_ra), pRA);
        AptInteger* pGA = AptInteger::Create(100.0f * pSpr->cxform.scale[2]);
        pObject->Set(StringPool::GetString(SC_ga), pGA);
        AptInteger* pBA = AptInteger::Create(100.0f * pSpr->cxform.scale[3]);
        pObject->Set(StringPool::GetString(SC_ba), pBA);
        AptInteger* pAA = AptInteger::Create(100.0f * pSpr->cxform.scale[0]);
        pObject->Set(StringPool::GetString(SC_aa), pAA);

        AptInteger* pRB = AptInteger::Create(255.0f * pSpr->cxform.translate[1]);
        pObject->Set(StringPool::GetString(SC_rb), pRB);
        AptInteger* pGB = AptInteger::Create(255.0f * pSpr->cxform.translate[2]);
        pObject->Set(StringPool::GetString(SC_gb), pGB);
        AptInteger* pBB = AptInteger::Create(255.0f * pSpr->cxform.translate[3]);
        pObject->Set(StringPool::GetString(SC_bb), pBB);
        AptInteger* pAB = AptInteger::Create(255.0f * pSpr->cxform.translate[0]);
        pObject->Set(StringPool::GetString(SC_ab), pAB);

        return pObject;
    }

    return gpUndefinedValue;
}

AptValue* AptScriptColour::sMethod_setTransform(AptValue* pThis, int nArgs)
{
    if (nArgs <= 0)
        return gpUndefinedValue;

    AptValue* pParam = gAptActionInterpreter.stackAt(0);
    AptScriptColour* pTemp = pThis->c_scriptcolour();
    AptCIH* pSpr = pTemp->pSprite;
    if (pSpr->isUndefined())
        return gpUndefinedValue;

    if (pParam->getIsDefined() && pParam->isObject())
    {
        AptObject* pObject = pParam->c_object();
        AptValue* pRA = pObject->Lookup(StringPool::GetString(SC_ra));
        if (pRA)
            pSpr->cxform.scale[1] = pRA->toInteger() / 100.0f;
        AptValue* pRB = pObject->Lookup(StringPool::GetString(SC_rb));
        if (pRB)
            pSpr->cxform.translate[1] = pRB->toInteger() / 255.0f;

        AptValue* pGA = pObject->Lookup(StringPool::GetString(SC_ga));
        if (pGA)
            pSpr->cxform.scale[2] = pGA->toInteger() / 100.0f;
        AptValue* pGB = pObject->Lookup(StringPool::GetString(SC_gb));
        if (pGB)
            pSpr->cxform.translate[2] = pGB->toInteger() / 255.0f;

        AptValue* pBA = pObject->Lookup(StringPool::GetString(SC_ba));
        if (pBA)
            pSpr->cxform.scale[3] = pBA->toInteger() / 100.0f;
        AptValue* pBB = pObject->Lookup(StringPool::GetString(SC_bb));
        if (pBB)
            pSpr->cxform.translate[3] = pBB->toInteger() / 255.0f;

        AptValue* pAA = pObject->Lookup(StringPool::GetString(SC_aa));
        if (pAA)
            pSpr->cxform.scale[0] = pAA->toInteger() / 100.0f;
        AptValue* pAB = pObject->Lookup(StringPool::GetString(SC_ab));
        if (pAB)
            pSpr->cxform.translate[0] = pAB->toInteger() / 255.0f;
    }

    return gpUndefinedValue;
}

void AptScriptColour::RegisterReferences() const
{
    AptObject::RegisterReferences();
    if (pSprite)
    {
        AptValue::sReferenceRegistrationCb((AptValue*)this, (AptValue*)pSprite, "CIH");
    }
}

void AptScriptColour::DestroyGCPointers()
{
    if (pSprite)
    {
        pSprite->Release(__PRETTY_FUNCTION__, __FILE__, SOURCE_LINE(342));
    }
    pSprite = NULL;
    AptObject::DestroyGCPointers();
}
