#include "target/external/apt/source/Apt/_Apt.h"
#include "target/external/apt/source/Apt/AptArrayMembers.h"
#include <stdlib.h>
#include <string.h>
#include "target/external/apt/source/Apt/_Apt.inl"

AptNativeFunction* AptArray::psMethod_concat = NULL;
AptNativeFunction* AptArray::psMethod_join = NULL;
AptNativeFunction* AptArray::psMethod_pop = NULL;
AptNativeFunction* AptArray::psMethod_push = NULL;
AptNativeFunction* AptArray::psMethod_shift = NULL;
AptNativeFunction* AptArray::psMethod_unshift = NULL;
EAStringC strFieldName;
static AptValue* gpfnScriptSortFunctionFunction = NULL;
static AptCIH* gpfnScriptSortFunctionContext = NULL;
AptNativeFunction* AptArray::psMethod_sort = NULL;
AptNativeFunction* AptArray::psMethod_sortOn = NULL;
AptNativeFunction* AptArray::psMethod_reverse = NULL;
AptNativeFunction* AptArray::psMethod_splice = NULL;
AptNativeFunction* AptArray::psMethod_slice = NULL;

AptArray::AptArray() : AptObject(AptVFT_Array, AptNativeHash::DEFAULT_SIZE)
{
    mnCapacity = 0;
    mpValues = NULL;
    mnLength = 0;
}

AptArray::~AptArray() {}

void AptArray::CleanNativeFunctions()
{
    APT_RELEASE_NATIVE(psMethod_concat, 95);
    APT_RELEASE_NATIVE(psMethod_join, 96);
    APT_RELEASE_NATIVE(psMethod_pop, 97);
    APT_RELEASE_NATIVE(psMethod_push, 98);
    APT_RELEASE_NATIVE(psMethod_shift, 99);
    APT_RELEASE_NATIVE(psMethod_unshift, 100);
    APT_RELEASE_NATIVE(psMethod_reverse, 101);
    APT_RELEASE_NATIVE(psMethod_sort, 102);
    APT_RELEASE_NATIVE(psMethod_splice, 103);
    APT_RELEASE_NATIVE(psMethod_slice, 104);
    APT_RELEASE_NATIVE(psMethod_sortOn, 105);
}

void AptArray::DestroyGCPointers()
{
    AptObject::DestroyGCPointers();
    for (int i = 0; i < mnLength; i++)
    {
        AptValue* pValue = mpValues[i];
        if (!pValue)
        {
            continue;
        }

        pValue->Release(APT_SOURCE_LOCATION(138));
        mpValues[i] = NULL;
    }

    if (mpValues)
    {
        gpNonGCPoolManager->Deallocate(mpValues, mnCapacity * sizeof(AptValue*));
    }
    mpValues = NULL;
    mnLength = 0;
    mnCapacity = 0;
}

void AptArray::RegisterReferences() const
{
    AptObject::RegisterReferences();
    for (int i = 0; i < mnLength; i++)
    {
        if (GetAt(i))
        {
            AptValue::sReferenceRegistrationCb(this, GetAt(i), "Element");
        }
    }
}

void AptArray::_reserve(int nSize)
{
    int nCapSize = 0;
    if (mnCapacity >= nSize)
    {
        return;
    }

    for (nSize--; nSize; nSize >>= 1)
    {
        nCapSize++;
    }
    nCapSize = (1 << nCapSize) < kMinCapacity ? kMinCapacity : 1 << nCapSize;

    AptValue** _aArray = (AptValue**)gpNonGCPoolManager->Allocate(nCapSize * sizeof(*_aArray));
    memset(_aArray, 0, nCapSize * sizeof(*_aArray));

    if (mpValues)
    {
        memcpy(_aArray, mpValues, mnCapacity * sizeof(*_aArray));
        gpNonGCPoolManager->Deallocate(mpValues, mnCapacity * sizeof(AptValue*));
    }
    mpValues = _aArray;
    mnCapacity = nCapSize;
}

void AptArray::set(int nIndex, AptValue* pValue)
{
    if (nIndex < 0)
    {
        return;
    }

    _reserve(nIndex + 1);
    SetAt(nIndex, pValue);
    mnLength = nIndex + 1 > mnLength ? nIndex + 1 : mnLength;
}

AptValue* AptArray::get(int nIndex)
{
    if (nIndex < 0 || nIndex >= mnLength)
    {
        return gpUndefinedValue;
    }

    AptValue* pValue = GetAt(nIndex);
    if (!pValue)
    {
        pValue = gpUndefinedValue;
    }
    return pValue;
}

void AptArray::setLength(int nLength)
{
    _reserve(nLength);
    mnLength = nLength;
}

