#include <string.h>
#include <stdio.h>
#include <ctype.h>
#include <stdarg.h>
#include "target/external/apt/source/Apt/string/EAString.inl"

char EAStringC::s_EmptyInternalData[9] = { 1, 1 };
AptUserFunctions* EAStringC::sAptCallbacks;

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
    char* pStrBuffer = GetInternalBuffer();
    memcpy(pStrBuffer + uLength1, strText.GetBuffer(), uLength2 + 1);
    return *this;
}

EAStringC& EAStringC::operator+=(const char* const pStrText)
{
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
    char* pStrBuffer = GetInternalBuffer();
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
    unsigned int uLength1;
    unsigned int uLength2;
    const char* pStrCount = pStrText;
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
    char* pStrBuffer = GetInternalBuffer();
    memcpy(pStrBuffer + uLength1, pStrText, uLength2);
    return *this;
}

void EAStringC::Format(const char* pStrFormat, ...)
{
    va_list Args;
    va_start(Args, pStrFormat);
    vsFormat(pStrFormat, Args);
}

void EAStringC::vsFormat(const char* const pStrFormat, __va_list_struct* Args)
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
    if (iStart >= (int)GetLength())
    {
        return -1;
    }
    if (iStart < 0)
    {
        iStart = 0;
    }
    const char* pFound = strstr(GetBuffer() + iStart, pStrText);
    if (pFound)
    {
        int iPos = pFound - GetBuffer();
        return iPos;
    }
    return -1;
}

int EAStringC::Find(char cChar, int iStart) const
{
    if (iStart >= (int)GetLength())
    {
        return -1;
    }
    if (iStart < 0)
    {
        iStart = 0;
    }
    const char* pFound = strchr(GetBuffer() + iStart, cChar);
    if (pFound)
    {
        int iPos = pFound - GetBuffer();
        return iPos;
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
    if (iClampedIndex == 0)
    {
        int newSize = iOldSize - iClampedEnd;
        ChangeBuffer(newSize, iClampedEnd, newSize, CB_PUSH_ZERO, newSize);
        return newSize;
    }
    if (iClampedEnd == iOldSize)
    {
        ChangeBuffer(iClampedIndex, 0, iClampedIndex, CB_PUSH_ZERO, iClampedIndex);
        return iClampedIndex;
    }
    char* pOldBuffer = GetInternalBuffer();
    ChangeBuffer(iClampedIndex + (iOldSize - iClampedEnd), 0, iClampedIndex, CB_NO_PUSH_ZERO,
                 iClampedIndex + (iOldSize - iClampedEnd));
    memcpy(GetInternalBuffer() + iClampedIndex, pOldBuffer + iClampedEnd, iOldSize - iClampedEnd + 1);
    return iClampedIndex + (iOldSize - iClampedEnd);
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
    int iSize = GetLength() - iClampedFirst;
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
    int i;
    ChangeBuffer(nLength, 0, nLength, CB_PUSH_ZERO, nLength);
    char* pBuffer = GetInternalBuffer();
    for (i = 0; i < nLength; i++, pBuffer++)
    {
        *pBuffer = tolower(*pBuffer);
    }
    return *this;
}

EAStringC& EAStringC::TrimRight(const char* const pStrText)
{
    unsigned int uSize = GetLength();
    const char* pBuffer = GetBuffer() + uSize - 1;
    unsigned int i;
    for (i = 0; i < uSize; i++)
    {
        char cChar = *pBuffer--;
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
    int iClampedFirst = iFirst;
    if (iFirst < 0)
    {
        iClampedFirst = 0;
    }
    pBufferStart = c_str();
    const char* pBufferFirst = UTF8_GetBuffer(pBufferStart, iClampedFirst);
    if (!pBufferFirst)
    {
        return EAStringC(EMPTY_STRING);
    }
    return Mid(pBufferFirst - pBufferStart);
}

EAStringC EAStringC::UTF8_Mid(int iFirst, int iCount) const
{
    if (iFirst < 0)
    {
        iCount -= iFirst;
        iFirst = 0;
    }
    int iClampedFirst = iFirst;
    int iClampedCount = iCount;
    if (iClampedCount <= 0)
    {
        return EAStringC(EMPTY_STRING);
    }
    const char* pBufferStart = c_str();
    const char* pBufferFirst = UTF8_GetBuffer(pBufferStart, iClampedFirst);
    if (!pBufferFirst)
    {
        return EAStringC(EMPTY_STRING);
    }
    const char* pBufferCount = UTF8_GetBuffer(pBufferFirst, iClampedCount);
    if (pBufferCount == NULL)
    {
        return Mid(pBufferFirst - pBufferStart);
    }
    else
    {
        return Mid(pBufferFirst - pBufferStart, pBufferCount - pBufferFirst);
    }
}

EAStringC& EAStringC::UTF8_Append(const char* const pStrText, int iSize)
{
    int iCharacter;
    const char* pBuffer = pStrText;
    for (int i = 0; i < iSize; i++)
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
    int i;
    const char* pBufferStart = c_str();
    const char* pBuffer = UTF8_GetBuffer(pBufferStart, iStart);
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
    int iFoundUTF8 = iStart;
    const char* pCurrentBuffer = pBufferStart;
    for (i = iStartASCII; i < iFoundASCII;)
    {
        int iSize = UTF8_GetCharacterSize(pCurrentBuffer);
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
    }
    else
    {
        char* pOldBuffer = GetInternalBuffer();
        DebugDataC* pData = m_pData;
        if (uSizeToReserve)
        {
            unsigned int uRealReservedSize = uSizeToReserve;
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
