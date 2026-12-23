#include "target/external/apt/source/Apt/_Apt.h"
#include <string.h>
#include <stdio.h>
#include <ctype.h>
#include <stdarg.h>
#include "target/external/apt/source/Apt/_Apt.inl"

char EAStringC::s_EmptyInternalData[kBufferOverhead] = { 1, 1 };
AptUserFunctions* EAStringC::sAptCallbacks = NULL;

EAStringC::EAStringC(unsigned int uSize)
{
    if (uSize)
    {
        AllocateBuffer(uSize);
        SetInternalSize(0);
        InvalidateHashValue();
        *GetInternalBuffer() = 0;
    }
    else
    {
        m_pData = (DebugDataC*)s_EmptyInternalData;
        IncreaseInternalRefCount();
    }
}

EAStringC::EAStringC(unsigned int uChar, unsigned int uLength)
{
    if (uLength)
    {
        AllocateBuffer(uLength);
        memset(GetInternalBuffer(), uChar, uLength);
        SetInternalSize(uLength);
        InvalidateHashValue();
        GetInternalBuffer()[uLength] = 0;
    }
    else
    {
        m_pData = (DebugDataC*)s_EmptyInternalData;
        IncreaseInternalRefCount();
    }
}

EAStringC& EAStringC::operator+=(const EAStringC& strText)
{
    char* pStrBuffer;
    unsigned int uLength1 = GetLength();
    if (uLength1 == 0)
    {
        *this = strText;
        return *this;
    }

    unsigned int uLength2 = strText.GetLength();
    if (uLength2 == 0)
    {
        return *this;
    }

    ChangeBuffer(uLength1 + uLength2, 0, uLength1, CB_NO_PUSH_ZERO, uLength1 + uLength2);
    pStrBuffer = GetInternalBuffer();
    memcpy(pStrBuffer + uLength1, strText.GetBuffer(), uLength2 + 1);
    return *this;
}

EAStringC EAStringC::operator+(const char* const pStrText) const
{
    unsigned int uLength1 = GetLength();
    if (uLength1 == 0)
    {
        return EAStringC(pStrText);
    }

    unsigned int uLength2 = strlen(pStrText);
    if (uLength2 == 0)
    {
        return *this;
    }

    EAStringC strNewText(uLength1 + uLength2);
    char* pStrBuffer = strNewText.GetInternalBuffer();
    memcpy(pStrBuffer, GetBuffer(), uLength1);
    memcpy(pStrBuffer + uLength1, pStrText, uLength2);
    pStrBuffer[uLength1 + (int)uLength2] = 0;
    strNewText.SetInternalSize(uLength1 + uLength2);
    strNewText.InvalidateHashValue();
    return strNewText;
}

EAStringC& EAStringC::operator+=(const char* const pStrText)
{
    char* pStrBuffer;
    unsigned int uLength1 = GetLength();
    if (uLength1 == 0)
    {
        *this = EAStringC(pStrText);
        return *this;
    }

    unsigned int uLength2 = strlen(pStrText);
    if (uLength2 == 0)
    {
        return *this;
    }

    ChangeBuffer(uLength1 + uLength2, 0, uLength1, CB_NO_PUSH_ZERO, uLength1 + uLength2);
    pStrBuffer = GetInternalBuffer();
    memcpy(pStrBuffer + uLength1, pStrText, uLength2 + 1);
    return *this;
}

EAStringC operator+(const char* const pStrText, const EAStringC& strText)
{
    unsigned int uLength1;
    unsigned int uLength2 = strText.GetLength();
    if (uLength2 == 0)
    {
        return EAStringC(pStrText);
    }

    uLength1 = strlen(pStrText);
    if (uLength1 == 0)
    {
        return strText;
    }

    EAStringC strNewText(uLength1 + uLength2);
    char* pStrBuffer = strNewText.GetInternalBuffer();
    memcpy(pStrBuffer, pStrText, uLength1);
    memcpy(pStrBuffer + uLength1, strText.GetBuffer(), uLength2);
    pStrBuffer[uLength1 + (int)uLength2] = 0;
    strNewText.SetInternalSize(uLength1 + uLength2);
    strNewText.InvalidateHashValue();
    return strNewText;
}

