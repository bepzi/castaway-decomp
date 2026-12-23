#include "target/external/apt/source/Apt/_Apt.h"
#include "common/base/core/e_debug.h"
#include <stdio.h>
#include <stdlib.h>
#include <cmath>
#include <string.h>
#include "target/external/apt/source/Apt/Display/AptRenderingContext.h"
#include "target/external/apt/source/Apt/AptObjects.h"
#include "target/external/apt/source/Apt/_Apt.inl"

AptMatrix gIdentityMatrix;
AptCXForm gIdentityCXForm;
AptNativeFunction* gpCBsetInterval;
AptNativeFunction* gpCBclearInterval;
AptNativeFunction* gpCBisNaN;
AptNativeFunction* gpCBunescape;
AptNativeFunction* gpCBescape;
AptNativeFunction* gpCBboolean;
AptNativeFunction* gpASSetPropFlags;
AptMathObj* gpGlobalMathObject;
AptKey* gpGlobalKeyObject;
AptNone* gpUndefinedValue;
AptExtern* gpExternValue;
AptStage* gpGlobalStageObject;
AptString* gpGlobalStringObject;
AptRenderingContext* gpRenderingContext;
AptValue* gpGlobalObjectPrototype;
AptValue* gpGlobalMovieclipPrototype;
AptNativeHash* gpObjRegistrationHash;
AptNativeFunction* gpObjRegistrationFunc;
bool AptValue::sbSuspendRefcountDeletions = false;
void (*AptValue::sReferenceRegistrationCb)(const AptValue*, AptValue*, const char*) = NULL;
unsigned int AptValue::snCurrentAllocationNumber = 0;
AptPrototype* gpObjectPrototype = NULL;

int AptValue::toInteger() const
{
    if (isUndefined())
    {
        return 0;
    }

    switch (getVtblIndex())
    {
        case AptVFT_StringValue:
        case AptVFT_StringObject:
        {
            AptString* pString = c_string();
            EAStringC* sBuf = pString->GetInternalString();
            if (sBuf->Size() > 2 && (*sBuf)[0] == '0' && (*sBuf)[1] == 'x')
            {
                return strtol(sBuf->c_str(), NULL, 16);
            }
            return atoi(sBuf->c_str());
        }

        case AptVFT_Boolean:
            return ((const AptBoolean*)this)->GetBool();
        case AptVFT_Integer:
            return ((const AptInteger*)this)->GetInt();
        case AptVFT_Float:
            return ((const AptFloat*)this)->GetFloat();
        default:
            return this != gpUndefinedValue;
    }
}

float AptValue::toFloat() const
{
    if (isUndefined())
    {
        return 0.0f;
    }

    switch (getVtblIndex())
    {
        case AptVFT_StringValue:
        case AptVFT_StringObject:
            return Apt_atoff(c_string()->GetInternalString()->c_str());
        case AptVFT_Boolean:
            return c_boolean()->GetBool() ? 1.0f : 0.0f;
        case AptVFT_Integer:
            return c_integer()->GetInt();
        case AptVFT_Float:
            return c_float()->GetFloat();
        default:
            return this != gpUndefinedValue ? 1.0f : 0.0f;
    }
}

bool AptValue::toBool() const
{
    switch (getVtblIndex())
    {
        case AptVFT_StringValue:
        case AptVFT_StringObject:
        {
            if (AptGetSwfVersion() == 7)
            {
                return !c_string()->str.IsEmpty();
            }

            AptString* pString = c_string();
            EAStringC* sBuf = pString->GetInternalString();
            if (sBuf->Size() > 2 && (*sBuf)[0] == '0' && (*sBuf)[1] == 'x')
            {
                return strtol(sBuf->c_str(), NULL, 16) != 0;
            }
            return Apt_atoff(c_string()->GetInternalString()->c_str()) != 0.0f;
        }

        case AptVFT_Boolean:
            return c_boolean()->GetBool();
        case AptVFT_Integer:
            return c_integer()->GetInt() != 0;
        case AptVFT_Float:
            return c_float()->GetFloat() != 0.0f;
        default:
            return this != gpUndefinedValue;
    }
}

void AptValue::toString(char* szBuf) const
{
    EAStringC sBuf;
    toString(sBuf);
    strcpy(szBuf, sBuf.ConstRawPtr());
}