void AptArray::toString(EAStringC& sBuf, const char* szSeparator)
{
    sBuf = "";
    for (int i = 0; i < mnLength; i++)
    {
        AptValue* pValue = GetAt(i);
        if (pValue)
        {
            EAStringC sVal;
            pValue->toString(sVal);
            sBuf += sVal;
        }

        if (i < mnLength - 1)
        {
            sBuf += szSeparator;
        }
    }
}

AptValue* AptArray::objectMemberLookup(AptValue* const pContext, const AptNativeString* const pName) const
{
    ArrayMembers* pProp = pContext ? ArrayMembersIndex::in_word_set(pName->c_str(), pName->Size()) : NULL;
    if (pProp)
    {
        switch (pProp->nIndex)
        {
            case ArrayMember_length:
                return AptInteger::Create(mnLength);
            case ArrayMember_concat:
                APT_NATIVE_METHOD(psMethod_concat, sMethod_concat, 414);
            case ArrayMember_join:
                APT_NATIVE_METHOD(psMethod_join, sMethod_join, 418);
            case ArrayMember_toString:
                APT_NATIVE_METHOD(psMethod_join, sMethod_join, 424);
            case ArrayMember_pop:
                APT_NATIVE_METHOD(psMethod_pop, sMethod_pop, 428);
            case ArrayMember_push:
                APT_NATIVE_METHOD(psMethod_push, sMethod_push, 432);
            case ArrayMember_shift:
                APT_NATIVE_METHOD(psMethod_shift, sMethod_shift, 436);
            case ArrayMember_unshift:
                APT_NATIVE_METHOD(psMethod_unshift, sMethod_unshift, 440);
            case ArrayMember_reverse:
                APT_NATIVE_METHOD(psMethod_reverse, sMethod_reverse, 444);
            case ArrayMember_sort:
                APT_NATIVE_METHOD(psMethod_sort, sMethod_sort, 448);
            case ArrayMember_splice:
                APT_NATIVE_METHOD(psMethod_splice, sMethod_splice, 452);
            case ArrayMember_slice:
                APT_NATIVE_METHOD(psMethod_slice, sMethod_slice, 456);
            case ArrayMember_sortOn:
                APT_NATIVE_METHOD(psMethod_sortOn, sMethod_sortOn, 460);
        }
    }

    char* pEnd = NULL;
    int nRet = strtol(pName->c_str(), &pEnd, 10);
    int nLen = pName->Size();
    if (nLen > 0 && pEnd == pName->c_str() + nLen)
    {
        return pContext->c_array()->get(nRet);
    }

    return Lookup(pName);
}

static int _isIndex(const char* szName)
{
    int nNum = atoi(szName);
    if (nNum == 0)
    {
        return szName[0] == '0';
    }
    return 1;
}

bool AptArray::objectMemberSet(AptValue* const pContext, const EAStringC* const pName, AptValue* const pValue)
{
    if (_isIndex(pName->c_str()))
    {
        int nNum = atoi(pName->c_str());
        pContext->c_array()->set(nNum, !pValue ? gpUndefinedValue : pValue);
        return true;
    }
    return false;
}

AptValue* AptArray::sMethod_concat(AptValue* pThis, int nParams)
{
    if (pThis->isArray())
    {
        AptArray* pArray = pThis->c_array();
        AptArray* pNewArray = new AptArray();
        int i;
        for (i = 0; i < pArray->mnLength; i++)
        {
            pNewArray->set(pNewArray->mnLength, pArray->GetAt(i));
        }

        for (i = 0; i < nParams; i++)
        {
            AptValue* pValue = gAptActionInterpreter.stackAt(i);
            if (pValue->isArray())
            {
                AptArray* pArray2 = pValue->c_array();
                for (int j = 0; j < pArray2->mnLength; j++)
                {
                    pNewArray->set(pNewArray->mnLength, pArray2->GetAt(j));
                }
            }
            else
            {
                pNewArray->set(pNewArray->mnLength, pValue);
            }
        }

        return pNewArray;
    }

    return gpUndefinedValue;
}

AptValue* AptArray::sMethod_join(AptValue* pThis, int nParams)
{
    if (pThis->isArray())
    {
        AptArray* pArray = pThis->c_array();
        EAStringC sBuf;
        EAStringC sSeparator;
        if (nParams > 0)
        {
            gAptActionInterpreter.stackAt(0)->toString(sSeparator);
            pArray->toString(sBuf, sSeparator.ConstRawPtr());
        }
        else
        {
            pArray->toString(sBuf, ",");
        }

        AptString* pString = AptString::Create();
        pString->str = sBuf;
        return pString;
    }

    return gpUndefinedValue;
}

