#ifndef TARGET_EXTERNAL_APT_SOURCE_APT_STRING_EASTRING_INL
#define TARGET_EXTERNAL_APT_SOURCE_APT_STRING_EASTRING_INL

#include <string.h>
#include "target/external/apt/include/apt/DogmaAllocator.h"
#include "target/external/apt/source/Apt/string/EAString.h"

inline void EAStringC::DeallocateBuffer(const void* pBuffer, unsigned int uSize)
{ gpNonGCPoolManager->Deallocate((void*)pBuffer, uSize); }

inline unsigned int EAStringC::GetInternalSize() const { return m_pData->m_uSize; }

inline void EAStringC::SetInternalSize(unsigned int uSize) { m_pData->m_uSize = uSize; }

inline unsigned int EAStringC::GetInternalMaxSize() const { return m_pData->m_uMaxSize; }

inline void EAStringC::SetInternalMaxSize(unsigned int uMaxSize) { m_pData->m_uMaxSize = uMaxSize; }

inline unsigned int EAStringC::GetInternalRefCount() const { return m_pData->m_uRefCount; }

inline void EAStringC::SetInternalRefCount(unsigned int uRefCount) { m_pData->m_uRefCount = uRefCount; }

inline char* EAStringC::GetInternalBuffer() const { return m_pData->m_strText; }

inline void EAStringC::IncreaseInternalRefCount() { m_pData->m_uRefCount++; }

inline void EAStringC::DecreaseInternalRefCount(EAStringC::StringDataC* pData)
{
    if (--pData->m_uRefCount == 0)
    {
        DeallocateBuffer(pData, pData->m_uMaxSize + kBufferOverhead);
    }
}

inline bool EAStringC::IsEmpty() const { return m_pData == (DebugDataC*)s_EmptyInternalData; }

inline char* EAStringC::GetBuffer() const { return GetInternalBuffer(); }

inline char* EAStringC::c_str() const { return GetBuffer(); }

inline char* EAStringC::ConstRawPtr() const { return c_str(); }

inline unsigned int EAStringC::GetLength() const { return GetInternalSize(); }

inline unsigned short EAStringC::GetHashValue() const { return m_pData->m_uHash; }

inline EAStringC::EAStringC() : m_pData((DebugDataC*)s_EmptyInternalData) { IncreaseInternalRefCount(); }

inline EAStringC::EAStringC(EAStringC::EmptyString) : m_pData((DebugDataC*)s_EmptyInternalData)
{ IncreaseInternalRefCount(); }

inline EAStringC::EAStringC(const char* pStrText) { InitFromBuffer(pStrText); }

inline EAStringC::EAStringC(const EAStringC& strText) : m_pData(strText.m_pData) { IncreaseInternalRefCount(); }

inline EAStringC::~EAStringC() { DecreaseInternalRefCount(m_pData); }

inline EAStringC::operator const char*() const { return GetBuffer(); }

inline unsigned int EAStringC::operator[](int index) const { return GetBuffer()[index]; }

inline EAStringC& EAStringC::operator=(const EAStringC& strText)
{
    ((EAStringC&)strText).IncreaseInternalRefCount();
    DecreaseInternalRefCount(m_pData);
    m_pData = strText.m_pData;
    return *this;
}

inline bool EAStringC::operator==(const EAStringC& strText) const
{
    unsigned int uSize = GetLength();
    if (uSize != strText.GetLength())
    {
        return false;
    }
    if (m_pData == strText.m_pData)
    {
        return true;
    }
    if (memcmp(GetInternalBuffer(), strText.GetInternalBuffer(), uSize) == 0)
    {
        return true;
    }
    return false;
}

inline bool EAStringC::operator!=(const EAStringC& strText) const { return (*this == strText) == false; }

inline bool EAStringC::operator==(const char* const pStrText) const { return strcmp(GetBuffer(), pStrText) == 0; }

inline bool EAStringC::operator!=(const char* pStrText) const { return (*this == pStrText) == false; }

inline void EAStringC::Clear()
{
    DecreaseInternalRefCount(m_pData);
    m_pData = (DebugDataC*)s_EmptyInternalData;
    IncreaseInternalRefCount();
}

inline bool EAStringC::Equal(const char* const pStrText) const { return strcmp(GetBuffer(), pStrText) == 0; }

inline bool EAStringC::Equal(const EAStringC& strText) const { return *this == strText; }

inline bool EAStringC::EqualNoCase(const char* const pStrText) const { return stricmp(GetBuffer(), pStrText) == 0; }

inline bool EAStringC::EqualNoCase(const EAStringC& strText) const
{
    unsigned int uSize = GetLength();
    if (uSize != strText.GetLength())
    {
        return false;
    }
    if (m_pData == strText.m_pData)
    {
        return true;
    }
    if (stricmp(GetInternalBuffer(), strText.GetInternalBuffer()) == 0)
    {
        return true;
    }
    return false;
}

