#include "common/base/core/e_string.h"
#include "common/base/core/e_path.h"
#include "common/base/core/e_storage.h"
#include "common/base/stdio/ea_vprintf.h"
#include <string.h>

char EString::m_null[1] = { 0 };

EString::EString(const char* szSource1, const char* szSource2)
{
    int len1 = szSource1 ? strlen(szSource1) : 0;
    int len2 = szSource2 ? strlen(szSource2) : 0;
    int len = len1 + len2;
    if (len)
    {
        char* pData = AllocBuffer(len + 1);
        if (pData)
        {
            memcpy(pData, szSource1, len1);
            // POTENTIAL RETAIL BUG: szSource2 can be NULL
            memcpy(pData + len1, szSource2, len2 + 1);
            m_p = pData;
            return;
        }
    }
    SetToNull();
}

void EString::SetToNull() { m_p = m_null; }

void EString::Deallocate(char* p)
{
    if (p != m_null)
    {
        FreeBuffer(p);
    }
}

char* EString::AllocBuffer(int nSize)
{
    char* pNew = (char*)MainHeap()->MallocWrapper(nSize, 0);
    return pNew;
}

void EString::FreeBuffer(char* pBuf) { MainHeap()->Free(pBuf); }

static inline bool IsDelimiter(char c, const char* szDelimiters)
{
    bool bFound = false;
    for (; *szDelimiters; szDelimiters++)
    {
        if (c == *szDelimiters)
        {
            bFound = true;
        }
    }
    return bFound;
}

bool EString::GetNextTokenInString(const char* szDelimiters, unsigned int& nStartPos, unsigned int& nEndPos)
{
    if ((int)nStartPos < GetLength())
    {
        const char* szCurrentTokenPointer = m_p + nStartPos;
        while (IsDelimiter(*szCurrentTokenPointer, szDelimiters))
        {
            szCurrentTokenPointer++;
        }

        const char* szStartPtr = szCurrentTokenPointer;
        while (*szCurrentTokenPointer && !IsDelimiter(*szCurrentTokenPointer, szDelimiters))
        {
            szCurrentTokenPointer++;
        }

        if (szStartPtr == szCurrentTokenPointer)
        {
            nEndPos = nStartPos;
            return false;
        }

        nStartPos = szStartPtr - m_p;
        nEndPos = szCurrentTokenPointer - m_p;
        return true;
    }
    return false;
}

int EString::Tokenize(const char* szDelimiters, TArray<EString, TArrayDefaultAllocator>& arrayTokens)
{
    if (*m_p == 0)
    {
        return 0;
    }

    unsigned int nStartPos = 0;
    unsigned int nEndPos = 0;
    while (GetNextTokenInString(szDelimiters, nStartPos, nEndPos))
    {
        arrayTokens.Add(Mid(nStartPos, nEndPos - nStartPos));
        nStartPos = nEndPos + 1;
    }
    return arrayTokens.GetSize();
}

void EString::MakeCopy(const char* szSource)
{
    int len = szSource ? strlen(szSource) : 0;
    if (len)
    {
        int allocSize = len + 1;
        char* p = AllocBuffer(allocSize);
        if (p)
        {
            memcpy(p, szSource, allocSize);
            m_p = p;
            return;
        }
    }
    SetToNull();
}

EString& EString::operator=(const char* szSource)
{
    char* pOld = m_p;
    MakeCopy(szSource);
    Deallocate(pOld);
    return *this;
}

int EString::GetLength() const { return strlen(m_p); }

inline void EString::Reserve(int nLength)
{
    if (nLength)
    {
        int nCurLength = GetLength();
        if (nLength <= nCurLength)
        {
            return;
        }

        char* p = AllocBuffer(nLength + 1);
        if (!p)
        {
            return;
        }

        memcpy(p, m_p, nCurLength + 1);
        Deallocate(m_p);
        m_p = p;
    }
    else
    {
        Empty();
    }
}

