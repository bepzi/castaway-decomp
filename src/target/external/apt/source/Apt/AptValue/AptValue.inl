#ifndef TARGET_EXTERNAL_APT_SOURCE_APT_APTVALUE_APTVALUE_INL
#define TARGET_EXTERNAL_APT_SOURCE_APT_APTVALUE_APTVALUE_INL

#include "target/external/apt/include/apt/AptValue/AptValue.h"
#include "target/external/apt/source/Apt/_Apt.h"
#include "target/external/apt/source/Apt/AptValue/AptValueVector.h"

inline AptValue::AptValue(AptVirtualFunctionTable_Indices eType)
{
    setVtblIndex(eType);
    setRefCount(0);
    setIsDefined(true);
    setGCMark(false);
    setGCRoot(0);
    SetAllowDelayedDeletion(true);
    mnID = snCurrentAllocationNumber++;

    if (eType == AptVFT_Prototype || eType == AptVFT_ScriptFunction1 || eType == AptVFT_ScriptFunction2)
    {
        ClearReleaseAtEnd();
    }
    else
    {
        SetReleaseAtEnd();
        gpValuesToRelease->PushValue(this);
    }

    SetMaxRefCountHit(false);
}

inline AptValue::AptValue(AptVirtualFunctionTable_Indices eType, AptValue::CIH_ONLY)
{
    setVtblIndex(eType);
    setRefCount(0);
    setIsDefined(true);
    setGCMark(false);
    setGCRoot(0);
    SetAllowDelayedDeletion(false);
    mnID = snCurrentAllocationNumber++;
    SetMaxRefCountHit(false);
    ClearReleaseAtEnd();
}

inline AptValue::~AptValue() {}

inline bool AptValue::GetMaxRefCountHit() const { return mValueBitfield.mnMaxRefCountHit; }

inline void AptValue::SetMaxRefCountHit(bool bHit) { mValueBitfield.mnMaxRefCountHit = bHit ? 1 : 0; }

inline unsigned int AptValue::getRefCount() const { return mValueBitfield.mnReferenceCount; }

inline AptVirtualFunctionTable_Indices AptValue::getVtblIndex() const { return mValueBitfield.meValueType; }

inline bool AptValue::getGCMark() const { return mValueBitfield.mbHasRegisterReferenceMark; }

inline unsigned int AptValue::getGCRoot() const { return mValueBitfield.mnGCRootCount; }

inline bool AptValue::getIsDefined() const { return mValueBitfield.mbIsDefined; }

inline void AptValue::setRefCount(unsigned int nRefCount)
{
    if (nRefCount > MAX_REFCOUNT)
    {
        SetMaxRefCountHit(true);
        nRefCount = MAX_REFCOUNT;
    }
    mValueBitfield.mnReferenceCount = nRefCount;
}

inline void AptValue::setVtblIndex(AptVirtualFunctionTable_Indices eType) { mValueBitfield.meValueType = eType; }

inline void AptValue::setIsDefined(bool bDefined) { mValueBitfield.mbIsDefined = bDefined ? 1 : 0; }

inline void AptValue::setGCMark(bool bMark) { mValueBitfield.mbHasRegisterReferenceMark = bMark ? 1 : 0; }

inline void AptValue::setGCRoot(unsigned int nGCRoot) { mValueBitfield.mnGCRootCount = nGCRoot; }

inline void AptValue::incGCRoot()
{
    if (mValueBitfield.mnGCRootCount < MAX_GCROOT)
    {
        mValueBitfield.mnGCRootCount++;
    }
}

inline void AptValue::decGCRoot()
{
    if (mValueBitfield.mnGCRootCount)
    {
        mValueBitfield.mnGCRootCount--;
    }
}

inline void AptValue::SetReleaseAtEnd() { mValueBitfield.mbIsInDeferredVector = 1; }

inline void AptValue::ClearReleaseAtEnd() { mValueBitfield.mbIsInDeferredVector = 0; }

inline bool AptValue::IsReleaseAtEnd() const { return mValueBitfield.mbIsInDeferredVector; }

#include "target/external/apt/source/Apt/AptValue/AptValueVector.inl"

inline AptLookup* AptValue::c_lookup() const { return (AptLookup*)this; }

inline AptInteger* AptValue::c_integer() const { return (AptInteger*)this; }

inline AptRegister* AptValue::c_register() const { return (AptRegister*)this; }

inline AptFloat* AptValue::c_float() const { return (AptFloat*)this; }

inline AptString* AptValue::c_string() const
{
    AptVirtualFunctionTable_Indices t = getVtblIndex();
    if (t == AptVFT_StringValue)
    {
        return (AptString*)this;
    }
    return ((AptStringObject*)this)->mpStringObject;
}

inline AptBoolean* AptValue::c_boolean() const { return (AptBoolean*)this; }