inline int EAStringC::CompareNoCase(const EAStringC& strText) const
{
    if (m_pData == strText.m_pData)
    {
        return 0;
    }
    return stricmp(GetBuffer(), strText.GetBuffer());
}

inline bool EAStringC::EqualNoCaseHash(const EAStringC& strText) const
{
    if (m_pData == strText.m_pData)
    {
        return true;
    }
    if (GetHashValue() != strText.GetHashValue())
    {
        return false;
    }
    return stricmp(GetBuffer(), strText.GetBuffer()) == 0;
}

inline int EAStringC::Size() const { return GetLength(); }

inline void EAStringC::Reserve(int iSize) { ReserveSize(iSize); }

inline void EAStringC::AllocateBuffer(unsigned int uSize)
{
    unsigned int uAllocateSize = uSize + kBufferOverhead + (kBufferSizeStep - 1);
    uAllocateSize &= ~(kBufferSizeStep - 1);
    m_pData = (DebugDataC*)gpNonGCPoolManager->Allocate(uAllocateSize);
    SetInternalRefCount(1);
    SetInternalMaxSize(uAllocateSize - kBufferOverhead);
}

inline void EAStringC::MemInitialize(AptUserFunctions* pCallbacks) { sAptCallbacks = pCallbacks; }

inline void EAStringC::MemUninitialize() { sAptCallbacks = NULL; }

inline void EAStringC::Invalidate()
{
    DecreaseInternalRefCount(m_pData);
    m_pData = NULL;
}

inline void EAStringC::Validate()
{
    m_pData = (DebugDataC*)s_EmptyInternalData;
    IncreaseInternalRefCount();
}

inline void EAStringC::Validate(const EAStringC& strText)
{
    m_pData = strText.m_pData;
    IncreaseInternalRefCount();
}

inline bool EAStringC::IsValid() const { return m_pData != NULL; }

inline unsigned short EAStringC::CalculateHashValue(const char* pStrText)
{
    unsigned int uHash = kHashOffsetBasis;
    int c;
    const char* pStr = pStrText;
    while ((c = *pStr++) != 0)
    {
        if (c <= 'Z' && c >= 'A')
        {
            c += 'a' - 'A';
        }

        uHash ^= c;
        uHash *= kHashPrime;
    }

    if ((unsigned short)uHash == 0)
    {
        return kHashValueInsteadOfZero;
    }
    return uHash;
}

inline unsigned short EAStringC::UpdateHashValue() const
{
    if (m_pData->m_uHash == 0)
    {
        CalculateHashValue();
    }
    return m_pData->m_uHash;
}

inline void EAStringC::InvalidateHashValue() const { m_pData->m_uHash = 0; }

inline int EAStringC::UTF8_GetCharacterSize(const char* pBuffer)
{
    unsigned char cChar0 = pBuffer[0];
    if (cChar0 <= 0x7F)
    {
        return 1;
    }
    if ((cChar0 & 0xE0) == 0xC0)
    {
        return 2;
    }
    if ((cChar0 & 0xF0) == 0xE0)
    {
        return 3;
    }
    return 4;
}

inline int EAStringC::UTF8_GetCharacterSize(int iCharacter)
{
    if (iCharacter < 0x80)
    {
        return 1;
    }
    if (iCharacter < 0x800)
    {
        return 2;
    }
    if (iCharacter < 0x10000)
    {
        return 3;
    }
    return 4;
}

inline char* EAStringC::UTF8_GetBuffer(const char* pBuffer, int iIndex)
{
    int i;
    int iCharacter;
    const char* pBufferToParse = pBuffer;
    for (i = 0; i < iIndex; i++)
    {
        pBufferToParse = UTF8_ReadCharacter(pBufferToParse, &iCharacter);
        if (!iCharacter)
        {
            return NULL;
        }
    }

    return (char*)pBufferToParse;
}

inline int EAStringC::UTF8_GetSize(const char* pBuffer)
{
    int nSize = 0;
    int iCharacter;
    const char* pBufferToParse = pBuffer;
    for (;;)
    {
        pBufferToParse = UTF8_ReadCharacter(pBufferToParse, &iCharacter);
        if (!iCharacter)
        {
            break;
        }

        nSize++;
    }

    return nSize;
}

