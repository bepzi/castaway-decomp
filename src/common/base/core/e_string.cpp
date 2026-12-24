#include "common/base/core/e_string.h"
#include "common/base/core/e_path.h"
#include "common/base/core/e_storage.h"
#include "common/base/core/wcharutil.h"
#include "common/base/stdio/ea_vprintf.h"
#include <ctype.h>
#include <string.h>

char EString::m_null[1] = { 0 };

EString::EString(char c)
{
    char sz[2];
    sz[0] = c;
    sz[1] = 0;
    MakeCopy(sz);
}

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

EString& EString::operator+=(const unsigned short* sz)
{
    char szBuffer[1024];
    CopyWStringToCharStr(sz, szBuffer, sizeof(szBuffer));
    EString t(m_p, szBuffer);
    *this = t;
    return *this;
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

bool EString::MatchesWildcard(const char* szPattern) const
{
    const char* p = m_p;
    const char* pStar = NULL;
    const char* pMatch = NULL;
    while (*p)
    {
        if (*szPattern == '*')
        {
            pStar = ++szPattern;
            pMatch = p + 1;
        }
        else if (*szPattern == '?' || tolower(*szPattern) == tolower(*p))
        {
            szPattern++;
            p++;
        }
        else if (pStar)
        {
            szPattern = pStar;
            p = pMatch++;
        }
        else
        {
            return false;
        }
    }
    for (; *szPattern; szPattern++)
    {
        if (*szPattern != '*')
        {
            return false;
        }
    }
    return true;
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

EString EString::Right(int count) const
{
    int length = strlen(m_p);
    count = count < 0 ? 0 : (count > length ? length : count);
    return EString(m_p + length - count);
}

EString& EString::operator+=(char c)
{
    char sz[2];
    sz[0] = c;
    sz[1] = 0;
    EString t = *this + sz;
    *this = t;
    return *this;
}

EString& EString::operator+=(const char* sz)
{
    EString t = *this + sz;
    *this = t;
    return *this;
}

EString& EString::TrimRight(char c)
{
    int length = strlen(m_p);
    while (length > 0 && m_p[length - 1] == c)
    {
        length--;
    }
    m_p[length] = 0;
    return *this;
}

void EString::Replace(int nIndex, int count, const char* sz)
{
    int length = GetLength();
    if (nIndex > length)
    {
        nIndex = length;
    }
    if (nIndex + count > length)
    {
        count = length - nIndex;
    }

    int insertLength = sz ? strlen(sz) : 0;
    char* p = AllocBuffer(length - count + insertLength + 1);
    if (p)
    {
        memcpy(p, m_p, nIndex);
        memcpy(p + nIndex, sz, insertLength);
        strcpy(p + nIndex + insertLength, m_p + nIndex + count);
        Deallocate(m_p);
        m_p = p;
    }
}

bool EString::Replace(const char* szOld, const char* szNew)
{
    const char* p = strstr(m_p, szOld);
    if (!p)
    {
        return false;
    }

    Replace(p - m_p, strlen(szOld), szNew);
    return true;
}

void EString::Delete(int nIndex, int count) { Replace(nIndex, count, m_null); }

int EString::ReverseFind(char c) const
{
    const char* p = strrchr(m_p, c);
    return p ? p - m_p : -1;
}

void EString::Insert(int nIndex, const char* sz) { Replace(nIndex, 0, sz); }

void EString::Insert(int nIndex, char c)
{
    char sz[2];
    sz[0] = c;
    sz[1] = 0;
    Replace(nIndex, 0, sz);
}

EString& EString::Convert(int value)
{
    char buffer[40];
    Snprintf(buffer, sizeof(buffer), "%d", value);
    buffer[sizeof(buffer) - 1] = 0;
    *this = buffer;
    return *this;
}

EString& EString::Convert(unsigned int value)
{
    char buffer[40];
    Snprintf(buffer, sizeof(buffer), "%u", value);
    buffer[sizeof(buffer) - 1] = 0;
    *this = buffer;
    return *this;
}

EString& EString::Convert(const unsigned short* sz)
{
    Deallocate(m_p);
    int length = ewcslen(sz);
    m_p = AllocBuffer(length + 1);
    CopyWStringToCharStr(sz, m_p, length + 1);
    return *this;
}

EString& EString::Convert(float fValue)
{
    char buffer[40];
    Snprintf(buffer, sizeof(buffer), "%f", fValue);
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

EString EString::ExtractPath() const
{
    char szBuffer[kMaxFileNameLength];
    return EString(::ExtractPath(szBuffer, m_p));
}

void EString::AppendSlash()
{
    char szBuffer[kMaxFileNameLength];
    *this = ::AppendSlash(szBuffer, m_p);
}

void EString::StripFilename()
{
    char szBuffer[kMaxFileNameLength];
    *this = ::ExtractPath(szBuffer, m_p);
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

EString EString::ChangeExtension(const char* szExtension) const
{
    int nDot = ReverseFind('.');
    if (nDot == -1)
    {
        return *this + szExtension;
    }
    return Left(nDot) + szExtension;
}

EString& EString::AppendPath(const char* szPath)
{
    char szBuffer[kMaxFileNameLength];
    ::AppendSlash(szBuffer, m_p);
    strcat(szBuffer, szPath);
    *this = szBuffer;
    return *this;
}

EString& EString::PadRight(int nLength, char c)
{
    while (GetLength() < nLength)
    {
        *this += c;
    }
    return *this;
}

bool EString::EndsWith(const char* sz) const
{
    int nStart = GetLength() - strlen(sz);
    if (nStart < 0)
    {
        return false;
    }
    return strcmp(m_p + nStart, sz) == 0;
}

EString& EString::Prepend(const char* sz)
{
    Replace(0, 0, sz);
    return *this;
}

bool EString::Contains(char c) const
{
    for (const char* p = m_p; *p; p++)
    {
        if (*p == c)
        {
            return true;
        }
    }
    return false;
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