void AptValue::toString(EAStringC& sBuf) const
{
    char szTemp[128];
    if (isUndefined())
    {
        sBuf.Clear();
        return;
    }

    switch (getVtblIndex())
    {
        case AptVFT_StringValue:
        case AptVFT_StringObject:
            sBuf = *c_string()->GetInternalString();
            break;
        case AptVFT_Boolean:
            if (((AptBoolean*)this)->GetBool())
            {
                sBuf = *StringPool::GetString(SC_true);
            }
            else
            {
                sBuf = *StringPool::GetString(SC_false);
            }
            break;
        case AptVFT_Integer:
            sprintf(szTemp, "%d", ((AptInteger*)this)->GetInt());
            sBuf = szTemp;
            break;

        case AptVFT_Float:
        {
            AptFloat* pF = (AptFloat*)this;
            if (std::fmod(pF->GetFloat(), 1.0f) == 0.0f)
            {
                sprintf(szTemp, "%d", (int)pF->GetFloat());
            }
            else
            {
                sprintf(szTemp, "%f", pF->GetFloat());
            }
            sBuf = szTemp;
            break;
        }

        case AptVFT_Array:
        {
            AptArray* pA = c_array();
            pA->toString(sBuf, ",");
            break;
        }
        case AptVFT_Sound:
            sBuf = "[sound]";
            break;
        case AptVFT_NativeFunction:
            sprintf(szTemp, "[native function 0x%08x]", c_nativefunction()->pFunc);
            sBuf = szTemp;
            break;
        case AptVFT_ScriptFunction1:
        case AptVFT_ScriptFunction2:
        case AptVFT_ScriptFunctionByteCodeBlock:
            sBuf = "[function]";
            break;
        case AptVFT_Math:
        case AptVFT_Key:
        case AptVFT_Global:
        case AptVFT_ScriptColour:
        case AptVFT_Object:
        case AptVFT_Mouse:
        case AptVFT_LoadVars:
        case AptVFT_TextFormat:
        case AptVFT_Stage:
            sBuf = "[object Object]";
            break;
        case AptVFT_XmlNode:
        case AptVFT_Xml:
        case AptVFT_XmlAttributes:
            sBuf = "[object]";
            break;
        case AptVFT_Prototype:
            sBuf = "[object (prototype)]";
            break;
        case AptVFT_Date:
        {
            AptDate* pA = c_date();
            pA->toString(sBuf);
            break;
        }
        case AptVFT_MovieClip:
            sBuf = "[MovieClip]";
            break;
        case AptVFT_Register:
            sBuf = "[Register]";
            break;
        case AptVFT_Lookup:
            sBuf = "[Lookup]";
            break;
        case AptVFT_Extern:
            sBuf = "[Extern]";
            break;
        case AptVFT_FrameStack:
            sBuf = "[FrameStack]";
            break;
        case AptVFT_Extension:
            sBuf = "[Extension]";
            break;
        case AptVFT_GlobalExtension:
            sBuf = "[GlobalExtension]";
            break;
        case AptVFT_Error:
            sBuf = ((AptError*)this)->msMessage;
            break;
        case AptVFT_CharacterSpriteInst:
        case AptVFT_CharacterButtonInst:
        case AptVFT_CharacterTextInst:
        case AptVFT_CharacterAnimationInst:
        case AptVFT_CharacterLevelInst:
            AptActionInterpreter::getName(c_cih(false), sBuf);
            break;
        default:
            sprintf(szTemp, "[Type=0x%X]", getVtblIndex());
            sBuf = szTemp;
            break;
    }
}

static AptValue* _constructorObject(AptValue*, int) { return gpUndefinedValue; }

static AptValue* _gObjRegistrationFunc(AptValue*, int nParams)
{
    if (nParams != 2)
    {
        return AptBoolean::Create(false);
    }

    AptValue* pParam1 = gAptActionInterpreter.stackAt(0);
    if (pParam1->getIsDefined() && pParam1->isString())
    {
        AptValue* pParam2 = gAptActionInterpreter.stackAt(1);
        if (pParam1->isUndefined())
        {
            return AptBoolean::Create(false);
        }

        if (!gpObjRegistrationHash)
        {
            gpObjRegistrationHash = new AptNativeHash(AptNativeHash::DEFAULT_SIZE);
        }
        if (pParam2->isNone())
        {
            gpObjRegistrationHash->Unset(pParam1->c_string()->GetInternalString());
        }
        else
        {
            gpObjRegistrationHash->Set(pParam1->c_string()->GetInternalString(), pParam2);
        }

        return AptBoolean::Create(true);
    }

    return AptBoolean::Create(false);
}