inline int EAStringC::UTF8_GetCharacter(const char* pBuffer)
{
    int unicode;
    unsigned char cChar0 = pBuffer[0];
    unsigned char cChar1;
    unsigned char cChar2;
    unsigned char cChar3;

    if (cChar0 <= 0x7F)
    {
        unicode = cChar0;
    }
    else if ((cChar0 & 0xE0) == 0xC0)
    {
        cChar1 = pBuffer[1];
        unicode = (cChar0 & 0x1F) << 6;
        unicode |= cChar1 & 0x3F;
    }
    else if ((cChar0 & 0xF0) == 0xE0)
    {
        cChar1 = pBuffer[1];
        cChar2 = pBuffer[2];
        unicode = (cChar0 & 0x0F) << 12;
        unicode |= (cChar1 & 0x3F) << 6;
        unicode |= cChar2 & 0x3F;
    }
    else
    {
        cChar1 = pBuffer[1];
        cChar2 = pBuffer[2];
        cChar3 = pBuffer[3];
        unicode = (cChar0 & 0x07) << 18;
        unicode |= (cChar1 & 0x3F) << 12;
        unicode |= (cChar2 & 0x3F) << 6;
        unicode |= cChar3 & 0x3F;
    }

    return unicode;
}

inline void EAStringC::UTF8_SetCharacter(char* pBuffer, int iCharacter)
{
    if (iCharacter < 0x80)
    {
        pBuffer[0] = iCharacter;
    }
    else if (iCharacter < 0x800)
    {
        pBuffer[0] = (iCharacter >> 6) | 0xC0;
        pBuffer[1] = (iCharacter & 0x3F) | 0x80;
    }
    else if (iCharacter < 0x10000)
    {
        pBuffer[0] = (iCharacter >> 12) | 0xE0;
        pBuffer[1] = ((iCharacter >> 6) & 0x3F) | 0x80;
        pBuffer[2] = (iCharacter & 0x3F) | 0x80;
    }
    else
    {
        pBuffer[0] = (iCharacter >> 18) | 0xF0;
        pBuffer[1] = ((iCharacter >> 12) & 0x3F) | 0x80;
        pBuffer[2] = ((iCharacter >> 6) & 0x3F) | 0x80;
        pBuffer[3] = (iCharacter & 0x3F) | 0x80;
    }
}

inline void EAStringC::UTF8_SetOneCharacter(int iCharacter)
{
    char* pBuffer = GetInternalBuffer();
    if (iCharacter < 0x80)
    {
        pBuffer[0] = iCharacter;
        pBuffer[1] = 0;
        SetInternalSize(1);
    }
    else if (iCharacter < 0x800)
    {
        pBuffer[0] = (iCharacter >> 6) | 0xC0;
        pBuffer[1] = (iCharacter & 0x3F) | 0x80;
        pBuffer[2] = 0;
        SetInternalSize(2);
    }
    else if (iCharacter < 0x10000)
    {
        pBuffer[0] = (iCharacter >> 12) | 0xE0;
        pBuffer[1] = ((iCharacter >> 6) & 0x3F) | 0x80;
        pBuffer[2] = (iCharacter & 0x3F) | 0x80;
        pBuffer[3] = 0;
        SetInternalSize(3);
    }
    else
    {
        pBuffer[0] = (iCharacter >> 18) | 0xF0;
        pBuffer[1] = ((iCharacter >> 12) & 0x3F) | 0x80;
        pBuffer[2] = ((iCharacter >> 6) & 0x3F) | 0x80;
        pBuffer[3] = (iCharacter & 0x3F) | 0x80;
        pBuffer[4] = 0;
        SetInternalSize(4);
    }

    InvalidateHashValue();
}

inline char* EAStringC::UTF8_ReadCharacter(const char* pBuffer, int* pCharacter)
{
    int unicode;
    unsigned char cChar0 = pBuffer[0];
    unsigned char cChar1;
    unsigned char cChar2;
    unsigned char cChar3;
    const char* pCurrentBuffer;

    if (cChar0 <= 0x7F)
    {
        unicode = cChar0;
        pCurrentBuffer = pBuffer + 1;
    }
    else if ((cChar0 & 0xE0) == 0xC0)
    {
        cChar1 = pBuffer[1];
        unicode = (cChar0 & 0x1F) << 6;
        unicode |= cChar1 & 0x3F;
        pCurrentBuffer = pBuffer + 2;
    }
    else if ((cChar0 & 0xF0) == 0xE0)
    {
        cChar1 = pBuffer[1];
        cChar2 = pBuffer[2];
        unicode = (cChar0 & 0x0F) << 12;
        unicode |= (cChar1 & 0x3F) << 6;
        unicode |= cChar2 & 0x3F;
        pCurrentBuffer = pBuffer + 3;
    }
    else
    {
        cChar1 = pBuffer[1];
        cChar2 = pBuffer[2];
        cChar3 = pBuffer[3];
        unicode = (cChar0 & 0x07) << 18;
        unicode |= (cChar1 & 0x3F) << 12;
        unicode |= (cChar2 & 0x3F) << 6;
        unicode |= cChar3 & 0x3F;
        pCurrentBuffer = pBuffer + 4;
    }

    *pCharacter = unicode;
    return (char*)pCurrentBuffer;
}

#endif
