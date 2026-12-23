#ifndef TARGET_EXTERNAL_APT_INCLUDE_APT_APTVALUE_APTVALUE_H
#define TARGET_EXTERNAL_APT_INCLUDE_APT_APTVALUE_APTVALUE_H

#include <stddef.h>
#include "common/base/e_standard_macros.h"
#include "target/external/apt/source/Apt/AptValue/AptValue_enums.h"
#include "target/external/apt/source/Apt/string/EAString.h"
#include "target/external/apt/include/apt/AptValueGCAllocator.h"

class AptArray;
class AptBoolean;
class AptCIH;
class AptDate;
class AptFloat;
class AptInteger;
class AptLoadVars;
class AptLookup;
class AptNativeFunction;
class AptNativeHash;
class AptObject;
class AptPrototype;
class AptRegister;
class AptScriptColour;
class AptScriptFunctionBase;
class AptSound;
class AptString;
class AptTextFormat;
class AptXml;
class AptXmlAttributes;
class AptXmlNode;
class EAStringC;

#if defined(FORCE_PS2_MATCH)
#define APT_SOURCE_FILE "D:/Sandboxes/cronus/Urbz2/ui_ehagen/" __FILE__
#else
#define APT_SOURCE_FILE __FILE__
#endif

#define APT_SOURCE_LOCATION(line) __PRETTY_FUNCTION__, APT_SOURCE_FILE, SOURCE_LINE(line)

class AptValue
{
public:
    enum CIH_ONLY
    {
        CIH_ONLY_TAG = 0
    };

    static const unsigned int MAX_REFCOUNT = 0xFFF;
    static const unsigned int MAX_GCROOT = 0x3F;

public:
    virtual void AddRef(const char*, const char*, int);
    virtual void Release(const char*, const char*, int);
    virtual void ForceDelete()
    {
        PreDestroy();
        DestroyGCPointers();
        delete this;
    }
    virtual AptNativeHash* GetNativeHashVirtual() { return NULL; }
    virtual bool ContainsNativeHashVirtual() const { return false; }
    virtual int getHasClass() const { return 0; }
    virtual void setHasClass(int) {}
    virtual AptValue* objectMemberLookup(AptValue*, const EAStringC*) const { return NULL; }
    virtual bool objectMemberSet(AptValue*, const EAStringC*, AptValue*) { return false; }
    virtual void DeleteThis() { delete this; }
    virtual void PreDestroy() {}
    virtual void DestroyGCPointers() {}
    virtual bool IsGarbageCollected() const = 0;
    virtual void RegisterReferences() const = 0;
    virtual ~AptValue();
    void setGCRoot(unsigned int nGCRoot);
    AptValue(AptVirtualFunctionTable_Indices eType, AptValue::CIH_ONLY);
    void ClearReleaseAtEnd();
    void SetMaxRefCountHit(bool bHit);
    void setGCMark(bool bMark);
    void setIsDefined(bool bDefined);
    void setRefCount(unsigned int nRefCount);
    void setVtblIndex(AptVirtualFunctionTable_Indices eType);
    bool isUndefined() const;
    bool getIsDefined() const;
    AptVirtualFunctionTable_Indices getVtblIndex() const;
    void SetReleaseAtEnd();
    AptCIH* c_cih(bool) const;
    bool isCIH(bool bUndefOK) const;
    void SetAllowDelayedDeletion(bool bAllow) { mValueBitfield.mbAllowsDelayedDeletion = bAllow; }
    AptValue(AptVirtualFunctionTable_Indices eType);
    AptString* c_string() const;
    bool isString() const;
    bool isScriptFunction() const;
    bool isNativeFunction() const;
    bool isNone() const;
    bool isFloat() const;
    bool isInteger() const;
    AptBoolean* c_boolean() const;
    bool isBoolean() const;
    bool isObject() const;
    AptScriptFunctionBase* c_scriptfunction() const;
    AptNativeFunction* c_nativefunction() const;
    AptInteger* c_integer() const;
    AptArray* c_array() const;
    bool isArray() const;
    bool isExtern() const;
    bool isExtension() const;
    unsigned int getRefCount() const;
    AptObject* c_object() const;
    AptPrototype* c_prototype() const;
    bool isPrototype() const;
    AptRegister* c_register() const;
    bool isRegister() const;
    AptLookup* c_lookup() const;
    bool isLookup() const;
    AptTextFormat* c_textformat() const;
    bool isTextFormat() const;
    AptFloat* c_float() const;
    AptDate* c_date() const;
    bool isDate() const;
    bool getGCMark() const;
    unsigned int getGCRoot() const;
    bool isMath() const;
    bool isKey() const;
    bool isGlobal() const;
    bool isMouse() const;
    AptLoadVars* c_loadvars() const;
    bool isLoadVars() const;
    AptSound* c_sound() const;
    bool isSound() const;
    int toInteger() const;
    float toFloat() const;
    bool toBool() const;
    void toString(char* szBuf) const;
    void toString(EAStringC& sBuf) const;
    EAStringC urlEncode();
    EAStringC urlEncodeCustomRender();
    AptValue* findChild(const EAStringC* pName, AptValue* pContext);
    int isMCInParentChain() const;
    bool CanCreateScriptObject() const;
    bool IsReleaseAtEnd() const;
    bool GetMaxRefCountHit() const;
    bool GetAllowDelayedDeletion() { return mValueBitfield.mbAllowsDelayedDeletion; }
    AptScriptColour* c_scriptcolour() const;
    bool isScriptColour() const;
    AptXml* c_xml() const;
    bool isXml() const;
    AptXmlAttributes* c_xmlattributes() const;
    bool isXmlAttributes() const;
    AptXmlNode* c_xmlnode() const;
    bool isXmlNode() const;
    void incGCRoot();
    void decGCRoot();

