#include "common/base/core/e_fixedstring.h"
#include <cstring>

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