static void _constructBuiltInObjects()
{
    gpValuesToRelease->ReleaseValues();

    gpGlobalGlobalObject->Set(StringPool::GetString(SC_Object), new AptNativeFunction(_constructorObject));
    gpGlobalGlobalObject->Set(StringPool::GetString(SC_Array), new AptNativeFunction(_constructorObject));
    gpGlobalGlobalObject->Set(StringPool::GetString(SC_Sound), new AptNativeFunction(_constructorObject));
    gpGlobalGlobalObject->Set(StringPool::GetString(SC_Color), new AptNativeFunction(_constructorObject));
    gpGlobalGlobalObject->Set(StringPool::GetString(SC_Date), new AptNativeFunction(_constructorObject));
    gpGlobalGlobalObject->Set(StringPool::GetString(SC_TextFormat), new AptNativeFunction(_constructorObject));
    gpGlobalGlobalObject->Set(StringPool::GetString(SC_MovieClip), new AptNativeFunction(_constructorObject));
    gpGlobalGlobalObject->Set(StringPool::GetString(SC_XML), new AptNativeFunction(_constructorObject));
    gpGlobalGlobalObject->Set(StringPool::GetString(SC_LoadVars), new AptNativeFunction(_constructorObject));
    gpGlobalGlobalObject->Set(StringPool::GetString(SC_Error), new AptNativeFunction(_constructorObject));
    gpGlobalGlobalObject->Set(StringPool::GetString(SC_String), new AptNativeFunction(_constructorObject));

    {
        AptValue* pObject = gpGlobalGlobalObject->Lookup(StringPool::GetString(SC_Object));
        gpObjectPrototype = new AptPrototype();
        pObject->GetNativeHashVirtual()->SetPrototype(gpObjectPrototype);
        gpGlobalObjectPrototype = gpObjectPrototype;
        pObject->setGCRoot(1);
        gpObjectPrototype->setGCRoot(1);
    }

    {
        AptValue* pArray = gpGlobalGlobalObject->Lookup(StringPool::GetString(SC_Array));
        AptValue* pConstructorPrototypeArray = new AptPrototype();
        pArray->GetNativeHashVirtual()->SetPrototype(pConstructorPrototypeArray);
        pArray->GetNativeHashVirtual()->Set__Proto__(gpObjectPrototype);
        pArray->setGCRoot(1);
        pConstructorPrototypeArray->setGCRoot(1);
    }

    {
        AptValue* pSound = gpGlobalGlobalObject->Lookup(StringPool::GetString(SC_Sound));
        AptValue* pConstructorPrototypeSound = new AptPrototype();
        pSound->GetNativeHashVirtual()->SetPrototype(pConstructorPrototypeSound);
        pSound->GetNativeHashVirtual()->Set__Proto__(gpObjectPrototype);
        pSound->setGCRoot(1);
        pConstructorPrototypeSound->setGCRoot(1);
    }

    {
        AptValue* pColor = gpGlobalGlobalObject->Lookup(StringPool::GetString(SC_Color));
        AptValue* pConstructorPrototypeColor = new AptPrototype();
        pColor->GetNativeHashVirtual()->SetPrototype(pConstructorPrototypeColor);
        pColor->GetNativeHashVirtual()->Set__Proto__(gpObjectPrototype);
        pColor->setGCRoot(1);
        pConstructorPrototypeColor->setGCRoot(1);
    }

    {
        AptValue* pDate = gpGlobalGlobalObject->Lookup(StringPool::GetString(SC_Date));
        AptValue* pConstructorPrototypeDate = new AptPrototype();
        pDate->GetNativeHashVirtual()->SetPrototype(pConstructorPrototypeDate);
        pDate->GetNativeHashVirtual()->Set__Proto__(gpObjectPrototype);
        pDate->setGCRoot(1);
        pConstructorPrototypeDate->setGCRoot(1);
    }

    {
        AptValue* pTextFormat = gpGlobalGlobalObject->Lookup(StringPool::GetString(SC_TextFormat));
        AptValue* pConstructorPrototypeTextFormat = new AptPrototype();
        pTextFormat->GetNativeHashVirtual()->SetPrototype(pConstructorPrototypeTextFormat);
        pTextFormat->GetNativeHashVirtual()->Set__Proto__(gpObjectPrototype);
        pTextFormat->setGCRoot(1);
        pConstructorPrototypeTextFormat->setGCRoot(1);
    }

    {
        AptValue* pMovieClip = gpGlobalGlobalObject->Lookup(StringPool::GetString(SC_MovieClip));
        AptValue* pConstructorPrototypeMovieClip = new AptPrototype();
        gpGlobalMovieclipPrototype = pConstructorPrototypeMovieClip;
        pMovieClip->setGCRoot(1);
        pConstructorPrototypeMovieClip->setGCRoot(1);
        pMovieClip->GetNativeHashVirtual()->SetPrototype(pConstructorPrototypeMovieClip);
        pMovieClip->GetNativeHashVirtual()->Set__Proto__(gpObjectPrototype);
    }

    {
        AptValue* pXml = gpGlobalGlobalObject->Lookup(StringPool::GetString(SC_XML));
        AptValue* pConstructorPrototypeXML = new AptPrototype();
        pXml->GetNativeHashVirtual()->SetPrototype(pConstructorPrototypeXML);
        pXml->GetNativeHashVirtual()->Set__Proto__(gpObjectPrototype);
        pXml->setGCRoot(1);
        pConstructorPrototypeXML->setGCRoot(1);
    }

    {
        AptValue* pLoadVars = gpGlobalGlobalObject->Lookup(StringPool::GetString(SC_LoadVars));
        AptValue* pConstructorPrototypeLoadVars = new AptPrototype();
        pLoadVars->GetNativeHashVirtual()->SetPrototype(pConstructorPrototypeLoadVars);
        pLoadVars->GetNativeHashVirtual()->Set__Proto__(gpObjectPrototype);
        pLoadVars->setGCRoot(1);
        pConstructorPrototypeLoadVars->setGCRoot(1);
    }

    {
        AptValue* pNativeFunction = gpGlobalGlobalObject->Lookup(StringPool::GetString(SC_Error));
        AptValue* pPrototype = new AptPrototype();
        pNativeFunction->GetNativeHashVirtual()->SetPrototype(pPrototype);
        pNativeFunction->GetNativeHashVirtual()->Set__Proto__(gpObjectPrototype);
        pNativeFunction->setGCRoot(1);
        pPrototype->setGCRoot(1);
    }

    {
        AptValue* pNativeFunction = gpGlobalGlobalObject->Lookup(StringPool::GetString(SC_String));
        AptValue* pPrototype = new AptPrototype();
        pNativeFunction->GetNativeHashVirtual()->SetPrototype(pPrototype);
        pNativeFunction->GetNativeHashVirtual()->Set__Proto__(gpObjectPrototype);
        pNativeFunction->setGCRoot(1);
        pPrototype->setGCRoot(1);
    }

    gpObjRegistrationFunc = new AptNativeFunction(_gObjRegistrationFunc);
    gpObjRegistrationFunc->setGCRoot(1);
    gpObjRegistrationFunc->AddRef(APT_SOURCE_LOCATION(713));
    gpValuesToRelease->ReleaseValues();
}