AptValue* AptArray::sMethod_pop(AptValue* pThis, int)
{
    AptValue* pRet = gpUndefinedValue;
    if (pThis->isArray())
    {
        AptArray* pArray = pThis->c_array();
        if (pArray->mnLength > 0)
        {
            pRet = pArray->get(pArray->mnLength - 1);
            pArray->mnLength--;
            pArray->mpValues[pArray->mnLength] = NULL;
        }
    }

    return pRet;
}

AptValue* AptArray::sMethod_push(AptValue* pThis, int nParams)
{
    if (pThis->isArray())
    {
        AptArray* pArray = pThis->c_array();
        for (int i = 0; i < nParams; i++)
        {
            pArray->set(pArray->mnLength, gAptActionInterpreter.stackAt(i));
        }

        return AptInteger::Create(pArray->mnLength);
    }
    return gpUndefinedValue;
}

AptValue* AptArray::sMethod_shift(AptValue* pThis, int)
{
    AptValue* pRet = gpUndefinedValue;
    if (pThis->isArray())
    {
        AptArray* pArray = pThis->c_array();
        if (pArray->mnLength > 0)
        {
            pRet = pArray->get(0);
            pArray->mnLength--;
            if (pArray->mnLength)
            {
                memmove(pArray->mpValues, pArray->mpValues + 1, pArray->mnLength * sizeof(*pArray->mpValues));
            }
            pArray->mpValues[pArray->mnLength] = NULL;
        }
    }

    return pRet;
}

AptValue* AptArray::sMethod_unshift(AptValue* pThis, int nParams)
{
    if (pThis->isArray())
    {
        AptArray* pArray = pThis->c_array();
        pArray->_reserve(pArray->mnLength + nParams);
        if (nParams)
        {
            memmove(&pArray->mpValues[nParams], pArray->mpValues, pArray->mnLength * sizeof(*pArray->mpValues));
            pArray->mnLength += nParams;
            for (int i = 0; i < nParams; i++)
            {
                pArray->mpValues[i] = NULL;
                pArray->set(i, gAptActionInterpreter.stackAt(i));
            }
        }

        return AptInteger::Create(pArray->mnLength);
    }

    return gpUndefinedValue;
}

int AptArray::defaultSortCompareFunc(const void* a, const void* b)
{
    AptValue* pA = ConvertAptValue(*(AptValue**)a);
    AptValue* pB = ConvertAptValue(*(AptValue**)b);
    EAStringC sA;
    EAStringC sB;
    pA->toString(sA);
    pB->toString(sB);
    return strcmp(sA, sB);
}

int AptArray::scriptFunctionSortFunc(const void* a, const void* b)
{
    if (!gpfnScriptSortFunctionFunction)
    {
        return 0;
    }

    AptValue* pA = ConvertAptValue(*(AptValue**)a);
    AptValue* pB = ConvertAptValue(*(AptValue**)b);
    AptActionSetup oActionSetup;
    void* pSavedValue = gAptActionInterpreter.PrepareForExecution(&oActionSetup);
    gAptActionInterpreter.stackPush(pB);
    gAptActionInterpreter.stackPush(pA);
    gAptActionInterpreter.callFunction(gpfnScriptSortFunctionContext, gpfnScriptSortFunctionFunction, 2);

    int nResult = gAptActionInterpreter.stackAt(0)->toInteger();
    gAptActionInterpreter.stackPop();
    gAptActionInterpreter.CleanupAfterExecution(pSavedValue, &oActionSetup);
    return nResult;
}

AptValue* AptArray::sMethod_sort(AptValue* pThis, int nParams)
{
    if (pThis->isArray())
    {
        AptArray* pArray = pThis->c_array();
        if (nParams == 0)
        {
            qsort(pArray->mpValues, pArray->mnLength, sizeof(AptValue*), defaultSortCompareFunc);
        }
        else
        {
            gpfnScriptSortFunctionFunction = gAptActionInterpreter.stackAt(0);
            gpfnScriptSortFunctionContext = gpfnScriptSortFunctionFunction->c_scriptfunction()->mpCIH;
            qsort(pArray->mpValues, pArray->mnLength, sizeof(AptValue*), scriptFunctionSortFunc);
        }
    }

    return gpUndefinedValue;
}

int AptArray::defaultSortOnCompareFunc(const void* a, const void* b)
{
    AptValue* pA = ConvertAptValue(*(AptValue**)a);
    AptValue* pB = ConvertAptValue(*(AptValue**)b);
    if (pA->isObject() && pB->isObject())
    {
        AptObject* pAObject = pA->c_object();
        AptObject* pBObject = pB->c_object();
        AptValue* pAValue = NULL;
        AptValue* pBValue = NULL;
        if ((pAValue = pAObject->Lookup(&strFieldName)) && (pBValue = pBObject->Lookup(&strFieldName)))
        {
            return defaultSortCompareFunc(&pAValue, &pBValue);
        }
    }
    else if (pA->isArray() && pB->isArray())
    {
        AptValue* pAValue = NULL;
        AptValue* pBValue = NULL;
        pAValue = pA->c_array()->get(atoi(strFieldName));
        pBValue = pB->c_array()->get(atoi(strFieldName));
        return defaultSortCompareFunc(&pAValue, &pBValue);
    }
    else
    {
        return 0;
    }

    return 0;
}

