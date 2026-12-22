#include "target/external/apt/source/Apt/AptObject/AptObject.h"
#include "common/base/e_standard_macros.h"
#include "target/external/apt/source/Apt/_Apt.h"
#include "target/external/apt/source/Apt/string/EAString.inl"

void AptPrototype::DestroyGCPointers()
{
    if (mp__constructor__)
    {
        mp__constructor__->Release(__PRETTY_FUNCTION__, __FILE__, SOURCE_LINE(51));
    }
    mp__constructor__ = NULL;
    AptValueWithHash::DestroyGCPointers();
}

void AptPrototype::RegisterReferences() const
{
    AptValueWithHash::RegisterReferences();
    if (mp__constructor__)
    {
        AptValue::sReferenceRegistrationCb((AptValue*)this, mp__constructor__, "SuperConstructor");
    }
}

AptValue* AptObject::objectMemberLookup(AptValue*, const EAStringC* pName) const
{
    if (*pName == "registerClass")
    {
        return (AptValue*)gpObjRegistrationFunc;
    }
    return NULL;
}

void AptObject::RegisterReferences() const { AptValueWithHash::RegisterReferences(); }

void AptObject::DestroyGCPointers() { AptValueWithHash::DestroyGCPointers(); }

void AptObject::SetImplementedObjects(AptArray* paImplementedObjects, int nNumObjects)
{
    EAStringC sTmp("__INTERFACEs__");
    mNativeHash.Set(&sTmp, paImplementedObjects);
    mnImplementedObjects = nNumObjects;
    mnImplementedObjects = nNumObjects;
}

AptArray* AptObject::GetImplementedObjects(int* pnNumObjects) const
{
    if ((*pnNumObjects = mnImplementedObjects) != 0)
    {
        EAStringC sTmp("__INTERFACES__");
        return mNativeHash.Lookup(&sTmp)->c_array();
    }
    return NULL;
}

bool AptObject::DoesImplementObject(AptValue* pPrototype) const
{
    for (AptValue* pProto = mNativeHash.Get__Proto__(); pProto;)
    {
        if (pProto == pPrototype)
        {
            return true;
        }
        if (!pProto->ContainsNativeHashVirtual())
        {
            break;
        }
        pProto = pProto->GetNativeHashVirtual()->Get__Proto__();
    }

    if (mnImplementedObjects)
    {
        EAStringC sTmp("__INTERFACES__");
        AptArray* pTmp = mNativeHash.Lookup(&sTmp)->c_array();
        for (unsigned int i = 0; i < mnImplementedObjects; i++)
        {
            if (pTmp->GetAt(i) == pPrototype)
            {
                return true;
            }
        }
    }

    return false;
}