void AptValueInitialize()
{
    gpUndefinedValue = new AptNone();
    gpRenderingContext = new AptRenderingContext();
    gpExternValue = new AptExtern();

    gpGlobalMathObject = new AptMathObj();
    gpGlobalMathObject->AddRef(APT_SOURCE_LOCATION(732));

    gpGlobalKeyObject = new AptKey();
    gpGlobalKeyObject->AddRef(APT_SOURCE_LOCATION(735));

    gpGlobalStageObject = new AptStage();
    gpGlobalStageObject->AddRef(APT_SOURCE_LOCATION(743));

    gpGlobalGlobalObject = new AptGlobal();
    gpGlobalGlobalObject->AddRef(APT_SOURCE_LOCATION(747));

    gpGlobalExtensionObject = new AptGlobalExtensionObject();
    gpGlobalExtensionObject->AddRef(APT_SOURCE_LOCATION(749));

    gpGlobalStringObject = AptString::Create();
    gpGlobalStringObject->setGCRoot(1);
    gpGlobalStringObject->AddRef(APT_SOURCE_LOCATION(754));

    gpObjRegistrationHash = NULL;
    _constructBuiltInObjects();

    gIdentityCXForm.scale[AptColourChannel_Alpha] = 1.0f;
    gIdentityCXForm.scale[AptColourChannel_Red] = 1.0f;
    gIdentityCXForm.scale[AptColourChannel_Green] = 1.0f;
    gIdentityCXForm.scale[AptColourChannel_Blue] = 1.0f;
    gIdentityCXForm.translate[AptColourChannel_Alpha] = 0.0f;
    gIdentityCXForm.translate[AptColourChannel_Red] = 0.0f;
    gIdentityCXForm.translate[AptColourChannel_Green] = 0.0f;
    gIdentityCXForm.translate[AptColourChannel_Blue] = 0.0f;

    gIdentityMatrix.a = 1.0f;
    gIdentityMatrix.b = 0.0f;
    gIdentityMatrix.c = 0.0f;
    gIdentityMatrix.d = 1.0f;
    gIdentityMatrix.tx = 0.0f;
    gIdentityMatrix.ty = 0.0f;

    gpCBsetInterval = new AptNativeFunction(AptActionInterpreter::cbCallMethod_setInterval);
    gpCBsetInterval->setGCRoot(1);
    gpCBsetInterval->AddRef(APT_SOURCE_LOCATION(781));

    gpCBclearInterval = new AptNativeFunction(AptActionInterpreter::cbCallMethod_clearInterval);
    gpCBclearInterval->setGCRoot(1);
    gpCBclearInterval->AddRef(APT_SOURCE_LOCATION(784));

    gpCBisNaN = new AptNativeFunction(AptActionInterpreter::cbCallMethod_isNaN);
    gpCBisNaN->setGCRoot(1);
    gpCBisNaN->AddRef(APT_SOURCE_LOCATION(787));

    gpCBunescape = new AptNativeFunction(AptActionInterpreter::cbCallMethod_unescape);
    gpCBunescape->setGCRoot(1);
    gpCBunescape->AddRef(APT_SOURCE_LOCATION(790));

    gpCBescape = new AptNativeFunction(AptActionInterpreter::cbCallMethod_escape);
    gpCBescape->setGCRoot(1);
    gpCBescape->AddRef(APT_SOURCE_LOCATION(793));

    gpCBboolean = new AptNativeFunction(AptActionInterpreter::cbCallMethod_boolean);
    gpCBboolean->setGCRoot(1);
    gpCBboolean->AddRef(APT_SOURCE_LOCATION(796));

    gpASSetPropFlags = new AptNativeFunction(AptActionInterpreter::cbCallMethod_ASSetPropFlags);
    gpASSetPropFlags->setGCRoot(1);
    gpASSetPropFlags->AddRef(APT_SOURCE_LOCATION(801));

    memset(gAptActionInterpreter.apRegisters, 0, sizeof(gAptActionInterpreter.apRegisters));
    gpValuesToRelease->ReleaseValues();
}