AptValue* AptArray::sMethod_sortOn(AptValue* pThis, int nParams)
{
    if (pThis->isArray())
    {
        AptArray* pArray = pThis->c_array();
        if (nParams > 0)
        {
            gAptActionInterpreter.stackAt(0)->toString(strFieldName);
            qsort(pArray->mpValues, pArray->mnLength, sizeof(AptValue*), defaultSortOnCompareFunc);
            strFieldName.Clear();
        }
    }

    return gpUndefinedValue;
}

AptValue* AptArray::sMethod_reverse(AptValue* pThis, int)
{
    if (pThis->isArray())
    {
        AptArray* pArray = pThis->c_array();
        AptValue* pTemp;
        for (int i = 0; i < pArray->mnLength / 2; i++)
        {
            pTemp = pArray->mpValues[i];
            pArray->mpValues[i] = pArray->mpValues[pArray->mnLength - i - 1];
            pArray->mpValues[pArray->mnLength - i - 1] = pTemp;
        }

        return pThis;
    }
    return gpUndefinedValue;
}

AptValue* AptArray::sMethod_splice(AptValue* pThis, int nParams)
{
    if (pThis->isArray())
    {
        AptArray* pArray = pThis->c_array();
        if (nParams > 0)
        {
            int i;
            int nStart = gAptActionInterpreter.stackAt(0)->toInteger();
            if (nStart < 0)
            {
                nStart += pArray->mnLength;
            }

            int nNumToDelete = pArray->mnLength - nStart;
            if (nParams > 1)
            {
                nNumToDelete = gAptActionInterpreter.stackAt(1)->toInteger();
            }
            if (nNumToDelete > pArray->mnLength - nStart)
            {
                nNumToDelete = pArray->mnLength - nStart;
            }
            if (nStart >= pArray->mnLength)
            {
                nNumToDelete = 0;
            }

            for (i = 0; i < nNumToDelete; i++)
            {
                AptValue* pValue = pArray->GetAt(nStart + i);
                if (pValue)
                {
                    pValue->Release(APT_SOURCE_LOCATION(885));
                }
            }

            memmove(&pArray->mpValues[nStart], &pArray->mpValues[nStart + nNumToDelete],
                    (pArray->mnLength - (nStart + nNumToDelete)) * sizeof(*pArray->mpValues));
            for (i = 0; i < nNumToDelete; i++)
            {
                pArray->mpValues[pArray->mnLength - nNumToDelete + i] = NULL;
            }
            pArray->mnLength -= nNumToDelete;

            if (nParams > 2)
            {
                int nNumToAdd = nParams - 2;
                pArray->_reserve(pArray->mnLength + nNumToAdd);
                memmove(&pArray->mpValues[nStart + nNumToAdd], &pArray->mpValues[nStart],
                        (pArray->mnLength - nStart) * sizeof(*pArray->mpValues));
                pArray->mnLength += nNumToAdd;
                for (i = 0; i < nNumToAdd; i++)
                {
                    pArray->mpValues[nStart + i] = NULL;
                    pArray->set(nStart + i, gAptActionInterpreter.stackAt(i + 2));
                }
            }
        }
        else
        {
            return gpUndefinedValue;
        }

        return pThis;
    }

    return gpUndefinedValue;
}

AptValue* AptArray::sMethod_slice(AptValue* pThis, int nParams)
{
    if (pThis->isArray())
    {
        AptArray* pArray = pThis->c_array();
        AptArray* pNewArray;
        int i;
        int nStart = 0;
        int nEnd = pArray->mnLength;
        if (nParams > 0)
        {
            nStart = gAptActionInterpreter.stackAt(0)->toInteger();
            if (nStart < 0)
            {
                nStart += pArray->mnLength;
            }
        }

        if (nParams > 1)
        {
            nEnd = gAptActionInterpreter.stackAt(1)->toInteger();
            if (nEnd < 0)
            {
                nEnd += pArray->mnLength;
            }
            else if (nEnd > pArray->mnLength)
            {
                nEnd = pArray->mnLength;
            }
        }

        if (nStart > nEnd || nStart < 0 || nEnd < 0)
        {
            return gpUndefinedValue;
        }

        pNewArray = new AptArray();
        for (i = nStart; i < nEnd; i++)
        {
            pNewArray->set(pNewArray->mnLength, pArray->GetAt(i));
        }

        return pNewArray;
    }

    return gpUndefinedValue;
}
