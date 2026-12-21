#ifndef TARGET_EXTERNAL_APT_SOURCE_APT_APTOBJECT_APTSCRIPTCOLOUR_H
#define TARGET_EXTERNAL_APT_SOURCE_APT_APTOBJECT_APTSCRIPTCOLOUR_H

#include "target/external/apt/include/apt/AptValue/AptValue.h"
#include "target/external/apt/source/Apt/AptObject/AptNativeFunction.h"
#include "target/external/apt/source/Apt/string/EAString.h"
#include "target/external/apt/source/Apt/AptObject/AptObject.h"

class AptCIH;
class AptNativeFunction;
class AptValue;
class EAStringC;

class AptScriptColour : public AptObject
{
public:
    virtual AptValue* objectMemberLookup(AptValue*, const AptNativeString* pName) const;
    virtual void DestroyGCPointers();
    virtual void RegisterReferences() const;
    virtual ~AptScriptColour();
    AptScriptColour(AptValue* pMovie);
    static void CleanNativeFunctions();
    static AptValue* sMethod_setRGB(AptValue* pThis, int);
    static AptValue* sMethod_getRGB(AptValue* pThis, int);
    static AptValue* sMethod_getTransform(AptValue* pThis, int nArgs);
    static AptValue* sMethod_setTransform(AptValue* pThis, int nArgs);

    AptCIH* pSprite;

    static AptNativeFunction* psMethod_setRGB;
    static AptNativeFunction* psMethod_getRGB;
    static AptNativeFunction* psMethod_getTransform;
    static AptNativeFunction* psMethod_setTransform;
};

#endif
