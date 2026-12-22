#include "target/external/apt/source/Apt/AptObject/AptNativeFunction.h"
#include "target/external/apt/source/Apt/AptStringMembers.h"
#include "target/external/apt/include/apt/AptValue/AptString.h"
#include "target/external/apt/include/apt/AptValue/AptString.inl"
#include <stdio.h>
#include "target/external/apt/source/Apt/_Apt.h"
#include "target/external/apt/source/Apt/AptActionInterpreter.inl"
#include "target/external/apt/source/Apt/AptValue/AptInteger.inl"
#include "target/external/apt/source/Apt/string/EAString.inl"

AptNativeFunction* AptString::psMethod_charAt;
AptNativeFunction* AptString::psMethod_charCodeAt;
AptNativeFunction* AptString::psMethod_concat;
AptNativeFunction* AptString::psMethod_fromCharCode;
AptNativeFunction* AptString::psMethod_indexOf;
AptNativeFunction* AptString::psMethod_lastIndexOf;
AptNativeFunction* AptString::psMethod_slice;
AptNativeFunction* AptString::psMethod_split;
AptNativeFunction* AptString::psMethod_substr;
AptNativeFunction* AptString::psMethod_substring;
AptNativeFunction* AptString::psMethod_toLowerCase;
AptNativeFunction* AptString::psMethod_toUpperCase;

AptString::AptString() : AptValueNoGC(AptVFT_StringValue) { mpNext = NULL; }

AptString::~AptString() {}

AptString::AptString(const char* szValue) : AptValueNoGC(AptVFT_StringValue), str(szValue) { mpNext = NULL; }

void AptString::DeleteThis() { Destroy(); }

void AptString::ForceDelete() { Destroy(); }

void AptString::CleanNativeFunctions()
{
    APT_RELEASE_NATIVE(psMethod_charAt, SOURCE_LINE(155));
    APT_RELEASE_NATIVE(psMethod_charCodeAt, SOURCE_LINE(156));
    APT_RELEASE_NATIVE(psMethod_concat, SOURCE_LINE(157));
    APT_RELEASE_NATIVE(psMethod_fromCharCode, SOURCE_LINE(158));
    APT_RELEASE_NATIVE(psMethod_indexOf, SOURCE_LINE(159));
    APT_RELEASE_NATIVE(psMethod_lastIndexOf, SOURCE_LINE(160));
    APT_RELEASE_NATIVE(psMethod_slice, SOURCE_LINE(161));
    APT_RELEASE_NATIVE(psMethod_split, SOURCE_LINE(162));
    APT_RELEASE_NATIVE(psMethod_substr, SOURCE_LINE(163));
    APT_RELEASE_NATIVE(psMethod_substring, SOURCE_LINE(164));
    APT_RELEASE_NATIVE(psMethod_toLowerCase, SOURCE_LINE(165));
    APT_RELEASE_NATIVE(psMethod_toUpperCase, SOURCE_LINE(166));
}

AptValue* AptString::sMethod_charAt(AptValue* pThis, int)
{
    AptValue* pIndex = gAptActionInterpreter.stackAt(0);
    int nIndex = pIndex->toInteger();
    EAStringC* pLocalString = pThis->c_string()->GetInternalString();
    if (nIndex < 0)
    {
        return gpUndefinedValue;
    }

    const char* pBuffer = pLocalString->UTF8_GetBuffer(nIndex);
    if (!pBuffer)
    {
        return gpUndefinedValue;
    }

    EAStringC localString;
    localString.UTF8_Append(pBuffer, 1);
    AptString* pReturnedString = AptString::Create();
    pReturnedString->cpy(&localString);
    return pReturnedString;
}

AptValue* AptString::sMethod_charCodeAt(AptValue* pThis, int)
{
    AptValue* pIndex = gAptActionInterpreter.stackAt(0);
    int nIndex = pIndex->toInteger();
    EAStringC* pLocalString = pThis->c_string()->GetInternalString();
    if (nIndex < 0)
    {
        return gpUndefinedValue;
    }

    const char* pBuffer = pLocalString->UTF8_GetBuffer(nIndex);
    if (!pBuffer)
    {
        return gpUndefinedValue;
    }

    char strBuffer[8];
    int unicode = EAStringC::UTF8_GetCharacter(pBuffer);
    sprintf(strBuffer, "%d", unicode);
    EAStringC localString(strBuffer);
    AptString* pReturnedString = AptString::Create();
    pReturnedString->cpy(&localString);
    return pReturnedString;
}

AptValue* AptString::sMethod_concat(AptValue* pThis, int nParams)
{
    EAStringC sResult;
    pThis->toString(sResult);
    for (int i = 0; i < nParams; i++)
    {
        EAStringC sAdd;
        AptValue* pVal = gAptActionInterpreter.stackAt(i);
        pVal->toString(sAdd);
        sResult += sAdd;
    }

    AptString* pStr = AptString::Create();
    pStr->str = sResult;
    return pStr;
}