EString& EString::MakeUpper()
{
    for (char* c = m_p; *c; c++)
    {
        if (*c >= 'a' && *c <= 'z')
        {
            *c -= 'a' - 'A';
        }
    }
    return *this;
}

EString& EString::MakeLower()
{
    strlwr(m_p);
    return *this;
}

void EString::Empty()
{
    Deallocate(m_p);
    SetToNull();
}

int EString::Compare(const char* sz) const
{
    if (*m_p == 0)
    {
        if (sz == NULL || *sz == 0)
        {
            return 0;
        }
        return -1;
    }
    if (sz == NULL || *sz == 0)
    {
        return 1;
    }
    return strcmp(m_p, sz);
}

int EString::CompareNoCase(const char* sz) const
{
    if (*m_p == 0)
    {
        if (sz == NULL || *sz == 0)
        {
            return 0;
        }
        return -1;
    }
    if (sz == NULL || *sz == 0)
    {
        return 1;
    }
    return stricmp(m_p, sz);
}

EString EString::Mid(int nFirst, int count) const
{
    if (count == -1)
    {
        return EString(m_p + nFirst);
    }
    return EString(m_p + nFirst).Left(count);
}

EString EString::Left(int count) const
{
    count = count < 0 ? 0 : (count > (int)strlen(m_p) ? strlen(m_p) : count);
    EString t(*this);
    t.m_p[count] = 0;
    return t;
}

EString& EString::operator+=(const char* sz)
{
    EString t = *this + sz;
    *this = t;
    return *this;
}

EString& EString::Convert(int value)
{
    char buffer[40];
    Snprintf(buffer, sizeof(buffer), "%d", value);
    buffer[sizeof(buffer) - 1] = 0;
    *this = buffer;
    return *this;
}

EStream& operator<<(EStream& s, const EString& d)
{
    s.WriteString(d.c_str());
    return s;
}

EStream& operator>>(EStream& s, EString& d)
{
    char szBuffer[1024];
    s.ReadString(szBuffer, sizeof(szBuffer));
    d = szBuffer;
    return s;
}

EString EString::ExtractFilename() const
{
    char szBuffer[kMaxFileNameLength];
    return EString(::ExtractFilename(szBuffer, m_p));
}

void EString::AppendSlash()
{
    char szBuffer[kMaxFileNameLength];
    *this = ::AppendSlash(szBuffer, m_p);
}

EString& EString::MakeLegalFilename()
{
    ::MakeLegalFilename(m_p, m_p);
    return *this;
}

EString& EString::MakeLegalSymbolName()
{
    for (char* szThis = m_p; *szThis; szThis++)
    {
        if (*szThis >= 'a' && *szThis <= 'z')
        {
            *szThis -= 'a' - 'A';
        }
        else if (!(*szThis >= 'A' && *szThis <= 'Z') && !(*szThis >= '0' && *szThis <= '9'))
        {
            *szThis = '_';
        }
    }
    return *this;
}

void EString::ForwardToBackSlashes()
{
    for (char* p = m_p; *p; p++)
    {
        if (*p == '/')
        {
            *p = '\\';
        }
    }
}

void EString::ForwardToBackSlashes(char* sz)
{
    for (; *sz; sz++)
    {
        if (*sz == '/')
        {
            *sz = '\\';
        }
    }
}

void EString::BackToForwardSlashes(char* sz)
{
    for (; *sz; sz++)
    {
        if (*sz == '\\')
        {
            *sz = '/';
        }
    }
}

char* const EString::Format(const char* pszFormat, ...)
{
    DECLARE_VA_LIST(argList);
    va_start(argList, pszFormat);
    int nLength = Vsnprintf(NULL, 0, pszFormat, argList);
    va_end(argList);

    Reserve(nLength);

    va_start(argList, pszFormat);
    Vsprintf(m_p, pszFormat, argList);
    va_end(argList);
    return m_p;
}