EAStringC& EAStringC::Duplicate(const EAStringC& strText)
{
    unsigned int uLength = strText.GetLength();
    ReserveSize(uLength);
    char* pStrBuffer = GetInternalBuffer();
    memcpy(pStrBuffer, strText.GetBuffer(), uLength);
    pStrBuffer[uLength] = 0;
    SetInternalSize(uLength);
    m_pData->m_uHash = strText.m_pData->m_uHash;
    return *this;
}

void EAStringC::ReserveSize(unsigned int uSize)
{
    unsigned int uCopySize = GetLength();
    if (uCopySize > uSize)
    {
        uCopySize = uSize;
    }

    ChangeBuffer(uSize, 0, uCopySize, CB_PUSH_ZERO, uCopySize);
}

bool EAStringC::IsEnoughSize(unsigned int uSize) const { return GetInternalMaxSize() > uSize; }

EAStringC& EAStringC::Append(const char* const pStrText, unsigned int uMaxLength)
{
    const char* pStrCount = pStrText;
    char* pStrBuffer;
    unsigned int uLength1;
    unsigned int uLength2;
    for (uLength2 = 0; uLength2 < uMaxLength; uLength2++)
    {
        if (*pStrCount++ == 0)
        {
            break;
        }
    }

    if (uLength2 == 0)
    {
        return *this;
    }

    uLength1 = GetLength();
    ChangeBuffer(uLength1 + uLength2, 0, uLength1, CB_PUSH_ZERO, uLength1 + uLength2);
    pStrBuffer = GetInternalBuffer();
    memcpy(pStrBuffer + uLength1, pStrText, uLength2);
    return *this;
}

void EAStringC::Format(const char* pStrFormat, ...)
{
    va_list Args;
    va_start(Args, pStrFormat);
    vsFormat(pStrFormat, Args);
    va_end(Args);
}

void EAStringC::vsFormat(const char* const pStrFormat, va_list Args)
{
    int iSize = strlen(pStrFormat) * 4;
    int iFilled;
    char* pStrBuffer;
    for (;;)
    {
        ChangeBuffer(iSize, 0, 0, CB_NO_PUSH_ZERO, 0);
        pStrBuffer = GetInternalBuffer();
        iFilled = vsnprintf(pStrBuffer, GetInternalMaxSize(), pStrFormat, Args);
        if (iFilled >= 0)
        {
            break;
        }

        iSize *= 2;
    }

    pStrBuffer[iFilled] = 0;
    SetInternalSize(iFilled);
    InvalidateHashValue();
}

int EAStringC::Find(const char* const pStrText, int iStart) const
{
    const char* pFound;

    if (iStart >= (int)GetLength())
    {
        return -1;
    }

    int iPos = iStart;
    if (iStart < 0)
    {
        iPos = 0;
    }

    pFound = strstr(GetBuffer() + iPos, pStrText);
    if (pFound)
    {
        return pFound - GetBuffer();
    }
    return -1;
}

int EAStringC::Find(char cChar, int iStart) const
{
    const char* pFound;

    if (iStart >= (int)GetLength())
    {
        return -1;
    }

    int iPos = iStart;
    if (iStart < 0)
    {
        iPos = 0;
    }

    pFound = strchr(GetBuffer() + iPos, cChar);
    if (pFound)
    {
        return pFound - GetBuffer();
    }
    return -1;
}

int EAStringC::Delete(int iFirst, int iCount)
{
    int iClampedIndex = iFirst;
    int iClampedEnd = iFirst + iCount;
    if (iCount <= 0)
    {
        Clear();
        return 0;
    }
    if (iClampedEnd <= 0)
    {
        Clear();
        return 0;
    }

    if (iFirst < 0)
    {
        iClampedIndex = 0;
    }

    int iOldSize = GetLength();
    if (iClampedEnd >= iOldSize)
    {
        iClampedEnd = iOldSize;
    }

    int newSize;
    if (iClampedIndex == 0)
    {
        newSize = iOldSize - iClampedEnd;
        ChangeBuffer(newSize, iClampedEnd, newSize, CB_PUSH_ZERO, newSize);
        return newSize;
    }

    if (iClampedEnd == iOldSize)
    {
        ChangeBuffer(iClampedIndex, 0, iClampedIndex, CB_PUSH_ZERO, iClampedIndex);
        return iClampedIndex;
    }

    char* pOldBuffer = GetInternalBuffer();
    newSize = iClampedIndex + (iOldSize - iClampedEnd);
    ChangeBuffer(newSize, 0, iClampedIndex, CB_NO_PUSH_ZERO, newSize);
    memcpy(GetInternalBuffer() + iClampedIndex, pOldBuffer + iClampedEnd, iOldSize - iClampedEnd + 1);
    return newSize;
}