void AptValueShutdown(int)
{
    if (gpObjRegistrationHash)
    {
        gpObjRegistrationHash->DestroyGCPointers();
        SAFE_DELETE(gpObjRegistrationHash);
    }

    gpGlobalExtensionObject->DestroyGCPointers();
    gpGlobalExtensionObject->Release(APT_SOURCE_LOCATION(825));
    gpGlobalExtensionObject = NULL;

    gpGlobalGlobalObject->DestroyGCPointers();
    gpGlobalGlobalObject->Release(APT_SOURCE_LOCATION(828));
    gpGlobalGlobalObject = NULL;

    gpGlobalMathObject->DestroyGCPointers();
    gpGlobalMathObject->Release(APT_SOURCE_LOCATION(836));
    gpGlobalMathObject = NULL;

    gpGlobalKeyObject->DestroyGCPointers();
    gpGlobalKeyObject->Release(APT_SOURCE_LOCATION(840));
    gpGlobalKeyObject = NULL;

    gpGlobalStageObject->DestroyGCPointers();
    gpGlobalStageObject->Release(APT_SOURCE_LOCATION(850));
    gpGlobalStageObject = NULL;

    gpGlobalStringObject->DestroyGCPointers();
    gpGlobalStringObject->Release(APT_SOURCE_LOCATION(855));
    gpGlobalStringObject = NULL;

    delete gpRenderingContext;

    gpCBsetInterval->DestroyGCPointers();
    gpCBsetInterval->Release(APT_SOURCE_LOCATION(861));
    gpCBsetInterval = NULL;

    gpCBclearInterval->DestroyGCPointers();
    gpCBclearInterval->Release(APT_SOURCE_LOCATION(864));
    gpCBclearInterval = NULL;

    gpCBisNaN->DestroyGCPointers();
    gpCBisNaN->Release(APT_SOURCE_LOCATION(867));
    gpCBisNaN = NULL;

    gpCBunescape->DestroyGCPointers();
    gpCBunescape->Release(APT_SOURCE_LOCATION(870));
    gpCBunescape = NULL;

    gpCBescape->DestroyGCPointers();
    gpCBescape->Release(APT_SOURCE_LOCATION(873));
    gpCBescape = NULL;

    gpCBboolean->DestroyGCPointers();
    gpCBboolean->Release(APT_SOURCE_LOCATION(876));
    gpCBboolean = NULL;

    gpASSetPropFlags->DestroyGCPointers();
    gpASSetPropFlags->Release(APT_SOURCE_LOCATION(880));
    gpASSetPropFlags = NULL;

    gpObjRegistrationFunc->DestroyGCPointers();
    gpObjRegistrationFunc->Release(APT_SOURCE_LOCATION(884));
    gpObjRegistrationFunc = NULL;
}

