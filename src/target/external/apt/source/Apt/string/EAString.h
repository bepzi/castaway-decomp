#ifndef TARGET_EXTERNAL_APT_SOURCE_APT_STRING_EASTRING_H
#define TARGET_EXTERNAL_APT_SOURCE_APT_STRING_EASTRING_H

#include <stdarg.h>
#include "target/external/apt/include/apt/AptSharedPtr.h"

struct AptUserFunctions;
class DebugDataC;

class EAStringC
{
public:
    enum EmptyString
    {
        EMPTY_STRING = 0
    };
    enum CBPushZero
    {
        CB_NO_PUSH_ZERO = 0,
        CB_PUSH_ZERO = 1
    };

public:
    class StringDataC;
    class StringDataC
    {
    public:
        unsigned short m_uRefCount;
        unsigned short m_uSize;
        unsigned short m_uMaxSize;
        unsigned short m_uHash;
    };

    static const unsigned int kBufferOverhead = sizeof(StringDataC) + 1;
    static const unsigned int kBufferSizeStep = 4;

    static const unsigned int kHashOffsetBasis = 0x811C9DC5;
    static const unsigned int kHashPrime = 0x01000193;
    static const unsigned short kHashValueInsteadOfZero = 0x4567;

public:
    static void DeallocateBuffer(const void* pBuffer, unsigned int uSize);
    unsigned int GetInternalSize() const;
    void SetInternalSize(unsigned int uSize);
    unsigned int GetInternalMaxSize() const;
    void SetInternalMaxSize(unsigned int uMaxSize);
    unsigned int GetInternalRefCount() const;
    void SetInternalRefCount(unsigned int uRefCount);
    char* GetInternalBuffer() const;
    void IncreaseInternalRefCount();
    static void DecreaseInternalRefCount(EAStringC::StringDataC* pData);
    bool IsEmpty() const;
    char* GetBuffer() const;
    char* c_str() const;
    char* ConstRawPtr() const;
    unsigned int GetLength() const;
    unsigned short GetHashValue() const;
    EAStringC();
    EAStringC(EAStringC::EmptyString);
    EAStringC(const char* pStrText);
    EAStringC(const EAStringC& strText);
    ~EAStringC();
    operator const char*() const;
    unsigned int operator[](int index) const;
    EAStringC& operator=(const EAStringC& strText);
    bool operator==(const EAStringC& strText) const;
    bool operator!=(const EAStringC& strText) const;
    bool operator==(const char* pStrText) const;
    bool operator!=(const char* pStrText) const;
    void Clear();
    bool Equal(const char* const pStrText) const;
    bool Equal(const EAStringC& strText) const;
    bool EqualNoCase(const char* const pStrText) const;
    bool EqualNoCase(const EAStringC& strText) const;
    int CompareNoCase(const EAStringC& strText) const;
    bool EqualNoCaseHash(const EAStringC& strText) const;
    int Size() const;
    void Reserve(int iSize);
    void AllocateBuffer(unsigned int uSize);
    static void MemInitialize(AptUserFunctions* pCallbacks);
    static void MemUninitialize();
    void Invalidate();
    void Validate();
    void Validate(const EAStringC& strText);
    bool IsValid() const;
    static unsigned short CalculateHashValue(const char* pStrText);
    unsigned short UpdateHashValue() const;
    EAStringC(unsigned int uSize);
    EAStringC(unsigned int uChar, unsigned int uLength);
    EAStringC& operator+=(const EAStringC& strText);
    EAStringC operator+(const char* pStrText) const;
    EAStringC& operator+=(const char* pStrText);
    EAStringC& Duplicate(const EAStringC& strText);
    void ReserveSize(unsigned int uSize);
    bool IsEnoughSize(unsigned int uSize) const;
    EAStringC& Append(const char* pStrText, unsigned int uMaxLength);
    void Format(const char* pStrFormat, ...);
    void vsFormat(const char* pStrFormat, va_list Args);
    int Find(const char* pStrText, int iStart) const;
    int Find(char cChar, int iStart) const;
    int Delete(int iFirst, int iCount);
    int Replace(const char* pStrOld, const char* pStrNew);
    int Replace(char cOld, char cNew);
    EAStringC Left(int iCount) const;
    EAStringC Right(int iCount) const;
    EAStringC Mid(int iFirst) const;
    EAStringC Mid(int iFirst, int iCount) const;
    EAStringC& MakeLower();
    EAStringC& MakeUpper();
    EAStringC& TrimRight(char cChar);
    EAStringC& TrimRight(const char* pStrText);
    bool StartWith(const char* pStrText) const;
    bool StartWithNoCase(const char* pStrText) const;
    bool EndWith(const char* pStrText) const;
    bool StartWithRemove(const char* pStrText);
    bool EndWithRemove(const char* pStrText);
    char* UTF8_GetBuffer(int iIndex);
    int UTF8_Size() const;
    EAStringC UTF8_Mid(int iFirst) const;
    EAStringC UTF8_Mid(int iFirst, int iCount) const;
    EAStringC& UTF8_Append(const char* pStrText, int iSize);
    int UTF8_Find(const char* pStrText, int iStart) const;
    EAStringC& UTF8_MakeLower();
    EAStringC& UTF8_MakeUpper();
    EAStringC& UTF8_Initialize(int iCharacter);
    void ChangeBuffer(unsigned int uSizeToReserve,
                      unsigned int uOffsetCopy,
                      unsigned int uSizeCopy,
                      EAStringC::CBPushZero bPushZero,
                      unsigned int uInternalSize);
    void InitFromBuffer(const char* pStrText);
    void CalculateHashValue() const;
    void InvalidateHashValue() const;
    static int UTF8_GetCharacterSize(const char* pBuffer);
    static int UTF8_GetCharacterSize(int iCharacter);
    static char* UTF8_GetBuffer(const char* pBuffer, int iIndex);
    static int UTF8_GetSize(const char* pBuffer);
    static int UTF8_GetCharacter(const char* pBuffer);
    static void UTF8_SetCharacter(char* pBuffer, int iCharacter);
    void UTF8_SetOneCharacter(int iCharacter);
    static char* UTF8_ReadCharacter(const char* pBuffer, int* pCharacter);

private:
    DebugDataC* m_pData;

public:
    static char s_EmptyInternalData[kBufferOverhead];
    static AptUserFunctions* sAptCallbacks;
};

class DebugDataC : public EAStringC::StringDataC
{
public:
    char m_strText[256];
};

typedef EAStringC AptNativeString;

EAStringC operator+(const char* pStrText, const EAStringC& strText);

#endif
