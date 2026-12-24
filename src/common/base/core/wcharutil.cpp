#include "common/base/core/wcharutil.h"
#include "common/base/stdio/ea_printf.h"

size_t ewcslen(const unsigned short* s)
{
    size_t result = 0;
    while (*s)
    {
        result++;
        s++;
    }
    return result;
}

int ewcscmp(const unsigned short* a, const unsigned short* b)
{
    int diff;
    for (;;)
    {
        diff = *a - *b;
        if (diff != 0 || *a++ == 0 || *b++ == 0)
        {
            break;
        }
    }
    return diff;
}

unsigned short* ewcscpy(unsigned short* out, const unsigned short* in)
{
    unsigned short* result = out;
    while (*in)
    {
        *out++ = *in++;
    }
    *out = 0;
    return result;
}

unsigned short* ewcsncpy(unsigned short* dst, const unsigned short* src, size_t n)
{
    unsigned short* result = dst;
    while (*src && n)
    {
        *dst++ = *src++;
        n--;
    }
    for (; n; n--)
    {
        *dst++ = 0;
    }
    return result;
}

int ewcsncmp(const unsigned short* a, const unsigned short* b, size_t n)
{
    int diff;
    int i = 0;
    do
    {
        i++;
        diff = *a - *b;
        if (diff != 0 || *a++ == 0 || *b++ == 0)
        {
            break;
        }
    } while (i < (int)n);
    return diff;
}

const unsigned short* ewcschr(const unsigned short* s, unsigned short c)
{
    while (*s && *s != c)
    {
        s++;
    }
    if (*s)
    {
        return s;
    }
    return NULL;
}

unsigned short* ewcsstr(const unsigned short* s, const unsigned short* pattern)
{
    unsigned int iPatternLen = ewcslen(pattern);
    const unsigned short a = *pattern;
    if (!iPatternLen)
    {
        return NULL;
    }

    const unsigned short* ptr = s;
    while ((ptr = ewcschr(ptr, a)) != NULL)
    {
        if (ewcsncmp(ptr, pattern, iPatternLen) == 0)
        {
            break;
        }
        ptr++;
    }
    return (unsigned short*)ptr;
}

const unsigned short* ewcscat(unsigned short* out, const unsigned short* in)
{
    const unsigned short* result = out;
    out += ewcslen(out);
    while (*in)
    {
        *out++ = *in++;
    }
    *out = 0;
    return result;
}

size_t FloatToWString(float fValue, unsigned short* outBuff, size_t outBuffSize)
{
    char szTempBuff[32];
    Sprintf(szTempBuff, "%f", fValue); // POTENTIAL RETAIL BUG: large values need more than 32 characters
    return CopyCharStrToWString(szTempBuff, outBuff, outBuffSize);
}

size_t IntToWString(int value, unsigned short* outBuff, size_t outBuffSize, int width)
{
    char szTempBuff[32];
    if (width == 0)
    {
        Sprintf(szTempBuff, "%d", value);
    }
    else
    {
        Sprintf(szTempBuff, "%0*d", width, value);
    }
    return CopyCharStrToWString(szTempBuff, outBuff, outBuffSize);
}

size_t CopyCharStrToWString(const char* pIn, unsigned short* pOut, size_t nMax)
{
    size_t i = 0;
    while (*pIn && i < nMax - 1)
    {
        *pOut = *pIn;
        pOut++;
        pIn++;
        i++;
    }
    *pOut = 0;
    return i;
}

size_t CopyWStringToCharStr(const unsigned short* pIn, char* pOut, size_t nMax)
{
    size_t i = 0;
    while (*pIn && i < nMax - 1)
    {
        *pOut = *pIn;
        pOut++;
        pIn++;
        i++;
    }
    *pOut = 0;
    return i;
}