void AptValueShutdownRemaining()
{
    gpUndefinedValue->ForceDelete();
    gpExternValue->ForceDelete();
}

EAStringC AptValue::urlEncode()
{
    EAStringC sResult;
    if (!getIsDefined())
    {
        return sResult;
    }

    AptNativeHash* pObjHash = GetNativeHashVirtual();
    if (!pObjHash)
    {
        return sResult;
    }

    EAStringC sValueBuf;
    for (AptHashItem* pInitItem = pObjHash->GetFirstItem(); pInitItem; pInitItem = pObjHash->GetNextItem(pInitItem))
    {
        if (pInitItem->Key.EqualNoCase(*StringPool::GetString(SC___proto__)) ||
            pInitItem->Key.EqualNoCase(*StringPool::GetString(SC_prototype)))
        {
            continue;
        }

        pInitItem->mValue->toString(sValueBuf);
        sResult += pInitItem->Key;
        sResult += "=";
        sResult += sValueBuf;
        sResult += "&";
    }

    sResult.EndWithRemove("&");
    return sResult;
}

EAStringC AptValue::urlEncodeCustomRender()
{
    EAStringC sResult;
    if (!getIsDefined())
    {
        return sResult;
    }

    AptNativeHash* pObjHash = GetNativeHashVirtual();
    if (!pObjHash)
    {
        return sResult;
    }

    EAStringC sValueBuf;
    for (AptHashItem* pInitItem = pObjHash->GetFirstItem(); pInitItem; pInitItem = pObjHash->GetNextItem(pInitItem))
    {
        EAStringC strKey(pInitItem->Key);
        if (strKey[0] == '_')
        {
            const char* pStrBuffer = strKey.c_str() + 1;
            if (!strcmp(pStrBuffer, "_proto__"))
            {
                continue;
            }
            if (!strcmp(pStrBuffer, "type"))
            {
                continue;
            }

            AptValue* pValue = pInitItem->mValue;
            if (!pValue->isNativeFunction())
            {
                pValue->toString(sValueBuf);
                sResult += strKey;
                sResult += "=";
                sResult += sValueBuf;
                sResult += "&";
            }
        }
    }

    sResult.EndWithRemove("&");
    return sResult;
}