int EAStringC::Replace(const char* const pStrOld, const char* const pStrNew)
{
    int iOldLength = strlen(pStrOld);
    if (iOldLength == 0)
    {
        return 0;
    }

    int iNewLength = strlen(pStrNew);
    int iReplaced = 0;
    int iPos = Find(pStrOld, 0);
    while (iPos >= 0)
    {
        EAStringC strNewText = Left(iPos) + pStrNew;
        strNewText += Mid(iPos + iOldLength);
        *this = strNewText;

        iPos = Find(pStrOld, iPos + iNewLength);
        iReplaced++;
    }

    return iReplaced;
}

int EAStringC::Replace(char cOld, char cNew)
{
    char strOld[2] = "*";
    char strNew[2] = "*";
    strOld[0] = cOld;
    strNew[0] = cNew;
    return Replace(strOld, strNew);
}

EAStringC EAStringC::Left(int iCount) const
{
    if (iCount <= 0)
    {
        return EAStringC(EMPTY_STRING);
    }
    if (iCount >= GetLength())
    {
        return *this;
    }

    EAStringC strText(*this);
    strText.ChangeBuffer(iCount, 0, iCount, CB_PUSH_ZERO, iCount);
    return strText;
}

EAStringC EAStringC::Right(int iCount) const
{
    if (iCount <= 0)
    {
        return EAStringC(EMPTY_STRING);
    }

    int iFirst = GetLength() - iCount;
    if (iFirst <= 0)
    {
        return *this;
    }

    EAStringC strText(*this);
    strText.ChangeBuffer(iCount, iFirst, iCount, CB_PUSH_ZERO, iCount);
    return strText;
}

EAStringC EAStringC::Mid(int iFirst) const
{
    if (iFirst <= 0)
    {
        return *this;
    }

    int iSize = GetLength() - iFirst;
    if (iSize <= 0)
    {
        return EAStringC(EMPTY_STRING);
    }

    EAStringC strText(*this);
    strText.ChangeBuffer(iSize, iFirst, iSize, CB_PUSH_ZERO, iSize);
    return strText;
}

EAStringC EAStringC::Mid(int iFirst, int iCount) const
{
    // POTENTIAL RETAIL BUG: a negative iFirst is clamped, but the copy still starts at iFirst
    int iSize;
    int iClampedFirst = iFirst;
    int iClampedCount = iCount;
    if (iClampedFirst < 0)
    {
        iClampedCount += iClampedFirst;
        iClampedFirst = 0;
    }
    if (iClampedCount <= 0)
    {
        return EAStringC(EMPTY_STRING);
    }

    iSize = GetLength() - iClampedFirst;
    if (iSize <= 0)
    {
        return EAStringC(EMPTY_STRING);
    }

    if (iClampedCount < iSize)
    {
        iSize = iClampedCount;
    }

    EAStringC strText(*this);
    strText.ChangeBuffer(iSize, iFirst, iSize, CB_PUSH_ZERO, iSize);
    return strText;
}

EAStringC& EAStringC::MakeLower()
{
    int nLength = GetLength();
    ChangeBuffer(nLength, 0, nLength, CB_PUSH_ZERO, nLength);
#if defined(EA_PLATFORM_PS2)
    strlwr(GetInternalBuffer());
#else
    int i;
    char* pBuffer = GetInternalBuffer();
    for (i = 0; i < nLength; i++, pBuffer++)
    {
        *pBuffer = tolower(*pBuffer);
    }
#endif
    return *this;
}

EAStringC& EAStringC::MakeUpper()
{
    int nLength = GetLength();
    ChangeBuffer(nLength, 0, nLength, CB_PUSH_ZERO, nLength);
#if defined(EA_PLATFORM_PS2)
    strupr(GetInternalBuffer());
#else
    int i;
    char* pBuffer = GetInternalBuffer();
    for (i = 0; i < nLength; i++, pBuffer++)
    {
        *pBuffer = toupper(*pBuffer);
    }
#endif
    return *this;
}

EAStringC& EAStringC::TrimRight(char cChar)
{
    unsigned int uSize = GetLength();
    const char* pBuffer = GetBuffer() + uSize - 1;
    unsigned int i;
    for (i = 0; i < uSize; i++)
    {
        if (*pBuffer-- != cChar)
        {
            break;
        }
    }

    uSize -= i;
    ChangeBuffer(uSize, 0, uSize, CB_PUSH_ZERO, uSize);
    return *this;
}

