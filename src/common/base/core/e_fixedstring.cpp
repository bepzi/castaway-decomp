#include "common/base/core/e_fixedstring.h"
#include <cstring>
#include <ctype.h>

char* _fixedStringNull = "";

void EFixedString::Init(void* pBuffer, int bufferLength, bool)
{
    m_p = (char*)pBuffer;
    m_bufferLength = bufferLength;
    m_p[0] = 0;
}

EFixedString::~EFixedString() {}

EFixedString& EFixedString::MakeCopy(const char* szSource)
{
    if (!szSource)
    {
        szSource = _fixedStringNull;
    }

    int len = strlen(szSource);
    len++;
    if (len <= m_bufferLength)
    {
        memcpy(m_p, szSource, len);
    }
    else
    {
        memcpy(m_p, szSource, m_bufferLength - 1);
        m_p[m_bufferLength - 1] = 0;
    }
    return *this;
}

int EFixedString::GetLength() const { return strlen(m_p); }

EFixedString& EFixedString::MakeUpper()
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

EFixedString& EFixedString::MakeLower()
{
    for (char* c = m_p; *c; c++)
    {
        if (*c >= 'A' && *c <= 'Z')
        {
            *c += 'a' - 'A';
        }
    }
    return *this;
}

bool EFixedString::IsNumeric() const
{
    for (const char* p = m_p; *p; p++)
    {
        if (*p < '0' || *p > '9')
        {
            return false;
        }
    }
    return true;
}

bool EFixedString::StartsWith(const char* szString) const
{
    for (const char* p = m_p; *szString; p++, szString++)
    {
        if (*p != *szString)
        {
            return false;
        }
    }
    return true;
}

bool EFixedString::EndsWith(const char* szString) const
{
    int len = strlen(m_p);
    int endLen = strlen(szString);
    return len >= endLen && strcmp(&m_p[len - endLen], szString) == 0;
}

void EFixedString::Truncate(int count)
{
    int len = strlen(m_p);
    if (count < len)
    {
        m_p[count] = 0;
    }
}

void EFixedString::Mid(EFixedString& ret, int first, int count) const
{
    const char* p = &m_p[first];
    int len = strlen(p);
    if (count > len)
    {
        count = len;
    }
    ret.MakeCopy(p);
    ret.Truncate(count);
}

void EFixedString::Right(EFixedString& ret, int count) const
{
    int len = strlen(m_p);
    if (count > len)
    {
        count = len;
    }
    ret.MakeCopy(&m_p[len - count]);
}

int EFixedString::FindNoCase(const char* szString) const
{
    int searchLen = strlen(szString);
    int last = strlen(m_p);
    last -= searchLen;

    for (int i = 0; i <= last; i++)
    {
        bool match = true;
        for (int j = 0; j < searchLen; j++)
        {
            if (!CharsEqualNoCase(m_p[i + j], szString[j]))
            {
                match = false;
                break;
            }
        }

        if (match)
        {
            return i;
        }
    }
    return -1;
}

bool EFixedString::MatchesWildcard(const char* szPattern) const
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

EFixedString& EFixedString::Append(char c)
{
    int len = strlen(m_p);
    if (len + 1 < m_bufferLength)
    {
        m_p[len] = c;
        m_p[len + 1] = 0;
    }
    return *this;
}

int EFixedString::Find(const char* szString) const
{
    const char* p = strstr(m_p, szString);
    return p ? p - m_p : -1;
}

void EFixedString::Remove(EFixedString& scratch, char c)
{
    if (Find(c) == -1)
    {
        return;
    }

    char* szTemp = scratch.m_p;
    char* szThis = m_p;
    while (*szThis)
    {
        if (*szThis != c)
        {
            *szTemp++ = *szThis;
        }
        szThis++;
    }
    *szTemp = 0;
    *this = scratch;
}

EFixedString& EFixedString::TrimRight()
{
    int len = strlen(m_p);
    while (len > 0 && (m_p[len - 1] == ' ' || m_p[len - 1] == '\t'))
    {
        len--;
    }
    m_p[len] = 0;
    return *this;
}

EFixedString& EFixedString::TrimLeft()
{
    const char* p = m_p;
    while (*p == ' ' || *p == '\t')
    {
        p++;
    }
    memmove(m_p, p, strlen(p) + 1);
    return *this;
}

int EFixedString::Compare(const char* szString) const
{
    for (const char* p = m_p;; p++, szString++)
    {
        if (!*p || *p != *szString)
        {
            return *p - *szString;
        }
    }
}

void EFixedString::StripExtension()
{
    int dot = ReverseFind('.');
    if (dot != -1)
    {
        m_p[dot] = 0;
    }
}

bool EFixedString::Contains(const char* szString) const { return Find(szString) != -1; }

void EFixedString::ExtractPath(EFixedString& ret) const
{
    ret = *this;
    char* pSlash = strrchr(ret.m_p, '\\');
    if (pSlash)
    {
        pSlash[1] = 0;
    }
    else
    {
        ret.MakeCopy(".\\");
    }
}

void EFixedString::SplitPath(EFixedString& path, EFixedString& name, EFixedString& extension) const
{
    int slash = ReverseFind('\\');
    path = *this;
    path.Truncate(slash + 1);
    name.MakeCopy(&m_p[slash + 1]);

    int dot = name.ReverseFind('.');
    if (dot == -1)
    {
        extension.m_p[0] = 0;
        return;
    }

    extension.MakeCopy(&name.m_p[dot + 1]);
    name.Truncate(dot);
}

void EFixedString::AppendSlash()
{
    int len = strlen(m_p);
    if (len + 1 < m_bufferLength && (len == 0 || m_p[len - 1] != '\\'))
    {
        m_p[len] = '\\';
        m_p[len + 1] = 0;
    }
}

void EFixedString::ExtractFilename(EFixedString& ret) const
{
    int slash = ReverseFind('\\');
    int dot = ReverseFind('.');
    ret.MakeCopy(&m_p[slash + 1]);
    if (dot > slash)
    {
        ret.Truncate(dot - slash - 1);
    }
}

void EFixedString::ExtractExtension(EFixedString& ret) const
{
    int dot = ReverseFind('.');
    int slash = ReverseFind('\\');
    if (dot == -1 || dot < slash)
    {
        ret.m_p[0] = 0;
        return;
    }

    int start = dot + 1;
    ret.MakeCopy(&m_p[start]);
}

bool EFixedString::CharsEqualNoCase(char a, char b)
{
    if (a == b)
    {
        return true;
    }
    if (a >= 'a' && a <= 'z' && b >= 'A' && b <= 'Z')
    {
        return a - ('a' - 'A') == b;
    }
    if (b >= 'a' && b <= 'z' && a >= 'A' && a <= 'Z')
    {
        return b - ('a' - 'A') == a;
    }
    return false;
}