    union
    {
        struct
        {
            unsigned int mbIsAllocated : 1;
            unsigned int mbHasRegisterReferenceMark : 1;
            unsigned int mbIsInDeferredVector : 1;
            unsigned int mbDestroyedGC : 1;
            unsigned int mbIsDefined : 1;
            unsigned int mbAllowsDelayedDeletion : 1;
            unsigned int mnReferenceCount : 12;
            unsigned int mnGCRootCount : 6;
            unsigned int mnMaxRefCountHit : 1;
            AptVirtualFunctionTable_Indices meValueType : 7;
        } mValueBitfield;
        unsigned int mnValueData;
    };

    static void (*sReferenceRegistrationCb)(const AptValue*, AptValue*, const char*);
    static unsigned int snCurrentAllocationNumber;
    static bool sbSuspendRefcountDeletions;

protected:
    unsigned int mnID;
};

extern AptValueGC_PoolManager* gpGCPoolManager;

class AptValueGC : public AptValue
{
public:
    virtual bool IsGarbageCollected() const { return true; }
    void operator delete(void* p, size_t nSize) { gpGCPoolManager->DeallocateAptValueGC((AptValueGC*)p, nSize); }
    void* operator new(size_t nSize) { return gpGCPoolManager->AllocateAptValueGC(nSize); }
    AptValueGC(AptVirtualFunctionTable_Indices eType) : AptValue(eType) {}
    AptValueGC(AptVirtualFunctionTable_Indices eType, AptValue::CIH_ONLY tag) : AptValue(eType, tag) {}
};

class AptValueNoGC : public AptValue
{
public:
    virtual bool IsGarbageCollected() const { return false; }
    virtual void RegisterReferences() const {}
    void operator delete(void* p, size_t nSize) { gpNonGCPoolManager->Deallocate(p, nSize); }
    AptValueNoGC(AptVirtualFunctionTable_Indices eType) : AptValue(eType) {}
    void* operator new(size_t nSize) { return gpNonGCPoolManager->Allocate(nSize); }
};

#endif