EAStringC& EAStringC::TrimRight(const char* const pStrText)
{
    const char* pBuffer;
    char cChar;
    unsigned int i;
    unsigned int uSize = GetLength();
    pBuffer = GetBuffer() + uSize - 1;
    for (i = 0; i < uSize; i++)
    {
        cChar = *pBuffer--;
        if (!strchr(pStrText, cChar))
        {
            break;
        }
    }

    EAStringC strText;
    strText = Left(uSize - i);
    *this = strText;
    return *this;
}

bool EAStringC::StartWith(const char* const pStrText) const
{
    unsigned int uLength = strlen(pStrText);
    if (GetLength() < uLength)
    {
        return false;
    }
    return memcmp(GetBuffer(), pStrText, uLength) == 0;
}

bool EAStringC::StartWithNoCase(const char* const pStrText) const
{
    unsigned int uLength = strlen(pStrText);
    if (GetLength() < uLength)
    {
        return false;
    }
    return strnicmp(GetBuffer(), pStrText, uLength) == 0;
}

bool EAStringC::EndWith(const char* const pStrText) const
{
    unsigned int uLength1 = GetLength();
    unsigned int uLength2 = strlen(pStrText);
    if (uLength1 < uLength2)
    {
        return false;
    }
    return memcmp(GetBuffer() + uLength1 - uLength2, pStrText, uLength2) == 0;
}

bool EAStringC::StartWithRemove(const char* const pStrText)
{
    unsigned int uLength = strlen(pStrText);
    if (GetLength() < uLength)
    {
        return false;
    }

    if (memcmp(GetBuffer(), pStrText, uLength) == 0)
    {
        *this = Mid(uLength);
        return true;
    }
    return false;
}

bool EAStringC::EndWithRemove(const char* const pStrText)
{
    unsigned int uLength1 = GetLength();
    unsigned int uLength2 = strlen(pStrText);
    if (uLength1 < uLength2)
    {
        return false;
    }

    if (memcmp(GetBuffer() + uLength1 - uLength2, pStrText, uLength2) == 0)
    {
        *this = Left(uLength1 - uLength2);
        return true;
    }
    return false;
}

char* EAStringC::UTF8_GetBuffer(int iIndex) { return UTF8_GetBuffer(c_str(), iIndex); }

int EAStringC::UTF8_Size() const { return UTF8_GetSize(c_str()); }

EAStringC EAStringC::UTF8_Mid(int iFirst) const
{
    const char* pBufferStart;
    const char* pBufferFirst;
    int iClampedFirst = iFirst;
    if (iClampedFirst < 0)
    {
        iClampedFirst = 0;
    }

    pBufferStart = c_str();
    pBufferFirst = UTF8_GetBuffer(pBufferStart, iClampedFirst);
    if (!pBufferFirst)
    {
        return EAStringC(EMPTY_STRING);
    }

    return Mid(pBufferFirst - pBufferStart);
}

EAStringC EAStringC::UTF8_Mid(int iFirst, int iCount) const
{
    // POTENTIAL RETAIL BUG: a negative iFirst makes the count larger
    if (iFirst < 0)
    {
        iCount -= iFirst;
        iFirst = 0;
    }

    if (iCount <= 0)
    {
        return EAStringC(EMPTY_STRING);
    }

    const char* pBufferStart = c_str();
    const char* pBufferFirst = UTF8_GetBuffer(pBufferStart, iFirst);
    if (!pBufferFirst)
    {
        return EAStringC(EMPTY_STRING);
    }

    const char* pBufferCount = UTF8_GetBuffer(pBufferFirst, iCount);
    if (pBufferCount == NULL)
    {
        return Mid(pBufferFirst - pBufferStart);
    }
    return Mid(pBufferFirst - pBufferStart, pBufferCount - pBufferFirst);
}

EAStringC& EAStringC::UTF8_Append(const char* const pStrText, int iSize)
{
    int i;
    int iCharacter;
    const char* pBuffer = pStrText;
    for (i = 0; i < iSize; i++)
    {
        pBuffer = UTF8_ReadCharacter(pBuffer, &iCharacter);
        if (!iCharacter)
        {
            break;
        }
    }

    return Append(pStrText, pBuffer - pStrText);
}