AptValue* AptValue::findChild(const EAStringC* pName, AptValue* pContext)
{
    pContext = pContext ? pContext : this;
    Objects* pObjects = ObjectIndex::in_word_set(pName->c_str(), pName->Size());
    if (pObjects)
    {
        switch (pObjects->nIndex)
        {
            case Object_this:
            {
                AptValue* pValue = gAptActionInterpreter.thisStack.top();
                if (pValue == this)
                {
                    return this;
                }

                if (gAptActionInterpreter.withStack.size() > 0 && !gAptActionInterpreter.withStack.top()->isUndefined())
                {
                    AptValue* pWithStkTop = gAptActionInterpreter.withStack.top();
                    if (pValue == pWithStkTop)
                    {
                        return pValue;
                    }

                    AptNativeHash* pNativeHash = pWithStkTop->GetNativeHashVirtual();
                    while (pNativeHash)
                    {
                        AptValue* pTempValue = pNativeHash->Get__Proto__();
                        if (pTempValue)
                        {
                            if (pTempValue == pValue)
                            {
                                return pWithStkTop;
                            }

                            pNativeHash = pTempValue->GetNativeHashVirtual();
                        }
                        else
                        {
                            break;
                        }
                    }
                }

                AptNativeHash* pNativeHash = GetNativeHashVirtual();
                while (pNativeHash)
                {
                    AptValue* pValue1 = pNativeHash->Get__Proto__();
                    if (pValue1)
                    {
                        if (pValue1 == pValue)
                        {
                            return this;
                        }

                        pNativeHash = pValue1->GetNativeHashVirtual();
                    }
                    else
                    {
                        break;
                    }
                }

                return gAptActionInterpreter.thisStack.top();
            }

            case Object_root:
                if (!pContext->isCIH(false))
                {
                    AptCIH* pParentAnim = gAptActionInterpreter.mpCurrentFunction->mpParentAnim;
                    if (pParentAnim && pParentAnim->isCIH(false))
                    {
                        while (pParentAnim->pParent)
                        {
                            pParentAnim = pParentAnim->pParent;
                        }
                        return pParentAnim;
                    }
                    return _AptGetAnimationAtLevel(0);
                }

                if (pContext->isCIH(false))
                {
                    AptCIH* pRootCIH = pContext->c_cih(false);
                    while (pRootCIH->pParent)
                    {
                        pRootCIH = pRootCIH->pParent;
                    }
                    return pRootCIH;
                }
                break;

            case Object_global:
                return gpGlobalGlobalObject;
            case Object_Key:
                return gpGlobalKeyObject;
            case Object_Mouse:
                return gpUndefinedValue;
            case Object_Math:
                return gpGlobalMathObject;
            case Object_String:
                return gpGlobalStringObject;
            case Object_Stage:
                return gpGlobalStageObject;
            case Object_extern:
                return gpExternValue;

            case Object_super:
            {
                AptValue* pStackTop = gAptActionInterpreter.thisStack.top();
                AptNativeHash* pNativeHash = pStackTop->GetNativeHashVirtual();
                AptValue* pValue;
                if (pNativeHash && (pValue = pNativeHash->Get__Proto__()) != NULL)
                {
                    if (pStackTop != this && pStackTop->isMCInParentChain() && !pStackTop->isCIH(false))
                    {
                        if (pStackTop->isObject() && pStackTop->c_object()->getInMainInst())
                        {
                            pNativeHash = pValue->GetNativeHashVirtual();
                            if (pNativeHash)
                            {
                                pValue = pNativeHash->Get__Proto__();
                                if (pValue)
                                {
                                    return pValue;
                                }
                            }
                        }
                        return pValue;
                    }

                    if (pStackTop->isPrototype())
                    {
                        return pValue;
                    }

                    if (pValue->isPrototype() && pValue->c_prototype()->GetSuperConstructor())
                    {
                        if (gAptActionInterpreter.withStack.size() > 0 &&
                            gAptActionInterpreter.withStack.top() == pStackTop)
                        {
                            if (pStackTop->isCIH(false))
                            {
                                if (!pStackTop->c_cih(false)->IsInCtor())
                                {
                                    return pValue->GetNativeHashVirtual()->Get__Proto__();
                                }
                            }
                            else if (pStackTop->isObject() && pStackTop->getHasClass())
                            {
                                return pValue->GetNativeHashVirtual()->Get__Proto__();
                            }
                        }

                        return pValue;
                    }

                    pNativeHash = pValue->GetNativeHashVirtual();
                    if (pNativeHash)
                    {
                        pValue = pNativeHash->Get__Proto__();
                        if (pValue)
                        {
                            return pValue;
                        }
                    }
                }

                return gpUndefinedValue;
            }

            case Object_parent:
                if (pContext->isCIH(false))
                {
                    return pContext->c_cih(false)->pParent;
                }
                break;
            case Object_target:
                return NULL;
            case Object_level0:
            case Object_level1:
            case Object_level2:
            case Object_level3:
            case Object_level4:
            case Object_level5:
            case Object_level6:
            case Object_level7:
            case Object_level8:
            case Object_level9:
            case Object_level10:
            case Object_level11:
            case Object_level12:
            case Object_level13:
            case Object_level14:
            case Object_level15:
            case Object_level16:
            case Object_level17:
            case Object_level18:
            case Object_level19:
            case Object_level20:
            case Object_level21:
            case Object_level22:
            case Object_level23:
            case Object_level24:
            {
                int nLevel = atoi(pName->c_str() + sizeof("_level") - 1);
                return _AptGetAnimationAtLevel(nLevel);
            }
        }

        return NULL;
    }

    if (pContext->isUndefined())
    {
        return NULL;
    }

    AptNativeHash* pNativeHash = pContext->GetNativeHashVirtual();
    if (!pNativeHash && pContext->isCIH(false) && pContext->c_cih(false)->isButtonInst(false))
    {
        pNativeHash = pContext->c_cih(false)->getNativeHash();
    }

    while (pNativeHash)
    {
        AptValue* pRet = pNativeHash->Lookup(pName);
        if (pRet)
        {
            return pRet;
        }

        AptValue* pProto = pNativeHash->Get__Proto__();
        if (pProto)
        {
            pNativeHash = pProto->GetNativeHashVirtual();
        }
        else
        {
            break;
        }
    }

    AptValue* pRet = gpGlobalExtensionObject->Lookup(pName);
    if (!pRet)
    {
        pRet = gpGlobalGlobalObject->Lookup(pName);
    }

    return pRet;
}