inline AptScriptFunctionBase* AptValue::c_scriptfunction() const { return (AptScriptFunctionBase*)this; }

inline AptNativeFunction* AptValue::c_nativefunction() const { return (AptNativeFunction*)this; }

inline AptCIH* AptValue::c_cih(bool) const { return (AptCIH*)this; }

inline AptArray* AptValue::c_array() const { return (AptArray*)this; }

inline AptSound* AptValue::c_sound() const { return (AptSound*)this; }

inline AptScriptColour* AptValue::c_scriptcolour() const { return (AptScriptColour*)this; }

inline AptObject* AptValue::c_object() const { return (AptObject*)this; }

inline AptPrototype* AptValue::c_prototype() const { return (AptPrototype*)this; }

inline AptDate* AptValue::c_date() const { return (AptDate*)this; }

inline AptTextFormat* AptValue::c_textformat() const { return (AptTextFormat*)this; }

inline AptXmlNode* AptValue::c_xmlnode() const { return (AptXmlNode*)this; }

inline AptXml* AptValue::c_xml() const { return (AptXml*)this; }

inline AptXmlAttributes* AptValue::c_xmlattributes() const { return (AptXmlAttributes*)this; }

inline AptLoadVars* AptValue::c_loadvars() const { return (AptLoadVars*)this; }

inline bool AptValue::isXmlNode() const { return getVtblIndex() == AptVFT_XmlNode; }

inline bool AptValue::isXml() const { return getVtblIndex() == AptVFT_Xml; }

inline bool AptValue::isXmlAttributes() const { return getVtblIndex() == AptVFT_XmlAttributes; }

inline bool AptValue::isExtension() const { return getVtblIndex() == AptVFT_Extension; }

inline bool AptValue::isNone() const { return getVtblIndex() == AptVFT_None; }

inline bool AptValue::isUndefined() const { return !getIsDefined(); }

inline bool AptValue::isLookup() const { return getVtblIndex() == AptVFT_Lookup && !isUndefined(); }

inline bool AptValue::isString() const
{
    AptVirtualFunctionTable_Indices t = getVtblIndex();
    return (t == AptVFT_StringValue || t == AptVFT_StringObject) && !isUndefined();
}

inline bool AptValue::isBoolean() const { return getVtblIndex() == AptVFT_Boolean && !isUndefined(); }

inline bool AptValue::isInteger() const { return getVtblIndex() == AptVFT_Integer && !isUndefined(); }

inline bool AptValue::isRegister() const { return getVtblIndex() == AptVFT_Register && !isUndefined(); }

inline bool AptValue::isFloat() const { return getVtblIndex() == AptVFT_Float && !isUndefined(); }

inline bool AptValue::isNativeFunction() const { return getVtblIndex() == AptVFT_NativeFunction && !isUndefined(); }

inline bool AptValue::isScriptFunction() const
{
    AptVirtualFunctionTable_Indices eType = getVtblIndex();
    return eType >= AptVFT_ScriptFunction1 && eType <= AptVFT_ScriptFunctionByteCodeBlock && !isUndefined();
}

inline bool AptValue::isExtern() const { return getVtblIndex() == AptVFT_Extern && !isUndefined(); }

inline bool AptValue::isArray() const { return getVtblIndex() == AptVFT_Array && !isUndefined(); }

inline bool AptValue::isSound() const { return getVtblIndex() == AptVFT_Sound && !isUndefined(); }

inline bool AptValue::isMath() const { return getVtblIndex() == AptVFT_Math && !isUndefined(); }

inline bool AptValue::isKey() const { return getVtblIndex() == AptVFT_Key && !isUndefined(); }

inline bool AptValue::isGlobal() const { return getVtblIndex() == AptVFT_Global && !isUndefined(); }

inline bool AptValue::isScriptColour() const { return getVtblIndex() == AptVFT_ScriptColour && !isUndefined(); }

inline bool AptValue::isCIH(bool bUndefOK) const
{
    AptVirtualFunctionTable_Indices eType = getVtblIndex();
    return eType >= AptVFT_CharacterShapeInst && eType <= AptVFT_CharacterLevelInst && (bUndefOK || !isUndefined());
}

inline bool AptValue::isObject() const { return getVtblIndex() == AptVFT_Object && !isUndefined(); }

inline bool AptValue::isPrototype() const { return getVtblIndex() == AptVFT_Prototype && !isUndefined(); }

inline bool AptValue::isDate() const { return getVtblIndex() == AptVFT_Date && !isUndefined(); }

inline bool AptValue::isMouse() const { return getVtblIndex() == AptVFT_Mouse && !isUndefined(); }

inline bool AptValue::isLoadVars() const { return getVtblIndex() == AptVFT_LoadVars && !isUndefined(); }

inline bool AptValue::isTextFormat() const { return getVtblIndex() == AptVFT_TextFormat && !isUndefined(); }

#endif