int EAStringC::UTF8_Find(const char* const pStrText, int iStart) const
{
    const char* pBuffer;
    const char* pBufferStart = c_str();
    pBuffer = UTF8_GetBuffer(pBufferStart, iStart);
    if (!pBuffer)
    {
        return -1;
    }

    int iStartASCII = pBuffer - pBufferStart;
    int iFoundASCII = Find(pStrText, iStartASCII);
    if (iFoundASCII < 0)
    {
        return -1;
    }

    int i = iStartASCII;
    int iFoundUTF8 = iStart;
    int iSize;
    const char* pCurrentBuffer = pBufferStart;
    while (i < iFoundASCII)
    {
        iSize = UTF8_GetCharacterSize(pCurrentBuffer);
        pCurrentBuffer += iSize;
        i += iSize;
        iFoundUTF8++;
    }

    return iFoundUTF8;
}

EAStringC& EAStringC::UTF8_MakeLower()
{
    int nLength = GetLength();
    int iCharacter;
    ChangeBuffer(nLength, 0, nLength, CB_PUSH_ZERO, nLength);
    char* pBuffer = GetInternalBuffer();
    for (;;)
    {
        char* pPrevBuffer = pBuffer;
        pBuffer = UTF8_ReadCharacter(pBuffer, &iCharacter);
        if (!iCharacter)
        {
            break;
        }

        UTF8_SetCharacter(pPrevBuffer, tolower(iCharacter));
    }

    return *this;
}

EAStringC& EAStringC::UTF8_MakeUpper()
{
    int nLength = GetLength();
    int iCharacter;
    ChangeBuffer(nLength, 0, nLength, CB_PUSH_ZERO, nLength);
    char* pBuffer = GetInternalBuffer();
    for (;;)
    {
        char* pPrevBuffer = pBuffer;
        pBuffer = UTF8_ReadCharacter(pBuffer, &iCharacter);
        if (!iCharacter)
        {
            break;
        }

        UTF8_SetCharacter(pPrevBuffer, toupper(iCharacter));
    }

    return *this;
}

EAStringC& EAStringC::UTF8_Initialize(int iCharacter)
{
    Clear();
    int iSize = UTF8_GetCharacterSize(iCharacter);
    ReserveSize(iSize);
    UTF8_SetOneCharacter(iCharacter);
    return *this;
}

void EAStringC::ChangeBuffer(unsigned int uSizeToReserve,
                             unsigned int uOffsetCopy,
                             unsigned int uSizeCopy,
                             EAStringC::CBPushZero bPushZero,
                             unsigned int uInternalSize)
{
    DebugDataC* pData;
    unsigned int uRealReservedSize;
    char* pOldBuffer;

    if (GetInternalRefCount() == 1 && uSizeToReserve <= GetInternalMaxSize())
    {
        if (uOffsetCopy)
        {
            memmove(GetInternalBuffer(), GetInternalBuffer() + uOffsetCopy, uSizeCopy);
        }

        SetInternalSize(uInternalSize);
        InvalidateHashValue();
        if (bPushZero)
        {
            GetInternalBuffer()[uInternalSize] = 0;
        }
        return;
    }

    pOldBuffer = GetInternalBuffer();
    pData = m_pData;
    if (uSizeToReserve)
    {
        uRealReservedSize = uSizeToReserve;
        uRealReservedSize += uRealReservedSize >> 3;
        AllocateBuffer(uRealReservedSize);
        SetInternalSize(uInternalSize);
        InvalidateHashValue();
        memcpy(GetInternalBuffer(), pOldBuffer + uOffsetCopy, uSizeCopy);
        if (bPushZero)
        {
            GetInternalBuffer()[uInternalSize] = 0;
        }
    }
    else
    {
        m_pData = (DebugDataC*)s_EmptyInternalData;
        IncreaseInternalRefCount();
    }

    DecreaseInternalRefCount(pData);
}

void EAStringC::InitFromBuffer(const char* const pStrText)
{
    if (*pStrText == 0)
    {
        m_pData = (DebugDataC*)s_EmptyInternalData;
        IncreaseInternalRefCount();
        return;
    }

    int iSize = strlen(pStrText);
    AllocateBuffer(iSize);
    SetInternalSize(iSize);
    InvalidateHashValue();
    memcpy(GetInternalBuffer(), pStrText, iSize + 1);
}

void EAStringC::CalculateHashValue() const { m_pData->m_uHash = CalculateHashValue(GetInternalBuffer()); }