AptValue* AptString::sMethod_fromCharCode(AptValue*, int nParams)
{
    EAStringC localString(nParams * 2);
    for (int i = 0; i < nParams; i++)
    {
        AptValue* pAptCode = gAptActionInterpreter.stackAt(i);
        int unicode = pAptCode->toInteger();
        EAStringC strOneCode;
        strOneCode.UTF8_Initialize(unicode);
        localString += strOneCode;
    }

    AptString* pReturnedString = AptString::Create();
    pReturnedString->cpy(&localString);
    return pReturnedString;
}

AptValue* AptString::sMethod_indexOf(AptValue* pThis, int nParams)
{
    EAStringC sString;
    EAStringC sLookFor;
    int nStartOffsset = 0;
    pThis->toString(sString);
    if (nParams == 0)
    {
        return gpUndefinedValue;
    }

    AptValue* pLookFor = gAptActionInterpreter.stackAt(0);
    pLookFor->toString(sLookFor);
    if (nParams == 2)
    {
        AptValue* pStartOffset = gAptActionInterpreter.stackAt(1);
        nStartOffsset = pStartOffset->toInteger();
        if (nStartOffsset < 0)
        {
            nStartOffsset = 0;
        }
    }

    return AptInteger::Create(sString.UTF8_Find(sLookFor, nStartOffsset));
}

AptValue* AptString::sMethod_lastIndexOf(AptValue*, int) { return gpUndefinedValue; }

AptValue* AptString::sMethod_slice(AptValue* pThis, int nParams)
{
    EAStringC sString;
    int nStart = -1;
    int nEnd = 9999999;
    if (nParams == 0)
    {
        return gpUndefinedValue;
    }

    if (nParams >= 1)
    {
        AptValue* pStart = gAptActionInterpreter.stackAt(0);
        nStart = pStart->toInteger();
    }
    if (nParams >= 2)
    {
        AptValue* pEnd = gAptActionInterpreter.stackAt(1);
        nEnd = pEnd->toInteger();
    }

    pThis->toString(sString);
    int nStrLen = sString.UTF8_Size();
    if (nStart < 0)
    {
        nStart += nStrLen;
    }
    if (nEnd < 0)
    {
        nEnd += nStrLen;
    }

    if (nStart < 0)
    {
        nStart = 0;
    }
    if (nEnd < 0)
    {
        nEnd = 0;
    }
    if (nStart >= nStrLen)
    {
        nStart = nStrLen;
    }
    if (nEnd >= nStrLen)
    {
        nEnd = nStrLen;
    }

    EAStringC newString;
    newString = sString.UTF8_Mid(nStart, nEnd - nStart);
    AptString* pSubStr = AptString::Create();
    pSubStr->str = newString;
    return pSubStr;
}

AptValue* AptString::sMethod_split(AptValue* pThis, int nParams)
{
    AptArray* pArray = new AptArray();
    if (nParams == 0)
    {
        pArray->set(0, pThis);
    }
    else if (nParams >= 1)
    {
        EAStringC sSeps;
        AptValue* pStr = gAptActionInterpreter.stackAt(0);
        int nLimit = 999999;
        pStr->toString(sSeps);
        if (nParams >= 2)
        {
            nLimit = gAptActionInterpreter.stackAt(1)->toInteger();
        }

        EAStringC localString(*pThis->c_string()->GetInternalString());
        int nSepSize = sSeps.Size();
        if (nSepSize == 0)
        {
            int iChar;
            int i;
            const char* pBuffer = localString.c_str();
            for (i = 0; i < nLimit; i++)
            {
                pBuffer = EAStringC::UTF8_ReadCharacter(pBuffer, &iChar);
                if (!iChar)
                {
                    break;
                }

                EAStringC subString;
                subString.UTF8_Initialize(iChar);
                AptString* pTemp = AptString::Create();
                pTemp->cpy(subString);
                pArray->set(i, pTemp);
            }
        }
        else
        {
            int lastIndex = 0;
            int i = 0;
            const char* pBuffer = localString.c_str();
            while (i < nLimit)
            {
                int index = localString.Find(sSeps, lastIndex);
                if (index == -1)
                {
                    AptString* pTemp = AptString::Create();
                    EAStringC subString;
                    if (lastIndex != index)
                    {
                        const char* pLocalBuffer = localString.c_str();
                        subString.Append(pLocalBuffer + lastIndex, index - lastIndex);
                    }
                    pTemp->cpy(&subString);
                    pArray->set(i, pTemp);
                    break;
                }

                AptString* pTemp = AptString::Create();
                EAStringC subString;
                subString.Append(pBuffer + lastIndex, index - lastIndex);
                pTemp->cpy(&subString);
                pArray->set(i, pTemp);
                lastIndex = index + nSepSize;
                i++;
            }
        }
    }

    return pArray;
}