int AptValue::isMCInParentChain() const
{
    AptValue* pMovieClip = gpGlobalGlobalObject->Lookup(StringPool::GetString(SC_MovieClip));
    AptValue* pPrototypeMovieClip = pMovieClip->GetNativeHashVirtual()->GetPrototype();
    AptValue* pObject = gpGlobalGlobalObject->Lookup(StringPool::GetString(SC_Object));
    AptValue* pPrototypeObject = pObject->GetNativeHashVirtual()->GetPrototype();

    if (this == pPrototypeMovieClip)
    {
        return 1;
    }

    AptNativeHash* pNativeHash = ((AptValue*)this)->GetNativeHashVirtual();
    while (pNativeHash)
    {
        AptValue* pValue = pNativeHash->Get__Proto__();
        if (pValue)
        {
            if (pValue == pPrototypeMovieClip)
            {
                return 1;
            }
            if (pValue == pPrototypeObject)
            {
                return 0;
            }

            pNativeHash = pValue->GetNativeHashVirtual();
        }
        else
        {
            break;
        }
    }

    return 0;
}

bool AptValue::CanCreateScriptObject() const
{
    switch (getVtblIndex())
    {
        case AptVFT_StringValue:
        case AptVFT_NativeFunction:
        case AptVFT_Sound:
        case AptVFT_Array:
        case AptVFT_ScriptColour:
        case AptVFT_Object:
        case AptVFT_Date:
        case AptVFT_MovieClip:
        case AptVFT_Xml:
        case AptVFT_LoadVars:
        case AptVFT_TextFormat:
        case AptVFT_Error:
        case AptVFT_StringObject:
        case AptVFT_ScriptFunction1:
        case AptVFT_ScriptFunction2:
            return true;
        default:
            return false;
    }
}

int gnUnknown1 = 0;
int gnUnknown2 = 0;
AptVirtualFunctionTable_Indices gVftTrackThisType = AptVFT_NumVFTs;
AptValue* gpTrackThisObject = NULL;

void AptValue::AddRef(const char*, const char*, int)
{
    AptVirtualFunctionTable_Indices mYtype = getVtblIndex();
    if (mYtype == gVftTrackThisType || this == gpTrackThisObject)
    {
        EAStringC temp;
        toString(temp);
    }

    setRefCount(getRefCount() + 1);
}

void AptValue::Release(const char*, const char*, int)
{
    int nRefCount = getRefCount();
    AptVirtualFunctionTable_Indices mYtype = getVtblIndex();
    if (mYtype == gVftTrackThisType || this == gpTrackThisObject)
    {
        EAStringC temp;
        toString(temp);
    }

    nRefCount--;
    setRefCount(nRefCount);
    if (nRefCount != 0)
    {
        return;
    }
    if (sbSuspendRefcountDeletions && IsGarbageCollected())
    {
        return;
    }

    if (GetMaxRefCountHit())
    {
        setRefCount(MAX_REFCOUNT);
    }
    else if (GetAllowDelayedDeletion())
    {
        if (IsReleaseAtEnd())
        {
            return;
        }

        if (!gpValuesToRelease->IsVectorFull())
        {
            SetReleaseAtEnd();
            gpValuesToRelease->PushValue(this);
        }
        else
        {
            ForceDelete();
        }
    }
    else
    {
        ForceDelete();
    }
}

AptNativeHash* AptValueWithHash::GetNativeHashVirtual() { return &mNativeHash; }

bool AptValueWithHash::ContainsNativeHashVirtual() const { return true; }

void AptValueWithHash::RegisterReferences() const { mNativeHash.RegisterReferences(this); }

void AptValueWithHash::DestroyGCPointers()
{
    AptValue::DestroyGCPointers();
    mNativeHash.DestroyGCPointers();
}