AptValue* AptString::sMethod_substr(AptValue* pThis, int nParams)
{
    EAStringC sString;
    int nStart = -1;
    int nLength = 9999999;
    if (nParams == 0)
    {
        return gpUndefinedValue;
    }

    if (nParams >= 1)
    {
        AptValue* pStart = gAptActionInterpreter.stackAt(0);
        nStart = pStart->toInteger();
    }
    if (nParams >= 2)
    {
        AptValue* pLength = gAptActionInterpreter.stackAt(1);
        nLength = pLength->toInteger();
    }

    pThis->toString(sString);
    int nStrLen = sString.UTF8_Size();
    if (nStart < 0)
    {
        nStart += nStrLen;
    }

    AptString* pSubStr = AptString::Create();
    pSubStr->str = sString.UTF8_Mid(nStart, nLength);
    return pSubStr;
}

AptValue* AptString::sMethod_substring(AptValue* pThis, int nParams)
{
    EAStringC sString;
    int nStart = -1;
    int nEnd = 9999999;
    if (nParams == 0)
    {
        return gpUndefinedValue;
    }

    if (nParams >= 1)
    {
        AptValue* pStart = gAptActionInterpreter.stackAt(0);
        nStart = pStart->toInteger();
    }
    if (nParams >= 2)
    {
        AptValue* pEnd = gAptActionInterpreter.stackAt(1);
        nEnd = pEnd->toInteger();
    }

    if (nStart > nEnd)
    {
        int nTemp = nEnd;
        nEnd = nStart;
        nStart = nTemp;
    }

    if (nStart < 0)
    {
        nStart = 0;
    }
    if (nEnd < 0)
    {
        nEnd = 0;
    }

    if (nStart > nEnd)
    {
        int nTemp = nEnd;
        nEnd = nStart;
        nStart = nTemp;
    }

    pThis->toString(sString);
    AptString* pSubStr = AptString::Create();
    pSubStr->str = sString.UTF8_Mid(nStart, nEnd - nStart);
    return pSubStr;
}

AptValue* AptString::sMethod_toLowerCase(AptValue* pThis, int)
{
    EAStringC sNew;
    pThis->toString(sNew);
    sNew.UTF8_MakeLower();
    AptString* pStr = AptString::Create();
    pStr->str = sNew;
    return pStr;
}

AptValue* AptString::sMethod_toUpperCase(AptValue* pThis, int)
{
    EAStringC sNew;
    pThis->toString(sNew);
    sNew.UTF8_MakeUpper();
    AptString* pStr = AptString::Create();
    pStr->str = sNew;
    return pStr;
}

AptValue* AptString::objectMemberLookup(AptValue* const pContext, const AptNativeString* const pName) const
{
    StringMembers* pProp = pContext ? StringMembersIndex::in_word_set(pName->c_str(), pName->Size()) : NULL;
    if (pProp)
    {
        switch (pProp->nIndex)
        {
            case StringMember_length:
            {
                EAStringC sBuf;
                pContext->toString(sBuf);
                return AptInteger::Create(sBuf.UTF8_Size());
            }
            case StringMember_charAt:
                APT_NATIVE_METHOD(psMethod_charAt, sMethod_charAt, SOURCE_LINE(548));
            case StringMember_charCodeAt:
                APT_NATIVE_METHOD(psMethod_charCodeAt, sMethod_charCodeAt, SOURCE_LINE(552));
            case StringMember_concat:
                APT_NATIVE_METHOD(psMethod_concat, sMethod_concat, SOURCE_LINE(556));
            case StringMember_fromCharCode:
                APT_NATIVE_METHOD(psMethod_fromCharCode, sMethod_fromCharCode, SOURCE_LINE(560));
            case StringMember_indexOf:
                APT_NATIVE_METHOD(psMethod_indexOf, sMethod_indexOf, SOURCE_LINE(564));
            case StringMember_lastIndexOf:
                APT_NATIVE_METHOD(psMethod_lastIndexOf, sMethod_lastIndexOf, SOURCE_LINE(568));
            case StringMember_slice:
                APT_NATIVE_METHOD(psMethod_slice, sMethod_slice, SOURCE_LINE(572));
            case StringMember_split:
                APT_NATIVE_METHOD(psMethod_split, sMethod_split, SOURCE_LINE(576));
            case StringMember_substr:
                APT_NATIVE_METHOD(psMethod_substr, sMethod_substr, SOURCE_LINE(580));
            case StringMember_substring:
                APT_NATIVE_METHOD(psMethod_substring, sMethod_substring, SOURCE_LINE(584));
            case StringMember_toLowerCase:
                APT_NATIVE_METHOD(psMethod_toLowerCase, sMethod_toLowerCase, SOURCE_LINE(588));
            case StringMember_toUpperCase:
                APT_NATIVE_METHOD(psMethod_toUpperCase, sMethod_toUpperCase, SOURCE_LINE(592));
        }
    }

    return NULL;
}

AptString* AptString::Create(const char* szValue)
{
    AptString* pString = StringPool::spFirstFree;
    if (pString)
    {
        StringPool::spFirstFree = pString->mpNext;
        pString->SetReleaseAtEnd();
        gpValuesToRelease->PushValue(pString);
        if (!pString->str.IsEmpty())
        {
            pString->str.ReserveSize(0);
        }
        pString->cpy(szValue);
        return pString;
    }
    return new AptString(szValue);
}
